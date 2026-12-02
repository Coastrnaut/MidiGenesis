# Contract: MG-604 guide check

`python -I scripts/round3_guides_check.py --feature MG-604 [--root DIR] [--ctest EXE --build-dir DIR [--config C] | --tests-file FILE]`

- Guide: `docs/guides/quickstart.md`; sections: menus, keys, tests, trace, shots, links, flow, obsolete.
- Output: one `<CLASS> <file>:<line> <detail>` per defect, then `round3 guide MG-604: OK (...)` or `... N defects (...)`.
- CTest: `docs.round4_guide_mg604`, pass regex `round3 guide MG-604: OK`.
- `flow`: exactly the eleven steps of the data model, in order, each once; `FLOW` defect otherwise.
- `obsolete`: bold paths matching an obsolete entry; `OBSOLETE` defect with the reason.
- MG-573 entry unchanged (same file, its own sections).
