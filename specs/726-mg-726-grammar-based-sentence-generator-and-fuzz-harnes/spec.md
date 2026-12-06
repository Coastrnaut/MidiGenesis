# Feature Specification: Grammar-based sentence generator and fuzz harness

**Feature Branch**: `feat/mg-674-755-checks-and-bench`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-726 (R6-167), preamble S1. Grammar-based sentence generator and fuzz harness. Why: theme T28 (MGL language robustness and formal semantics); informs paper reasons C01-R2, C05-R3, C20-R3 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: the parser and validator are exercised on every production of the published grammar, valid and invalid by construction, with labelled expectations (C01-R2, C05-R3). Basis: Hanford 1970, doi:10.1147/sj.94.0242; Purdom 1972, doi:10.1007/BF01932308; Godefroid, Kiezun & Levin 2008, doi:10.1145/1375581.1375607; Aschermann et al. 2019, doi:10.14722/ndss.2019.23412. Acceptance scenarios: Production coverage 100% at k >= 50 in the default run; a planted parser bug (an injected exception on a rare production in a test build) is found; same seed gives byte-identical case lists and reports; per-case time and input size are recorded for the scaling fit. Failure that must be detectable: A production is never generated, or the planted bug is missed."

**Ledger scope**: Seeded derivation generator over the R6-166 (MG-724) production table with production and alternative coverage (every production and every alternative at least k times), depth and size control and plausible terminals; an invalid-by-construction mode with 10 grammar-level mutation classes labelled with the expected diagnostic code and span; every case runs through lex, parse, semantic, lint, format and compile under the MG-166 bounds; diagnostic stability by rerun and by whitespace and comment perturbation. Acceptance: `ctest --preset windows-msvc-release -R "^(core\.r6_mgl_grammar_fuzz|core\.r6_mgl_grammar_fuzz_coverage|core\.r6_mgl_grammar_fuzz_planted)"` passes. Predecessors MG-724, MG-651, MG-652 (all pass).

## Clarifications

### Session 2026-12-05

- Q: How does this relate to MG-166? → A: Complementary: MG-166 mutates bytes; this derives sentences and makes grammar-level mutations with expected codes. Both run in E49 (FR-005 reuses the MG-166 check).
- Q: How is expansion guided? → A: Production and alternative coverage counters steer expansion toward unvisited alternatives; uniform expansion is the E49 ablation (FR-002).
- Q: What is the time budget per case? → A: 2 s for all stages on the reference build, recorded per case; the MG-166 10 s cap stays the hard limit (FR-005, Edge Cases).
- Q: What note budget does the compile stage use? → A: The MG-166 CompileLimits default (20,000 notes); refusals are counted, not failures (Edge Cases).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD (FR-009).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every production of the published grammar is exercised (Priority: P1)

An experiment runner (E49) runs the grammar fuzzer with a seed and gets cases derived from the published MGL grammar: every production and every alternative of every production is generated at least k times (k = 50 by default), each case runs through every stage, and the run reports coverage and any bounded-failure finding.

**Why this priority**: C01-R2 and C05-R3 claim the language is robust on its whole published grammar; a production never generated is an untested claim.

**Independent Test**: `core.r6_mgl_grammar_fuzz_coverage`.

**Acceptance Scenarios**:

1. **Given** the default run (seed 20261203, k = 50), **When** it finishes, **Then** every production and every alternative has a count of at least 50 and the report states coverage 100% for both.
2. **Given** a grammar with a production the generator cannot reach (negative case, a test copy of the table with an orphan production), **When** coverage is computed, **Then** the report names that production as uncovered and coverage is below 100%.
3. **Given** the valid-by-construction cases, **When** they run, **Then** none has a lex or parse error (a parse error on a derived sentence is reported as a grammar-parser disagreement finding) and every case is free of bounded-failure findings (exception, timeout, unbounded or unsanitized diagnostics, format round trip).

---

### User Story 2 - Invalid-by-construction cases carry labelled expectations (Priority: P1)

The fuzzer also makes cases that are wrong on purpose, one grammar-level mutation each, in 10 classes: token deletion, wrong keyword in slot, swapped items, unclosed block, duplicate singleton, out-of-range number, undeclared reference, bad duration, bad chord, excess nesting. Each case is labelled with the expected diagnostic code (or code family) and span (line range); the run checks that the diagnostics meet the label.

**Why this priority**: C05-R3 claims useful diagnostics; an expectation per mutation makes that checkable.

**Independent Test**: `core.r6_mgl_grammar_fuzz`.

**Acceptance Scenarios**:

1. **Given** the default run, **When** each mutation class runs, **Then** each class has at least k cases and every case reports a diagnostic with the expected code (prefix) on the expected line range; a miss is an `expectation` finding.
2. **Given** a valid derived case, **When** it is rerun, and **When** its whitespace or comments are perturbed (extra spaces, a blank line, a comment line), **Then** the diagnostic codes are the same and their locators relative to the sentence are the same (stability).
3. **Given** the same seed twice, **When** the case list and report are written, **Then** both are byte-identical (timings are kept apart, see FR-008).
4. **Given** each case, **When** it runs, **Then** its input size in bytes and its time over all stages are recorded for the scaling fit.

---

### User Story 3 - A planted parser bug is found (Priority: P1)

A test build plants a parser fault: an injected exception raised in the parse stage on a rare production alternative. The fuzzer must find it: an `exception` finding in stage `parse` whose case derivation contains that alternative.

