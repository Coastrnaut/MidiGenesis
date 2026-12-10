# Tasks: Path, link, device-name and Unicode tests (MG-1093)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/path-tests.md, quickstart.md
**Tests**: the feature is tests; each story's cases are its own verification.

## Phase 1: Setup

- [ ] T001 Add `paths/rel_paths.cpp` to `reliability_check`, link `mg_mcp`, register the six cases
  `core.r8_reliability_paths_<case>` (contain, links, root, device_names, unicode, unicode_cut) and set
  `SKIP_RETURN_CODE 3` on every reliability case (MG-1092's `process_tree` included) in `tests/reliability/CMakeLists.txt`
- [ ] T002 Declare the six entry points in `tests/reliability/rel_support.h` and dispatch them in
  `tests/reliability/reliability_check.cpp`

## Phase 2: Foundational

- [ ] T003 Write shared helpers in `tests/reliability/paths/rel_paths.cpp`: `tryLink(target, link, dir?)` (returns the
  error text or empty; never changes privileges), `isValidUtf8`, `escapeAscii(name)` for finding lines, and a
  case-insensitivity probe of the temp folder's file system

## Phase 3: US1 Containment and links (P1)

**Independent test**: core.r8_reliability_paths_contain, core.r8_reliability_paths_links.

- [ ] T004 [US1] Implement `paths_contain` with >= 20 rows (path, folder, rule Exact | Insensitive, expected per
  platform, windowsOnly) over real folders in TEMP, in `tests/reliability/paths/rel_paths.cpp`
- [ ] T005 [US1] Implement `paths_links` (outside, inside, chain, dangling; `SKIPPED: <reason>` and exit 3 when a link
  cannot be created) in `tests/reliability/paths/rel_paths.cpp`

## Phase 4: US2 Allowed root (P1)

**Independent test**: core.r8_reliability_paths_root.

- [ ] T006 [US2] Implement `paths_root`: `<tmp>/root/song.mgl`, `<tmp>/above.mgl`, `<tmp>/outside/far.mgl`, links
  `root/linkdir` and `root/linkfile.mgl`; listing == {"song.mgl"}; `<tmp>/root/../root` lists the same; a relative
  root, a UNC root `\\nohost.invalid\share` (Windows), the drive root of TEMP and a missing root are each refused
  `mcp.workspace.bad_root`; link rows skipped without privilege (exit 3 after the other checks) in
  `tests/reliability/paths/rel_paths.cpp`

## Phase 5: US3 Device names (P2)

**Independent test**: core.r8_reliability_paths_device_names.

- [ ] T007 [US3] Implement `paths_device_names`: table of documented rows (CON, PRN, AUX, NUL, COM1-9, LPT1-9, any
  case, bare and with extension; import also components ending in dot or space) checked strictly, undocumented rows
  (CONIN$, CONOUT$, COM/LPT superscript 1-3, COM0, LPT0, trailing space before extension) printed as
  `FINDING <rule> <name> <outcome>`, disagreements printed as `FINDING shared_rule ...`, in
  `tests/reliability/paths/rel_paths.cpp`

## Phase 6: US4 Unicode (P2)

**Independent test**: core.r8_reliability_paths_unicode, core.r8_reliability_paths_unicode_cut.

- [ ] T008 [US4] Implement `paths_unicode` (>= 8 names; shared writer + bounded reader for each; project save/load for
  two; MCP listing of the `.mgl` copies under `<tmp>/uroot`; folder listing reports the stored names) in
  `tests/reliability/paths/rel_paths.cpp`
- [ ] T009 [US4] Implement `paths_unicode_cut` (2-, 3-, 4-byte and mixed long names through `safeFileName`; fail on a
  result over 100 bytes; `FINDING unicode_cut <name> cut@<n>` for invalid UTF-8) in `tests/reliability/paths/rel_paths.cpp`

## Phase 7: Polish and evidence

- [ ] T010 Update `tests/reliability/fault-map.tsv` (F40-17 covered with the six tests; F40-18 junctions gap with reason)
  and add R8F40-AC04 to the required ids in `tests/reliability/rel_fault_map.cpp`
- [ ] T011 Reconfigure and build `agent-ninja-release` (target `mg_core_tests`) through the build token
- [ ] T012 Run `^(core\.r8_reliability_paths_|governance\.r8_fault_map)` through the test token; record results in
  `specs/1093-mg-1093-path-symlink-device-name-unicode/evidence/targeted-tests.md`
- [ ] T013 Record every FINDING line with the shared-name-rule request to F08 in
  `specs/1093-mg-1093-path-symlink-device-name-unicode/evidence/findings.md`

## Dependencies

Setup -> Foundational -> US1..US4 (independent; all in one source file, so done in order) -> Polish.

## Parallel opportunities

T010 (map) can be written alongside the stories; the stories share one file, so they are sequential.

## Implementation strategy

MVP: US1 + US2 (R8F40-AC04's traversal and allowed-root clauses). Then US3 and US4.
