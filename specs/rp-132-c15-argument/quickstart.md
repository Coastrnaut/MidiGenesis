# Quickstart: validate RP-132 (C15 node)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `test -f argument-nodes/C15.md`; fields and words by the RP-002 rule (six field lines, bold labels included; heading, bullet markers, Check line
   and notes outside the fields excluded; the lead's node_words.py gives the same count):
   `python -I -c "import re;t=open('argument-nodes/C15.md',encoding='utf-8').read();b=re.findall(r'^- (\*\*(?:Claim \(final\)|Warrant|Qualifiers|Strongest counterargument|Experiments|Edges):\*\*.*(?:\n  .*)*)',t,re.M);print(len(b),len(' '.join(b).split()))"`
   → `6 <= 275` (275 on 2026-12-03). Dated note 2026-12-03 (convergence T044): replaces steps 1-2 (labels 'Final wording' and 'Counterargument'; a prose count); the node uses `Claim (final)` and `Strongest counterargument`. Steps 3-7 keep their numbers.
2. (merged into step 1)
3. Every work cited as support appears with `counted=True` for C15 in `claim-evidence-matrix.csv`; merged links appear
   only in Open items as pending re-review.
4. `specs/rp-132-c15-argument/trace.md` has one row per factual statement with a source (matrix, counterargument,
   experiment); 0 untraced rows.
5. `grep -niE "better music|higher quality|sounds better" argument-nodes/C15.md` returns nothing.
6. X6 numbers in the node match `experiments.md` (24/24, 24/24, 19/24).
7. `git status --short` shows `argument-nodes/C15.md` new and `argument-map.md` unchanged.
