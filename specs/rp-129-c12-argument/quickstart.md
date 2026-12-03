# Quickstart: validate RP-129 (C12 node)

Run from `C:/GIT/MidiGenesis` after Phase B.

1. File exists: `docs/lab/paper/argument-nodes/C12.md`.
2. Fields: `grep -c "^- \*\*\(Claim (final)\|Warrant\|Qualifiers\|Strongest counterargument\|Experiments\|Edges\):\*\*" docs/lab/paper/argument-nodes/C12.md` → 6.
3. Words: `python -I -c "print(len(open('docs/lab/paper/argument-nodes/C12.md',encoding='utf-8').read().split()))"` → <= 275.
4. Trace audit in `specs/rp-129-c12-argument/trace.md`: every sentence mapped to a `lit/C12.json` link or contrary
   item, `counterarguments.md` §C12 or an `experiments.md` section; 0 untraced.
5. `grep -i -E "better music|improv(es|ed) predictab|measured predictab.*gain" docs/lab/paper/argument-nodes/C12.md`
   → only the negated "not measured" phrase.
6. `git diff --stat docs/lab/paper/argument-map.md` → empty.
