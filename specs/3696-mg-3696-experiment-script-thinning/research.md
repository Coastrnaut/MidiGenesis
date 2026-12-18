# Research: MG-3696 slice 1

## D1 Transport
- **Decision**: add `rows.*` ops to `mg_evidence review-serve`.
- **Rationale**: one process per Python process already exists for hashing and canonical JSON (MG-3618). The runner calls
  these helpers many times per run, and a process start per call would eat the time budget. A new tool would need its
  own discovery.
- **Alternatives**:
  - a `midigenesis experiment rows` subcommand: a process start per call;
  - ctypes into a DLL: a new binding style with no precedent in the repository.

## D2 Key order
- **Decision**: the server writes each answer as JSON text in the old insertion order, and the wrapper parses it with
  json.loads.
- **Rationale**: mg::Json objects are sorted maps. experiment.py prints its result with `json.dumps` unsorted, so stdout
  bytes depend on insertion order. Files are written canonically (sorted), so their order does not matter.
- **Alternatives**: reorder in Python per helper, which puts logic back into the wrapper.

## D3 Python semantics
- **Decision**: implement and test these utilities:
  - `truthy`: null, false, 0, 0.0, "", [] and {} are false;
  - `pyEqual`: numbers compare by value across int, float and bool (True == 1), and objects and arrays compare deeply;
  - `isTrue`: identity with JSON true;
  - number arithmetic: int op int gives int, otherwise double;
  - `pyStr` for `str(g.get("id"))`: None, True and False, integer digits, float repr, the string itself, and "<object>"
    otherwise, which never matches the id pattern.
- **Rationale**: the old code relies on all of these (`terms` equality, `is True`, sums of bools).

## D4 Errors
- **Decision**: the old exception comes back as an answer: {"raises": "ValueError", "message": ...} for a failed
  `require`, {"raises": "KeyError", "key": K} for a missing subscript, and {"raises": "TypeError", "message": ...}
  for a str concatenation or arithmetic on a non-number. The experiment.py wrapper `_rows` raises it. Checks run in
  the old evaluation order, so the first error is the same one the old code would raise.
- **Why not a new protocol error kind**: review_evidence.py would change, and accept.rule_hashes writes its sha256
  into every result.json, so a planted run would no longer be byte-identical.
- **Scope**: TypeError paths (unhashable or incomparable values) are not reproduced. Planted and real inputs never reach
  them, and they are listed as a limit.

## D5 Order-carrying inputs
- **Decision**: `conditions` sends `when` as a list of [dependency, predicate] pairs and only the rows it reads. `routes`
  returns the indices of the caller's choices in sorted order, so callers keep their own objects. `link_records` returns
  the reasons and the pass flag, and the wrapper puts back the caller's two record objects. The old function returned
  those same objects, so this matches.

## D6 Equivalence fixture
- **Decision**: `rows_equiv_test.py --record OLD_DIR` imports the base revision's experiment.py from a folder and writes
  each case's answer. Sets become sorted lists, tuples become lists, and an exception becomes
  {"raises": TYPE, "message": str(e)}. The file is rows_equiv.expected.json, with the base revision named. The normal
  mode runs the same cases on the current module and compares the texts.
