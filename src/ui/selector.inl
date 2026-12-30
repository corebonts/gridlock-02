// Included in Front: the screen for a Selector (ui/selector.h). It is opened from the pause menu, or straight from the
// street, where leaving it goes back to the game.
Selector list;
int listTop = 0;
static const int LIST_ROWS = 8;
enum ListSpot { LIST_BACK = 99, LIST_ROW = 400, LIST_LESS = 380, LIST_MORE, LIST_GO };
void openSelector(Selector s, bool fromGame) {
  openPause();
  list = std::move(s);
  listTop = 0;
  direct = fromGame;
  spots.clear();
  go(SELECT);
}
Act selectorInput(int dy, int dx, bool ok, bool back, int at) {
  if (back || at == LIST_BACK) {
    tick_(1.3f);
    if (direct) return RESUME;
    go(HOME);
    return NOTHING;
  }
  const int n = (int)list.rows.size(), o = (int)list.options.size();
  if (!n) return NOTHING;
  if (dy) {
    list.sel = (list.sel + dy + n) % n;
    tick_();
  }
  // A tap picks a row, a second one starts it: on a phone the first must leave time to read.
  if (at >= LIST_ROW && at < LIST_ROW + n) {
    if (at - LIST_ROW == list.sel)
      ok = true;
    else {
      list.sel = at - LIST_ROW;
      tick_();
    }
  }
  if (at == LIST_LESS) dx = -1;
  if (at == LIST_MORE) dx = 1;
  if (dx && o) {
    list.option = (list.option + dx + o) % o;
    tick_(dx > 0 ? 1.8f : 1.5f);
  }
  if (!ok && at != LIST_GO) return NOTHING;
  const Selector::Row &r = list.rows[list.sel];
  if (!r.locked.empty()) {
    tick_(.7f);
    return NOTHING;
  }
  snd.play(SX_TAPE, .35f, 0, 1.5f);
  if (list.start) list.start(r.id, list.option);
  return RESUME;
}
void selectorScreen() {
  const float W_ = ink.W, H = ink.H;
  const float bw = std::min(W_ - 48, 960.f), bx = (W_ - bw) * .5f, by = 138, bh = H - by - 70;
  const int n = (int)list.rows.size();
  ink.box(0, 0, W_, H, 0, C(Ink::NIGHT, .62f));
  header(list.title, std::max(66.f, bx), 84);
  ink.text(FN_STEN, 24, bx + bw, 92, C(Ink::CAB), fmt("%d OF %d GOLD", list.golds(), n), 1, Hud::ol(2.4f));
  Ink::Dim in(ink, smooth(0, .12f, pageT));
  ink.plate(bx, by, bw, bh, .9f, 12);

  // the columns, from the right: what gold takes, the player's best
  const float xGold = bx + bw - 30, xBest = xGold - 104, xTag = xBest - 210;
  ink.text(FN_CAPS, 14, xBest, by + 24, C(Ink::DUST), "BEST", 1);
  ink.text(FN_CAPS, 14, xGold, by + 24, C(Ink::CAB), "GOLD", 1);
  ink.checkRow(bx + 22, by + 38, bw - 44, 3.6f, .85f);
  listTop = std::max(std::min(listTop, list.sel), list.sel - LIST_ROWS + 1);
  listTop = std::max(0, std::min(listTop, n - LIST_ROWS));
  for (int k = 0; k < LIST_ROWS && listTop + k < n; k++) {
    const int i = listTop + k;
    const Selector::Row &r = list.rows[i];
    const float y = by + 66 + k * 42;
    const bool on = i == list.sel, open = r.locked.empty();
    if (on) ink.box(bx + 14, y - 20, bw - 28, 40, 8, C(0x34313b));
    if (r.medal == Selector::NOT_DONE)
      ink.box(bx + 38, y - 4, 8, 8, 4, C(Ink::DUST, open ? .9f : .45f));
    else
      ink.icon(IC_STAR, bx + 42, y, r.medal == Selector::GOLD ? 24 : 19, C(r.medal == Selector::GOLD ? Ink::CAB : 0x8d9096));
    ink.fit(FN_STEN, 22, bx + 68, y, C(on ? Ink::CAB : Ink::PAPER, open ? 1 : .45f), r.name, xTag - bx - 80);
    ink.fit(FN_CAPS, 13, xTag, y, C(Ink::DUST, open ? 1 : .6f), r.tag, 140);
    ink.text(FN_BODY, 18, xBest, y, C(Ink::PAPER, open ? 1 : .5f), r.best, 1);
    ink.text(FN_BODY, 18, xGold, y, C(r.medal == Selector::GOLD ? Ink::CAB : Ink::PAPER, open ? 1 : .5f), r.target, 1);
    spots.push_back({bx + 14, y - 21, bw - 28, 42, LIST_ROW + i});
  }
  if (listTop > 0) ink.icon(IC_CHEV, bx + bw * .5f, by + 24, 14, C(Ink::PAPER));
  if (listTop + LIST_ROWS < n) ink.icon(IC_CHEV, bx + bw * .5f, by + 66 + LIST_ROWS * 42 - 16, 14, C(Ink::PAPER), Ink::Fx(), PI);

  const float fy = by + bh - 90;
  if (n) {
    const Selector::Row &r = list.rows[list.sel];
    ink.box(bx + 22, fy, bw - 44, 1.2f, 0, C(Ink::DUST, .35f));
    ink.fit(FN_BODY, 17, bx + 30, fy + 24, C(Ink::PAPER, .92f), r.brief, bw - 60);
    const float y = fy + 62, bwide = 190, gx = bx + bw - bwide - 22;
    if (!r.locked.empty())
      ink.fit(FN_BODY, 18, bx + 30, y, C(Ink::STOP), r.locked, bw - 60);
    else {
      if (list.optionName && !list.options.empty()) {
        const float vx = bx + 128, vw = std::min(300.f, gx - vx - 18);
        ink.text(FN_CAPS, 16, bx + 30, y, C(Ink::DUST), list.optionName);
        ink.box(vx, y - 16, vw, 32, 6, C(0x24222a));
        ink.fit(FN_CAPS, 17, vx + vw * .5f, y + .5f, C(Ink::PAPER), list.options[list.option], vw - 56, 0);
        for (float s : {-1.f, 1.f}) ink.icon(IC_CHEV, vx + vw * .5f + s * (vw * .5f - 15), y, 12, C(Ink::CAB), Ink::Fx(), s * PI / 2);
        spots.push_back({vx, y - 22, vw * .5f, 44, LIST_LESS});
        spots.push_back({vx + vw * .5f, y - 22, vw * .5f, 44, LIST_MORE});
      }
      ink.box(gx, y - 20, bwide, 40, 6, C(Ink::CAB));
      ink.text(FN_STEN, 24, gx + bwide * .5f, y, C(Ink::NIGHT), list.verb, 0);
      spots.push_back({gx, y - 24, bwide, 48, LIST_GO});
    }
  }
  const char *bk = gGamepadActive ? "B" : "ESC";
  const float bkw = ink.keyW(bk, 11.5f), ex = bx + bw - bkw - 54;
  ink.text(FN_BODY, 15, ex + bkw + 8, by - 18, C(Ink::PAPER, .8f), "Back");
  ink.key(ex, by - 18, bk, 11.5f);
  spots.push_back({ex - 8, by - 36, bkw + 56, 36, LIST_BACK});
  std::vector<KeyRow> keys_{{gGamepadActive ? "LS" : "W S", "Choose"}};
  if (list.optionName) keys_.push_back({gGamepadActive ? "LS" : "A D", list.optionName});
  keys_.push_back({gGamepadActive ? "A" : "ENTER", list.verb});
  keys_.push_back({bk, "Back"});
  foot(keys_);
}
