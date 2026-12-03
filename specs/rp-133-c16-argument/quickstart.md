# Quickstart: validate RP-133 (C16 node)

Run from `C:/GIT/MidiGenesis` with `SPECIFY_FEATURE_DIRECTORY=specs/rp-133-c16-argument SPECIFY_FEATURE_NO_PERSIST=1`.

1. Preconditions: RP-098..RP-101 report "implemented, awaiting re-review"; the lead has said "proceed".
2. Fields: `docs/lab/paper/argument-nodes/C16.md` has the six bold field labels in order, plus Open items and Check.
3. Words: count the six field bodies (headings excluded); <= 250, never > 275.
4. Trace: every row of the trace table in `research.md` names a matrix row, the C16 register entry or an X result;
   0 untraced statements.
5. Support: every cited work for support appears with `counted=True` for C16 in `claim-evidence-matrix.csv`.
6. Experiments: X3 density and energy results match `experiments.md`; X1 cited only for the counterargument.
7. Edges: each has relation and justification; the C01 provisional edge has a status.
8. Scope: `git status --short` shows the node file and this directory only (plus other agents' work);
   `argument-map.md` unchanged.
