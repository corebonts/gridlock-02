// ============================================================================
//  THE METRO: tunnels, stations and what stands beside the tracks. Built from metro::map() alone; how each station looks is in metro_style.inl.
//  Included inside gridlock_kit_impl::Kit. Do NOT add non-static data members to Kit; atlas UVs must be inline static.
// ============================================================================
struct MetroArt {
  vec4 tablet, frieze, badge, number, head, hang[2];  // the name in mosaic, one length of the frieze, the motif, the sign on the columns, over the stairs, over the platforms
};
inline static std::vector<MetroArt> tMtStop;  // by stop; empty ones for those that are not built
inline static std::vector<vec4> tMtPassage;   // by roomDefs(), only the passages
inline static std::vector<vec4> tMtExit;      // by way in
inline static vec4 tMtToken, tMtFare, tMtDanger, tMtStaff, tMtPhone, tMtExitUp, tMtWayOut, tMtDoNot, tMtNews, tMtShine, tMtPhoto, tMtFlower, tMtVolt, tMtClosed, tMtYard, tMtSlow, tMtTrackNo[4], tMtGang, tMtOld[4], tMtSleep, tMtSoon, tMtCola, tMtSnack, tMtVend, tMtHose, tMtClock, tMtHere, tMtWet, tMtRoom[metro::SPACE_N];

void paintMetro();
void metroNear(int line, float s0, float s1);  // all that lies below the street between two places on a line
void metroFar(int line, float s0, float s1);
void metroHead(int way);                       // what stands on the pavement round a flight of stairs
