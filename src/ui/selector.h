// A list of things to do again, each with its medal. To offer another activity, fill one of these in and hand it to
// Front::openSelector(); the screen (ui/selector.cpp) knows nothing about what is in it.
struct Selector {
  enum Medal { NOT_DONE, DONE, GOLD };
  struct Row {
    std::string name, tag, brief;  // tag: a short word beside the name, such as where it is
    std::string best, target;      // the player's record and what gold takes, as they are shown
    std::string locked;            // why it cannot be started just now; empty when it can
    Medal medal = NOT_DONE;
    int id = 0;  // handed back to start()
  };
  const char *title = "", *verb = "START";  // verb: what the button says
  std::vector<Row> rows;
  int sel = 0;
  std::function<void(int id)> start;  // called as the menu closes
  int golds() const {
    int n = 0;
    for (auto &r : rows) n += r.medal == GOLD;
    return n;
  }
  // Puts the cursor on the first row from `from` on that can be started and is not golded yet, else on `from`.
  void seek(int from = 0) {
    const int n = (int)rows.size();
    sel = from >= 0 && from < n ? from : 0;
    for (int k = 0; k < n; k++)
      if (const int i = (sel + k) % n; rows[i].medal != GOLD && rows[i].locked.empty()) {
        sel = i;
        return;
      }
  }
};
