#!/usr/bin/env python3
"""Listening bench for the sound effects.

  sfx_lab.py render  --set new [--old] [--only NAME]   build and write WAVs to linux/build/sfx/<set>/
  sfx_lab.py sheet   --set new --only skid [--vs before]   spectrogram contact sheet (PNG)
  sfx_lab.py measure --set new [--only NAME] [--vs before]  loudness, brightness, attack, clipping
  sfx_lab.py analyse --set new [--only NAME]             how fast a sound pulses, where it rings, how its octaves are balanced
  sfx_lab.py compare --set new [--vs before]                a local page with before/after players
  sfx_lab.py stats|hash [--old]                          build cost and memory | fingerprints of every sound
  sfx_lab.py judge   --set new --only NAME[,NAME] [--tier routine|final] [--reps N]   blind test by Gemini
  sfx_lab.py check   [--only NAME] [--old REV]           every check a sound change needs, against the last commit (or REV)
  sfx_lab.py spend                                       what the judge has cost so far

--old builds the sound code of a git revision (default: the last one before the effects were rebuilt) instead of the working tree.
judge reads GEMINI_API_KEY from .env, uploads only the rendered clip under no name, and stops at the spending cap.
"""
import argparse, base64, hashlib, io, json, os, re, subprocess, sys, time, wave
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "linux/build/sfx"
SR = 44100
FIRST = "2b6ebf5"  # the last commit before the effects were rebuilt


# ---- building and rendering ----
def build(old=None, asan=False):
    d = OUT / ("bin-asan" if asan else "bin" if not old else "bin-old" if old == FIRST else "bin-base")
    d.mkdir(parents=True, exist_ok=True)
    exe, root = d / "sfx_lab", ROOT
    if old:
        root = d / "tree"
        rev = subprocess.check_output(["git", "rev-parse", old], cwd=ROOT, text=True).strip()
        stamp = d / "rev"
        if not stamp.exists() or stamp.read_text() != rev:
            subprocess.run(["rm", "-rf", str(root)], check=True)
            exe.unlink(missing_ok=True)  # files from git carry the time of their commit, so an older revision would look up to date
            root.mkdir()
            third = subprocess.run(["git", "ls-tree", "--name-only", rev, "third_party"], cwd=ROOT, check=True, stdout=subprocess.PIPE, text=True).stdout.split()
            tar = subprocess.run(["git", "archive", rev, "src", "linux"] + third, cwd=ROOT, check=True, stdout=subprocess.PIPE).stdout
            subprocess.run(["tar", "-x", "-C", str(root)], input=tar, check=True)
            stamp.write_text(rev)
    head = (root / "src/audio/audio_dsp.h").read_text()
    names = re.findall(r"\bSX_(\w+)", re.search(r"enum Sfx \{(.*?)\};", head, re.S).group(1))
    inc, text = d / "sfx_names.inc", "".join(f'"{n.lower()}",\n' for n in names if n != "N")
    if not inc.exists() or inc.read_text() != text:
        inc.write_text(text)
    flags = ["-std=c++17", "-w", "-pthread", f"-I{root}", f"-I{root/'src'}", f"-I{root/'linux'}", f"-I{d}"]
    flags += ["-O1", "-g", "-fsanitize=address,undefined"] if asan else ["-O2", "-fno-math-errno", "-fno-trapping-math"]
    if "struct SkidHold" not in head:
        flags.append("-DLAB_OLD")
    src = [ROOT / "tools/sfx_lab.cpp", root / "src/audio/audio_dsp.cpp", *(root / "src/audio").glob("voices.S")]
    deps = src + list((root / "src/audio").iterdir()) + [inc]
    if not exe.exists() or max(p.stat().st_mtime for p in deps) > exe.stat().st_mtime:
        jobs = [subprocess.Popen(["g++", *flags, "-c", str(s), "-o", str(d / (s.stem + ".o"))]) for s in src]
        if any([j.wait() for j in jobs]):
            sys.exit("build failed")
        subprocess.run(["g++", *[str(d / (s.stem + ".o")) for s in src], "-o", str(exe), "-ldl", "-pthread"] + (["-fsanitize=address,undefined"] if asan else []), check=True)
    return exe


def render(a):
    exe, d = build(a.old, a.asan), OUT / a.set
    d.mkdir(parents=True, exist_ok=True)
    for name in (a.only or "").split(","):
        subprocess.run([str(exe), str(d), "all"] + ([name] if name else []), check=True)
    print(f"{len(list(d.glob('*.wav')))} clips in {d}")


