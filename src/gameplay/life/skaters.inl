// Skaters who are not the player: a light rider for the skate parks and later for the pavements, with its boards.
bool skate(int i, float dt, bool bailed) { return false; }  // a whole turn in place of person(); true when the player ran into him
void sceneWrite(const Npc &n, NpcS &o) const { pastimeWrite(n, o); }  // the last word on what the snapshot says of him
void sceneDraw(MB &b, const Snap &s, const View &v) { pastimeDraw(b, s, v); }  // what draw() does not: the boards
