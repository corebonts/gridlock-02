#!/usr/bin/env python3
"""Bakes every human voice of the game into src/audio/voices.ogg and its index src/audio/voices_index.inc.

  python3 -m venv linux/build/voices/venv && linux/build/voices/venv/bin/pip install kokoro-onnx soundfile numpy
  linux/build/voices/venv/bin/python tools/voice_bake.py

Talk is made-up words (halandzsa) spoken by the open Kokoro voice model. What it cannot do, screams, pain and audiences, is cut from CC0 film sound
libraries on archive.org. Both are downloaded once into linux/build/voices. The game itself only decodes the result; needs ffmpeg with libvorbis.
"""
import hashlib, random, re, subprocess, sys, urllib.parse
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parent.parent
WORK, OUT = ROOT / "linux/build/voices", ROOT / "src/audio"
SR, QUALITY, GAP = 24000, 3, .08
TALK = 9.0  # seconds of every talker's loop; all alike, the mixer counts on it
MODEL = "https://github.com/thewh1teagle/kokoro-onnx/releases/download/model-files-v1.0/"
FILES = {"kokoro.onnx": ("kokoro-v1.0.int8.onnx", "6e742170d309016e5891a994e1ce1559c702a2ccd0075e67ef7157974f6406cb"),
         "voices.bin": ("voices-v1.0.bin", "bca610b8308e8d99f32e6fe4197e7ec01679264efed0cac9140fe9c29f1fbf7d")}

# ---- the made-up language: IPA, ' before the stressed vowel as the model wants it ----
SMALL = "də nə zʊ mi ən vʊ ɪz tə".split()
WORDS = ("vˈɪnəɹ mˈʌzɡoʊ ɡˈɔːlfə bˈuːni lˈæfəɹ wˈɑːtʃoʊ mˈɑːɹni ɡˈɑːɹbə vˈɛnə ævˈuːki stˈaɪp zˈiːbə plˈɔːndəɹ kɹˈɪmbəl dʒˈoʊfɪs tˈɛlboʊ ʃˈʌmpə hˈoʊldɪn sˈuːmɑː "
         "flˈɪvɪt bɹˈɛnzoʊ kˈæzəl dˈoʊmi lˈuːvɪʃ pˈɑːtsi ɹˈuːblə jˈɪndəɹ wˈɪblɪn ɡɹˈæftən mˈiːlɔː snˈɔːɹki tɹˈæmbəl zˈuːpɪk fˈɛɹnoʊ").split()
OPEN = "ˈeɪ, |ˈoʊ, |nˈoʊ, |jˈɑː, |ˈʌ, ||||".split("|")
SHOUTS = ["hˈeɪ! wˈɑːtʃoʊ!", "jˈoʊ! mˈɑːɹni!", "ɡˈɑːɹbə vˈɛnə!", "ævˈuːki stˈaɪp!", "wˈoʊ, wˈoʊ, wˈoʊ!", "ˈɔː, zˈuːpɪk!", "hˈeɪ! hˈeɪ!", "dˈoʊmi, kˈæzəl!", "flˈɪvɪt! bɹˈɛnzoʊ!", "ˈaɪ! ʃˈʌmpə!"]
POLICE = ["sˈɛntɹəl fˈoːɹ, tˈɛn fˈoːɹ.", "ˈeɪt ˈædəm, kˈɑːpi.", "nˌaɪntˈiːn, nˈoːɹθ æt fˈɪfθ.", "dˌɪsɹᵻɡˈɑːɹd, tˈuː sˈɪks.", "ɹˈɑːdʒəɹ, ɑːn ɹˈuːt.", "ˈɔːl jˈuːnɪts, stˈænd bˈaɪ."]
MEN = ["am_michael", "am_fenrir", "am_puck", "am_michael+am_onyx"]  # a + b: a person halfway between two
WOMEN = ["af_heart", "af_bella", "af_sarah", "af_kore+af_aoede"]

