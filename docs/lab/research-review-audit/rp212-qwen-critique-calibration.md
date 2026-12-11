# RP-212 Local-Qwen critique calibration: pre-registered protocol and table shell

Date: 2026-12-10 (EST). Status: **pre-registered, before T6**. Feature: `specs/rp-212-local-qwen-critique-calibration/`.

Outcome-blind statement: written with no read of any run folder, cells file, lane log result field, entry result
(E47 or other) or rulings-2026-12-10.md, and with no send to any model. 0 USD. Agreement with planted labels is the
only quantity; no row is a quality claim about songs, and the critic never "listens".

## 1. Sources and pins

| Source | Pin |
|---|---|
| E47 design (planted pairs, 6 classes x 2 sizes, labels from construction, random-locator baseline) | `docs/lab/round6/experiments-r6.md` §E47, frozen, read only |
| Six planting classes: register_collision, off_key_notes, leap_insertion, density_spike, flattened_velocity, bass_non_chord_tones | `src/analysis/critique_faults.cpp:145-146` (read only) |
| S5a critic system prompt `kS5aSystem` and the call that adds the plan and facts | `tests/tools/real_validation.cpp:3270`, `:3579`; last change 07c7fa0f6; file sha256 4bb992e81c689534f24bf2b2cbe54a51399088aa0f151057887692816dccade0 |
| Released catalog: `studio critique counterfactual` (plants and scores internally; arms critic 0.10/0.15/0.25, guard facts, diagnosis, mock; no model arm), `studio analyze` | `docs/lab/reference/cli/command-catalog.md` |

Finding (no run): the studio CLI refuses `local:qwen` for provider select and send (exit 7,
studio.provider.unavailable_in_cli), and `studio critique run --critic role` runs only on mock or replay. The only
released path where local Qwen writes a critique is the S5a stage inside `real_validation fullsong`, which is a
whole-song pipeline and is not used here. Handed to engineering (handoff E1, E5).

## 2. Design

- Bases: 8 new research-written MGL songs B1..B8 (16-32 bars, 4/4, 4 in major and 4 in minor keys, each with bass,
  melody, a second pitched track and drums so every class can plant). No RC1, R6-004, sealed or copied music.
- Versions: each base x 6 classes x 2 sizes (the released planting sizes) = 96 faulted versions, plus the 8 clean
  bases = 104 versions, all hashed before the first send.
- Sends: each version once at each of seeds 1, 2, 3 = 312 sends, temperature 0, model qwen/qwen3.8-27b.

## 3. Unit, label, flag rule and family map

- Judgment unit: (version, family). Positive units: each faulted version with its own class's family (96). Negative
  units: each clean base with each of the 6 families (48). Total 144.
- Label: 1 for a positive unit, 0 for a negative unit, from construction only.
- Flag per seed: 1 when at least one finding of the reply cites a fact id whose metric is in the unit's family;
  0 otherwise, including an unparsed reply.
- Majority: over the seeds without a technical exclusion; flagged when flags = 1 outnumber flags = 0; a tie (1-1)
  or no remaining seed is "no flag" and is listed.
- Family map (by registry metric name; final membership fixed from the released facts list, handoff E2, by these
  name rules in a dated amendment before any send):

| Class | Family: fact metrics |
|---|---|
| register_collision | arrangement.register_collisions, arrangement.role_separation |
| off_key_notes | harmony.scale_alignment, harmony.chromaticism, harmony.dissonance_rate, song.melody_in_scale_time |
| leap_insertion | every interval.* metric, melody.leap_recovery, melody.stepwise_ratio, melody.interval_entropy |
| density_spike | every metric whose name contains "density", "duration" or "articulation" |
| flattened_velocity | every expression.* metric, rhythm.accent_alignment |
| bass_non_chord_tones | harmony.chord_tone_ratio and every metric whose name contains "bass" |

A class whose family has no fact in the released list is "undefined" in the table, decided at the amendment, before
any reply exists.

## 4. Statistics

### 4.1 Primary

Cohen's kappa between the majority flag and the label over the 144 units, with a song-resampling percentile
bootstrap 95% interval (resample the 8 bases with replacement, each carrying its 12 positive and 6 negative units;
10,000 reps; seed 20261210; nearest-rank 2.5th and 97.5th percentiles; replicates with undefined kappa are counted
and dropped).

### 4.2 Secondaries (described, no second verdict)

- Recall per class and per class x size, and false-flag rate per family, each with a Wilson 95% interval (z 1.959964).
- Off-target flag rate: share of faulted versions flagging a family other than their own.
- Seed agreement: share of units whose 3 seed flags are identical.
- Unparsed-reply rate, and kappa excluding units with any unparsed seed (sensitivity).
- Facts-only baseline: a unit is flagged when any fact of its family is marked "!" in the prompt; its kappa and the
  paired bootstrap difference (Qwen minus baseline, same resamples).
- Location (only if path A returns locations): share of positive flags naming the planted bar span.

### 4.3 Analysis function (`rp212_stats.py`, Python 3 standard library, run with `python -I`)

sha256 of the block below as a file (LF line ends, trailing newline): b52825abdd871928a936cc3a5f239a5d485855205d798bd2a26f8b7d01261092.

