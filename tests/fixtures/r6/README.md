# Round 6 frozen fixture sets (MG-659, R6-004)

What this is: the frozen fixture sets (briefs, songs and their hashes) that the experiments read.
How to run it: nothing to run here; the test `backlog.mg_4935.ac01_frozen_fixtures_checked` checks every hash of the main
set in every gate.

Every Round 6 experiment reads its inputs from this folder and pins them by the hashes in
[manifest.json](manifest.json). The set is frozen: a change after a registered run needs a regenerated manifest and a
deviation entry naming the new hash in every affected results folder. The test
`backlog.mg_4935.ac01_frozen_fixtures_checked` fails when a file under `main/` or the sidecar schema differs from the
manifest. It does not read the seal or the results folders, so it does not check the deviation entry (the test that did,
`governance.r6_fixture_manifest`, was retired on 2026-12-15).

## Authorship

The briefs, sidecars, songs and seed list under `main/` were written for MidiGenesis by a Claude Code agent session
(model id `claude-opus-5-5`, 2026-12-04) as feature MG-659 (R6-004). They are **LLM-written plans**: every experiment
entry that uses them must say so. They are not derived from any song, use no copied music, lyrics or text, and imitate
no artist. This is a provenance statement, not an originality guarantee. Work was offline: no provider call, 0 USD.

## Contents

| Path | What | Provenance |
|---|---|---|
| `main/briefs/main-01.md` .. `main-24.md` | 24 prose briefs, 8 genres x 3 stacked-constraint levels | line 1 is a provenance comment; the brief text is every following line; prose written by the agent session for this project, paraphrased brief by brief (no shared sentence of six or more words) |
| `main/sidecars/main-NN.targets.json` | checkable targets of brief NN (tempo, metre, key, length, ordered sections, each with `stated_in_text`), valid against `brief-targets.schema.json` | drawn by `tests/r6/fixture_manifest/draw_targets.py` (since MG-866 `mg_repo_check draw-targets`, byte-identical redraw; the manifest keeps the recorded script name) from seed 20261203 (below); `hints.genre` names the genre |
| `main/songs/main-NN.mgl` | 24 MGL 1 songs; song NN realises brief NN's key, tempo, metre, total bars and section plan | written by hand in MGL by the agent session: original themes plus the product's offline engines; the `//` header lines name author, model, date, MG-659 and the brief; validated with `midigenesis mgl validate --lint` and compiled with seed 20261203 (24/24 exit 0, record in `.autonomy/evidence/MG-659/mgl-validate.json`) |
| `main/planted-transform-seeds.json` | one seed per (song, transform) for the planted-transform suite (R6-018): 7 transforms x 24 songs | rule below |
| `brief-targets.schema.json` | sidecar schema | R6-245 (MG-649); listed by hash, unchanged |
| `holdout/sealed.sha256` | seal of the independent sealed holdout (30 briefs, 30 sidecars, 12 MGL songs) | R6-245 (MG-649); listed by its sha256 and set hash; the sealed files are kept outside the repository and were not read by MG-659; R6-235 unseals them after the R6-230 evidence build freeze |
| `manifest.json` | sha256 and size per listed file, set hash, seeds, authorship, the seal reference | written by `mg_repo_check fixture-manifest --write-manifest` (formerly `check_fixture_manifest.py`, ported by MG-866) |

## Brief levels

Brief number NN = 3 x genre index + level. Level 1 states tempo, metre and key in its prose; level 2 adds the total
length in bars; level 3 adds the ordered section plan. The sidecar always holds all five targets, with
`stated_in_text` true exactly for the targets the level states. An unstated length never appears as `<n> bars`.

| Genre (index) | Briefs | Tempo range | Metres | Keys | Forms (section: bars) |
|---|---|---|---|---|---|
| pop (0) | 01-03 | 96-124 | 4/4 | C, G, D major; A, E minor; F major | Intro 4, Verse 8, Chorus 8, Verse 8, Chorus 8, Outro 4 / Verse 8, Prechorus 4, Chorus 8, Verse 8, Prechorus 4, Chorus 8, Bridge 4, Chorus 8 / Intro 4, Verse 8, Chorus 8, Bridge 8, Chorus 8 |
| rock (1) | 04-06 | 110-150 | 4/4 | E, A minor; D, G major; A mixolydian | Intro 4, Verse 8, Chorus 8, Verse 8, Chorus 8, Solo 8, Chorus 8 / Riff 4, Verse 8, Chorus 8, Riff 4, Verse 8, Chorus 8, Outro 4 |
| jazz (2) | 07-09 | 88-176 | 4/4, 3/4 | F, Bb, Eb major; C minor; D dorian | Head 8, Head 8, Bridge 8, Head 8 / Intro 4, Head 16, Solo 16, Head 16 |
| folk (3) | 10-12 | 72-112 | 3/4, 6/8, 4/4 | G, D major; A minor; E dorian | Verse 8, Verse 8, Refrain 8, Verse 8, Refrain 8 / Intro 2, Verse 8, Refrain 8, Verse 8, Refrain 8, Outro 2 |
| ambient (4) | 13-15 | 60-84 | 4/4, 3/4 | Eb major; F lydian; C# minor; A major | Drift 16, Bloom 16, Drift 8 / Opening 8, Swell 16, Fade 8 |
| house (5) | 16-18 | 120-128 | 4/4 | F, A, G, D minor | Intro 8, Build 8, Drop 16, Break 8, Drop 16, Outro 8 / Intro 8, Groove 16, Break 8, Groove 16 |
| hiphop (6) | 19-21 | 76-96 | 4/4 | C, F#, Bb, D minor | Intro 4, Verse 16, Hook 8, Verse 16, Hook 8 / Verse 8, Hook 8, Verse 8, Hook 8, Outro 4 |
| chamber (7) | 22-24 | 66-108 | 3/4, 4/4, 6/8 | D minor; Bb major; E minor; A major | Exposition 8, Episode 8, Return 8, Coda 4 / Statement 8, Contrast 8, Statement 8 |

## Seeds

- Target draw: one `random.Random(20261203)`; for briefs 01..24 in order: tempo = `randrange(lo, hi + 1)`, metre =
  `choice(metres)`, key = `choice(keys)`, form = `choice(forms)`; repeated section names get " 1", " 2"; length = sum
  of section bars. Song section names are the sidecar names upper-cased with spaces as `_`.
- Run seeds of the 20261203 family: 20261203 + k for k = 0..9 (`run_seeds`); bootstrap seed 20261203.
- Planted-transform seeds: seed = 20261203 + 1000 x (transform index + 1) + song number, transforms in the order
  transpose, re_rhythm, ornament, inner_voice, reharmonise, fragment, augment.

## Using the set in an experiment

1. Read `manifest.json` and record its `set_sha256` as `fixture_set_sha256` (optionally the sha256 of manifest.json as
   `fixture_manifest_sha256`) in the result manifest.
2. State that the briefs and songs are LLM-written plans (`authorship` in the manifest).
3. Never open the sealed holdout files; use them only after R6-235 has unsealed them.

Check: `mg_repo_check fixture-manifest --all` (CTest `governance.r6_fixture_manifest`; the Python check was ported by MG-866).
