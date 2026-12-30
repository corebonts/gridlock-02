// Pastimes at the river and in the parks: anglers, chess players, pigeon feeders, joggers who stretch and tai chi groups, with their places.
void sceneSites(const Tile &t, float R) {}  // places from the props and rails of a live tile, R around the player
void sceneSpots(float R) {}                 // places at fixed coordinates
void sceneStaff(bool now) {}                // fills them; now: in view as well
void sceneAct(int i, float dt, float &face, float &arm, float &talk) {}  // somebody standing or sitting somewhere with an act of his own
