#!/usr/bin/env python3
"""Where the time of a picture goes, and whether a change made it better.

  python3 tools/benchmark.py build before [--linux-only]     # this checkout as it is now, for Linux and the phone
  python3 tools/benchmark.py try before [--scenes a,b]       # a few pictures of each scene with a contact sheet: does it work? Measures nothing
  python3 tools/benchmark.py run before after --rounds 3     # in turns, on this PC, now
  python3 tools/benchmark.py phone before after --rounds 3   # the same on the phone that adb shows
  python3 tools/benchmark.py night before after [--phone]    # the same once the PC is idle, between 01:00 and 07:00
  python3 tools/benchmark.py show before [after] [--on phone] [--all]    # the table

Scenes: src/app/bench.inl. Names of the parts: src/core/profile.h. Builds and results are in linux/build/bench/ and are not committed.
On the phone the two versions are the apps com.gridlock02.bench.before and .after, beside the game, whose saves they never see.
`night` uses the phone only while its screen is off. On the PC it starts after ten quiet minutes, throws a run away when somebody else's build or test came in between, and repeats it.
"""
import argparse
import datetime
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import statistics
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]
STORE = ROOT / "linux/build/bench"
ADB = shutil.which("adb") or str(Path.home() / "Android/Sdk/platform-tools/adb")
SIZE = (1704, 782)  # as the game draws on the phone it is made for
BUSY = re.compile(r"(^|/)(cc1plus|cc1|clang\S*|ld|lld|ld\.lld|ninja|gradle|javac|ccache|gridlock\S*|test_\S+|all_tests\S*)$")
QUIET_LOAD = 2.5  # this PC also runs a home server: one to two is as quiet as it gets
TEMP = 38.0
BATTERY = 40


def sh(*a, **k):
    return subprocess.run([str(x) for x in a], text=True, **k)


def log(*a):
    line = datetime.datetime.now().strftime("%H:%M:%S ") + " ".join(str(x) for x in a)
    print(line, flush=True)
    STORE.mkdir(parents=True, exist_ok=True)
    with open(STORE / "log.txt", "a") as f:
        f.write(line + "\n")


# ---- the state of the PC ----
def strangers(mine=()):
    """Compilers, games and tests of anybody else."""
    out = []
    for p in Path("/proc").iterdir():
        if not p.name.isdigit() or int(p.name) in mine:
            continue
        try:
            exe = (p / "cmdline").read_bytes().split(b"\0")[0].decode(errors="replace")
        except OSError:
            continue
        if BUSY.search(exe):
            out.append(f"{os.path.basename(exe)} ({p.name})")
    return out


def load():
    return os.getloadavg()[0]


def wait_idle(minutes, until):
    """True after that many quiet minutes in a row, False when it is too late."""
    since, told = None, 0
    while time.time() < until:
        why = strangers() or ([f"load {load():.1f}"] if load() > QUIET_LOAD else [])
        if why:
            since = None
            if time.time() - told > 1800:
                log("waiting:", ", ".join(why[:3]))
                told = time.time()
        else:
            since = since or time.time()
            if time.time() - since >= minutes * 60:
                return True
        time.sleep(15)
    return False


# ---- building ----
def build(label, linux_only):
    d = STORE / label
    d.mkdir(parents=True, exist_ok=True)
    low = ["nice", "-n", "19", "ionice", "-c3"]
    sh(*low, ROOT / "linux/build.sh", "--bench", check=True)
    shutil.copy2(ROOT / "linux/build/gridlock-bench", d / "gridlock-bench")
    if not linux_only:
        if label not in ("before", "after", "lab"):
            sys.exit("the phone knows only the labels before, after and lab")
        env = dict(os.environ)
        if "KEYSTORE" not in env:  # a worktree has no key of its own, and a new one would not fit the apps that are installed
            common = Path(sh("git", "rev-parse", "--path-format=absolute", "--git-common-dir", cwd=ROOT, capture_output=True, check=True).stdout.strip())
            key = common.parent / "android/build/debug.keystore"
            if key.exists():
                env["KEYSTORE"] = str(key)
        sh(*low, ROOT / "android/build.sh", f"--bench={label}", check=True, env=env)
        shutil.copy2(ROOT / f"android/build/gridlock-02-bench-{label}.apk", d / "bench.apk")
    git = lambda *a: sh("git", *a, cwd=ROOT, capture_output=True, check=True).stdout.strip()
    (d / "build.json").write_text(json.dumps({"commit": git("log", "-1", "--format=%h %s"), "changed": git("status", "--short").splitlines()}, indent=1))
    for f in d.glob("*.tsv"):  # results of another program
        f.unlink()
    log("built", label)


