// A full street is some 180 people, and building their bodies one after another takes most of a frame on a phone. So it is
// shared out over a few cores. Those at the closest level stay with the caller: the finest parts are made and thrown out only there.
struct Figure {
  Skel sk;
  const Look *look;
  Expr e;
  int lod;
};
class CrowdMesh {
  static const int CHUNK = 8;
  struct Part {
    Mesh m;
    std::atomic<bool> ready{false};
  };
  std::vector<std::thread> hands;
  std::mutex mu;
  std::condition_variable go, done;
  std::deque<Part> part;  // of CHUNK people each, joined in order, so that the picture does not depend on who built what
  std::vector<const Figure *> rest;
  std::atomic<int> next{0};
  mat4 X;
  Finish st;
  uint32_t round = 0;
  int parts = 0, busy = 0, want;
  bool open = false, quit = false;

  bool build() {  // the next part that nobody has taken yet; false when there is none
    const int c = next.fetch_add(1);
    if (c >= parts) return false;
    Part &p = part[c];
    p.m.clear();
    MB b(&p.m);
    b.X = X, b.st = st;
    for (int i = c * CHUNK, e = std::min((int)rest.size(), i + CHUNK); i < e; i++) drawPerson(b, rest[i]->sk, *rest[i]->look, rest[i]->lod, rest[i]->e);
    p.ready.store(true, std::memory_order_release);
    return true;
  }
  void work() {
    std::unique_lock<std::mutex> lk(mu);
    for (uint32_t seen = 0;;) {
      go.wait(lk, [&] { return quit || (open && round != seen); });
      if (quit) return;
      seen = round;
      busy++;
      lk.unlock();
      while (build()) {
      }
      lk.lock();
      if (!--busy) done.notify_one();
    }
  }
  static void append(Mesh &o, const Mesh &m) {
    const uint32_t base = (uint32_t)o.v.size();
    const size_t at = o.i.size();
    o.v.insert(o.v.end(), m.v.begin(), m.v.end());
    o.i.insert(o.i.end(), m.i.begin(), m.i.end());
    for (size_t k = at; k < o.i.size(); k++) o.i[k] += base;
  }

public:
  // helpers: threads besides the caller's; below 0: as many as suit this computer
  explicit CrowdMesh(int helpers = -1) : want(helpers >= 0 ? helpers : std::min(3, std::max(0, (int)std::thread::hardware_concurrency() - 2))) {}
  ~CrowdMesh() {
    {
      std::lock_guard<std::mutex> lk(mu);
      quit = true;
    }
    go.notify_all();
    for (auto &t : hands) t.join();
  }
  // Adds everybody to b: those of the finest level first, then the rest, each group in the order given.
  void draw(MB &b, const std::vector<Figure> &all) {
    rest.clear();
    for (const Figure &f : all)
      if (f.lod >= 0) rest.push_back(&f);
    const bool share = want > 0 && (int)rest.size() > CHUNK;
    if (share) {
      while ((int)hands.size() < want) hands.emplace_back([this] { work(); });
      {
        std::lock_guard<std::mutex> lk(mu);
        parts = ((int)rest.size() + CHUNK - 1) / CHUNK;
        while ((int)part.size() < parts) part.emplace_back();
        for (int c = 0; c < parts; c++) part[c].ready.store(false, std::memory_order_relaxed);
        X = b.X, st = b.st;
        next = 0;
        round++;
        open = true;
      }
      go.notify_all();
    }
    for (const Figure &f : all)
      if (f.lod < 0) drawPerson(b, f.sk, *f.look, f.lod, f.e);
    if (!share) {
      for (const Figure *f : rest) drawPerson(b, f->sk, *f->look, f->lod, f->e);
      return;
    }
    // join the parts while the others are still being built, and build some too while there is nothing to join
    for (int c = 0; c < parts; c++) {
      while (!part[c].ready.load(std::memory_order_acquire))
        if (!build()) std::this_thread::yield();
      append(*b.out, part[c].m);
    }
    std::unique_lock<std::mutex> lk(mu);
    open = false;  // a helper that wakes late finds nothing to do, and nobody waits for it
    done.wait(lk, [&] { return !busy; });
  }
};
static CrowdMesh crowdMesh;
