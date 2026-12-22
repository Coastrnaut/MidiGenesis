# Feature Specification: MG-2363 evaluation tools: one-region exemption and per-route honesty checks

**Feature**: `2363-mg-2363-extends-mg-192-evaluation-tools` · **Created**: 2026-12-22 · **Status**: Draft
**Input**: ledger MG-2363 (rule-8 addition to the passed MG-192, source R8-090): AC-1 (residual) "Section findings exist;
precise one-region exemption remains." AC-2 (residual) "Unknown-value and aesthetic assertions are real. Whole group
bundles six routes; verify each independently." Tests backlog.r8_090.ac01, backlog.r8_090.ac02.

## Clarifications

### Session 2026-12-22

Autonomous run: answers are documented reversible defaults (recommended options), not owner approvals.

- Q: How is the exemption written in a diagnosis request, and how is it reported? → A: An optional `exempt` object with either `from_bar` and `to_bar` (1-based, inclusive) or `section` (a label as in score.sections); the result then holds `exempted` {from_bar, to_bar, section ("" for bars), count}.
- Q: Are part (whole-track) findings ever exempted? → A: Only when the region covers every bar of the song; a part slice spans the whole song, so it is otherwise only overlapping and stays.
- Q: Does flagged_total still count exempted findings? → A: Yes; flagged_total counts every flagged slice and exempted.count says how many of them were left out of the list.
- Q: Which song makes the unknown-value checks real? → A: A sparse planted song (one short melodic track, no chords) on which the library itself reports unknown metrics; each route's check asserts that at least one unknown entry is present before checking it carries no number.
- Q: How does a failing route check identify its route? → A: Each check prints one line `route <tool>: unknown-value <ok|FAIL>, aesthetic <ok|FAIL>`, and the case fails if any line has FAIL.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Leave one deliberate region out of a diagnosis (Priority: P1)

As a composer who wrote a passage that breaks the usual pattern on purpose (a sparse break, a dissonant bridge), I want
to ask for the located findings of a metric with that one region exempted, so the deliberate passage does not crowd out
the findings I need, while the result still tells me how many findings were left out and why.

**Why this priority**: MG-192 gives bar, part and phrase findings; the residual is a precise exemption of one region.

**Independent Test**: diagnose a planted song whose one deviating bar range is exempted: its findings disappear from the
list and are counted as exempted; a finding that only overlaps the region stays; without the exemption the result is
unchanged.

**Acceptance Scenarios**:

1. **Given** a song with flagged slices inside bars 5-6 and elsewhere, **When** the diagnosis is asked with bars 5-6
   exempted, **Then** no listed finding lies wholly inside bars 5-6, the result states the exempted region and the number
   of findings left out, and every other finding is listed as before.
2. **Given** a flagged slice that starts inside the region and ends after it, **When** the region is exempted, **Then**
   that finding stays in the list.
3. **Given** a section label instead of bars, **When** it is exempted, **Then** the section's bars are the region.
4. **Given** no exemption, **When** the diagnosis runs, **Then** the result is byte-identical to MG-192's.
5. **Given** an exemption naming an unknown section, both a section and bars, or bars out of order, **When** asked,
   **Then** the request is refused with a typed error naming the field and no figures.
6. **Given** a song with sections, **When** phrase findings are asked, **Then** findings come back for the section
   phrases (the existing section findings, kept as a regression check).

### User Story 2 - Each evaluation route proves its own honesty (Priority: P1)

As a reviewer of the evaluation tools, I want each of the six evaluation routes (hard gate, metric vector, diagnosis,
comparison, uncertainty, brief adherence) checked on its own for two promises: an unknown metric never carries a number,
and the result makes no aesthetic claim, so that a regression in one route is caught even when the other five are fine.

**Why this priority**: MG-192 checked the group in one sweep; the residual is one real check per route.

**Independent Test**: on a sparse song where some metrics are unknown, each route has its own check; a fault planted in
one route fails that route's check only.

**Acceptance Scenarios**:

1. **Given** a sparse song with unknown metrics, **When** each measuring route runs (metric vector, diagnosis,
   comparison, uncertainty), **Then** every entry marked unknown carries no value, and at least one unknown entry is
   present in that route's result (the check is not empty).
2. **Given** the same song, **When** the hard gate and brief adherence run, **Then** they carry no metric value for an
   unknown metric (they report none) and no aesthetic claim.
3. **Given** any of the six routes, **When** its result and its tool description are read, **Then** no banned quality
   word appears (good, better, best, pleasing, beautiful, excellent, high quality) and each measuring route states
   aesthetic_judgement false with the fixed statement.
4. **Given** a planted fault in one route (a number for an unknown metric, or the assessment removed), **When** the checks
   run, **Then** that route's check fails and the report names that route.

### Edge Cases

- A part (whole-track) finding is exempted only when the region covers every bar.
- An exempted region that holds no flagged slice gives an exempted count of 0 and the full list.
- The exemption applies to listed findings only; the global value, typical values and slice count are unchanged.
- The flagged total keeps counting every flagged slice; the exempted count is reported beside it.
- The max_flagged limit applies after the exemption.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: evaluate.diagnose accepts an optional `exempt` of one region: either 1-based inclusive bars
  (from_bar..to_bar) or one section label, not both.
- **FR-002**: A flagged slice whose bars lie wholly inside the region (its start_bar and end_bar as printed in the result
  both within from_bar..to_bar) is left out of the listed findings; a slice only overlapping the region stays.
- **FR-003**: With an exemption the result holds `exempted` {from_bar, to_bar, section, count}; flagged_total still counts
  every flagged slice; without one, the result is byte-identical to MG-192's.
- **FR-004**: An unknown section, both forms at once, bars below 1 or from_bar > to_bar are refused with a typed error
  (mcp.evaluate.exempt) and no figures.
- **FR-005**: One independent check per route covers the six evaluation routes on a sparse song with library-reported
  unknown metrics. Unknown-value promise: in every route no object marked `unknown: true` holds `value`; in addition, per
  route shape, metrics and diagnose give no `value` for a metric the library reports unknown, compare gives no `a`/`b`/
  `delta` for a side that is unknown, uncertainty gives no step `value` where the sweep is unknown and counts the
  library's unknown metrics in `confidence.unknown`; gate and adherence carry no metric figures, so only the general rule
  applies to them. Aesthetic promise: no banned word in the result and the tool description, and for the five measuring
  routes `assessment` = {aesthetic_judgement: false, the fixed statement}. Each check prints
  `route <tool>: unknown-value <ok|FAIL>, aesthetic <ok|FAIL>`.
- **FR-006**: No metric, CHART input, metric registry row or provider call changes; offline; 0 USD; Qt-free core.

### Key Entities

- **Exempted region**: first bar, last bar, optional section label, exempted count.
- **Route check**: route name, unknown-value verdict, aesthetic verdict.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: backlog.r8_090.ac01 and ac02 pass; the MG-192 evaluation tests still pass.
- **SC-002**: Planted faults caught: the exemption ignored (ac01 fails); a number for an unknown metric in one measuring
  route, and the assessment removed from one route (ac02 fails naming that route).
- **SC-003**: The tool catalogue changes only by the new optional diagnose argument and its result fields.

## Assumptions

- "Six routes" are the six evaluation tools that read a score: evaluate.gate, evaluate.metrics, evaluate.diagnose,
  evaluate.compare, evaluate.uncertainty and evaluate.adherence (metrics.styles lists styles and reads no score).
- The hard gate is a validity check, not a measurement, so it carries no assessment block; its aesthetic check is the
  banned-word scan and the absence of any aesthetic field.