**Why this priority**: a fuzzer that misses a known bug proves nothing (detectable failure in the ledger).

**Independent Test**: `core.r6_mgl_grammar_fuzz_planted`.

**Acceptance Scenarios**:

1. **Given** a fault hook that throws inside the guarded parse stage for every case using the rarest alternative (the alternative with the smallest count in the same run without the hook; ties by table order), **When** the default run executes, **Then** the report has at least one `exception` finding in `parse` naming a case that derives that alternative, and the run itself completes (no exception escapes).
2. **Given** no hook, **When** the same run executes, **Then** there is no exception finding (the planted finding comes from the plant only).

### Edge Cases

- Recursion (harmony repeat groups, phrase items) is bounded by a depth limit: past the limit only the shortest alternative is taken; derived sentences stay below a size limit (default 4 KiB).
- A derived case whose compile would exceed the MG-166 note budget (20,000 notes) is refused by the compiler: counted as refused, not a failure.
- Semantic and lint diagnostics on valid-by-construction cases (for example an engine parameter out of range) are recorded and counted, not failures: "valid by construction" means grammatical (no lex or parse error).
- A case over the per-case time budget (2 s on the reference build) is recorded as slow in the report; only the MG-166 hard cap (10 s) is a `timeout` finding.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The generator MUST derive sentences from the published MGL production table (MG-724) by expanding right-hand sides (concatenation, alternation, option, repetition, grouping), each derivation substituted into its production's context, seeded and deterministic.
- **FR-002**: Coverage guidance MUST count every production and every alternative branch and steer each choice to the least-visited alternative (ties by the seeded generator); the run continues until every count is at least k (default 50) or a case cap is reached; uniform choice is available as the ablation mode. An alternative is each branch of an alternation anywhere in a right-hand side, named `<production>#<n>` in pre-order; options and repetitions are not alternatives.
- **FR-003**: Depth and size control MUST bound every derivation (default depth 6, size 4 KiB); terminals MUST be plausible: names from a declared pool reused by references, pitches and chords from the key, durations of power-of-two denominators, numbers within each slot's documented range.
- **FR-004**: The invalid mode MUST provide the 10 mutation classes named in US2, each case labelled with its class, the expected code or code prefix and the expected line range, and MUST report an `expectation` finding when no diagnostic matches the label. Expected codes: token deletion, wrong keyword, swapped items and unclosed block `mgl.parse.*`; duplicate singleton `mgl.parse.duplicate_statement` or `mgl.parse.duplicate_item`; out-of-range number `mgl.sem.range` (host `number`); undeclared reference `mgl.sem.unknown_reference`; bad duration `mgl.parse.bad_duration`; bad chord `mgl.parse.bad_chord`; excess nesting `mgl.parse.too_deep`; each also listed in the host production's published codes. The span is the line range from the mutated sentence's line to the next line.
- **FR-005**: Every case MUST run through lex, parse, semantic validation, lint, format and compile with the MG-166 bounds (no exception escapes, per-case time recorded with a 2 s soft budget and the 10 s hard cap, at most 101 diagnostics per stage, sanitized diagnostics, format round trip), reusing the MG-166 bounded-failure check.
- **FR-006**: Diagnostic stability MUST be checked on valid cases by rerunning and by whitespace and comment perturbation: diagnostic codes and line offsets relative to the sentence MUST not change; a change is a `stability` finding.
- **FR-007**: A test-only fault hook MUST let a test plant an exception in the guarded parse stage for chosen alternatives; the default run has no hook.
- **FR-008**: The report MUST be deterministic JSON (`midigenesis.mgl.grammar_fuzz.v1`): seed, k, mode, counts per production, alternative and mutation class, coverage, findings and per-case records (index, production, mode, class, input bytes, sha256 of the text, expected label, codes seen); per-case times are kept in a separate timings list so the deterministic report is byte-identical for the same seed.
- **FR-009**: The run is offline, Qt-free and single-threaded; the report holds generated text hashes, codes and counts only (no absolute paths); a sample report is committed as `tests/r6/mgl/fuzz/report-sample.json`.

### Key Entities

- **Derivation case**: production, mode (valid | invalid), mutation class, text, alternatives used, expected label.
- **Coverage table**: counts per production and per alternative (production name plus branch index).
- **Finding**: kind (exception | timeout | unbounded | unsanitized | roundtrip | expectation | stability | disagreement), stage, case index, detail.
- **Fuzz report**: deterministic summary plus a separate timing list.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the default run, production coverage and alternative coverage are 100% at k >= 50.
- **SC-002**: The planted fault is found (at least 1 exception finding on the planted alternative); without the plant there are 0 exception findings.
- **SC-003**: Two runs with the same seed give byte-identical case lists and reports.
- **SC-004**: Every case records input bytes and time; every mutation class has at least k cases, each meeting its label.
- **SC-005**: The three named tests pass, each well under the suite's default timeout.

## Assumptions

- The published grammar is the MG-724 table (`grammarProductions()`), the same one exported to docs/mgl/grammar/.
- MG-166 (`checkInput`) is the bounded-failure oracle; this feature adds derivation, labels and stability, not new stage checks.
- "Valid by construction" means grammatical; semantic and lint diagnostics on valid cases are recorded, not failures.
- Evidence: the three test logs under `.autonomy/evidence/MG-726/`; offline, 0 USD.