def load(p):
    b = Path(p).read_bytes()
    ch = int.from_bytes(b[22:24], "little")
    return np.frombuffer(b[44:], np.float32).reshape(-1, ch).astype(np.float64)


def clips(s, only):
    return [p for p in sorted((OUT / s).glob("*.wav")) if not only or any(n in p.stem for n in only.split(","))]


# ---- measuring ----
def kweight(x):  # ITU-R BS.1770 loudness weighting, 44.1 kHz
    from scipy.signal import lfilter
    y = lfilter([1.5308412300498355, -2.6509799951536985, 1.1690790799210682], [1, -1.6636551132560204, 0.7125954280732254], x, axis=0)
    return lfilter([1, -2, 1], [1, -1.9891696736297957, 0.9891990357870394], y, axis=0)


def loudest(x, win=.2):  # LUFS of the loudest 200 ms
    e = (kweight(x) ** 2).sum(1)
    n = min(len(e), int(win * SR))
    c = np.cumsum(np.r_[0, e])
    return -.691 + 10 * np.log10(max((c[n:] - c[:-n]).max() / n, 1e-12))


def features(x):
    m = x.mean(1)
    pk = np.abs(x).max() + 1e-12
    S = np.abs(np.fft.rfft(m * np.hanning(len(m)))) ** 2
    f = np.fft.rfftfreq(len(m), 1 / SR)
    tot = S.sum() + 1e-20
    lg = np.log(S[(f > 60) & (f < 14000)] + 1e-20)
    env = np.abs(m)
    i = int(np.argmax(env > .1 * env.max()))
    j = i + int(np.argmax(env[i:] > .9 * env.max()))
    return dict(peak=pk, lufs=loudest(x), crest=20 * np.log10(pk / (np.sqrt((m**2).mean()) + 1e-12)), centroid=(S * f).sum() / tot,
                tonal=1 - np.exp(lg.mean()) / np.exp(lg).mean(), attack=(j - i) / SR * 1000, dc=abs(m.mean()), clip=int((np.abs(x) >= .999).sum()),
                bad=int((~np.isfinite(x)).sum()), secs=len(x) / SR, edge=np.abs(x[-1]).max())


def measure(a):
    print(f"{'clip':34}{'LUFS':>7}{'peak':>6}{'crest':>7}{'Hz':>7}{'tonal':>7}{'att ms':>8}{'secs':>6}  flags")
    for p in clips(a.set, a.only):
        rows = [("", features(load(p)))]
        q = OUT / (a.vs or "-") / p.name
        if q.exists():
            rows.append((" was", features(load(q))))
        for tag, r in rows:
            bad = [k for k, v in dict(NAN=r["bad"], CLIP=r["clip"], DC=r["dc"] > .004, EDGE=r["edge"] > .02 and "scene" not in p.stem).items() if v]
            print(f"{(tag or p.stem):34}{r['lufs']:7.1f}{r['peak']:6.2f}{r['crest']:7.1f}{r['centroid']:7.0f}{r['tonal']:7.3f}{r['attack']:8.1f}{r['secs']:6.2f}  {' '.join(bad)}")


OCTAVES = [60, 120, 250, 500, 1000, 2000, 4000, 8000, 16000]
PULSE = [.5, 4, 12, 30, 80, 200, 500]


