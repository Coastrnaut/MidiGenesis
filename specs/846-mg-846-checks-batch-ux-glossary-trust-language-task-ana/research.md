# Research: MG-846 checks batch

- Decision: hand-written scanners for patterns with look-behind or multi-line semantics; `std::regex` only for short
  claim patterns. Rationale: ECMAScript regex lacks look-behind and MSVC's std::regex recurses deeply on long inputs.
  Alternatives: a third-party regex library (rejected: download/dependency, owner rule).
- Decision: fold the harnesses as planted cases on temporary copies inside each `--self-test`. Rationale: framework
  convention (MG-836); no planted defect is committed. Alternatives: committed fixture files per case (rejected: copies
  of large documents would drift).
- Decision: task-success keeps its committed fixture folder and the `--selftest DIR` mode, since the CTest passes it.
- Decision: parity driver is a throwaway under `out/` reusing the Python harness mutations so old and new run on the
  identical planted trees. Alternatives: re-implement plants twice (rejected: risk of unequal plants).