# ---- recordings: archive.org item, file, then (second, length) of every take ----
SSE, RED = "SSE_Library_", "Red_Library_"
RECORDED = {
    "scream_m": [(RED + "Voices_Men_1", "R21-11-Man Screams", [(7.9, 0.92), (11.99, 0.88)]),
                 (RED + "Voices_Men_1", "R21-09-Man Screams", [(1.11, 1.79)]), (SSE + "VOICES", "SCREAM/VOXScrm_Man?s death scream_CS_USC", [(0, 2.0)])],
    "scream_f": [(SSE + "VOICES", "SCREAM/VOXScrm_Woman screams in dismay_CS_USC", [(15.16, 1.39)]),
                 (SSE + "VOICES", "SCREAM/VOXScrm_Woman screams_CS_USC", [(0.18, 0.87), (14.9, 1.8)]),
                 (SSE + "CROWDS", "PANIC/CRWDPanic_A few young women scream_CS_USC", [(2.93, 1.38)])],
    "ow_m": [(SSE + "VOICES", "EFFORTS/VOXEfrt_Man Grunts_CS_USC", [(1.50, .6), (5.80, .6)]), (RED + "Voices_Men_2", "R19-16-Male Grunts", [(1.97, .7), (4.43, .45)]),
             (RED + "Voices_Men_1", "R21-08-Man Moans", [(.39, .6)])],
    "ow_f": [(RED + "Voices_Women", "R21-15-Female Fighting Grunts", [(4.90, .45), (15.78, .65), (17.88, .65), (19.12, .7)]),
             (SSE + "VOICES", "SCREAM/VOXScrm_Woman screams in dismay_CS_USC", [(6.95, .5)])],
    "cheer": [(SSE + "CROWDS", "CHEERING/CRWDCheer_Outdoor crowd reactions; cheering; very happy_CS_USC", [(0.48, 2.8), (31.39, 2.8)]),
              (RED + "Crowds_Mixed", "R07-53-Mixed Group Yelling and Screaming", [(5.53, 2.8)]),
              (SSE + "CROWDS", "CHEERING/CRWDCheer_Small group men cheering; encouraging_CS_USC", [(0.1, 2.8)])],
    "ooh": [(SSE + "CROWDS", "REACTION/CRWDReac_Crowd reactions; oohs; ahh; cheering; laughing;_CS_USC", [(51.0, 1.9), (60.9, 1.9)]),
            (RED + "Crowds_Men", "R07-35-Men Exclaiming", [(.25, 1.4)])],
}


def fetch(url, to):
    if not to.exists():
        to.parent.mkdir(parents=True, exist_ok=True)
        part = to.with_suffix(to.suffix + ".part")
        subprocess.run(["curl", "-fsSL", "--retry", "3", "-A", "voice-bake/1.0", "-o", str(part), url], check=True)
        part.rename(to)
    return to


def pcm(cmd_in, *filters):
    raw = subprocess.run(["ffmpeg", "-v", "error", "-i", str(cmd_in), *filters, "-ac", "1", "-ar", str(SR), "-f", "f32le", "-"], check=True, capture_output=True).stdout
    return np.frombuffer(raw, np.float32).astype(np.float64)


