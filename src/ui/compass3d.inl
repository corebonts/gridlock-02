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

  // aM.z carries surface type:
  //   0.00 = dark brushed-steel housing wall & underside
  //   0.25 = recessed inner channel trough wall (catches warm bounce glow)
  //   0.50 = machined silver-steel chamfered outer rim
  //   1.00 = recessed backlit faceplate with nested luminous chevrons
  static void addTri(MB &b, vec3 p0, vec3 p1, vec3 p2, vec3 col, float surfType, bool planarUv = false) {
    vec3 n = cross(p1 - p0, p2 - p0);
    float l = len(n);
    n = l > 1e-6f ? n * (1.f / l) : vec3{0, 1, 0};
    b.st = S(col, M_PLAIN, .3f, surfType);
    uint32_t i0 = b.vert(p0, n, planarUv ? vec2{p0.x, p0.z} : vec2{0, 0});
    b.vert(p1, n, planarUv ? vec2{p1.x, p1.z} : vec2{0, 0});
    b.vert(p2, n, planarUv ? vec2{p2.x, p2.z} : vec2{0, 0});
    b.tri(i0, i0 + 1, i0 + 2);
  }

  static void addQuad(MB &b, vec3 p0, vec3 p1, vec3 p2, vec3 p3, vec3 col, float surfType, bool planarUv = false) {
    addTri(b, p0, p1, p2, col, surfType, planarUv);
    addTri(b, p0, p2, p3, col, surfType, planarUv);
  }

  // Swept 4-point delta marquee chevron centered at origin, pointing along local -Z.
  void buildMesh() {
    Mesh m;
    MB b(&m);

    // 4-point elongated delta outline (~1.41:1 length-to-width, clockwise viewed from +Y):
    // 0: tip (-Z), 1: right wing (+X,+Z), 2: tail notch (+Z), 3: left wing (-X,+Z)
    static const vec2 O[4] = {
        {0.00f, -1.52f}, {+0.92f, +1.08f}, {0.00f, +0.44f}, {-0.92f, +1.08f},
    };
    // Crisp chamfered outer metal lip (top edge of brushed-steel housing).
    static const vec2 L[4] = {
        {0.00f, -1.45f}, {+0.86f, +1.01f}, {0.00f, +0.39f}, {-0.86f, +1.01f},
    };
    // Inner rim of the channel-letter bezel opening (generous backlit face).
    // Leading edge slope dz/d|x| = 2.20 / 0.76 = 2.894737; trailing edge = 0.61 / 0.76 = 0.80263.
    static const vec2 I[4] = {
        {0.00f, -1.30f}, {+0.76f, +0.90f}, {0.00f, +0.29f}, {-0.76f, +0.90f},
    };
    // Slightly inset bottom rim so the heavy steel chassis tapers cleanly underneath.
    static const vec2 B[4] = {
        {0.00f, -1.44f}, {+0.86f, +1.00f}, {0.00f, +0.38f}, {-0.86f, +1.00f},
    };

    const float yLipTop  = +0.21f;  // top of machined metal bezel
    const float yBevel   = +0.14f;  // outer metallic bevel shoulder
    const float yFace    = +0.10f;  // recessed backlit acrylic faceplate
    const float ySideBot = -0.17f;  // lower brushed-steel wall
    const float yBot     = -0.24f;  // underside center

    const vec3 steelDark  = rgb(0x23252c);
    const vec3 steelRim   = rgb(0x7c828d);
    const vec3 troughCol  = rgb(0x1b1817);
    const vec3 faceCol    = {1.f, 1.f, 1.f};

    // 1. Recessed backlit faceplate (2 clean triangles splitting along centerline tip -> notch).
    // Uses planar (x, z) UVs so FS_COMP evaluates razor-sharp parallel chevrons.
    addTri(b, {I[0].x, yFace, I[0].y}, {I[2].x, yFace, I[2].y}, {I[1].x, yFace, I[1].y}, faceCol, 1.0f, true);
    addTri(b, {I[0].x, yFace, I[0].y}, {I[3].x, yFace, I[3].y}, {I[2].x, yFace, I[2].y}, faceCol, 1.0f, true);

    // 2. Perimeter housing: inner recessed trough, flat top metal frame, metallic chamfer, steel side wall, bottom bevel.
    for (int i = 0; i < 4; i++) {
      int j = (i + 1) % 4;
      vec3 fi{I[i].x, yFace, I[i].y},    fj{I[j].x, yFace, I[j].y};
      vec3 ii{I[i].x, yLipTop, I[i].y},  ij{I[j].x, yLipTop, I[j].y};
      vec3 li{L[i].x, yLipTop, L[i].y},  lj{L[j].x, yLipTop, L[j].y};
      vec3 oi{O[i].x, yBevel, O[i].y},   oj{O[j].x, yBevel, O[j].y};
      vec3 di{O[i].x, ySideBot, O[i].y}, dj{O[j].x, ySideBot, O[j].y};
      vec3 bi{B[i].x, yBot, B[i].y},     bj{B[j].x, yBot, B[j].y};

      // Inner trough vertical wall (faces inward toward glowing faceplate).
      addQuad(b, ii, fi, fj, ij, troughCol, 0.25f);
      // Top flat dark brushed-steel frame around the recessed face.
      addQuad(b, li, ii, ij, lj, steelDark, 0.0f);
      // Machined silver-steel chamfered outer rim catching highlights.
      addQuad(b, oi, li, lj, oj, steelRim, 0.50f);
      // Brushed-steel side wall.
      addQuad(b, di, oi, oj, dj, steelDark, 0.0f);
      // Lower metallic edge bevel.
      addQuad(b, bi, di, dj, bj, steelRim, 0.50f);
    }

    // 3. Underside brushed-steel plate.
    addTri(b, {B[0].x, yBot, B[0].y}, {B[1].x, yBot, B[1].y}, {B[2].x, yBot, B[2].y}, steelDark, 0.0f);
    addTri(b, {B[0].x, yBot, B[0].y}, {B[2].x, yBot, B[2].y}, {B[3].x, yBot, B[3].y}, steelDark, 0.0f);

    mesh.upload(m, false);
  }

  void ensureInit() {
    if (ready) return;
    ready = true;
    buildMesh();
    fbo = R.makeTarget(FBO_W, FBO_H, GL_RGBA16F, true);
    glGenVertexArrays(1, &blitVao);

    static const char *VS_COMP = R"GLSL(
layout(location=0) in vec3 aP;
layout(location=1) in vec4 aN;
layout(location=2) in vec2 aU;
layout(location=3) in vec4 aC;
layout(location=4) in vec4 aM;
uniform mat4 uModel, uVP;
out vec3 vN, vCol, vPos;
out vec2 vUv;
out float vSurf;
void main(){
  vec4 wp = uModel * vec4(aP, 1.0);
  vPos = wp.xyz;
  vN = normalize(mat3(uModel) * aN.xyz);
  vCol = aC.rgb;
  vUv = aU;
  vSurf = aM.z;
  gl_Position = uVP * wp;
}
)GLSL";

    static const char *FS_COMP = R"GLSL(
