"""Build an isolated Android performance test APK. Never installs or launches it."""
import argparse
from pathlib import Path
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]
PACKAGE = "com.gridlock02.fracturebench"
BENCH = r"""
        // Each phase lasts 300 frames. End with a quiet recovery phase.
        static int frameIndex = -120;
        static std::vector<float> work, intervals;
        static int peakBodies = 0;
        static double lastFrame = 0;
        if (frameIndex == -120) {
          game.mode = Game::PLAY;
          sk8.respawn({avX(A6), 0, stZ(46)}, 0);
          hero.p = sk8.pos;
          W.stream(hero.p, {}, true);
          gEnv.hour = 15;
        }
        if (frameIndex == 300 || (frameIndex >= 600 && frameIndex < 840 && frameIndex % 6 == 0)) {
          const int k = std::max(0, (frameIndex - 600) / 6);
          const vec3 origin{avX(A6), 3.f + (k / 20) * 4.f, stZ(46) + 32.f - (k % 20) * 3.2f};
          int id = -1;
          const float d = W.ray(origin, {1,0,0}, 70, true, &id);
          if (id >= 0) gDestruct.onRocketHit(origin + vec3{d,0,0}, {-1,0,0}, id, 1.4f, false);
        }
        game.advance(1.f / 60);
        game.mix();
        View camera;
        camera.eye = {avX(A6)-6, 9, stZ(46)+53};
        camera.at = {avX(A6)+18, 12, stZ(46)+14};
        const float renderScale = BENCH_SCALE;
        game.draw(camera, 1.f / 60, 0, pw, ph, renderScale);
        if (frameIndex >= 0) {
          int active = 0;
          for (auto &piece : gDestruct.pieces) active += piece.active;
          peakBodies = std::max(peakBodies, active);
          intervals.push_back((t0-lastFrame)*1000);
          work.push_back(std::max(float((now()-t0)*1000), R.gpuMs));
          if (work.size() == 300) {
            double sum=0, worst=0, period=0;
            for (int i=0; i<300; ++i) {
              sum += intervals[i];
              period += intervals[i];
              if (i>=60) period -= intervals[i-60];
              worst=std::max(worst,period);
            }
            std::sort(work.begin(),work.end());
            std::sort(intervals.begin(),intervals.end());
            int cuts = 0, pending = gDestruct.dirtyTiles.size();
            for (auto &tile : W.tile) {
              cuts += tile->damage.cuts.size();
              pending += tile->requested != tile->applied;
            }
            __android_log_print(ANDROID_LOG_INFO,"GridBench",
              "phase=%d render=%dx%d fps=%.2f worst60=%.2f work95=%.2f interval95=%.2f peak=%.2f cuts=%d peakBodies=%d pending=%d",
              frameIndex/300,int(pw*renderScale),int(ph*renderScale),300000./sum,60000./worst,work[284],intervals[284],intervals.back(),cuts,peakBodies,pending);
            peakBodies = 0;
            work.clear();
            intervals.clear();
          }
        }
        lastFrame = t0;
        if (++frameIndex >= 1200) front.quit = true;
"""

def replace(path, old, new):
    contents = path.read_text()
    assert contents.count(old) == 1, (path, old)
    path.write_text(contents.replace(old, new))

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path, help="New directory for independent release build")
    parser.add_argument("--adaptive", action="store_true", help="Use the normal Android dynamic resolution settings")
    args = parser.parse_args()
    staging = args.directory.resolve()
    staging.mkdir(parents=True, exist_ok=False)
    for subdir in ["android/app", "android/jni", "third_party", "src"]:
        shutil.copytree(ROOT / subdir, staging / subdir)
    shutil.copy2(ROOT / "android/build.sh", staging / "android/build.sh")
    manifest = staging / "android/app/src/main/AndroidManifest.xml"
    replace(manifest, 'package="com.gridlock02.app"', f'package="{PACKAGE}"')
    replace(manifest, 'android:name=".MainActivity"', 'android:name="com.gridlock02.app.MainActivity"')
    replace(manifest, "Gridlock '02", "Gridlock Benchmark")
    code = BENCH.replace("BENCH_SCALE", "scale * R.scale" if args.adaptive else "640.f / ph")
    replace(staging / "android/jni/android_main.cpp", "game.frame(dt, 0, pw, ph, scale * R.scale);", code)
    subprocess.run([staging / "android/build.sh"], check=True)
