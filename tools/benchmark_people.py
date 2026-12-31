"""Build an isolated Android app that measures what people cost on a phone. Never installs or launches it.

  python3 tools/benchmark_people.py <new directory> --label before [--source <checkout>]

Every label is an app of its own (com.gridlock02.peoplebench.<label>), so two versions can be installed side by side next to the
game and run in turns. It shows six scenes of 300 frames, unlimited by vsync, logs "PeopleBench" lines and quits.
Rendering is at a fixed resolution: the adaptive scale and the lite mode are held off.
"""
import argparse
from pathlib import Path
import re
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]
STAGE = r"""
static int gBenchPhase = 0, gBenchFrame = 0;
static float gBenchMs = 0;
static size_t gBenchTris = 0;
static const vec3 BENCH_AT{91, 0, -50};
// 0 nobody, 1 a full street, 2 eight people at five metres, 3 one face filling the picture, 4 the full street at night, 5 Dex's face, in the finest detail there is
static void benchPeople(MB &b, const Snap &s) {
  static std::vector<Look> look;
  static const Look dex = skaterLook();
  if (look.empty())
    for (int i = 0; i < 180; i++) {
      Rng r(i * 7919 + 17);
      look.push_back(randomLook(r));
    }
  const auto t = std::chrono::steady_clock::now();
  const size_t tris = b.out->i.size();
  CROWD_BEGIN
  const int n = gBenchPhase == 0 ? 0 : gBenchPhase == 2 ? 8 : gBenchPhase == 3 || gBenchPhase == 5 ? 1 : 180;
  for (int i = 0; i < n; i++) {
    NpcS p;
    p.id = (int16_t)i;
    p.yaw = PI / 2 + (i % 5 - 2) * .3f;
    p.speed = n == 1 || i % 4 == 0 ? 0.f : 1.4f;
    p.phase = gBenchFrame * (1.4f * 4.75f / 60) + i;
    int lod = 0;
    if (n > 8) {
      const float d = i < 7 ? 4 + i * .6f : i < 30 ? 9 + (i - 7) * .68f : i < 72 ? 25 + (i - 30) * .78f : 58 + (i - 72) * .6f;
      lod = i < CLOSEST ? -1 : i < 7 ? 0 : i < 30 ? 1 : i < 72 ? 2 : 3;
      p.p = BENCH_AT + vec3{(i * 37 % 13 - 6) * std::min(1.f, d * .09f), 0, 7 - d};
    } else
      p.p = BENCH_AT + vec3{n == 1 ? 0 : (i - 3.5f) * .62f, 0, n == 1 ? 5.9f : 2.f};
    const Look &l = gBenchPhase == 5 ? dex : look[i];
    const Skel sk = personSkel(p, l, s);
    DRAW_PERSON
  }
  CROWD_END
  gBenchTris = (b.out->i.size() - tris) / 3;
  gBenchMs = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t).count();
}
"""
LOOP = r"""
        static int total = -180;
        static std::vector<float> frameMs, gpu, cpu;
        static double lastFrame = 0;
        if (total == -180) {
          game.mode = Game::PLAY;
          front.title = false;
          sk8.respawn({91, 0, 60}, 0);
          hero.p = sk8.pos;
          W.stream(BENCH_AT, {}, true);
        }
        gBenchPhase = std::max(0, total) / 300;
        gBenchFrame = total;
        gEnv.hour = gBenchPhase == 4 ? 22 : 14;
        gEnv.rain = gEnv.wet = gEnv.fog = 0;
        if (total < -120) {
          game.advance(1.f / 60);
          W.stream(BENCH_AT, {}, true);
        }
        R.scale = 1;
        R.lite = false;
        View camera;
        camera.eye = BENCH_AT + vec3{0, 1.65f, 7};
        camera.at = BENCH_AT + vec3{0, gBenchPhase == 3 || gBenchPhase == 5 ? 1.58f : 1.1f, 0};
        camera.fov = gBenchPhase == 3 || gBenchPhase == 5 ? .36f : .9f;
        game.draw(camera, 1.f / 60, 0, pw, ph, BENCH_HEIGHT.f / ph);
        // The first 60 frames of a scene are left out: the clocks of the phone and the timer's average settle in them.
        if (total >= 0 && total % 300 >= 60) {
          frameMs.push_back((float)(t0 - lastFrame) * 1000);
          gpu.push_back(R.gpuMs);
          cpu.push_back(gBenchMs);
          if (total % 300 == 299) {
            for (auto *v : {&frameMs, &gpu, &cpu}) std::sort(v->begin(), v->end());
            const size_t k = gpu.size() / 2, hi = gpu.size() * 95 / 100;
            __android_log_print(ANDROID_LOG_INFO, "PeopleBench", "BENCH_LABEL scene=%d %dx%d frame=%.2f frame95=%.2f gpu=%.2f people_cpu=%.3f people_cpu95=%.3f triangles=%zu",
                                gBenchPhase, int(pw * (BENCH_HEIGHT.f / ph)), BENCH_HEIGHT, frameMs[k], frameMs[hi], gpu[k], cpu[k], cpu[hi], gBenchTris);
            frameMs.clear();
            gpu.clear();
            cpu.clear();
          }
        }
        lastFrame = t0;
        if (++total >= 1800) {
          __android_log_print(ANDROID_LOG_INFO, "PeopleBench", "BENCH_LABEL done");
          front.quit = true;
        }
"""