# ---- one run ----
def play(label, out, scenes="", frames=0, shots=None, watch=False):
    """Runs the scenes on this PC. None if somebody disturbed it."""
    cmd = [STORE / label / "gridlock-bench", "--bench", out, "--width", SIZE[0], "--height", SIZE[1], "--fonts", ROOT / "android/app/src/main/assets/fonts"]
    if scenes:
        cmd += ["--bench-scenes", scenes]
    if frames:
        cmd += ["--bench-frames", frames]
    if shots:
        cmd += ["--out-dir", shots]
    with open(STORE / label / "output.txt", "w") as txt:
        p = subprocess.Popen([str(c) for c in cmd], stdout=txt, stderr=subprocess.STDOUT)
        seen = set()
        while p.poll() is None:
            if watch and (who := strangers({p.pid})):
                seen.update(who)
                p.terminate()
                p.wait()
                log("disturbed by", ", ".join(sorted(seen)[:3]))
                return None
            time.sleep(1)
    if p.returncode or "# done" not in Path(out).read_text():
        raise RuntimeError(f"{label} stopped with {p.returncode}, see {STORE / label / 'output.txt'}")
    return out


def adb(*a):
    try:
        return sh(ADB, *a, capture_output=True, timeout=60).stdout
    except subprocess.TimeoutExpired:  # out of reach for a moment
        return ""


def phone_state():
    if "device" not in adb("get-state"):
        return None
    t = adb("shell", "dumpsys", "battery")
    num = lambda k: int(re.search(rf"^\s*{k}: (\d+)", t, re.M).group(1))
    return (num("level"), num("temperature") / 10) if "temperature" in t else None


def phone_ready(until, asleep=False, warm=TEMP):
    """Cool and charged enough; asleep: and nobody has its screen on."""
    while time.time() < until:
        s = phone_state()
        if not s:
            log("no phone")
            return False
        if s[0] <= BATTERY:
            log(f"the phone has only {s[0]} %")
            return False
        if s[1] <= warm and not (asleep and "mWakefulness=Awake" in adb("shell", "dumpsys", "power")):
            return True
        time.sleep(30)  # it cools down
    return False


def phone_play(label, out):
    app = f"com.gridlock02.bench.{label}"
    file = f"/sdcard/Android/data/{app}/files/save/bench.tsv"
    adb("shell", "rm", "-f", file)
    adb("shell", "am", "start", "-n", f"{app}/com.gridlock02.app.MainActivity")
    try:
        for _ in range(150):
            time.sleep(4)
            text = adb("shell", "cat", file)
            if "# done" in text:
                Path(out).write_text(text)
                return out
            if "device" not in adb("get-state").split():  # the connection dropped, the app goes on
                adb("reconnect", "offline")
                continue
            if not adb("shell", "pidof", app).strip() and phone_state():
                log(f"{app} is gone")
                return None
        log(f"{app} took too long")
        return None
    finally:
        adb("shell", "am", "force-stop", app)


def install(labels):
    for l in labels:
        # A phone may ask its owner about an installation, and at night nobody answers: leave out what is there already.
        there = adb("shell", f"md5sum $(pm path com.gridlock02.bench.{l} | cut -d: -f2)").split()
        if there and there[0] == hashlib.md5((STORE / l / "bench.apk").read_bytes()).hexdigest():
            continue
        log("installing", l)
        r = sh(ADB, "install", "-r", STORE / l / "bench.apk", capture_output=True)
        if "Success" not in r.stdout:
            raise RuntimeError(f"installing {l}: {r.stdout}{r.stderr}")