def loud(x):  # the loudest 200 ms, as the ear would have it: little weight on the bass
    y = np.convolve(np.diff(x, prepend=0) * 2 + x * .3, [.5, .5], "same")
    n = min(len(y), SR // 5)
    return np.sqrt(np.convolve(y * y, np.ones(n) / n, "valid").max())


def finish(x, fade_in=.006, fade_out=.05, target=.12):
    a, b = int(fade_in * SR), int(fade_out * SR)
    x = x - x.mean()
    x[:a] *= np.linspace(0, 1, a)
    x[-b:] *= np.linspace(1, 0, b) ** 2
    for _ in range(4):  # as loud as asked; only the highest peaks give way, softly
        x = x * target / loud(x)
        a = np.abs(x)
        x = np.sign(x) * np.where(a > .55, .55 + .37 * np.tanh((a - .55) / .37), a)
    return x


def trim(x, db=-42):
    on = np.flatnonzero(np.abs(x) > np.abs(x).max() * 10 ** (db / 20))
    return x[max(0, on[0] - 120):on[-1] + 480]


class Speaker:
    def __init__(self):
        from kokoro_onnx import Kokoro
        for name, (src, want) in FILES.items():
            got = hashlib.sha256(fetch(MODEL + src, WORK / name).read_bytes()).hexdigest()
            if got != want:
                sys.exit(f"{name}: unexpected contents ({got})")
        self.k = Kokoro(str(WORK / "kokoro.onnx"), str(WORK / "voices.bin"))

    def say(self, ipa, who, speed):
        kept = WORK / "said" / (hashlib.sha1(f"{ipa}|{who}|{speed:.4f}|{FILES['kokoro.onnx'][1]}".encode()).hexdigest() + ".npy")
        if kept.exists():
            return trim(np.load(kept).astype(np.float64))
        style = sum(self.k.get_voice_style(w) for w in who.split("+")) / len(who.split("+"))
        x, sr = self.k.create(ipa, voice=style.astype(np.float32), speed=speed, is_phonemes=True)
        assert sr == SR
        kept.parent.mkdir(exist_ok=True)
        np.save(kept, np.asarray(x, np.float32))
        return trim(np.asarray(x, np.float64))


def line(r):
    out = r.choice(OPEN)
    for part in range(r.choice([1, 1, 2])):
        out += ", " if part else ""
        for k in range(r.randint(2, 4)):
            out += (r.choice(SMALL) + " " if r.random() < .45 else "") + r.choice(WORDS) + " "
        out = out.rstrip()
    return out + r.choice("..!??")


def talk(sp, who, seed):  # one person's side of a conversation, exactly TALK seconds, quiet at both ends so that it loops
    r, w, at = random.Random(seed), np.zeros(int(TALK * SR)), .1
    speed = r.uniform(1.08, 1.2)
    while at < TALK - 1.1:
        for _ in range(20):
            x = sp.say(line(r), who, speed)
            if at + len(x) / SR < TALK - .15:
                break
        else:
            break
        i = int(at * SR)
        w[i:i + len(x)] += finish(x) * r.uniform(.8, 1)
        at += len(x) / SR + r.uniform(.25, .8)
    return w


def recorded(group):
    out = []
    for item, name, takes in RECORDED[group]:
        p = fetch(f"https://archive.org/download/{item}/{urllib.parse.quote(name + '.wav')}", WORK / "raw" / f"{item}__{name.split('/')[-1]}.wav")
        crowd = group in ("cheer", "ooh")
        for at, n in takes:
            x = pcm(p, "-ss", str(at), "-t", str(n), "-af", "highpass=f=110")
            out.append(finish(x, .05 if crowd else .008, .5 if crowd else .09, .21 if group.startswith("scream") else .17 if group == "cheer" else .12))
    return out


def main():
    sp, clips = Speaker(), {}
    for sex, cast in (("m", MEN), ("f", WOMEN)):
        clips["shout_" + sex] = [finish(sp.say(s, cast[i % len(cast)], 1.2), target=.19) for i, s in enumerate(SHOUTS)]
        clips["talk_" + sex] = [talk(sp, who, 40 + i + 10 * (sex == "f")) for i, who in enumerate(cast)]
    clips["police"] = [finish(sp.say(s, (MEN + WOMEN)[(i * 5) % 8], 1.25)) for i, s in enumerate(POLICE)]
    with ThreadPoolExecutor(3) as ex:
        clips.update(zip(RECORDED, ex.map(recorded, RECORDED)))
    head = (OUT / "audio_dsp.h").read_text()
    for const, groups in {"AUDIO_NOISES_VOX": ("shout_m", "shout_f"), "AUDIO_SCREAMS": ("scream_m", "scream_f"), "AUDIO_OWS": ("ow_m", "ow_f"), "AUDIO_CHEERS": ("cheer",),
                          "AUDIO_OOHS": ("ooh",), "AUDIO_TALKERS": ("talk_m", "talk_f")}.items():
        want = int(re.search(const + r" = (\d+)", head).group(1))
        for g in groups:
            if len(clips[g]) != want:
                sys.exit(f"{len(clips[g])} clips in {g}, but {const} is {want} in audio_dsp.h")
    gap, tape, at, rows = np.zeros(int(GAP * SR)), [np.zeros(int(GAP * SR))], int(GAP * SR), []
    for name, c in clips.items():
        rows.append(f"// {name}: {len(c)}")
        for x in c:
            rows.append(f"VOICE({name}, {at}, {len(x)})")
            tape += [x, gap]
            at += len(x) + len(gap)
    w = np.concatenate(tape)
    ogg = OUT / "voices.ogg"
    subprocess.run(["ffmpeg", "-y", "-v", "error", "-f", "f32le", "-ar", str(SR), "-ac", "1", "-i", "-", "-map_metadata", "-1", "-fflags", "+bitexact", "-flags:a", "+bitexact",
                    "-c:a", "libvorbis", "-q:a", str(QUALITY), str(ogg)], input=w.astype("<f4").tobytes(), check=True)
    back = pcm(ogg)
    n = min(len(back), len(w))
    fit = np.dot(back[:n], w[:n]) / np.sqrt(np.dot(back[:n], back[:n]) * np.dot(w[:n], w[:n]))
    if abs(len(back) - len(w)) > 2048 or fit < .95:
        sys.exit(f"the coded file does not match what went in ({len(back)} of {len(w)} samples, likeness {fit:.3f})")
    (OUT / "voices_index.inc").write_text("// Written by tools/voice_bake.py: group, first sample and length in voices.ogg (24 kHz). "
                                          f"{hashlib.sha1(ogg.read_bytes()).hexdigest()[:12]}\n" + "\n".join(rows) + "\n")
    print(f"{sum(map(len, clips.values()))} clips, {len(w) / SR:.0f} s, {ogg.stat().st_size // 1024} KB, likeness {fit:.3f}")


if __name__ == "__main__":
    main()
