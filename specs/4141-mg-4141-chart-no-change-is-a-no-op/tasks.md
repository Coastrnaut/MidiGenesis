# Tasks: a chart edit that changes no note is a no-op in the writer (MG-4141)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/edit-noop.md, quickstart.md
**Tests**: requested (each case on the user's way, each with its planted fault). Build and test runs wait for the
combined build of written branches.

## Phase 1: Setup

- [X] T001 Register `cli.chart_noop_receipt` in tests/cli/CMakeLists.txt (EXE, FIXTURE funk-002, DIR, PASS "chart_noop_receipt: OK") and `mcp.chart_noop` in tests/mcp/CMakeLists.txt (MCP=midigenesis_mcp, FIXTURE, WORK, PASS "chart_noop: OK")

## Phase 2: Foundational (core)

- [X] T002 Move `registerOverlaps` from src/cli/main.cpp into src/mgl/chart_writer.cpp unchanged in behaviour and declare it in include/midigenesis/mgl/chart_writer.h
- [X] T003 Add `bool keepParent = false` to `OrderRetry` in src/mgl/chart_writer.cpp and copy it in both order retries
- [X] T004 In `writeChartImpl` (src/mgl/chart_writer.cpp): after the locked-notes check compute `unchanged` (keepParent, revision, sorted parent rows == wanted); when unchanged skip the TAKE line and use the parent's text as `text`; add `unchanged: true` to the result
- [X] T005 Split `morphChart` into `morphChartImpl(request, keepParent)` whose inner write passes the flag; `morphChart` calls it with false (src/mgl/chart_writer.cpp)
- [X] T006 Add `writeChartEdit` and `morphChartEdit` (keepParent true, then `register_overlaps` only when non-empty and not unchanged) in src/mgl/chart_writer.cpp and include/midigenesis/mgl/chart_writer.h

## Phase 3: User Story 1 - the receipt names the written bytes (P1)

**Independent test**: chart-write with a protection record and --transpose 0; receipt hashes equal the written file and its export.

- [X] T007 [US1] Write tests/cli/chart_noop_receipt.cmake part 1: build a protection record for funk-002 BASS section 3: the body {"lane":"BASS","parent_sha256":P,"section":3,"spans":[{"end":15360,"start":0}]} written compact with keys in name order (the writer's dump), sha256 = file(SHA256) of that body (protectionHash, src/mgl/chart_writer.cpp:907-911), then the record with sha256 added, run chart-write --transpose 0 with it, assert unchanged, receipt.source_sha256 == file(SHA256 W) == parent and receipt.midi_sha256 == SHA-256 of midi-export W (planted: today's candidate hashes)
- [X] T008 [US1] cmdChartWrite in src/cli/main.cpp calls `chart::writeChartEdit` / `chart::morphChartEdit`; the MG-3752 parent-copy block goes; the note is printed from `register_overlaps` with today's wording

## Phase 4: User Story 2 - no false refusals (P1)

- [X] T009 [US2] tests/cli/chart_noop_receipt.cmake part 2: funk-002 padded with comment lines to exactly 262144 - 64 bytes (the rewritten TAKE line of BASS section 3 adds about 1 kB, so the candidate passes the limit), chart-extract BASS 3 and chart-write --transpose 0 exits 0 with the padded parent's bytes (planted: chart.write.size)
- [X] T010 [US2] tests/cli/chart_noop_receipt.cmake part 3: a small chart whose two BASS patterns overlap on one pitch; its unchanged extraction writes with exit 0 and the parent's bytes; an edit that makes the first note reach into the second is refused with chart.write.overlap

## Phase 5: User Story 3 - MCP parity (P1)

- [X] T011 [US3] Write tests/mcp/chart_noop.cmake: midigenesis_mcp over stdio; chart.write with transpose 0 returns the parent's source, source_sha256 and unchanged (planted: candidate); chart.write of BASS section 2 transpose 12 returns register_overlaps (planted: absent); chart.morph with changes equal to the current values returns the parent's source (planted: candidate)
- [X] T012 [US3] src/mcp/tools/mgl_tools.cpp: chart.write and chart.morph handlers call `chart::writeChartEdit` / `chart::morphChartEdit`; schemas untouched

## Phase 6: User Story 4 - chart-morph and drum lanes (P2)

- [X] T013 [P] [US4] tests/cli/write_noop_overlap.cmake: chart-morph --policy {"transpose":0} preview, approve, write: parent's bytes, approval hash = parent, no note; chart-morph BASS section 2 transpose 12 prints the register note; on that written chart a velocity-only chart-morph of BASS section 2 prints no note and has no register_overlaps (US4.3)
- [X] T014 [P] [US4] tests/cli/chart_noop_receipt.cmake part 4: KICK section 3 unchanged extraction keeps the parent's bytes with empty stderr; a KICK velocity edit writes with no overlap note (US4.4)

## Phase 7: Polish

- [X] T015 (2026-12-30, from the log: gate MG-1807 run 20261230T071838Z at 28eb1d3d34, test-product.log: the seven tests of the quickstart regex Passed, cli.cli_faults_bytes among them) Combined build, then the quickstart regex and `cli.cli_faults_bytes` (deferred: no builds or test runs now)
- [x] T016 (2026-12-30: written, tables and second look in converge.md; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g30-b.md, sha256 5bda72c47a, read at 56cf0e2216; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) Converge table in converge.md (FR, SC, AC with code line and assertion)

## Dependencies

T002-T006 before T008 and T012. Tests T007, T009-T011, T013-T014 can be written first. T015 after all.

## Implementation strategy

US1 and US3 (core plus both front ends) are the MVP; US2 and US4 add coverage.