```python
import math, random

def majority(flags):
    seen = [f for f in flags if f is not None]
    return sum(seen) > len(seen) - sum(seen)  # a tie (or no seed) is "no flag"

def kappa(units):
    n = len(units)
    if n == 0:
        return None
    a = sum(1 for u in units if u["label"] == 1 and majority(u["flags"]))
    d = sum(1 for u in units if u["label"] == 0 and not majority(u["flags"]))
    flagged = sum(1 for u in units if majority(u["flags"]))
    pos = sum(u["label"] for u in units)
    po = (a + d) / n
    pe = (flagged * pos + (n - flagged) * (n - pos)) / (n * n)
    return None if pe == 1 else (po - pe) / (1 - pe)

def nearest_rank(v, p):
    return v[math.ceil(p / 100 * len(v)) - 1]

def bootstrap_kappa(units, reps=10000, seed=20261210):
    songs = sorted({u["song"] for u in units})
    by_song = {s: [u for u in units if u["song"] == s] for s in songs}
    rng = random.Random(seed)
    vals, undefined = [], 0
    for _ in range(reps):
        pick = rng.choices(songs, k=len(songs))
        k = kappa([u for s in pick for u in by_song[s]])
        if k is None:
            undefined += 1
        else:
            vals.append(k)
    vals.sort()
    return nearest_rank(vals, 2.5), nearest_rank(vals, 97.5), undefined

def wilson(k, n, z=1.959964):
    if n == 0:
        return None
    p = k / n
    c = z * math.sqrt(p * (1 - p) / n + z * z / (4 * n * n))
    m = (p + z * z / (2 * n))
    return ((m - c) / (1 + z * z / n), (m + c) / (1 + z * z / n))
```

### 4.4 Synthetic checks (no model, no run; 8 songs, units assigned round-robin)

| Table | Hand value | Function |
|---|---|---|
| S1: 72/96 positives flagged, 6/48 negatives flagged | po 114/144, pe 10656/20736, kappa 4/7 = 0.571429 | 0.571429; bootstrap 95% (0.538462, 0.619718), 0 undefined |
| S2: all positives flagged, no negatives | 1 | 1.000000 |
| S3: every unit flagged | 0 | 0.000000 |
| Majority [1, 0, excluded] / [1, 1, 0] | no flag / flag | no flag / flag |
| Wilson 12/16 | (0.5050, 0.8982) | (0.505017, 0.898179) |

## 5. Model and runner path

- Model qwen/qwen3.8-27b in LM Studio, endpoint 127.0.0.1 only; temperature 0; seeds 1, 2, 3; maximum output tokens
  = the released S5a stage setting (handoff E4). Recorded at run time: LM Studio version, model file sha256, the
  endpoint, the prompt sha256 per send and the reply sha256 per send.
- Path A: a released offline command that runs the S5a critic on one song with `local:qwen` (handoff E1).
- Path B (only if A is not released by T6): a short research script in `docs/lab/research-review-audit/rp212/` sends
  the frozen `kS5aSystem` text as the system message and, as the user message, "Plan:", a newline, the version MGL,
  a newline, "Facts:", a newline and the released facts text for that version (handoff E2). No other wording.
- The path is chosen in a dated amendment (§9) before the first send. Never `real_validation fullsong`, never a
  remote endpoint, never a substitute model; if the server or model id is missing, no send.

## 6. Exclusions

Technical only: a send that fails (timeout, refused connection) is retried once as the same send; a second failure
is excluded and listed. A version the planting rule cannot plant is "not planted", listed, and its base is fixed and
re-hashed before any send. No exclusion based on reply content.

## 7. Fixtures (filled at T6, task T009)

| Version | Base | Class | Size | Planting seed | Command | Path | sha256 | Planted |
|---|---|---|---|---|---|---|---|---|
| B1..B8 clean, then 96 faulted | ____ | ____ | ____ | ____ | ____ | ____ | ____ | ____ |

## 8. Calibration table (filled after T6, task T012)

Runner path: ____. LM Studio version: ____. Model file sha256: ____. Send dates (EST): ____. Sends logged ____ / 312;
excluded ____ (listed: ____); unparsed ____.

Primary: kappa ____ (95% bootstrap ____ to ____; undefined replicates ____).

| Class | Size | Planted n | Flagged | Recall | Wilson 95% |
|---|---|---|---|---|---|
| register_collision | small / large | ____ | ____ | ____ | ____ |
| off_key_notes | small / large | ____ | ____ | ____ | ____ |
| leap_insertion | small / large | ____ | ____ | ____ | ____ |
| density_spike | small / large | ____ | ____ | ____ | ____ |
| flattened_velocity | small / large | ____ | ____ | ____ | ____ |
| bass_non_chord_tones | small / large | ____ | ____ | ____ | ____ |

| Family | Clean n | False flags | Rate | Wilson 95% |
|---|---|---|---|---|
| each of the 6 | 8 | ____ | ____ | ____ |

Secondaries: off-target ____; seed agreement ____; kappa without unparsed ____; facts-only kappa ____ and difference
____ (95% ____ to ____); location ____ (path A only).

## 9. Amendments

None.
