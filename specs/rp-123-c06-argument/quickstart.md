# Quickstart: validate RP-123 (C06 node)

Run from `C:/GIT/MidiGenesis` after Phase B.

1. File exists: `docs/lab/paper/argument-nodes/C06.md`.
2. Fields: `grep -c "^- \*\*\(Claim (final)\|Warrant\|Qualifiers\|Strongest counterargument\|Experiments\|Edges\):\*\*" docs/lab/paper/argument-nodes/C06.md` → 6.
3. Words: `python -I -c "print(len(open('docs/lab/paper/argument-nodes/C06.md',encoding='utf-8').read().split()))"` → <= 275.
4. Trace audit: for each sentence, find its work in `lit/C06.json` (links or contrary), its entry in
   `counterarguments.md` §C06, or its X result in `experiments.md`; 0 untraced.
5. `grep -i -E "better music|improv(es|ed) (the )?aesthetic|sounds better" docs/lab/paper/argument-nodes/C06.md` → no hits.
6. `git diff --stat docs/lab/paper/argument-map.md` → empty (not edited).