def analyse(a):  # what a sound is mistaken for is mostly a matter of how fast it pulses and whether it rings; the skill gridlock-sound-design says how to read this
    share = lambda P, f, edges: [P[(f >= lo) & (f < hi)].sum() / (P.sum() + 1e-20) for lo, hi in zip(edges, edges[1:])]
    print("octaves from (Hz)   " + "".join(f"{x:7}" for x in OCTAVES[:-1]) + "   dB of the whole")
    print("pulsing from (Hz)   " + "".join(f"{x:7}" for x in PULSE[:-1]) + "   % of the movement")
    for p in clips(a.set, a.only):
        x = load(p).mean(1)
        e = np.sqrt((x[:len(x) // 441 * 441].reshape(-1, 441) ** 2).mean(1))
        on = np.where(e > e.max() * .12)[0]
        x = x[on[0] * 441:(on[-1] + 1) * 441]  # without the silence around it
        P = np.abs(np.fft.rfft(x * np.hanning(len(x)))) ** 2
        print(f"{p.stem}\n  octaves           " + "".join(f"{10 * np.log10(v + 1e-9):7.1f}" for v in share(P, np.fft.rfftfreq(len(x), 1 / SR), OCTAVES)))
        n = 44
        v = np.sqrt((x[:len(x) // n * n].reshape(-1, n) ** 2).mean(1))
        v = v / (v.mean() + 1e-12) - 1
        M = np.abs(np.fft.rfft(v * np.hanning(len(v)))) ** 2
        r = np.correlate(v, v, "full")[len(v) - 1:]
        lo, hi = int(SR / n / 300), min(int(SR / n / 3), len(r) - 1)
        beat = f"strongest beat {SR / n / (lo + (k := int(np.argmax(r[lo:hi])))):.0f} Hz ({r[lo + k] / (r[0] + 1e-12):.2f} of 1)" if hi > lo + 2 else "too short for a beat"
        print("  pulsing           " + "".join(f"{100 * m:7.0f}" for m in share(M, np.fft.rfftfreq(len(v), n / SR), PULSE)) + f"   depth {v.std():.2f}, {beat}")
        W = 4096
        if len(x) < W:
            x = np.pad(x, (0, W - len(x)))
        S = np.mean([np.abs(np.fft.rfft(x[i:i + W] * np.hanning(W))) ** 2 for i in range(0, len(x) - W + 1, W // 2)], 0)
        f, over = np.fft.rfftfreq(W, 1 / SR), 10 * np.log10(S / (np.convolve(S, np.ones(41) / 41, "same") + 1e-20) + 1e-9)
        lines = []
        for i in np.argsort(-S * ((f > 60) & (f < 12000) & (over > 6))):
            if over[i] <= 6 or len(lines) == 8:
                break
            if all(abs(f[i] - q) > 80 for q, _ in lines):
                lines.append((f[i], over[i]))
        print("  rings at          " + (", ".join(f"{q:.0f} Hz (+{o:.0f} dB)" for q, o in sorted(lines)) or "nothing stands out"))


def sheet(a):
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    np.seterr(divide="ignore")
    ps = clips(a.set, a.only)[: a.max]
    sets = [a.vs, a.set] if a.vs else [a.set]
    cols = len(sets) if a.vs else min(4, len(ps))
    rows = len(ps) if a.vs else -(-len(ps) // cols)
    fig, ax = plt.subplots(rows, cols, figsize=(5.2 * cols, 2.3 * rows), squeeze=False)
    cells = [(s, p) for p in ps for s in sets]
    for x in ax.flat[len(cells):]:
        x.axis("off")
    for x, (s, p) in zip(ax.flat, cells):
        q = OUT / s / p.name
        x.set_title(f"{s}: {p.stem}", fontsize=8)
        if not q.exists():
            x.axis("off")
            continue
        w = load(q).mean(1)
        x.specgram(w / (np.abs(w).max() + 1e-9) + 1e-9, NFFT=1024, noverlap=768, Fs=SR, cmap="magma", vmin=-130, vmax=-35)
        x.set_yscale("symlog", linthresh=1000)
        x.set_ylim(40, 16000)
        x.set_yticks([100, 500, 1000, 2000, 5000, 10000], ["100", "500", "1k", "2k", "5k", "10k"], fontsize=6)
        x.tick_params(axis="x", labelsize=6)
        b = x.twinx()
        b.plot(np.arange(len(w)) / SR, w, lw=.3, color="white", alpha=.55)
        b.set_ylim(-4 * np.abs(w).max() - 1e-9, 4 * np.abs(w).max() + 1e-9)
        b.axis("off")
    fig.tight_layout()
    out = OUT / f"sheet-{a.set}-{re.sub(r'[^a-z0-9]+', '-', (a.only or 'all').lower())}.png"
    fig.savefig(out, dpi=75)
    print(out)


def compare(a):
    """Pairs of clips and a local page to play them side by side."""
    d = OUT / "compare"
    d.mkdir(exist_ok=True)
    rows = []
    for p in clips(a.set, a.only or "reel_,scene_"):
        cells = []
        for s in (a.vs or "before", a.set):
            q = OUT / s / p.name
            if q.exists():
                (d / f"{p.stem}-{s}.wav").write_bytes(pcm16(load(q)))
                cells.append(f'<td><audio controls preload="none" src="{p.stem}-{s}.wav"></audio></td>')
            else:
                cells.append("<td>new sound</td>")
        rows.append(f"<tr><th>{p.stem.split('_', 1)[1].replace('_', ' ')}</th>{''.join(cells)}</tr>")
    (d / "index.html").write_text('<!doctype html><meta charset="utf-8"><title>Sound effects: before and after</title><style>body{font:16px system-ui;margin:2rem;background:#1b1b1d;color:#eee}'
                                  "th,td{padding:.35rem 1rem;text-align:left}</style><h1>Before and after</h1><table><tr><th></th><th>Before</th><th>After</th></tr>" + "".join(rows) + "</table>")
    print(d / "index.html")


# ---- the blind test ----
CAP = 6.00  # dollars, agreed with the owner of the key; do not raise without asking
TIER = {"routine": ("gemini-3.5-flash-lite", .30, 2.50, "minimal"), "final": ("gemini-helium", 1.50, 7.50, "low"), "alt": ("gemini-4-hydrogen", 1.50, 7.50, "low")}
LEDGER = OUT / "judge.jsonl"
# what a clip is meant to be, by the start of its name; {name: (truth, tempting mistakes)}
GUN, GULL = "distant gunfire", "seagulls or another bird calling"
TRUTH = {
    "skid": ("car or motorcycle tyres skidding on a road", [GULL, "a siren", "a person or animal crying out", "steam or running water", "an electronic synthesiser"]),
    "burnout": ("car or motorcycle tyres skidding on a road", [GULL, "a siren", "an electric saw", "steam or running water", "an electronic synthesiser"]),
    "scrape": ("metal scraping along something hard", ["steam or running water", "an electric saw", GULL, "radio static"]),
    "flutter": ("birds flapping their wings as they take off", [GUN, "a helicopter", "footsteps running", "applause", "a flag or sail in the wind"]),
    "canopy": ("fabric or a parachute snapping open and flapping", [GUN, "birds flapping their wings as they take off", "footsteps running", "a door slamming"]),
    "shot": ("pistol shots", ["a drum hit", "a door slamming", "a balloon popping", "fireworks", "a book dropped flat on a floor"]),
    "rifle": ("a single shot from a heavy sniper rifle, then its bolt being worked", ["a firework", "thunder", "a door slamming", "a drum hit"]),
    "smg": ("gunshots from a small automatic weapon", ["a drum hit", "a door slamming", "a hand clap", "a stapler"]),
    "rico": ("a bullet striking or ricocheting off a hard surface", ["a drum hit", "a whistle", "a coin dropped on a table", "a laser in a film"]),
    "backfire": ("an engine backfiring or a bang from an exhaust pipe", ["a drum hit", "a door slamming", "a hand clap", "a dog barking"]),
    "reload": ("a gun being reloaded", ["a door being unlocked", "a stapler", "cutlery", "a camera shutter"]),
    "crash": ("a car crash", ["a drum kit", "a door slamming", "thunder", "dishes breaking", "a pile of wood falling"]),
    "thud": ("a heavy body or object hitting something with a dull thud", ["a drum hit", "a gunshot", "a door slamming", "a heartbeat"]),
    "glass": ("glass shattering", ["wind chimes or bells", "coins or keys dropping", "a cymbal", "gravel"]),
    "debris": ("debris and loose pieces clattering to the ground", ["footsteps", "wind chimes or bells", "a wooden xylophone", "applause"]),
    "boom": ("a large explosion", ["thunder", "a drum hit", "a jet flying over", "waves breaking"]),
    "punch": ("a punch landing on a body", ["a drum hit", "a gunshot", "a footstep", "a book dropped flat on a floor"]),
    "swing": ("something swung fast through the air (a whoosh)", ["waves breaking", "a breath", "a car driving past", "a zip"]),
    "engine_": ("a car, truck or motorcycle engine revving", ["a chainsaw", "a helicopter", "a foghorn", "an electronic synthesiser"]),
    "idle_": ("a car, truck or motorcycle engine idling", ["a chainsaw", "a helicopter", "a washing machine", "an electronic synthesiser"]),
    "bmx": ("a bicycle being ridden or coasting", ["an animal or monster growling or clicking its throat", "an insect", "a fishing reel or ratchet", "radio static", "an electronic synthesiser"]),
    "cart": ("an electric golf cart or forklift driving", ["a vacuum cleaner", "a lawnmower", "a car engine", "an electric drill", "an electronic synthesiser"]),
    "passby": ("a car driving past", ["waves breaking", "an aeroplane", "steam or running water", "an electronic synthesiser"]),
    "tyres_drive": ("a car driving on a road", ["rain", "a jet flying over", "radio static", "waves breaking"]), "tyres_wet": ("tyres rolling on a wet road", ["rain", "radio static", "a jet flying over", "waves breaking"]),
    "tyres_faster": ("tyres rolling on a road at speed", ["rain", "a jet flying over", "radio static", "waves breaking", "wind"]),
    "tyres_roll": ("tyres rolling on a road at speed", ["waves breaking", "steam or running water", "radio static"]),
    "horn": ("a car or truck horn", ["a trumpet", "a ship's horn", "a siren", "an electronic synthesiser"]),
    "train_door": ("the sliding doors of an underground train closing", ["a drawer", "a garage door", "a steam engine", "a gun being reloaded"]),
    "train_chime": ("a two-note announcement chime", ["a door bell", "a telephone", "a xylophone", "an electronic synthesiser"]),
    "train_horn": ("a train or lorry blowing its horn", ["a trumpet", "a ship's horn", "a siren", "an electronic synthesiser"]),
    "train": ("an underground train", ["rain", "a jet flying over", "waves breaking", "a washing machine", "an electronic synthesiser"]),
    "siren": ("an emergency vehicle siren", ["a whistle", "a person or animal crying out", "a car alarm", "an electronic synthesiser"]),
    "plane": ("an aircraft engine", ["a vacuum cleaner", "a lawnmower", "steam or running water", "an electronic synthesiser"]),
    "helicopter": ("a helicopter", ["a washing machine", "a drum", "a steam train", "an electronic synthesiser"]),
    "boat_jetski": ("a jet ski or motorboat", ["a vacuum cleaner", "a lawnmower", "an electronic synthesiser"]), "boat_outboard": ("a jet ski or motorboat", ["a vacuum cleaner", "a lawnmower", "an electronic synthesiser"]),
    "boat": ("a boat moving through water without a motor", ["wind", "radio static", "a shower", "traffic"]),
    "airbrake": ("air brakes of a truck or bus releasing", ["a spray can", "a sneeze", "waves breaking", "a snake"]),
    "start": ("a car engine being started", ["a drill", "a chainsaw", "a horse", "an electronic synthesiser"]),
    "shift": ("a gear lever being moved", ["a drum hit", "a light switch", "a footstep"]),
    "blowout": ("a tyre bursting", ["a drum hit", "a gunshot", "a door slamming"]),
    "step": ("footsteps", ["a drum hit", "a clock ticking", "knocking on a door", "a hand clap"]),
    "board_grind": ("a skateboard grinding along a rail or ledge", ["bells", "steam or running water", "a saw", "an electronic synthesiser"]), "board": ("a skateboard rolling", ["a train", "steam or running water", "wind", "a jet"]),
    "pop": ("a skateboard popping off the ground or landing", ["a drum hit", "a gunshot", "a door slamming", "a hand clap"]), "land": ("a skateboard popping off the ground or landing", ["a drum hit", "a gunshot", "a door slamming", "a hand clap"]),
    "clank": ("a metal truck or bar striking metal", ["a bell", "a drum hit", "a cash register", "glass breaking"]),
    "bail": ("somebody falling and their skateboard clattering away", ["a drum hit", "a xylophone", "a door slamming"]),
    "splash": ("a splash into water", ["a cymbal", "wind", "a spray can", "applause"]), "stroke": ("somebody swimming", ["wind", "a spray can", "breathing"]),
    "gull": ("seagulls", ["a siren", "a baby crying", "a squeaky toy", "an electronic synthesiser"]), "pigeon": ("a pigeon cooing", ["an owl", "a phone", "a flute", "an electronic synthesiser"]),
    "bird": ("small songbirds", ["a phone", "a whistle", "a squeaky toy", "an electronic synthesiser"]), "bark": ("a dog barking", ["a person coughing", "a seal", "a drum hit", "an electronic synthesiser"]),
    "ferry": ("a ship's horn", ["a car horn", "a trombone", "a train", "an electronic synthesiser"]), "thunder": ("thunder", ["an explosion", "wind", "a jet flying over"]),
    "jackhammer": ("a jackhammer", ["gunfire", "a helicopter", "a drum roll"]), "hammer": ("somebody hammering", ["a bell", "a drum", "footsteps"]), "saw": ("a power saw", ["a siren", "a vacuum cleaner", "an insect", "an electronic synthesiser"]),
    "spray": ("a spray can", ["breathing", "waves breaking", "a sneeze"]), "shutter": ("a roll-down metal shutter", ["gunfire", "a train", "a drum roll", "a zip"]),
    "phone": ("an old telephone ringing", ["an alarm clock", "a bicycle bell", "an electronic synthesiser"]), "creak": ("metal or wood creaking under strain", ["a frog", "a door slamming", "a cello", "an electronic synthesiser"]),
    "collapse": ("a building collapsing", ["thunder", "waves breaking", "a jet"]), "cash": ("a cash register", ["a bicycle bell", "wind chimes", "keys"]),
    "amb_rain": ("rain", ["radio static", "applause", "frying"]), "amb_roof": ("rain on a car roof", ["radio static", "popcorn", "frying"]), "amb_leaves": ("wind in leaves", ["radio static", "waves breaking", "rain"]),
    "amb_water": ("water lapping at a shore", ["radio static", "wind", "traffic"]), "amb_crickets": ("crickets", ["a phone", "a bird", "an electronic synthesiser"]), "amb_wind": ("wind", ["radio static", "traffic", "waves breaking"]), "amb_fall": ("wind", ["radio static", "traffic", "waves breaking"]),
    "amb_fire": ("a fire burning", ["radio static", "rain", "crumpling paper"]), "amb_hydrant": ("gushing or splashing water", ["radio static", "wind", "traffic"]), "amb_fountain": ("gushing or splashing water", ["radio static", "wind", "traffic"]),
    "amb_steam": ("steam escaping", ["radio static", "rain", "a snake"]), "amb_city": ("distant city traffic", ["waves breaking", "radio static", "wind"]),
    "shout": ("a person calling out", ["a dog barking", "a crowd cheering", "a robot or computer voice", "somebody singing", "an electronic synthesiser"]),
    "scream": ("a person screaming in fear", ["a siren", "a baby crying", "a seagull", "a person laughing", "an electronic synthesiser"]),
    "ow": ("a person grunting or crying out in pain", ["a dog barking", "a person laughing", "a person coughing", "a drum hit", "an electronic synthesiser"]),
    "cheer": ("a group of people cheering or applauding", ["rain", "waves breaking", "a fight", "radio static", "an electronic synthesiser"]),
    "ooh": ("a group of people reacting with surprise", ["wind", "a siren", "a cow", "a choir", "an electronic synthesiser"]),
    "chatter": ("speech over a police or taxi radio", ["a telephone ringing", "a crowd", "a printer", "an electronic synthesiser"]),
    "talk": ("people talking in a language you do not know", ["a robot or computer voice", "somebody singing", "a crowd cheering", "a radio play", "an electronic synthesiser"]),
    "crowd_murmur": ("a crowd murmuring", ["rain", "waves breaking", "a robot or computer voice", "a swarm of insects"]),
    "door": ("a car door being shut", ["a drum hit", "a gunshot", "a footstep", "a book dropped flat on a floor"]),
}


def spent():
    return sum(json.loads(l).get("usd", 0) for l in LEDGER.read_text().splitlines()) if LEDGER.exists() else 0.


def truth(stem):
    n = re.sub(r"^(raw|mix|scene|reel)_", "", stem)
    return next((TRUTH[k] for k in sorted(TRUTH, key=len, reverse=True) if n.startswith(k)), None)


def upload(p):  # neutral clip: 16-bit, same loudness for every candidate so that only the character differs
    x = load(p)
    return pcm16(x * min(10 ** ((-20 - loudest(x)) / 20), .97 / (np.abs(x).max() + 1e-9)))


def pcm16(x):
    b = io.BytesIO()
    with wave.open(b, "wb") as w:
        w.setnchannels(x.shape[1]), w.setsampwidth(2), w.setframerate(SR)
        w.writeframes((np.clip(x, -1, 1) * 32767).astype("<i2").tobytes())
    return b.getvalue()


def ask(key, tier, audio, prompt, schema, tag):
    import requests
    model, pin, pout, think = TIER[tier]
    if spent() >= CAP:
        sys.exit(f"spending cap of ${CAP:.2f} reached; nothing sent")
    body = {"contents": [{"parts": [{"inline_data": {"mime_type": "audio/wav", "data": base64.b64encode(audio).decode()}}, {"text": prompt}]}],
            "generationConfig": {"responseMimeType": "application/json", "responseSchema": schema, "maxOutputTokens": 1500, "thinkingConfig": {"thinkingLevel": think}}}
    for k in range(4):
        r = requests.post(f"https://generativelanguage.googleapis.com/v1beta/models/{model}:generateContent", headers={"x-goog-api-key": key}, json=body, timeout=90)
        if r.status_code not in (429, 500, 503):
            break
        time.sleep(3 * 2**k)
    if not r.ok:
        raise RuntimeError(f"{r.status_code}: {r.text[:300]}")
    j, u = r.json(), r.json().get("usageMetadata", {})
    out = u.get("candidatesTokenCount", 0) + u.get("thoughtsTokenCount", 0)
    usd = (u.get("promptTokenCount", 0) * pin + out * pout) / 1e6
    with LEDGER.open("a") as f:
        f.write(json.dumps(dict(t=int(time.time()), model=model, tag=tag, tin=u.get("promptTokenCount", 0), tout=out, usd=usd)) + "\n")
    try:
        return json.loads(j["candidates"][0]["content"]["parts"][-1]["text"])
    except (KeyError, IndexError, json.JSONDecodeError):
        return None


def judge_one(key, tier, p, rep):
    audio, (good, wrong) = upload(p), truth(p.stem)
    opts = sorted([good, *wrong], key=lambda s: hashlib.md5(f"{s}{rep}".encode()).hexdigest())
    cache = OUT / "judged" / (hashlib.sha1(audio + f"{tier}{rep}v2{opts}".encode()).hexdigest() + ".json")
    if cache.exists():
        return json.loads(cache.read_text())
    s, n = {"type": "STRING"}, {"type": "INTEGER"}
    a = ask(key, tier, audio, "This clip was made outdoors in a city; it may repeat the same kind of sound a few times. Say in at most 8 words what real-world event it sounds most like, and a second guess. Judge only what you hear.",
            {"type": "OBJECT", "properties": {"first": s, "second": s}, "required": ["first", "second"]}, p.stem)
    b = ask(key, tier, audio, "Which of these does the clip sound most like?\n" + "\n".join(f"{i}: {o}" for i, o in enumerate(opts)) +
            f"\nThen: if it is meant to be '{good}', how convincing is it as a real recording, from 1 (obviously fake) to 10 (indistinguishable)? "
            "Name its biggest flaw in at most 14 words.",
            {"type": "OBJECT", "properties": {"choice": n, "realism": n, "flaw": s}, "required": ["choice", "realism", "flaw"]}, p.stem)
    if not a or not b:
        return None
    pick = opts[b["choice"]] if 0 <= b["choice"] < len(opts) else "?"
    r = dict(clip=p.stem, first=a["first"], second=a["second"], pick=pick, right=pick == good, realism=b["realism"], flaw=b["flaw"])
    cache.parent.mkdir(exist_ok=True)
    cache.write_text(json.dumps(r))
    return r


def judge(a):
    env = dict(l.split("=", 1) for l in (ROOT / ".env").read_text().splitlines() if "=" in l and not l.startswith("#"))
    key = env.get("GEMINI_API_KEY", "").strip().strip("\"'")
    if not key:
        sys.exit("GEMINI_API_KEY is empty in .env")
    ps = [p for p in clips(a.set, a.only) if truth(p.stem)]
    reps = a.reps or (3 if a.tier == "final" else 1)
    each = {"routine": .0012, "final": .006, "alt": .006}[a.tier]
    print(f"{len(ps)} clips x {reps}: at most about ${len(ps)*reps*2*each:.3f}; spent so far ${spent():.3f} of ${CAP:.2f}")
    with ThreadPoolExecutor(24) as ex:
        res = list(ex.map(lambda q: judge_one(key, a.tier, *q), [(p, r) for p in ps for r in range(reps)]))
    for i, p in enumerate(ps):
        rs = [r for r in res[i * reps:(i + 1) * reps] if r]
        if not rs:
            print(f"{p.stem:32} no usable answer")
            continue
        print(f"{p.stem:32} right {sum(r['right'] for r in rs)}/{len(rs)}  realism {np.mean([r['realism'] for r in rs]):.1f}")
        for r in rs:
            print(f"      \"{r['first']}\" / \"{r['second']}\"" + ("" if r["right"] else f"  -> {r['pick']}") + f"  [{r['flaw']}]")
    print(f"total spent ${spent():.3f} of ${CAP:.2f}")


# ---- everything a sound change has to pass ----
def check(a):
    base, logs, bad = a.old or "HEAD", OUT / "check", []
    logs.mkdir(parents=True, exist_ok=True)
    me = [sys.executable, str(Path(__file__).resolve())]

    def step(name, cmd):
        t0, log = time.time(), logs / (name.replace(" ", "-") + ".txt")
        with open(log, "w") as f:
            try:
                rc = subprocess.run([str(c) for c in cmd], cwd=ROOT, stdout=f, stderr=subprocess.STDOUT, timeout=900).returncode
            except subprocess.TimeoutExpired:
                rc = "timeout"
        text = log.read_text(errors="replace")
        ok = rc == 0 and "runtime error:" not in text and "AddressSanitizer" not in text
        print(f"{'ok  ' if ok else 'FAIL'} {name:16}{time.time() - t0:5.0f} s" + ("" if ok else f"  (exit {rc}, {log})\n" + "\n".join("       " + l for l in text.splitlines()[-12:])), flush=True)
        if not ok:
            bad.append(name)
        return text if ok else None

    def together(jobs):
        with ThreadPoolExecutor(len(jobs)) as ex:
            return dict(zip(jobs, ex.map(lambda k: step(k, jobs[k]), jobs)))

    # Builds first, then the tests side by side, and the timing last with the machine to itself.
    fp = together({"game build": ["linux/build.sh", "--dev"], "sounds now": me + ["hash"], "sounds before": me + ["hash", "--old", base],
                   "memory build": me + ["hash", "--asan", "--only", "pop"]})
    if bad:
        sys.exit("FAILED: " + ", ".join(bad))
    clean = OUT / "check/clips"
    subprocess.run(["rm", "-rf", str(clean)], check=True)
    together({
        "static audit": [sys.executable, "tools/gridlock_kit.py", "audit-static"],
        "vehicles": [sys.executable, "tools/gridlock_kit.py", "verify", "--no-build", "--only", "vehicles", "--summary"],
        "handbrake": ["tools/run_game_test.sh", "tools/test_handbrake.cpp"],
        "replay": ["linux/build/gridlock", "--headless", "--no-audio", "--check-replay"],
        "memory safety": me + ["render", "--asan", "--set", "check/clips"] + (["--only", a.only] if a.only else []),
    })
    n = 0
    for p in clean.glob("*.wav"):
        x, n = load(p), n + 1
        if not np.isfinite(x).all() or np.abs(x).max() >= .999:
            bad.append(p.stem)
            print(f"FAIL {p.stem}: " + ("clips" if np.isfinite(x).all() else "invalid samples"))
    if not n:
        bad.append("no clips")
    print(f"{n} clips rendered and looked at")
    now, was = [dict(l.split(" ", 1) for l in fp[k].splitlines() if re.match(r"\w+ [0-9a-f]{16}", l)) for k in ("sounds now", "sounds before")]
    print(f"one-shots, tape and murmur that differ from {base}: " + (", ".join(sorted(k for k in now.keys() | was.keys() if now.get(k) != was.get(k))) or "none") + "  (vehicles and ambience are not in this list)")
    cost = [re.findall(r"^mixer (\w+)\s+([\d.]+)|^(one-shots): (\d+)", t or "", re.M) for t in (step("cost now", me + ["stats"]), step("cost before", me + ["stats", "--old", base]))]
    for (k, v, k2, v2), (_, w, _, w2) in zip(*cost):
        v, w = float(v or v2), float(w or w2)
        print(f"  {k or k2:10}{w:8.1f} -> {v:7.1f} ms" + (" per second" if k else "") + f"  {v / w:.2f}x" + ("  MORE THAN 1.25x" if v > 1.25 * w else ""))
    print("FAILED: " + ", ".join(bad) if bad else "all checks passed")
    sys.exit(bool(bad))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("cmd", choices="render sheet measure analyse compare check stats hash judge spend".split())
    ap.add_argument("--set", default="new")
    ap.add_argument("--only")
    ap.add_argument("--vs")
    ap.add_argument("--old", nargs="?", const=FIRST)
    ap.add_argument("--asan", action="store_true", help="render with memory and undefined-behaviour checks")
    ap.add_argument("--tier", default="routine", choices=TIER)
    ap.add_argument("--reps", type=int)
    ap.add_argument("--max", type=int, default=24)
    a = ap.parse_args()
    if a.cmd in ("stats", "hash"):
        subprocess.run([str(build(a.old, a.asan)), str(OUT), a.cmd] + ([a.only] if a.only else []), check=True)
    elif a.cmd == "spend":
        print(f"${spent():.3f} of ${CAP:.2f}")
    else:
        globals()[a.cmd](a)


if __name__ == "__main__":
    main()