def replace(path, old, new):
    text = path.read_text()
    assert text.count(old) == 1, (path, old, text.count(old))
    path.write_text(text.replace(old, new))


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("directory", type=Path, help="new directory for the build")
    ap.add_argument("--label", required=True, help="short name of this version, a-z and digits")
    ap.add_argument("--source", type=Path, default=ROOT, help="checkout to build (default: this one)")
    ap.add_argument("--height", type=int, default=782, help="lines rendered; 782 is what the game itself uses on a 2608x1200 phone")
    a = ap.parse_args()
    assert re.fullmatch(r"[a-z][a-z0-9]*", a.label), "label: a-z and digits"
    src, out = a.source.resolve(), a.directory.resolve()
    out.mkdir(parents=True, exist_ok=False)
    for d in ("android/app", "android/jni", "third_party", "src"):
        shutil.copytree(src / d, out / d)
    shutil.copy2(src / "android/build.sh", out / "android/build.sh")
    manifest = out / "android/app/src/main/AndroidManifest.xml"
    replace(manifest, 'package="com.gridlock02.app"', f'package="com.gridlock02.peoplebench.{a.label}"')
    replace(manifest, 'android:name=".MainActivity"', 'android:name="com.gridlock02.app.MainActivity"')
    replace(manifest, "Gridlock '02", f"People {a.label}")
    if (src / "tools/build_units.sh").exists():
        (out / "tools").mkdir()
        shutil.copy2(src / "tools/build_units.sh", out / "tools/build_units.sh")
    file = "app/game_loop.cpp" if (out / "src/app/game_loop.cpp").exists() else "app/game_loop.inl"  # older versions
    loop = out / "src" / file
    indent = "" if file.endswith(".cpp") else "  "
    replace(loop, f"{indent}  life.draw(b, s, v);\n{indent}  police.draw(b, s, v);\n", "  benchPeople(b, s);\n")
    levels = "struct CloseUps" in (out / "src/entities/characters.h").read_text()  # older versions: drawFar, and nobody but Dex in the finest detail
    shared = (out / "src/gameplay/life/crowd_mesh.inl").exists()  # versions that build a crowd on several threads
    far = "drawPerson(b, sk, l, lod)" if levels else "drawFar(b, sk, l)"
    one = "people.push_back({sk, &l, {}, lod});" if shared else f"if (lod > 2) {far};\n    else drawPerson(b, sk, l, lod);"
    stage = (STAGE.replace("CROWD_BEGIN", "static std::vector<Figure> people;\n  people.clear();" if shared else "").replace("DRAW_PERSON", one)
             .replace("CROWD_END", "crowdMesh.draw(b, people);" if shared else "").replace("CLOSEST", "2" if levels else "0"))
    replace(out / "src/gridlock.cpp", f'#include "{file}"', "#include <chrono>\n" + stage + f'#include "{file}"')
    host = out / "android/jni/android_main.cpp"
    replace(host, "game.frame(dt, 0, pw, ph, scale * R.scale);", LOOP.replace("BENCH_LABEL", a.label).replace("BENCH_HEIGHT", str(a.height)))
    pacing = out / "src/app/input_map.inl"
    replace(pacing if pacing.exists() else host, "Front::fpsLimitHz(front.fpsLimit)", "0")
    subprocess.run([out / "android/build.sh"], check=True)
    print(f"Built {out}/android/build/gridlock-02-arm64.apk (com.gridlock02.peoplebench.{a.label})")
