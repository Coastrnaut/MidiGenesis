# Quickstart: validate RP-123 (C06 node)

Run from `C:/GIT/MidiGenesis` after Phase B.

1. File exists: `docs/lab/paper/argument-nodes/C06.md`.
2. Fields: `grep -c "^- \*\*\(Claim (final)\|Warrant\|Qualifiers\|Strongest counterargument\|Experiments\|Edges\):\*\*" docs/lab/paper/argument-nodes/C06.md` → 6.
3. Words (RP-002 rule, updated 2026-12-03; was a whole-file `split()` count): whitespace tokens of the six field lines,
   bold labels included; heading, bullet markers, Check line and notes outside the fields excluded (the lead's
   node_words.py gives the same count for C06):
   `python -I -c "import re;t=open('docs/lab/paper/argument-nodes/C06.md',encoding='utf-8').read();b=re.findall(r'^- (\*\*(?:Claim \(final\)|Warrant|Qualifiers|Strongest counterargument|Experiments|Edges):\*\*.*(?:\n  .*)*)',t,re.M);print(len(b),len(' '.join(b).split()))"`
   → `6 <= 275` (275 on 2026-12-03).
4. Trace audit: for each sentence, find its work in `lit/C06.json` (links or contrary), its entry in
   `counterarguments.md` §C06, or its X result in `experiments.md`; 0 untraced.
5. `grep -i -E "better music|improv(es|ed) (the )?aesthetic|sounds better" docs/lab/paper/argument-nodes/C06.md` → no hits.
6. `git diff --stat docs/lab/paper/argument-map.md` → empty (not edited).
