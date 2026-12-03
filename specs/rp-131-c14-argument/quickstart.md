# Quickstart: validate the C14 node

From `C:/GIT/MidiGenesis` (after Phase B):
1. Fields and words by the RP-002 rule (six field lines, bold labels included; heading, bullet markers, Check line
   and notes outside the fields excluded; the lead's node_words.py gives the same count):
   `python -I -c "import re;t=open('docs/lab/paper/argument-nodes/C14.md',encoding='utf-8').read();b=re.findall(r'^- (\*\*(?:Claim \(final\)|Warrant|Qualifiers|Strongest counterargument|Experiments|Edges):\*\*.*(?:\n  .*)*)',t,re.M);print(len(b),len(' '.join(b).split()))"`
   → `6 <= 275` (275 on 2026-12-03). Dated note 2026-12-03 (convergence T051): replaces the whole-file count (291; and the old 'Final wording.'-style labels).
2. `grep -c "8 of 10" docs/lab/paper/argument-nodes/C14.md` >= 1, and the node contains "0.68", "0.70" and "0.22".
3. For each author named in the node, check it is a counted C14 row in `claim-evidence-matrix.csv` or a revision-3
   entry in `lit/C14.json` followed by "(unreviewed)".
4. `git status --short docs/lab/paper/argument-map.md docs/lab/paper/counterarguments.md` shows no change from this
   feature.
