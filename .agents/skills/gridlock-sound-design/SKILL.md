---
name: gridlock-sound-design
description: >-
  Use this skill when adding, fixing or judging sound effects in GRIDLOCK '02
  (vehicles, tyres, impacts, guns, footsteps, skateboard, weather, water,
  animals, ambience), or when the user says that something sounds wrong.
  Covers where each sound lives, what makes it sound like something else, and
  the tools/sfx_lab.py listening bench.
---

# Sound Effects in GRIDLOCK '02

Every sound is computed, no samples, except human voices. The target is realistic and punchy. **Leave radio and the tape alone** unless the user asks for them: they use the older `Noises`/`Foley` tools (`room`, `level`, `Mouth`), so do not change those either.

## 1. Where a sound lives

| Sound | Place |
|---|---|
| One-shots (steps, guns, doors, crashes, glass, birds) | `src/audio/foley.inl`, rendered at startup into `Mixer::bank` |
| Engines, tyres, skids, scraping, horns, BMX, boats, planes | `Ride::run_` and `Motor::run` in `src/audio/audio_dsp.cpp`; state in `audio_dsp.h` |
| Rain, wind, leaves, water, fire, skateboard rolling and grinding | `Mixer` in `src/audio/audio_dsp.cpp` |
| Human voices (shouts, talk, murmur, police radio, screams, pain, cheers) | `src/audio/voices.ogg` + `voices_index.inc`, both written by `tools/voice_bake.py`; read by `src/audio/voices.inl` |
| What is heard, how loud, how far, from where | `Ears` in `src/audio/audio.inl` |
| Bench scenes and what the judge should recognise | `tools/sfx_lab.cpp` (`scenes()`), `TRUTH` in `tools/sfx_lab.py` |

`wl/wr` is the outside world (muffled inside a car), `nl/nr` is what is close. New one-shots go just before `SX_N`.

## 2. What sounds like what

Find the cause before writing code: most wrong sounds are one of these.

| Heard as | Cause | Cure |
|---|---|---|
| Rain, radio static | steady filtered noise | let it come and go, give it pitch or pulse, turn it down |
| Electric hiss, high voltage | bright noise on metal | no noise bed; let a hollow plate or a rail ring |
| Predator, growling throat | dull noise pops 20 to 35 times a second | drop the pops; if clicks belong there, make them short, bright and uneven |
| Jackhammer, buzzer | knocks fast and even | fewer, uneven in time and strength |
| Car horn, buzzer | very narrow resonances | wider ones, several, not in tune |
| Seagull, mewing | a few near-pure tones whose pitch follows a control | rough stick-slip; let the control drive loudness and roughness, not pitch |
| Distant gunshots | bursts with silence between them, dulled by distance | overlap them, soft edges, shorter reach |
| Sweeping broom | one shared gust about once a second | several slow gusts independent of each other |
| Somebody breathing, lung disease | noise through resonances, swelling slowly | the steel itself has to sing: short clashing shrieks over a crunch |
| Beans in a box | many equal small hits | fewer, heavier, joined by friction |
| Synthesiser | bare decaying sines, exact repetition | uneven modes, a contact pulse, jitter on everything |
| Wet, when it should be dry | ringing bubbles | keep those for water |

- Phone speakers play little below about 250 Hz: a sound that lives there needs something above it too.
- Click trains must be placed per sample, not once per audio block.
- Code in the ambience loop that always runs slows every scene. Give an optional layer its own loop, entered only when it is audible.

### Human voices

The user chose made-up words (halandzsa) in a natural voice at natural speed, over a computed voice and over a sped-up GTA 1 effect. Talk comes from the open Kokoro model, which can only speak calmly; screams, pain and audiences are cut from CC0 film libraries on archive.org.

- To change a line, a speaker or a take, edit the tables in `tools/voice_bake.py` and run it. Never edit the two files it writes. Keep the counts in step with `AUDIO_NOISES_VOX`, `AUDIO_SCREAMS`, `AUDIO_OWS`, `AUDIO_CHEERS`, `AUDIO_OOHS`, `AUDIO_TALKERS` in `audio_dsp.h`; the tool checks them.
- Use recordings that are marked CC0 or public domain at their source, and add them to `THIRD_PARTY_LICENSES.md`. Respect robots.txt: Freesound and OpenGameArt do not allow automated access.
- Judge clips one speaker or one take at a time: a poor one hides in a reel.

## 3. The routine

```sh
python3 tools/sfx_lab.py render  --set a1 --only bmx               # WAVs in linux/build/sfx/a1, seconds
python3 tools/sfx_lab.py render  --set a0 --only bmx --old HEAD    # the same from git, to compare
python3 tools/sfx_lab.py measure --set a1 --only bmx --vs a0       # loudness, brightness, NAN/CLIP flags
python3 tools/sfx_lab.py analyse --set a1 --only bmx               # pulse rate, ringing, octave balance
python3 tools/sfx_lab.py judge   --set a1 --only scene_bmx --tier final --reps 2
python3 tools/sfx_lab.py check                                     # before handing over; about a minute
```

1. Read the code of the sound, render it as it is, and `analyse` it. Add a scene to the bench if there is none that plays it the way the game does.
2. Change it, render, measure. Compare sounds at equal loudness, and look at where they sit against the others (`measure`), since a good sound that is too loud is a bad one.
3. Judge once, not after every tweak. Then give it to the user: a before/after clip, or the phone build.
4. Stop when the user is content. **Their ears outrank the judge.** Gemini calls nearly every soft noise rain, and its clips are raised to equal loudness, so what is a whisper in the game is a roar to it.
5. If two reworks of a sound are no better, go back to the old one and say so. The tyre burst is such a case: it is still taken for a gunshot.

`check` builds, runs the static audit, vehicle, handbrake and replay tests, renders every clip with memory checks, lists the one-shots that differ from the last commit (it must name only what you meant to change), and compares the cost. Its `--only NAME` renders fewer clips: use that while working, never for the last run. Loudness, vehicles and ambience are not in the list of differences; compare those with `measure --vs`.

## 4. Limits

- `judge` costs money and stops at `CAP` in `tools/sfx_lab.py`. Raising it, or deleting the ledger `linux/build/sfx/judge.jsonl`, needs the user's OK. `spend` shows the total.
- The key is in `.env`: never print, copy or commit it. Only rendered clips go to Gemini, without names or project details.
- Cost: at most 1.25x per second of sound against the last commit; it has to run on a phone.
