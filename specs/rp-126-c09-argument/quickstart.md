# Quickstart: validate RP-126 (C09 node)

Run from `C:/GIT/MidiGenesis` after Phase B.

1. File exists: `docs/lab/paper/argument-nodes/C09.md`.
2. Fields: `grep -c "^- \*\*\(Claim (final)\|Warrant\|Qualifiers\|Strongest counterargument\|Experiments\|Edges\):\*\*" docs/lab/paper/argument-nodes/C09.md` → 6.
3. Words by the RP-002 rule (six field lines, bold labels included; heading, bullet markers and Check excluded; dated
   note 2026-12-03, convergence: replaces the whole-file `split()` count, 297):
   `python -I -c "import re;t=open('docs/lab/paper/argument-nodes/C09.md',encoding='utf-8').read();b=re.findall(r'^- (\*\*(?:Claim \(final\)|Warrant|Qualifiers|Strongest counterargument|Experiments|Edges):\*\*.*(?:\n  .*)*)',t,re.M);print(len(b),len(' '.join(b).split()))"` → `6 <= 275` (274).
4. Trace audit: each sentence maps to `lit/C09.json` (links or contrary), `counterarguments.md` §C09 or `experiments.md`; 0 untraced.
5. `grep -i -E "guarantee|always recover|fully reproducib" docs/lab/paper/argument-nodes/C09.md` → no affirmative hits.
6. `git diff --stat docs/lab/paper/argument-map.md` → empty.