def lab(variants, scenes, n):
    """Tries shader texts on the phone: a variant is a folder of linux/build/bench/lab/ with any of common.glsl, scene.vert, scene.frag and tune.txt (src/core/tune.h)."""
    files = "/sdcard/Android/data/com.gridlock02.bench.lab/files/save"
    names = ("common.glsl", "scene.vert", "scene.frag", "tune.txt")
    (STORE / "lab/bench.txt").write_text(scenes + "\n")
    try:
        adb("push", STORE / "lab/bench.txt", files + "/bench.txt")
        for i in range(n):
            for v in variants if i % 2 == 0 else variants[::-1]:
                if not phone_ready(time.time() + 1800, warm=TEMP + 3):  # only rough answers are wanted
                    return
                d = STORE / "lab" / v
                d.mkdir(exist_ok=True)
                for f in names:
                    adb("push", d / f, f"{files}/{f}") if (d / f).exists() else adb("shell", "rm", "-f", f"{files}/{f}")
                if phone_play("lab", d / "part.tsv"):
                    (d / "part.tsv").rename(d / f"phone-{len(list(d.glob('phone-*.tsv')))}.tsv")
                    log(f"lab {v} round {i + 1} done")
    finally:
        adb("shell", "rm", "-f", files + "/bench.txt", *(f"{files}/{f}" for f in names))


def rounds(labels, n, one, kind):
    """In turns, and every other round the other way about, so that a machine that gets warmer is fair to both."""
    for i in range(n):
        for l in labels if i % 2 == 0 else labels[::-1]:
            k = len(list((STORE / l).glob(f"{kind}-*.tsv")))
            part = STORE / l / "part.tsv"
            if one(l, part):
                part.rename(STORE / l / f"{kind}-{k}.tsv")
                log(f"{kind} {l} round {i + 1} done")
            else:
                log(f"{kind} {l} round {i + 1} skipped")


def night(a):
    now = datetime.datetime.now()
    start = now.replace(hour=1, minute=0, second=0, microsecond=0)
    if now.hour >= 7:
        start += datetime.timedelta(days=1)
    end = start.replace(hour=7).timestamp()
    log(f"armed for {start:%a %H:%M} to 07:00: {' '.join(a.labels)}{', phone too' if a.phone else ''}")
    if a.phone and phone_state():
        install(a.labels)  # now, while somebody is there to say yes to the phone's question
    time.sleep(max(0, start.timestamp() - time.time()))

    def quiet(l, out):
        while wait_idle(10 if quiet.first else 2, end):
            quiet.first = False
            if play(l, out, watch=True):
                return out
        return None

    quiet.first = True

    def phone(until):
        """True when it has had its turn."""
        if not phone_ready(until, True):
            return False
        try:
            install(a.labels)
            rounds(a.labels, a.rounds, lambda l, out: phone_play(l, out) if phone_ready(end, True) else None, "phone")
        except RuntimeError as e:
            log("ERROR", e)
        return True

    later = a.phone and not phone(start.timestamp() + 5400)
    if later:
        log("the phone is in use or out of reach: once more after the PC")
    try:
        rounds(a.labels, a.rounds, quiet, "linux")
    except RuntimeError as e:
        log("ERROR", e)
    if later and not phone(end):
        log("phone part left out")
    log("night is over")


# ---- results ----
CONSTANT = ("gpu", "final")  # a pass whose work is the same in every picture: it tells how fast the GPU was running


def read(label, kind):
    """{scene: {(kind, name): [(median, p95, mean) of each run]}}"""
    res = {}
    for f in sorted((STORE / label).glob(f"{kind}-*.tsv")):
        for line in f.read_text().splitlines():
            if line.startswith("#"):
                continue
            scene, k, name, *v = line.split("\t")
            res.setdefault(scene, {}).setdefault((k, name), []).append(tuple(map(float, v[:3])))
    return res