in vec3 vN, vCol, vPos;
in vec2 vUv;
in float vSurf;
uniform vec3 uTint, uEye;
uniform float uPulse, uTime;
out vec4 o;
void main(){
  vec3 N = normalize(vN);
  vec3 V = normalize(uEye - vPos);
  vec3 L1 = normalize(vec3(-0.42, 0.85, 0.52));
  vec3 L2 = normalize(vec3(0.70, 0.32, -0.50));
  float ndl1 = max(dot(N, L1), 0.0);
  float ndl2 = max(dot(N, L2), 0.0);
  vec3 H1 = normalize(L1 + V);
  vec3 H2 = normalize(L2 + V);
  float fres = pow(1.0 - max(dot(N, V), 0.0), 3.0);

  if (vSurf > 0.75) {
    // Backlit translucent faceplate with bright border tube + 3 nested glowing chevrons (>>>)
    float ax = abs(vUv.x);
    float s = vUv.y - 2.894737 * ax;     // constant along leading-edge parallel chevrons (-1.30 at front -> +0.29 at tail)
    float r = vUv.y - 0.80263 * ax;      // +0.29 along trailing edges, -1.30 at front tip
    float dLead  = max(0.0, (s + 1.30) * 0.3265);   // Euclidean distance from leading inner bezel
    float dTrail = max(0.0, (0.29 - r) * 0.7799);   // Euclidean distance from trailing inner bezel
    float dEdge  = min(dLead, dTrail);

    // Inner glowing perimeter outline just inside the steel bezel
    float rimGlow = smoothstep(0.085, 0.014, abs(dEdge - 0.030));
    // Subtle dark trough vignette right against the steel wall
    float troughAO = smoothstep(0.0, 0.048, dEdge);

    // 3 nested luminous V-chevron ribs marching toward the tip
    float maskIn = smoothstep(0.022, 0.082, dEdge);
    float c1 = smoothstep(0.115, 0.022, abs(s - (-0.92)));
    float c2 = smoothstep(0.115, 0.022, abs(s - (-0.50)));
    float c3 = smoothstep(0.115, 0.022, abs(s - (-0.08)));

    // Gentle forward marquee wave (rear -> front tip)
    float w1 = 0.80 + 0.20 * sin(uTime * 4.2 + 2.2);
    float w2 = 0.80 + 0.20 * sin(uTime * 4.2 + 1.1);
    float w3 = 0.80 + 0.20 * sin(uTime * 4.2 + 0.0);
    float chev = max(max(c1 * w1, c2 * w2), c3 * w3) * maskIn;

    // Rich backlit color body + luminous core along ribs & perimeter
    vec3 hotCore = mix(uTint, vec3(1.0, 0.96, 0.84), 0.48);
    vec3 deepTint = uTint * 0.94;
    float energy = clamp(rimGlow * 0.86 + chev * 1.05, 0.0, 1.25);

    vec3 face = mix(deepTint * (0.64 + 0.34 * troughAO), hotCore * 1.16, clamp(energy * 0.78, 0.0, 1.0));
    // Soft glossy acrylic reflection on top of the backlit glass
    float glassSpec = pow(max(dot(N, H1), 0.0), 42.0) * 0.28;
    face += vec3(1.0, 0.97, 0.90) * glassSpec + uTint * (uPulse * 0.28);
    // Keep alpha = 1.0, allow slight HDR (>1.0) in RGBA16F FBO so FS_BLIT blooms the lit core!
    o = vec4(face, 1.0);
    return;
  }

  if (vSurf > 0.38) {
    // Machined silver-steel chamfered edge trim
    float spec1 = pow(max(dot(N, H1), 0.0), 44.0);
    float spec2 = pow(max(dot(N, H2), 0.0), 28.0);
    vec3 lit = vCol * (0.48 + 0.68 * ndl1 + 0.35 * ndl2)
             + vec3(0.95, 0.97, 1.0) * (spec1 * 0.75 + spec2 * 0.35)
             + uTint * (fres * 0.22);
    o = vec4(clamp(lit, 0.0, 1.0), 1.0);
    return;
  }

  if (vSurf > 0.15) {
    // Recessed inner bezel trough catching warm bounce light from the lit faceplate
    vec3 lit = vCol * (0.35 + 0.35 * ndl1) + uTint * (0.34 + 0.16 * uPulse);
    o = vec4(clamp(lit, 0.0, 1.0), 1.0);
    return;
  }

  // Dark brushed-steel outer housing walls & underside
  float spec = pow(max(dot(N, H1), 0.0), 24.0);
  float rimSpec = pow(max(dot(N, H2), 0.0), 18.0);
  vec3 lit = vCol * (0.42 + 0.62 * ndl1 + 0.28 * ndl2)
           + vec3(0.65, 0.70, 0.78) * (spec * 0.34 + rimSpec * 0.18)
           + mix(vec3(0.42, 0.46, 0.54), uTint, 0.35) * (fres * 0.28);
  o = vec4(clamp(lit, 0.0, 1.0), 1.0);
}
)GLSL";

    static const char *VS_BLIT = R"GLSL(
