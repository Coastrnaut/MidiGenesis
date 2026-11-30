# Independent critic (MG-216)

`include/midigenesis/orchestration/independent_critic.h` (mg_core, Qt-free). Role id `independent_critic`; it
proposes no change.

## What the critic reads

`CriticInput` is the critic's whole input: the score of record, the intent constraints and optional explicit context
(at most 8 entries of at most 2000 bytes). `criticInputFrom(snapshot)` copies only the score and the constraints.
The critic never receives the snapshot, the plan, revision history, pending changes, proposal rationales or another
role's output. Explicit context is listed in `inputs` ("explicit context (n)") and `context`, offered (truncated to 400
bytes per entry) to an enabled provider, and never read by the offline findings. The same score therefore always
gets the same critique, whoever produced it.

## Findings (`critique`)

Every chosen metric (default: the MG-281 offline critic set: `melody.stepwise_ratio`, `melody.leap_recovery`,
`interval.gap_fill`, `harmony.dissonance_rate`, `harmony.chord_tone_ratio`, `rhythm.accent_alignment`) is localized
with MG-272 to bar, track and phrase slices. Every flagged, known slice becomes a finding:

| Field | Meaning |
|---|---|
| `id` | `<metric>@<kind><index>` |
| `kind`, `bar`, `bars`, `track` | slice kind (bar, track, phrase), first bar (1-based), number of bars, track name for track slices |
| `value`, `typical`, `deviation` | slice value, typical value of its kind (median), value - typical (normalized 0..1 scale) |
| `severity` | flag confidence = slice confidence x min(1, \|deviation\| / (2 x threshold)) |
| `confidence` | slice confidence |
| `note_ids` | supporting notes (at most 32) |
| `locked` | a locked track; or every supporting note locked; or a region inside a locked section |
| `suggested_role` | harmony_specialist, melody_specialist, rhythm_specialist, expression_specialist or orchestrator, by metric area |
| `text`, `suggestion` | measurement wording ("Bar 5: melody.stepwise_ratio measures 0.00 against a typical 1.00 for bar slices ...") and the MG-272 advisory suggestion |

Findings are ordered by severity, then metric order, then slice order; duplicates are dropped; at most `maxFindings`
(1..64) with `truncated` set when cut. Options are checked (`orch.critic.bad_options`: unregistered or duplicate
metric, threshold outside (0, 1], bound outside 1..64, oversized context); a score without notes gives
`orch.critic.empty_score`.

## Honesty

- `basis`: "Symbolic score metrics only: no audio was rendered or listened to, and no statement here is a judgement of
  taste or quality."
- Metrics that cannot be localized or are unknown on the score are listed in `unknowns` with the reason; they never
  produce findings and are never scored as zero.
- With no finding, the summary states that this does not show the piece has no problems.
- `claimsListening` detects (case-insensitively) "heard", "hear ", "hearing", "listen", "sounds ", "sounded",
  "audible", "by ear", "to my ear", "i played it"; no generated text uses them, and a provider commentary that does is
  rejected (offline fallback, reason "commentary claims listening to audio").

## Interoperability

`toCritique` emits the MG-281 `midigenesis.critique` v1 object (source offline; id, area, track index or -1, 0-based
start bar, bars, severity, metric, text), which the MG-281 strict parser validates and `critiqueToOperators` maps to
localized operators. The MG-217 revision specialist consumes the `CriticReport` directly.

## Sources

No new measure: the metric families carry their own register sources (S001, S002, S003, S004, S006, S007, S009, S010,
S018, S020, S023, S035, S036 as mapped for MG-216); localization is MG-272.
