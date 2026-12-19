# Feature Specification: A failed AI run shows its cause class and whether a repair was tried

**Feature Branch**: `feat/w1-g004-evidence` (ledger id MG-1515)

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: "MG-1515 AC-2: A failed AI run shows its cause class and whether a repair was tried. Test
backlog.cap_0171.ac02_failed_run_cause_class [fail: The report shows a generic error.]"

## Background

Each AI song of a factory batch has a song record (MG-3659): every send, its result (ok, refused, failed, timeout or
uncertain, with a failure code), every repair and the song's state. The batch runner's status table already names a
class per cell (MG-3668), but a musician looking at one song's record sees only the state `failed` or `held` and must read
the raw event log to learn why, and whether anyone tried to repair the song.

## Clarifications

### Session 2026-12-18

Autonomous defaults (reversible decisions, nobody was asked).

- Q: What is a "failed AI run"? → A: A song whose state is not replied or delivered; replied songs are listed with class
  `none` so the counts cover the batch.
- Q: Which class list? → A: A fixed list that reuses the batch runner's class names (MG-3668) and adds the song-record
  cases (interrupted, held, not_sent, record_broken); an unmatched code is `other` and keeps its code.
- Q: Where does the class come from when codes vary by provider? → A: From the result's outcome first, then from words in
  the failure code (spend, credit, billing, usage limit; rate, overload; malformed, empty, parse).
- Q: What is "a repair was tried"? → A: Any `repair` event or any send with attempt `repair-N` in the record.
- Q: Is the report written anywhere? → A: No; it is printed (table or JSON), read-only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See why each AI run failed (Priority: P1)

A musician runs the run report on the song folders of a batch. Each song that did not end with a reply shows a cause
class from a fixed list, the failure code and message behind it, and whether a repair was tried (how many, and the
outcome of the last one).

**Why this priority**: it is the whole feature.

**Independent Test**: CTest `backlog.cap_0171.ac02_failed_run_cause_class`.

**Acceptance Scenarios**:

1. **Given** planted songs whose last results are a model refusal, a spend refusal, a rate limit, a timeout, a malformed
   reply and an unknown failure code, **When** the report runs, **Then** each shows its own class (`refused_by_model`,
   `spend`, `rate_limit`, `timeout`, `malformed`, `other`) and its failure code; none shows a bare "error".
2. **Given** a song whose first reply failed and that was then repaired with a repair send that also failed, **When** the
   report runs, **Then** it shows `repair_tried: yes`, 1 repair, last repair outcome `failed`, and the class of the last
   failure.
3. **Given** a failed song with no repair, **When** the report runs, **Then** it shows `repair_tried: no` and 0 repairs.
4. **Given** a song with a send and no result, **When** the report runs, **Then** its class is `interrupted` (it may
   have reached the provider), not a failure code.

### Edge Cases

- A replied or delivered song: listed with class `none` (not failed) and its repair count.
- A song held after a reply (a check refused it): class `held` with the recorded reasons.
- A song never sent: class `not_sent`.
- An unreadable or broken record: class `record_broken` with the record problem; never a generic error.
- `--failed-only` lists only songs whose class is not `none`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence run-report (--song DIR ... | --songs PARENT) [--failed-only]` MUST read factory song records
  read-only and give one row per song: folder name, state, cause class, failure code, failure message (when recorded),
  repair_tried, repairs, last_repair_outcome.
- **FR-002**: The cause class MUST come from this fixed list: `none`, `refused_by_model`, `spend`, `rate_limit`,
  `timeout`, `malformed`, `uncertain`, `interrupted`, `held`, `not_sent`, `record_broken`, `other`. Precedence, first
  match wins: record unreadable or with problems → record_broken; state `replied` or `delivered` → none; state `held` →
  held; state `planned` → not_sent; a send with no result after it → interrupted; else from the last result (words in
  the code matched without regard to case): outcome `timeout` → timeout; `uncertain` → uncertain; `refused` → spend when the code names spend, credit,
  billing or a usage limit, rate_limit when it names a rate limit or overload, else refused_by_model; `failed` →
  malformed when the code names a malformed, empty or unparsable reply, else other.
- **FR-003**: A repair MUST be counted for every `repair` event and every send whose attempt is `repair-N`;
  last_repair_outcome is the outcome of the result after the last repair send (`ok`, a failure outcome, `none` when no
  result followed) or `recorded` for a repair event that was not a send.
- **FR-004**: The table MUST print class and repair columns; `--json` returns `mg.evidence.run_report/1` in the envelope
  with `counts` per class.
- **FR-005**: No network, provider contact or write.

### Key Entities

- **Run row**: song, state, class, code, message, repair_tried, repairs, last_repair_outcome.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The six planted failure kinds give six different classes (6 of 6), each with its failure code.
- **SC-002**: The repaired and unrepaired songs are told apart (repair_tried yes and no) in 2 of 2.

## Assumptions

- The class names match the batch runner's classes (MG-3668) where they overlap, so both reports read alike.
- The failure message is shown only when the record holds one; the record never holds a secret (MG-3659).
