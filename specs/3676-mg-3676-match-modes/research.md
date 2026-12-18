# Research: MG-3676

## R1 Where today's matching lives
- Decision: two matchers exist. Event pairing: C++ `midi::pairEvents` (note_events.cpp; `midigenesis events pair`,
  mg.edit.trace/1 chart-write/replace pairing, must_sound `silentNew`) and its Python mirror
  `review_evidence.pair_events` (silent_new, coverage.py `replaced`, chart_review counts, decision 171/181 counts).
  Hook matching: `review_evidence.hook_survival` (Music's hooksurv.py method: top line, first note within PPQ/8).
- Rationale: version 1 of each mode is defined as this code, so naming it changes nothing.
- Alternatives: a new unified matcher replacing both now (rejected: the ledger asks for a side-by-side list before any
  replacement).

## R2 Ambiguity groups
- Decision: after pairing, leftover notes per track are grouped by onset, joining onsets within the mode's tolerance
  (identity 0, edit-2tick 2) as connected runs over the sorted onsets of both sides; groups with notes on both sides are
  listed; `ambiguous` when a side has more than one note.
- Rationale: a re-pitched three-note chord leaves 3+3 notes at one onset that today's rules do not decide; listing them
  makes the tie visible without inventing pairs.
- Alternatives: assignment by minimal pitch distance (rejected: invents pairs and would change verdicts).

## R3 Hook mode
- Decision: port hook_survival to C++ line by line (map status checks, `lead_top_line` with drum channel 10 left out,
  window = PPQ // 8 from the header's division, bisect for the first top-line tick at or after t - tol and at most
  t + tol, exact / transposed / lost, first five lost lines with Python's list repr, survival = (exact + transposed) /
  occurrences printed as Python floats, label "lead/hook replaced" when survival is 0).
- Rationale: the acceptance asks the named legacy mode to reproduce 0/97 byte for byte; the frozen surv8 rows are
  produced by Music's hooksurv.py with the same method.
- Local check: the 8 steps (057-s005 ... 169-s004) with their maps under MidiGenesis-tmp/funk/music-work/hookmaps
  (index.tsv sha256 723135700c2ebd15785cdbcad925606e5eacf71a365f44c990454a47096b2fff); the product's rows are printed
  in surv8's tab format and compared byte for byte, locally only.

## R4 Comparison numbers
- Decision: per step and mode: pairs, unresolved per side, ambiguous notes (both sides), changed_gross (unresolved on
  both sides plus pairs that are not exact or changed velocity or length; coverage's gross count), and, with a key map,
  silent_new, unknown_new and unresolved_new from `silentNew` run with that matcher. Old = edit-2tick v1, new =
  identity v1. Changed fields are listed by name; the summary counts compared, changed and failed steps.
- Rationale: these are the verdict inputs that depend on the event matcher.
- Steps file: TSV with a header row `step final parent original keymap` (original and keymap may be empty); paths
  absolute or relative to the file.

## R5 Review-script names
- Decision: review_evidence gets `MATCH_EDIT` and `MATCH_HOOK` constants; accept.py's guard_sections and hook section,
  coverage.py's receipt and chart_review's rows add `matcher`. The rule functions (silent_new, pair_events,
  hook_survival) are untouched, so their rule hashes stay; accept.py's 128-142 hash changes only if accept() itself is
  edited (the hook section is built in accept()), which is reported with the drop.
