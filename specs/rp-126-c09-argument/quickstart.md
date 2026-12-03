# Quickstart: validate RP-126 (C09 node)

Run from `C:/GIT/MidiGenesis` after Phase B.

1. File exists: `docs/lab/paper/argument-nodes/C09.md`.
2. Fields: `grep -c "^- \*\*\(Claim (final)\|Warrant\|Qualifiers\|Strongest counterargument\|Experiments\|Edges\):\*\*" docs/lab/paper/argument-nodes/C09.md` → 6.
3. Words: `python -I -c "print(len(open('docs/lab/paper/argument-nodes/C09.md',encoding='utf-8').read().split()))"` → <= 275.
4. Trace audit: each sentence maps to `lit/C09.json` (links or contrary), `counterarguments.md` §C09 or `experiments.md`; 0 untraced.
5. `grep -i -E "guarantee|always recover|fully reproducib" docs/lab/paper/argument-nodes/C09.md` → no affirmative hits.
6. `git diff --stat docs/lab/paper/argument-map.md` → empty.