def show(labels, kind, everything):
    data = [read(l, kind) for l in labels]
    if not all(data):
        sys.exit(f"no {kind} results for {' or '.join(l for l, d in zip(labels, data) if not d)}")
    if kind == "phone":  # a warm phone lowers the clock of its GPU by some per cent: reckon every run at the same one
        best = min(r[0] for d in data for rows in d.values() for r in rows.get(CONSTANT, []))
        for rows in (rows for d in data for rows in d.values() if CONSTANT in rows):
            k = [best / r[0] for r in rows[CONSTANT]]
            for key in rows:
                if key[0] == "gpu":
                    rows[key] = [tuple(x * f for x in r) for r, f in zip(rows[key], k)]
    for scene in data[0]:
        print(f"\n== {scene} ({kind}, median of {len(next(iter(data[0][scene].values())))} runs; slowest 5 % in brackets)")
        rows = data[0][scene]
        order = {"cpu": 0, "gpu": 1, "count": 2}
        for key in sorted(rows, key=lambda k: (order[k[0]], k[1] not in ("whole", "picture to picture"), -statistics.median(r[0] for r in rows[k]))):
            cells, mids = [], []
            for d in data:
                r = d.get(scene, {}).get(key)
                if not r:
                    cells.append(f"{'-':>18}")
                    continue
                mids.append([x[0] for x in r])
                f = "{:9.0f} ({:6.0f})" if key[0] == "count" else "{:9.3f} ({:6.2f})"
                cells.append(f.format(statistics.median(mids[-1]), statistics.median(x[1] for x in r)))
            mid = [statistics.median(m) for m in mids]
            if not everything and key[0] != "count" and max(mid, default=0) < .05:
                continue
            end = ""
            if len(mids) == 2:
                noise = max(max(m) - min(m) for m in mids)
                diff = mid[1] - mid[0]
                end = f"  {diff:+8.3f}" + (f" {100 * diff / mid[0]:+5.0f} %" if mid[0] else "") + ("" if abs(diff) > noise else "  (within noise)")
            print(f"  {key[0]:5} {key[1]:28}" + " ".join(cells) + end)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    s = p.add_subparsers(dest="cmd", required=True)
    q = s.add_parser("build")
    q.add_argument("label")
    q.add_argument("--linux-only", action="store_true")
    q = s.add_parser("try")
    q.add_argument("label")
    q.add_argument("--scenes", default="")
    q.add_argument("--frames", type=int, default=3)
    for c in ("run", "phone", "night"):
        q = s.add_parser(c)
        q.add_argument("labels", nargs="+")
        q.add_argument("--rounds", type=int, default=3)
        if c == "night":
            q.add_argument("--phone", action="store_true")
    q = s.add_parser("lab")
    q.add_argument("labels", nargs="+", help="folders in linux/build/bench/lab; an empty one is the program as it was built")
    q.add_argument("--rounds", type=int, default=1)
    q.add_argument("--scenes", default="times square night,high,street")
    q = s.add_parser("show")
    q.add_argument("labels", nargs="+")
    q.add_argument("--on", choices=["linux", "phone"], default="linux")
    q.add_argument("--all", action="store_true", help="small ones too")
    a = p.parse_args()
    if a.cmd == "build":
        build(a.label, a.linux_only)
    elif a.cmd == "lab":
        install(["lab"])
        lab(a.labels, a.scenes, a.rounds)
    elif a.cmd == "try":
        d = STORE / a.label / "shots"
        d.mkdir(parents=True, exist_ok=True)
        play(a.label, STORE / a.label / "try.txt", a.scenes, a.frames, d)
        print((STORE / a.label / "try.txt").read_text())
        sh(sys.executable, ROOT / "tools/shot.py", "sheet", d, "--out", d / "sheet.png")
    elif a.cmd == "run":
        rounds(a.labels, a.rounds, play, "linux")
        show(a.labels, "linux", False)
    elif a.cmd == "phone":
        if not phone_ready(time.time() + 900):
            sys.exit(1)
        install(a.labels)
        rounds(a.labels, a.rounds, lambda l, out: phone_play(l, out) if phone_ready(time.time() + 900) else None, "phone")
        show(a.labels, "phone", False)
    elif a.cmd == "night":
        night(a)
    else:
        show(a.labels, a.on, a.all)


if __name__ == "__main__":
    main()