uniform vec4 uRect; // x0, y0, w, h in NDC (-1..1)
out vec2 vU;
void main(){
  int idx = (gl_VertexID == 0) ? 0 : (gl_VertexID == 1) ? 1 : (gl_VertexID == 2) ? 2 :
            (gl_VertexID == 3) ? 2 : (gl_VertexID == 4) ? 1 : 3;
  vec2 p = vec2((idx & 1) != 0 ? 1.0 : 0.0, (idx & 2) != 0 ? 1.0 : 0.0);
  vU = p;
  gl_Position = vec4(uRect.x + p.x * uRect.z, uRect.y + p.y * uRect.w, 0.0, 1.0);
}
)GLSL";

    static const char *FS_BLIT = R"GLSL(
in vec2 vU;
uniform sampler2D uTex;
uniform float uAlpha;
out vec4 o;
vec3 bloomTap(vec2 u) {
  vec4 s = texture(uTex, clamp(u, vec2(0.0), vec2(1.0)));
  float l = max(s.r, max(s.g, s.b));
  return s.rgb * smoothstep(0.62, 1.12, l) * s.a;
}
void main(){
  vec4 fg = texture(uTex, vU);
  // Subtle backlit halo around the glowing chevron face
  vec2 px = vec2(1.0 / 336.0, 1.0 / 168.0);
  vec3 glow = (bloomTap(vU + vec2( 3.0,  0.0) * px) + bloomTap(vU + vec2(-3.0,  0.0) * px) +
               bloomTap(vU + vec2( 0.0,  3.0) * px) + bloomTap(vU + vec2( 0.0, -3.0) * px) +
               bloomTap(vU + vec2( 5.5,  5.5) * px) + bloomTap(vU + vec2(-5.5,  5.5) * px) +
               bloomTap(vU + vec2( 5.5, -5.5) * px) + bloomTap(vU + vec2(-5.5, -5.5) * px)) * 0.125;
  // Soft drop shadow beneath the steel housing
  vec2 shU = vU + vec2(0.0, 0.070);
  float sh = (shU.y <= 1.0) ? texture(uTex, shU).a : 0.0;
  float shA = sh * 0.46 * (1.0 - fg.a);
  float glA = clamp(max(glow.r, max(glow.g, glow.b)) * 0.42, 0.0, 0.42) * (1.0 - fg.a);

  vec3 fgTone = clamp(fg.rgb, 0.0, 1.0);
  vec3 col = fgTone * fg.a + glow * (0.28 * fg.a + glA * 1.15);
  float a = clamp(fg.a + max(shA, glA), 0.0, 1.0);
  if (a < 0.005) discard;
  o = vec4(clamp(col / max(a, 1e-4), 0.0, 1.0), a * uAlpha);
}
)GLSL";

    prog = makeProg("compass3d", VS_COMP, FS_COMP, "", false, false);
    blitProg = makeProg("compass3d_blit", VS_BLIT, FS_BLIT, "", false, false);
  }

  static std::string formatDist(float meters) {
    float ft = std::max(0.f, meters) * 3.28084f;
    if (ft < 25.f) return "HERE";
    if (ft < 1000.f) return fmt("%d FT", (int)(roundf(ft / 10.f) * 10.f));
    if (ft < 5280.f) return fmt("%.2f MI", ft / 5280.f);
    return fmt("%.1f MI", ft / 5280.f);
  }

  void draw(const Snap &s, const View &v, float dt, float topY, float alpha, bool enabled) {
    clock += dt;
    const Chart::CompassNav nav = chart.compassNav(s);
    const bool want = enabled && nav.active && alpha > .02f;
    visA = damp(visA, want ? 1.f : 0.f, want ? 12.f : 16.f, dt);
    if (!want) {
      if (visA < .02f) seeded = false;
      return;
    }
    const float a = visA * alpha;
    if (a < .02f) return;

    ensureInit();

    // Decompose aim vector in camera horizontal frame (+right, +fwd, +up).
    vec3 camFwd = flat(v.at - v.eye);
    if (len2(camFwd) < 1e-6f) camFwd = {1, 0, 0};
    camFwd = norm(camFwd);
    const vec3 camRight{-camFwd.z, 0.f, camFwd.x};

    vec3 to = nav.aimPos - s.pos;
    vec3 toFlat = flat(to);
    float targetYaw = 0.f;
    if (len2(toFlat) > 1e-4f) {
      vec3 dirH = norm(toFlat);
      targetYaw = atan2f(dot(dirH, camRight), dot(dirH, camFwd));
    }
    float targetPitch = 0.f;
    if (nav.aerial || fabsf(to.y) > 9.f) {
      float hDist = std::max(4.f, len(toFlat));
      targetPitch = clampf(atan2f(to.y, hDist), -.58f, .58f);
    }

    if (!seeded) {
      smoothYaw = targetYaw;
      smoothPitch = targetPitch;
      smoothBank = 0.f;
      seeded = true;
    } else {
      float dy = wrapPi(targetYaw - smoothYaw);
      float step = dy * (1.f - expf(-11.f * dt));
      smoothYaw = wrapPi(smoothYaw + step);
      float yawRate = dt > 1e-4f ? dy / std::max(dt, .016f) : 0.f;
      float targetBank = clampf(yawRate * .14f, -.38f, .38f);
      smoothBank = damp(smoothBank, targetBank, 9.f, dt);
      smoothPitch = damp(smoothPitch, targetPitch, 9.f, dt);
    }

    const float bob = sinf(clock * 2.8f) * .045f;
    const float closeK = smooth(42.f, 8.f, nav.distM);
    const float pulse = closeK * (.5f + .5f * sinf(clock * 6.5f));
    const float sc = 1.f + .06f * pulse;

    mat4 model = mTrans({0.f, bob, 0.f}) *
                 mQuat(qaxis({0, 1, 0}, -smoothYaw)) *
                 mQuat(qaxis({1, 0, 0}, smoothPitch)) *
                 mQuat(qaxis({0, 0, 1}, -smoothBank));
    model.m[0] *= sc; model.m[1] *= sc; model.m[2] *= sc;
    model.m[4] *= sc; model.m[5] *= sc; model.m[6] *= sc;
    model.m[8] *= sc; model.m[9] *= sc; model.m[10] *= sc;

    const vec3 eye{0.f, 2.52f, 3.72f};
    const mat4 vp = mPersp(.60f, (float)FBO_W / (float)FBO_H, .2f, 20.f) * mLook(eye, {0.f, -.04f, -.08f}, {0, 1, 0});

    // Flush pending 2D Ink geometry before switching FBOs.
    ink.flush();

    // 1. Render 3D chevron into clean offscreen depth-tested FBO.
    glBindFramebuffer(GL_FRAMEBUFFER, fbo.fb);
    glViewport(0, 0, FBO_W, FBO_H);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LEQUAL);
    glClearDepthf(1.f);
    glClearColor(0.f, 0.f, 0.f, 0.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    prog.use();
    prog.m("uModel", model);
    prog.m("uVP", vp);
    prog.v3("uTint", rgb(nav.col));
    prog.v3("uEye", eye);
    prog.f("uPulse", pulse);
    prog.f("uTime", clock);
    glBindVertexArray(mesh.vao);
    glDrawElements(GL_TRIANGLES, mesh.n, GL_UNSIGNED_INT, nullptr);

    // 2. Composite supersampled 3D chevron onto ink.fb at top-center.
    glBindFramebuffer(GL_FRAMEBUFFER, ink.fb);
    glViewport(0, 0, ink.pw, ink.ph);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

    const float x0 = ink.W * .5f - BOX_W * .5f;
    const float y0 = topY;
    const float ndcX = (x0 / ink.W) * 2.f - 1.f;
    const float ndcW = (BOX_W / ink.W) * 2.f;
    const float ndcY = 1.f - ((y0 + BOX_H) / ink.H) * 2.f;
    const float ndcH = (BOX_H / ink.H) * 2.f;

    blitProg.use();
    R.tex(TU_A, GL_TEXTURE_2D, fbo.tex);
    blitProg.i("uTex", TU_A);
    const float rect[4] = {ndcX, ndcY, ndcW, ndcH};
    glUniform4fv(blitProg.u("uRect"), 1, rect);
    blitProg.f("uAlpha", a);
    glBindVertexArray(blitVao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glDisable(GL_BLEND);

    // 3. Draw compact NYC-styled distance & next-turn pill directly underneath via Ink.
    Ink::Dim dim(ink, a);
    const std::string distTxt = formatDist(nav.distM);
    const bool showNext = nav.nextTurn != Chart::NT_NONE;
    const float distW = ink.width(FN_DIN, 14.5f, distTxt);
    const float nextW = showNext ? (ink.width(FN_CAPS, 11.5f, "NEXT") + 28.f) : 0.f;
    const float pillW = distW + 28.f + nextW;
    const float pillH = 22.f;
    const float px = ink.W * .5f - pillW * .5f;
    const float py = topY + BOX_H + 1.f;
    const float midY = py + pillH * .5f;

    ink.plate(px, py, pillW, pillH, .82f, 6.f);
    ink.disc(px + 10.5f, midY, 3.6f, Ink::C(nav.col));
    ink.text(FN_DIN, 14.5f, px + 19.f, midY + .5f, Ink::C(Ink::PAPER), distTxt);
    if (showNext) {
      float nx = px + 19.f + distW + 9.f;
      ink.line({nx, py + 5.f}, {nx, py + pillH - 5.f}, 1.2f, Ink::C(Ink::PAPER, .25f));
      nx += 7.f;
      ink.text(FN_CAPS, 11.5f, nx, midY + .5f, Ink::C(nav.col), "NEXT");
      nx += ink.width(FN_CAPS, 11.5f, "NEXT") + 10.f;
      float rot = nav.nextTurn == Chart::NT_LEFT  ? -PI * .5f
                : nav.nextTurn == Chart::NT_RIGHT ? PI * .5f
                : nav.nextTurn == Chart::NT_UTURN ? PI
                                                  : 0.f;
      ink.icon(IC_CHEV, nx, midY, 12.f, Ink::C(nav.col), Ink::Fx(), rot);
    }
  }
};
static Compass3D gCompass3D;
