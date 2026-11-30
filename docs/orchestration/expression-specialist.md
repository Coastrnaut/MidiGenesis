# Expression specialist (MG-212)

`include/midigenesis/orchestration/expression_specialist.h` (mg_core, Qt-free). Role id `expression_specialist`.

## Review (`analyseExpression`)

The review builds one profile for every pitched track in every section:

- onsets;
- mean, minimum and maximum velocity;
- notes clipped at 1 or 127;
- the articulation mix;
- **velocity jitter** and **timing jitter**.

**Jitter.** Onsets are the distinct note starts. A chord is one onset, with its rounded mean velocity. Each onset has
a metric weight:

| Weight | Position |
|---|---|
| 3 | bar line |
| 2 | half bar, in meters with an even numerator of at least 4 |
| 1 | other beats |
| 0 | off the beat |

This is the same scheme as the MG-248 expression strategies.

The **residual** of an onset is its velocity minus the mean velocity of the section's onsets that share its weight.
A regular strong-weak accent pattern therefore has no residual.

A **reversal** happens when consecutive residual differences change sign and both are at least 6 velocity steps.
Jitter is reversals / (onsets - 2).

Timing jitter uses the same rule on each onset's signed offset from the nearest sixteenth grid line, with a step of
max(2, PPQ/48) ticks.

| Code | Severity | Rule |
|---|---|---|
| `expr.velocity_jitter` | warning | at least 8 onsets and velocity jitter >= 0.25 (bar of the first reversal) |
| `expr.timing_jitter` | warning | at least 8 onsets and timing jitter >= 0.25 |
| `expr.flat_dynamics` | info | at least 8 onsets and a velocity range below 4 |
| `expr.clipped` | warning | any velocity of 1 or 127 |

## Shapes (`proposeExpression`)

A request names:

- a track and a plan section;
- a shape, or "" for all six shapes;
- `depth` (1..40, default 16);
- `maxShift` (1..PPQ/4 ticks, default PPQ/12).

In the formulas, x is the onset index divided by (onsets - 1), base is the rounded mean velocity of the shaped notes
before shaping, and w is the metric weight.

| Shape | Change |
|---|---|
| `phrase_arch` | velocity = base + depth/2 x (2 sin(pi x) - 1) |
| `crescendo` | velocity = base + depth x (x - 0.5) |
| `diminuendo` | velocity = base + depth x (0.5 - x) |
| `metric_accent` | velocity = base + depth x (w/3 - 0.5) |
| `cadence_ritardando` | notes in the last shaped bar start later by maxShift x y^2, where y is the position in that bar; a delayed note is shortened when needed so it still ends inside the shaped bars and before the next note of the same pitch |
| `articulation_contrast` | notes of at most half a beat become staccato, notes of at least two beats become legato, and the rest become normal; each only where the track's instrument (MG-211) supports it |

Velocity offsets are clamped to ±floor(depth/2), and velocities stay within 1..127. Pitches, note count and order are
always kept. No randomness and no seed are used, so requests that differ only in `ctx.seed` return identical
candidates.

**Shaped bars.** These are the section's bars that contain no locked note of the track and no locked chord. Bars
next to each other form runs. Notes that cross the edge of a run are kept unchanged, and every kept bar is listed
with its reason.

**Application.** Each run becomes one exact note directive (MG-155 `PATCH`). It clears the run's notes and writes
each shaped note back with its pitch, exact position, exact length, velocity and articulation. The candidate is the
plan with these patches appended. It is dry-run as a plan revision compiled over the current score with the score's
seed, which is how MG-202 stages it.

A candidate is kept only when all of these hold:

- the dry run passes the lock invariant;
- every note outside the runs, in every track, is unchanged (start, length, pitch, velocity, articulation);
- the notes inside the runs are exactly the intended notes;
- the jitter of the property the shape changes does not increase;
- a velocity shape leaves no velocity-jitter finding;
- the shape changes at least one note.

**Ranking.** score = 0.5 x (1 - velocity jitter after) + 0.5 x fit. The fit depends on d, the energy of the next
section minus the energy of this one:

| Shape | Fit |
|---|---|
| `crescendo` | 0.5 + d |
| `diminuendo` | 0.5 - d |
| `cadence_ritardando` | 0.75 when d <= 0, otherwise 0.25 |
| all others | 0.5 |

## Locks, proposals, provider

- A locked track or section is refused with `orch.expr.locked`. Bars with locked notes or chords are kept exactly.
- `expressionProposal` returns an MG-202 **plan revision** authored by `expression_specialist`, with the score's
  seed. Approving it reproduces the dry run.
- An enabled provider may add a short commentary over the symbolic findings (MG-203 policy). Mock providers are
  labelled.

## Limitations

- A plan revision recompiles the score from the plan. If earlier changes are not represented in the plan, for
  example a regeneration with another seed or hand-edited velocities in other bars, the dry run detects the mismatch
  and drops the candidate ("regenerate first").
- The catalog expression strategies (`ex_*`) draw their own base line, so they are not used to shape existing notes.
- Shaping does not cover tempo maps, pedalling or controller curves.
- On the test fixture, the default `contour_arch` melody already shows velocity jitter above the threshold. The review
  reports it, and every velocity shape removes it.

## Sources

S026 (KTH rule system) and S027 (Todd). The constants are original, and no perceptual claim or performer imitation is
made.
