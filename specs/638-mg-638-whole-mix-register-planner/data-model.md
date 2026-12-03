# Data model: Whole-mix register planner (MG-638)

All entities are transient values returned by pure functions; nothing is persisted.

## Lane (constant table)

| id | role layer | band |
|---|---|---|
| low | Bass | 28..45 (E1..A2) |
| mid | Piano, Chords, Guitar, Pad, Strings, Other | 43..67 (G2..G4) |
| melody | Lead, Winds, Brass | 60..84 (C4..C6) |
| high | Arpeggio; displaced sustained pad | 79..93 (G5..A6) |

## Score core (`mg::arrange`)

- **Band** `{int low, high}` inclusive MIDI; `valid()` when low <= high.
- **CollisionStats** `{size_t pitchedNotes, collidingNotes; double rate; vector<PairCollision> pairs}`;
  PairCollision `{size_t a, b (track indices, a<b); size_t notesAinB, notesBinA}`.
- **ScoreTrackPlan** `{size_t track; string name; TrackRole role; string lane; Band current; Band suggested;
  Band laneBand; int shift; bool fixed; string fixedReason ("track locked" | "has locked notes" | ""); string reason}`.
- **OverlapFlag** `{string a, b; Band bandA, bandB; int overlapSemitones; vector<string> sections;
  size_t collidingNotes; string hint}` (max 64, sorted by collidingNotes desc, then names).
- **ScoreRegisterPlan** `{vector<ScoreTrackPlan> tracks; CollisionStats before, after; vector<OverlapFlag>
  overlapsBefore, overlapsAfter; bool changed}`; `applyScoreRegisterPlan(Composition, plan) -> Composition`
  returns a copy with shifted pitches (note ids, timing, velocities unchanged).

Validation: shift multiple of 12 in [-24, 24]; shifted notes inside 0..127 and the track's gate range; fixed tracks
shift 0; `changed` iff some shift != 0 and after.collidingNotes < before.collidingNotes.

## Plan core (`mg::mgl`)

- **PlanTrackBand** `{size_t track; string name; TrackRole role; string lane; optional<Band> current (REGISTER);
  Band observed (compiled seed 1 notes, empty when no notes); optional<Band> suggested; bool fixed;
  string fixedReason ("theme track" | "drums" | "engine refuses lane"); bool sustained; string reason; bool changed}`.
- **PlanCandidate** `{string name ("lanes" | "lanes_missing" | "octaves" | "lanes_octaves" | "lanes_under"); map<size_t, Band> bands;
  vector<double> rates (per seed); double meanRate; bool compiled; string failure; bool identicalToCurrent}`.
- **RegisterPlan** `{vector<PlanTrackBand> tracks; vector<uint64_t> seeds; vector<double> beforeRates;
  double beforeMean; vector<double> afterRates; double afterMean; vector<PlanCandidate> candidates;
  string chosen ("current" or candidate name); bool changed; vector<OverlapFlag> overlapsBefore, overlapsAfter;
  optional<Document> proposed; string proposedText; vector<Diagnostic> diagnostics; string errorCode}`.
- `ok()` iff errorCode empty. When `changed` is false, `proposed` equals the input and `proposedText` is its
  canonical text.

Error codes (conditions in spec FR-013): `registers.parse`, `registers.invalid`, `registers.compile`,
`registers.same_path` (CLI only), `registers.seeds` (bad seed list). A plan without pitched parts is not an error: ok,
unchanged, note "no pitched parts: nothing to plan".
