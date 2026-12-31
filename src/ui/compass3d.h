// ============================================================================
//  21b. 3D NAVIGATION COMPASS
//      A floating, brushed-steel backlit NYC marquee chevron hovering at
//      top-center (recessed glowing faceplate + nested luminous chevrons in
//      the active blip color). Rendered into a small supersampled offscreen
//      depth-tested FBO so it never clips world geometry and stays crisp in
//      every camera mode (including hood cam) on both Linux and Android GLES 3.2.
// ============================================================================

struct Compass3D {
  static constexpr int FBO_W = 336, FBO_H = 168;
  static constexpr float BOX_W = 168.f, BOX_H = 84.f;
  static constexpr float RESERVE_H = 104.f;  // 3D chevron + compact distance pill underneath

  GpuMesh mesh;
  Target fbo;
  Prog prog, blitProg;
  GLuint blitVao = 0;
  bool ready = false;

  float visA = 0.f;
  float smoothYaw = 0.f, smoothPitch = 0.f, smoothBank = 0.f;
  float clock = 0.f;
  bool seeded = false;

  static void addTri(MB &b, vec3 p0, vec3 p1, vec3 p2, vec3 col, float surfType, bool planarUv = false);

  static void addQuad(MB &b, vec3 p0, vec3 p1, vec3 p2, vec3 p3, vec3 col, float surfType, bool planarUv = false);

  void buildMesh();

  void ensureInit();

  static std::string formatDist(float meters);

  void draw(const Snap &s, const View &v, float dt, float topY, float alpha, bool enabled);
};
SHARED Compass3D gCompass3D;
