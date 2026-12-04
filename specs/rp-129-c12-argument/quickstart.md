# Quickstart: validate RP-129 (C12 node)

Run from `C:/GIT/MidiGenesis` after Phase B.

1. File exists: `docs/lab/paper/argument-nodes/C12.md`.
2. Fields: `grep -c "^- \*\*\(Claim (final)\|Warrant\|Qualifiers\|Strongest counterargument\|Experiments\|Edges\):\*\*" docs/lab/paper/argument-nodes/C12.md` → 6.
3. Words by the RP-002 rule (six field lines, bold labels included; heading, bullet markers and Check line excluded;
   dated note 2026-12-03, RP-129 T053: replaces the whole-file `split()` count, 291):
   `python -I -c "import re;t=open('docs/lab/paper/argument-nodes/C12.md',encoding='utf-8').read();b=re.findall(r'^- (\*\*(?:Claim \(final\)|Warrant|Qualifiers|Strongest counterargument|Experiments|Edges):\*\*.*(?:\n  .*)*)',t,re.M);print(len(b),len(' '.join(b).split()))"`
   → `6 <= 275` (271 on 2026-12-03).
4. Trace audit in `specs/rp-129-c12-argument/trace.md`: every sentence mapped to a `lit/C12.json` link or contrary
   item, `counterarguments.md` §C12 or an `experiments.md` section; 0 untraced.
5. `grep -i -E "better music|improv(es|ed) predictab|measured predictab.*gain" docs/lab/paper/argument-nodes/C12.md`
   → only the negated "not measured" phrase.
6. `git diff --stat docs/lab/paper/argument-map.md` → empty.
