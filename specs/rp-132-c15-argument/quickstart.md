# Quickstart: validate RP-132 (C15 node)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `test -f argument-nodes/C15.md` and the six field labels (Final wording, Warrant, Qualifiers, Counterargument,
   Experiments, Edges) each appear once.
2. Word count of the six field bodies (labels, Open items and Check excluded) <= 250, hard limit 275.
3. Every work cited as support appears with `counted=True` for C15 in `claim-evidence-matrix.csv`; merged links appear
   only in Open items as pending re-review.
4. `specs/rp-132-c15-argument/trace.md` has one row per factual statement with a source (matrix, counterargument,
   experiment); 0 untraced rows.
5. `grep -niE "better music|higher quality|sounds better" argument-nodes/C15.md` returns nothing.
6. X6 numbers in the node match `experiments.md` (24/24, 24/24, 19/24).
7. `git status --short` shows `argument-nodes/C15.md` new and `argument-map.md` unchanged.
