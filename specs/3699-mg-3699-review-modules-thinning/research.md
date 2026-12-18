# Research: MG-3699 design decisions

## D1. Answers as ordered JSON text
- Decision: as MG-3696, each op answers {"text"} written in the old insertion order; the wrapper uses json.loads.
- Rationale: mg::Json objects are sorted maps; text keeps the order the old dicts had.
- Alternatives: sorted answers (would change the key order of reports that are dumped unsorted).

## D2. Copied input objects are reattached in Python
- Decision: where the old helper copied an input object into its answer (compare's `scores`, lead_selection's
  `policy`), the op omits it and the wrapper puts the caller's own object back. compare's metric_delta is reordered by
  the wrapper to follow the caller's metric maps.
- Rationale: the server parses requests into sorted maps and cannot see the caller's key order.
- Alternatives: moving mutation_cost, decision and groups too. They are mostly such copies, so they stay in Python.

## D3. Constants stay in Python
- Decision: MUTATION_CAP, METHOD, COUNT and DYNAMICS are passed with each call; expanded_cost's limit, within_limit and
  method are added by the wrapper.
- Rationale: one source for each constant; other kept code reads them.

## D4. check_patch keeps its in-place update
- Decision: the op returns the patch_check block and the refusal status it would set for an eligible row; the wrapper
  assigns patch_check, then changes the status only when the row's status is "eligible".
- Rationale: the same assignment order and the same KeyError point as the old code.

## D5. Error kinds
- Decision: the shared answer translation adds ZeroDivisionError to ValueError, TypeError and KeyError. The modules'
  `_serve` helper maps the names to the built-in exceptions.
- Rationale: grid_diagnostics divides by a metre-derived step.

## D6. name_overlap without std::regex
- Decision: the pattern `chart\.write\.overlap.*?pitch (\d+) at absolute tick (\d+)` is matched by hand: for each
  occurrence of the prefix, scan forward on the same line for the first place where the tail matches.
- Rationale: identical leftmost, lazy semantics with no regex engine differences (ECMAScript `.` also excludes \r).

## D7. Shared header
- Decision: py_values.h holds the moved utilities as inline functions in `mgevidence::pysem` (mgevidence::py is pyvalue.h's).
- Rationale: one copy; MG-3696's fixture guards the move.

## D8. Python-only paths
- See spec "Kept in Python". bounds stays because Python 3.12's float sum is compensated (Neumaier) and the bound
  checks use math.isclose; reproducing both is possible but not needed for this slice.
