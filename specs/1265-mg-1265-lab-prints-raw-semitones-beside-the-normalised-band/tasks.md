# Tasks: Lab prints raw semitones beside the normalised band (MG-1265)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md)

## Phase 1: Setup

- [X] T001 Group note: the report change is regenerated into docs/lab/cycles/ once with MG-1261/1262/1272

## Phase 2: Foundational

- [X] T002 Add `std::string units; double rawScale = 0;` to `LabTarget` and `std::vector<std::optional<double>> rawValues;` to `LabCandidate` in include/midigenesis/generators/discovery_lab.h
- [X] T003 When the cycle runs (`runLabCycle`, src/generators/discovery_lab.cpp) fill units/rawScale from the metric registry: units containing "semitone" and a formula containing `min(1, raw / N)`; no match leaves rawScale 0 (no raw print)

## Phase 3: User Story 1 - raw semitones in the report (P1)

**Independent test**: `catalog.lab_raw_semitones` replays c04 and finds collatz_melody -002 printed as `0.3000 (18 semitones)` and band `0.2000 .. 0.6000 (12 .. 36 semitones)`.

- [X] T004 [US1] In `runLabCycle` store `MetricValue.raw` per target in `rawValues` (nullopt when the metric is unknown)
- [X] T005 [US1] JSON: targets with a scale gain `"units"`, `"rawLow"`, `"rawHigh"` (low*N, high*N); candidates gain `"raw"` (array aligned with targets, null for no value) only when the cycle has a semitone target, in `labReportJson`
- [X] T006 [US1] Markdown: band cell `L .. H (rl .. rh semitones)` and candidate cells `v (r semitones)`, raw numbers with `%g` (six significant digits, no trailing zeros), in `labReportMarkdown`; ranking still uses normalised values (FR-005)
- [X] T007 [US1] `lab_tool raw-semitones ROOT` in tests/tools/lab_tool.cpp: replay c04, require the band text, the -002 pairing (normalised 0.3, raw 18), raw = normalised*N for every unclamped value, no raw for non-semitone targets (c02 harmony.chord_tone_ratio); a copy with raw values cleared must be refused; exit 0/1 with the failed expectation named
- [X] T008 [US1] Register CTest `catalog.lab_raw_semitones` in tests/catalog/CMakeLists.txt

## Phase 4: Polish

- [X] T009 Regenerate committed cycles (group step); run `catalog.lab_raw_semitones`, `catalog.discovery_lab`; record results in specs/1265-.../evidence.md

## Dependencies

T002 -> T003 -> T004 -> T005/T006 -> T007 -> T008 -> T009.

## Implementation strategy

Single story; MVP is the whole feature.
