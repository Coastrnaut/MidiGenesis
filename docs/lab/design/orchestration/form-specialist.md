# Form specialist (MG-214)

`include/midigenesis/orchestration/form_specialist.h` (mg_core, Qt-free). Role id `form_specialist`.

## Measurement

For one pitched (non-drum) track and two sections, the specialist compares the bars both sections share (the first
min(bars) bars of each). Each note starting there becomes an event (bar index in the section, tick offset in the bar,
pitch minus the track's lowest pitch in that section). Similarity is the Jaccard ratio of the two event sets, so a
transposed restatement still counts as the same material. Section similarity is the mean over the pitched tracks with
notes in both sections; it is unknown when there is none. Drum tracks are excluded because repeating grooves would make
every section a return. A return is **exact** when the events also match with absolute pitches and durations.

## Review (`analyseForm`)

| Role | Rule |
|---|---|
| theme | the first section with pitched notes |
| return | best similarity to an earlier non-empty section >= 0.8 (reference: the earliest best section) |
| development | best similarity strictly between 0.3 and 0.8 |
| contrast | best similarity <= 0.3 |
| empty | no pitched note |
| unknown | no pitched track shared with any earlier non-empty section |

Scheme letters: theme and contrast take a new letter, a return its reference's letter, a development its reference's
letter plus `'`, empty `-`, unknown `?`. The **climax** is the single section with the highest declared energy.

| Code | Severity | Rule |
|---|---|---|
| `form.no_return` | warning | at least 3 non-empty sections and no return (linked to the last non-empty section) |
| `form.no_contrast` | warning | at least 2 non-empty sections and no contrast or development (linked to the second) |
| `form.no_climax` | info | at least 3 sections and the highest energy is shared |
| `form.early_climax` | info | at least 3 sections and the climax starts in the first third of the bars |
| `form.constraint` | warning | a recurrence constraint is violated (linked to its section's first bar) |
| `form.constraint_unknown` | info | a constraint cannot be evaluated, or a scheme is malformed or has the wrong length |

Recurrence constraints: return (similarity >= 0.8), contrast (<= 0.3), development (between), climax (the section is
the climax). They come from every intent constraint of kind `form` holding a letter scheme (`A B A' C A` or `ABA'CA`,
one label per section: a repeated label is a return of its first occurrence, a primed one a development, a new label a
contrast against the first section of every earlier label) and then from `FormOptions::constraints`. A score without
sections reports `orch.form.no_sections`. Known values of `form.section_contrast`, `form.motif_recurrence`,
`form.self_similarity_mean`, `longform.theme_recurrence`, `longform.energy_arc_fit` and `longform.form_balance` are
reported as estimates, never as quality.

## Devices (`proposeForm`)

| Device | Change | Allowed region | Confirmation |
|---|---|---|---|
| return | plan revision: an MGL theme made exactly from the track's reference-section notes (pitch names, durations, rests; single line only) plays in the reference and target sections; the planned engine stays in every other section through section overrides | the track in the reference and target sections (theme notes take the compiler's theme velocity) | the target restates the reference exactly |
| contrast | `adjust_track` engine = a registered strategy for the role (not transition, not form, not the planned engine), `regenerate_phrase` of the target section, planned engine restored | the track in the target section | similarity to the reference <= 0.3 |
| development | the same shape with an MG-244 `af_*` strategy | the track in the target section | a bar recurs exactly later in the section and similarity < 0.8 |
| climax | plan revision: target energy = min(1, max(others) + 0.1); when the others reach 1, sections above 0.9 drop to 0.9 and the target becomes 1 | every track in the revised sections | the target is the single highest-energy section |

Every candidate is dry-run on a private copy with the MG-202 lock invariant and dropped (with its reason) when notes
outside the allowed region change. Contrast and development candidates must lie inside the track's REGISTER, differ
from the current material and from each other by a Jaccard distance of at least 0.1; at most 8 are returned from at
most 4 x candidates attempts, strategies in catalog order rotated by the seed. Scores: return and climax 1, contrast
1 - similarity, development 1 - |similarity - 0.55|.

Errors: `orch.form.bad_request` (unknown device, section, reference or track; same target and reference; a drum track;
a track not playing in the section; a section override engine; a theme track or polyphonic reference for a return;
an incompatible strategy; candidates outside 1..8; a section that is already the climax; an energy ramp),
`orch.form.locked` (locked track, target section, reference section of a return, or a section whose energy would
change), `orch.form.infeasible` (no confirmed candidate). `formProposal` returns an MG-202 transaction or plan
revision authored by `form_specialist`; nothing changes before user approval.

A return after earlier transactions may change other notes when the plan is recompiled; such a candidate is dropped,
never staged silently.

## Provider

Optional, through `askProvider` (MG-203 policy): one bounded call with a minimized symbolic brief; a mock is labelled
as a protocol test; an unusable answer falls back to offline with the reason recorded.

## Sources

S017 (Caplin, formal functions), S028 (Foote, novelty from self-similarity; applied to notes, not audio), S062 (Braga
et al., narrative structure and tension). Thresholds are original documented defaults, not calibrated against
listeners.
