# Implementation Plan: A lane can be locked by its name or id

**Branch**: `feat/mg-4479-4635-lock-ref-write-order` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4479-mg-4479-lane-lock-reachable/spec.md`

## Summary

`studio lock add|remove --kind track --track REF` reads REF as a number by its leading digits, so `2nd Guitar` locks the
track with id 2 (src/cli/studio/studio_edit.cpp:382-400 at 4fd72c77b9). Stage 1 takes MG-4870's id reader, which refuses
anything but a whole id in `--track`, `--tracks` and `--notes`, and adds the user-path test that shows it through the real
program. Stage 2 resolves a `--track` that is not a whole id with the lane rules (findLane) and sets the lock with the lane
lock (setLaneLock, MG-3583), keeping the "already locked" refusal and the unlock override. Nothing else changes.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang on Linux, Clang on macOS)

**Primary Dependencies**: mg_core lane rules (`include/midigenesis/core/lanes.h`); MG-4870's whole-number reader
(`include/midigenesis/core/option_number.h`, `readWhole`) and its `idList(option, text)` in studio_edit.cpp

**Storage**: the song workspace; one `lock_change` version per successful lock, none on a refusal (unchanged)

**Testing**: CTest. A CMake script test through `midigenesis_ws` (the real studio program); the existing in-process
`r6_studio_edit` cases stay as they are; plants as patches under `MidiGenesis-tmp/spec-handover/`

**Target Platform**: Windows x64 of record; Linux and macOS build the same code

**Project Type**: CLI (studio command family `mg.studio.cli/1`)

**Performance Goals**: none beyond today's (one scan of the tracks)

**Constraints**: mg_core stays Qt-free (lanes.cpp is already in mg_core and does not change); offline; no new reader of
numbers (the lead: "use its function and don't write a second one")

**Scale/Scope**: one source file (studio_edit.cpp), its option schema, one new test script and its CMake lines

## Constitution Check

- I Native toolchains: no new tool or language. Pass.
- II Local-first, Qt-free core: lanes.cpp is unchanged; the change is in the CLI layer. Pass.
- III Modular engines: reuses the lane rules and MG-4870's reader; no second copy. Pass.
- IV MIDI correctness: no MIDI change; a lock changes only the lock flag. Pass.
- V Proportionate verification: one user-path test through the real program, two plants red then green. Pass.
- VI Honest claims: the answer names the track that was locked; a refusal says nothing was written. Pass.
- VII Provenance and privacy: no provider, no outbound content. Pass.
- Studio 2.0 human control: locks stay transactional (one version or none), stale-revision checks unchanged. Pass.

Re-check after design: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/4479-mg-4479-lane-lock-reachable/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/lock-track-ref.md
├── checklists/requirements.md
└── tasks.md              (from /speckit-tasks)
```

### Source Code (repository root)

```text
src/cli/studio/studio_edit.cpp          editLock (kind track): whole-id first, else findLane; setLaneLock; schema maxLength 256
tests/cli/studio/edit/lock_by_name.cmake  new: the user-path test through midigenesis_ws (US1, US2)
tests/cli/CMakeLists.txt                 registers cli.studio_lock_by_name_mg4479 (stage 1 and stage 2 cases)
docs/cli/ (generated command lists)      renewed in the last commit (the --track description and limit)
```

**Structure Decision**: the change stays in the studio CLI command; the lane rules already hold the name and id rules.

## Design

1. **Order of reading `--track`** (contract point 1): the text goes first to MG-4870's `idList("--track", text)`. A whole id
   is used as today (FR-007, byte-identical). In stage 1 every other text returns the reader's refusal (FR-002). In stage 2
   a text the reader refuses is passed to `findLane`; its `lane.ambiguous` or `lane.unknown` sentence becomes the
   `studio.validation.lock` message with "; nothing was written" (FR-003).
2. **Lock by reference**: for a found lane, the "already locked/unlocked" check is made on the track first (FR-005); then
   `setLaneLock(c, "id:<n>" or the name, add)` sets it, so every lock by reference has one path (FR-004). A track whose id is
   unusable (0 or shared) is reached by name only, as the lane rules say.
3. **Answer**: `laneLabel` for a lock by reference (FR-008). For a whole id the answer stays `track <id> '<name>'` (FR-007).
4. **Limit**: the option schema's `maxLength` for `track` goes from 32 to 256 (FR-006); `--tracks` and `--notes` keep theirs.
5. **Unlock**: `studio lock remove` keeps its `--allow-lock-override` check before editLock runs; nothing new is needed.
6. **MG-4418**: a ledger note "setLaneLock is wired by MG-4479" is the lead's to write (this agent does not write the
   ledger); it is named in the report.

## Testing

`cli.studio_lock_by_name_mg4479` (tests/cli/studio/edit/lock_by_name.cmake, through `midigenesis_ws`):
- stage 1 cases (US1): `2nd Guitar` refused, exit 5, no new version (snapshot revision unchanged), no lock in `lock list`;
  `--tracks 1,2x` and `--notes 5,-1` refused; `--track 2` answer compared byte for byte with the answer at the base revision.
- stage 2 cases (US2): `2nd Guitar` locks id 3 only, and a later `studio edit apply` that moves a note of track 3 exits 7
  naming it; two `Horn` tracks (31, 32) refused with both ids; `id:32` locks 32 only; `808` read as an id; lock twice refused;
  unlock by name without the override refused.

Plants (patches under `C:/GIT/MidiGenesis-tmp/spec-handover/`, logs under `spec-handover/mg-4479/`):
- `mg-4479-plant-01-leading-number`: restores today's `std::stoull` reader → the `2nd Guitar` case locks Bass and fails.
- `mg-4479-plant-02-first-match`: takes the first track with the name instead of refusing a shared one → the `Horn` case fails.

Targeted tests after the final merge: the feature test, the `r6_studio_edit` and parity cases of tests/cli/studio, and
`ctest --preset agent-ninja-product` (the change touches tests/ and CMake files).

## Complexity Tracking

None.
