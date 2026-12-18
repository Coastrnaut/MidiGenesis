# Quickstart: MG-3585

```text
ctest -C Release -R "^evidence\.mg3585_record" --output-on-failure
```

## Evidence

2026-12-18, Windows Release, slot-7 (branch feat/mg-3585-evidence-build-record from 25c2cb062):

- evidence.mg3585_record passed (0.23 s): source 2966226db is an ancestor of HEAD; the MG-769 record's LF sha256 is
  43dd397e... as named; the fixture manifest (b9cc8ccd...) and sealed hash file (647199e7...) digests at 2966226db match.
- evidence.mg3585_record_planted passed (0.47 s): 4 of 4 planted faults refused, each naming its field.
- evidence.r7_build_record passed (unchanged live check).
- Product guards (`agent-ninja-product`): 2394/2394.
- Neither record, the waiver nor mg_evidence changed (`git diff 25c2cb062 -- docs/lab tools` is empty).
