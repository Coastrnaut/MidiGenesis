# Tasks: Budget profile for paid runs (MG-1079b, MG-1079 slice B)

**Input**: `specs/1111-mg-1079b-budget-profile/` (spec, plan, research, data-model, contracts/budget-profile-b.md),
MG-1079's `data-model.md` and `contracts/budget-profile.md`. Former MG-1079 tasks T018-T022 map to T002-T012 below.

**Tests**: required by the spec (FR-011, MG-1079 FR-013 cases 11-14, 16, 17); mock and offline only (no key, no
credential store entry, no network, no provider).

## Phase 1: Setup

- [ ] T001 Add `src/ai/budget_profile.cpp` to the mg_core source list (src/CMakeLists.txt or the file listing src/ai sources) and declare the API of contracts/budget-profile-b.md in `include/midigenesis/ai/budget_profile.h` (Qt-free; `BudgetProfile`, `ProfileShare`, `ShareOpening`, `parseBudgetProfile`, `parseShareOpenings`, `checkShareOpen`)

## Phase 2: Foundational (core reader, blocks every story)

- [ ] T002 Implement `parseBudgetProfile` in `src/ai/budget_profile.cpp` (former T018): `Json::parseStrict`; schema "`mg.budget_profile/1`"; profile_id "1..64 of `[A-Za-z0-9_-]`"; combined_cap_usd "six-decimal USD string, > 0" and <= `kCombinedCapMicros`; shares "1..8 entries: name (1..32 of `[a-z0-9_-]`) -> {cap_usd (> 0), owner_only (bool)}; sum of caps <= combined_cap"; end_utc "`YYYY-MM-DDTHH:MM:SS[.mmm]Z`"; opening_balance_usd ">= 0"; key_labels "1..5 labels" (key-ring label rule, no duplicates); ledger_name "1..64 of `[A-Za-z0-9._-]`, no path separators, not `.`/`..`"; album_bible_max_tokens "optional integer 1024..32000"; unknown fields refused; every refusal `budget.profile_invalid` with the field first in the message; `sha256` of the bytes
- [ ] T003 Implement `parseShareOpenings` (one strict JSON object per non-empty line, schema `mg.share_opening/1`, share, profile_sha256 (64 lower-case hex), owner_quote (1..2000), quoted_utc, recorded_utc; malformed line -> `budget.profile_invalid` "ledger line N") and `checkShareOpen` (`budget.owner_only_share` unless a line names this share and this profile sha) in `src/ai/budget_profile.cpp`
- [ ] T004 [P] Core tests in `tests/core_standalone/budget_limits_check.cpp`: case `profile_parse` (a good profile; the 17 malformed classes of FR-001 each refused with its field: bad json, duplicate key, wrong schema, unknown field, missing field, bad profile_id, combined cap 0, combined cap above 1000, bad amount form, 0 shares, 9 shares, bad share name, share cap 0, caps sum above combined, bad end, negative opening, 0 labels, 6 labels, bad label, bad ledger name `a/b` and `..`, album 1023 and 32001), case `share_open` (closed, opened, other hash, other share, malformed ledger); register `core.budget_profile_parse` and `core.budget_share_open` in `tests/orchestration/CMakeLists.txt`
- [ ] T005 [P] Key-ring hard-stop override `KeyRingSession::setHardStop(std::string utc, std::string personText)` in `include/midigenesis/ai/key_ring.h` / `src/ai/key_ring.cpp` (checkHardStop uses it when set; default unchanged) with a case in the existing key-ring core test

## Phase 3: User Story 1 - limits from one profile (P1)

**Independent test**: mock runs with a planted profile vs. without (byte identity).

- [ ] T006 [US1] `--budget-profile FILE` in `resolveShare` in `tests/tools/real_validation.cpp` (former T019): read and parse the file (`budget.profile_invalid`, exit 2, nothing reserved), require `--share` (usage exit 2), share must be a profile share, share cap / combined cap / campaign end / opening balance from the profile, spend file `budget-<profile_id>-share-<share>.jsonl` beside the key-ring ledger, RC1 share and opening-balance files not touched; key-ring hard stop set to the profile end; usable unlisted key label -> `budget.profile_key_label`
- [ ] T007 [US1] Profile combined cap in the wire guard and the dry-run caps in `tests/tools/real_validation.cpp`: this profile's share files spent + reserved + worst case against `combined_cap_usd` (`budget.over_combined`), integer micro-USD; `campaignEndMillis` returns the profile end
- [ ] T008 [US1] Tests (former T022 cases 11, 12) in `tests/qt/test_real_validation_budget.cpp`: (11) mock run without a profile byte-identical to the expected outputs of the predecessor (existing goldens/assertions unchanged, and a run before/after comparison of result and dispatch lines); (12) profile cap 400 refusing an over-combined worst case and end 2027-01-31 refusing after the end (`setCampaignEnd`/now-utc); malformed profile file and profile without `--share` refused before any send

## Phase 4: User Story 2 - owner-only shares (P1)

- [ ] T009 [US2] Owner-only check in `resolveShare` (`tests/tools/real_validation.cpp`): read `<ledger dir>/<ledger_name>` when present, `checkShareOpen` -> `budget.owner_only_share` exit 2 before anything is reserved; the quote is never copied into any output
- [ ] T010 [US2] Tests (former T022 case 13) in `tests/qt/test_real_validation_budget.cpp`: closed share refused; opened by a planted ledger line quoting the owner accepted; line for another profile hash refused; the planted quote string absent from every file the run wrote

## Phase 5: User Story 3 - dispatch sha (P2)

- [ ] T011 [US3] `budget_profile_sha256` on dispatch lines only with a profile (former T020): add it to `kWireDispatchOptionalFields` in `tests/tools/real_validation.h`, write it in the dispatch line in `tests/tools/real_validation.cpp`, add its line to "Recorded fields" in `docs/guides/privacy-security.md`; test (case 14) in `tests/qt/test_real_validation_budget.cpp`

## Phase 6: User Story 4 - album-bible limit (P3)

- [ ] T012 [US4] `stageTable` album-bible output limit from the profile (default 4096) and its worst-case pricing in `tests/tools/real_validation.cpp` (former T021); test (case 16) in `tests/qt/test_real_validation_budget.cpp`: preflight worst case with 8192 is larger than with 4096 by the 4096 extra output tokens' price

## Phase 7: Polish

- [ ] T013 Build (agent-ninja-release) and run targeted tests: `core.budget_*`, `core.key_ring*`, `test_real_validation_budget`, `test_real_validation_authz`, `test_real_song_production`, `docs.audit_fields`, `^(governance|docs)\.`; record results in `specs/1111-mg-1079b-budget-profile/evidence/targeted-tests.md`

## Dependencies

T001 -> T002 -> T003 -> (T004, T006..T012); T005 before T006. US1 before US2..US4 (they share `resolveShare`). T004 and
T005 are parallel (different files).

## Implementation Strategy

MVP: Phases 1-3 (core reader and profile limits). Then US2 (security), US3, US4. All in `real_validation.cpp`, so the
story phases run in sequence.
