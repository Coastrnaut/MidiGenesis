# Contract: reference guard (MG-2153)

Header `midigenesis/analysis/reference_guard.h`, namespace `mg::analysis`, schema `midigenesis.reference_guard/1`.

- `Result<Json> initialStateCheck(const Composition& initial, const BriefShape& brief, const std::vector<GuardReference>& refs)` - 9a. Reasons: leftover_note, hidden_snapshot, structure_mismatch, structure_from_reference.
- `Result<Json> injectionScan(const std::vector<GuardContent>& contents, const std::vector<GuardReference>& refs)` - 9b. Reasons: reference_bytes, reference_hash, reference_run, reference_title, reference_fact; replay-confirmed tool-result matches go to `coincidences` as gen_replay_coincidence.
- `Result<Json> runGuard(const GuardRun& run, const std::vector<GuardReference>& refs, double threshold = 0.35)` - AC-2: 9a + 9b + overlap alarm (screen outcome hit).
- Errors: guard.references (none given, empty or duplicate label).
- Statement: "Reference guard: checks the run's initial state and content against the listed synthetic references only; a pass means none of their notes, bytes, ids, titles or facts were found there." No report contains "original" or "clearance".
