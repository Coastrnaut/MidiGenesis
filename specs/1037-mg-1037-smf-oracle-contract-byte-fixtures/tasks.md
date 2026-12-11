# Tasks: SMF oracle contract byte fixtures, error offsets and note tuples (MG-1037)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/oracle-smf-cli.md, quickstart.md
**Tests**: requested (test-first): fixtures, expected outputs and planted wrong values come before the code.
All paths are relative to the repository root. Fixture folder `C = tests/oracles/fileformat/contract`.

## Phase 1: Setup

- [X] T001 Create `tests/oracles/fileformat/contract/` with `README.md` (provenance: hand-typed from SMF 1.0, S6 at 41942816c sha256 9fad50fa...6ff6c and H10 section 2 cited, product code never read or used; how to add a case) and an empty `cases.txt` with its column header comment

## Phase 2: Foundational (test-first inputs, no code)

- [X] T002 [P] Write hand-typed hex listings for AC01 in `C/hex/ac01_format1_three_tracks.hex`, `ac01_truncated_chunk.hex`, `ac01_oversize_chunk.hex` (declared length 0xFFFFFFF0), each event commented with its delta and absolute tick
- [X] T003 [P] Write hex listings for AC02 in `C/hex/ac02_vel0_off.hex`, `ac02_missing_off.hex`, `ac02_unmatched_off.hex`
- [X] T004 [P] Write hex listings for AC05 in `C/hex/ac05_vlq_too_long.hex`, `ac05_vlq_past_chunk.hex`, `ac05_running_after_meta.hex`, `ac05_data_high_bit.hex`
- [X] T005 [P] Write hex listings for H10 T1-T8 in `C/hex/t1.hex` .. `t8.hex` (T7 holds notes at onsets 959, 960, 1919, 1920)
- [X] T006 [P] Write hex listings for S6 in `C/hex/g09.hex`, `g10a.hex`, `g10b.hex`, `g10c.hex`, `g14_plain.hex`, `g14_running.hex` (G14 T1 bytes verbatim from S6; B0/B8 conductor per the Clarifications encoding)
- [X] T007 [P] Write track-identity listings `C/hex/tid_missing_name.hex` and `tid_duplicate_name.hex`
- [X] T008 Write hand-computed expected outputs in `C/expected/*.txt` for every case (check lines with offsets counted from the hex listings, the AC01 dump, tuples JSON per contracts/oracle-smf-cli.md; the nine `corrupt_*` check lines with their current reasons and counted offsets), and fill `C/cases.txt`; T1 and T2 share one expected file `expected/t1_t2.tuples.txt` (byte identity); T7 uses mode `region` with region [960, 1920)
- [X] T009 Write planted wrong expectations in `C/planted/*.txt` (one field changed each: AC01 chunk length, AC02 duration, AC05 offset, T4 LIFO tuple, G09 onset unscaled, G10a false flag, G10b rounded onset, G14 LIFO tuple, tid missing flag) and list them in `C/cases.txt`
- [X] T010 Commit inputs (WIP) before any code change

## Phase 3: User Story 2 - Refusal offsets (P1)

Goal: every refusal carries offset, track and status; pinned texts unchanged. Independent test: `--check` on the AC05,
AC01 negative and corrupt files equals `expected/`.

- [X] T011 [US2] Add `offset`, `track`, `status` to `SmfError` (constructor defaults -1, `what()` unchanged) in `tests/oracles/fileformat/smf.h`
- [X] T012 [US2] Pass offset/track/status at every throw in `parseSmf`, `parseTrack`, `readVlq` per the Clarifications offset rule in `tests/oracles/fileformat/smf.cpp`
- [X] T013 [US2] Add `--check FILE.mid` (ok line with chunk lengths, or `refused: <reason> at offset N (track T, status S)`) in `tests/oracles/fileformat/smf_main.cpp`

## Phase 4: User Story 1 - Contract fixtures (P1)

Goal: hand fixtures read to the hand expectations. Independent test: `oracle.smf_contract` fixture and pairing cases.

- [X] T014 [US1] Add `--hex2mid IN OUT` (comments `#`, separators whitespace and `|`, refuse odd digits or non-hex naming the line) in `tests/oracles/fileformat/smf_main.cpp`
- [X] T015 [US1] Generate `C/mid/*.mid` from `C/hex/*.hex` with `--hex2mid` once and write `C/manifest.sha256` (mid files plus the nine `planted/corrupt_*.mid` with the S6 sha256 values; refuse if any S6 value differs)
- [X] T016 [US1] Implement `pairNotes` reporting mode (FIFO per channel and key, vel-0 note-on is an off, `unmatched_off`, `unclosed_note` ends at EOT) in new `tests/oracles/fileformat/tuples.h` and `tuples.cpp`; `noteSpans` unchanged
- [X] T017 [US1] Write the CTest driver `tests/oracles/fileformat/SmfContract.cmake` (per case: hex2mid sha equals manifest and committed mid; run mode; exact compare with CR stripped; planted files must differ, print first differing line; final summary line)
- [X] T018 [US1] Register `oracle.smf_contract` and add `tuples.cpp` to `mg_oracle_smf` in `tests/oracles/CMakeLists.txt` (TIMEOUT 300; judged by exit code, no pass pattern, per governance.r6_test_honesty)

## Phase 5: User Story 3 - Note tuples (P1)

Goal: S-1 tuples with flags. Independent test: `--tuples` on T1-T8, G09, G10a-c, G14, tid cases equals `expected/`.

- [X] T019 [US3] Implement `readTuples` (track id = first FF 03 text, index recorded, program first or `none`, exact t*480/division on onset and off, `ppq_not_integral` drops the note, `track_id_ambiguous` over note-bearing tracks, tempo/meter maps scaled apart) and `inRegion(onset, start, end)` half-open in `tests/oracles/fileformat/tuples.cpp`
- [X] T020 [US3] Implement canonical JSON writer (fixed key order; tuples sorted by index, onset, pitch, duration, velocity; flags by name, track, tick, key; `"ppq": 480`; string escaping) and `--tuples`, `--region` modes in `tests/oracles/fileformat/tuples.cpp` and `smf_main.cpp`

## Phase 6: Mutation run (US2, AC05)

- [X] T021 [US2] Add `--mutate FILE SEED COUNT` (32-bit LCG, single-byte XOR with non-zero mask, read or refuse, offset inside file) in `tests/oracles/fileformat/smf_main.cpp`; the driver runs it with seed 1037 and count 64 on every `C/mid/*.mid`

## Phase 7: Polish

- [X] T022 Build `mg_oracle_smf` through the build token (agent-ninja-release, -j 8, below normal)
- [X] T023 Run through the test token: `oracle.smf_contract`, `governance.r6_oracle_smf_parity` (23/23), `governance.oracle_independence`, `^(governance|docs)\.` (known four failures ignored), `-j 4 --timeout 900`
- [X] T024 Record results in `specs/1037-mg-1037-smf-oracle-contract-byte-fixtures/quickstart.md` notes and commit

## Dependencies

T001 → T002..T007 (parallel) → T008 → T009 → T010 → US2 (T011-T013) → US1 (T014-T018) → US3 (T019-T020) → T021 →
T022 → T023 → T024. US1's driver needs `--check` (US2); US3 reuses the pairing of US1.

## Parallel examples

T002, T003, T004, T005, T006, T007 touch different hex files and run together.

## Implementation strategy

MVP: US2 + US1 (offsets and fixture contract, AC01/AC02/AC05); then US3 (tuples for MG-1102). Each phase ends with a
WIP commit.
