# Quickstart: validate RP-130 (node C13)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `docs/lab/paper/argument-nodes/C13.md` exists and contains the six bold field labels of
   [contracts/node-c13.md](contracts/node-c13.md).
2. Fields and words by the RP-002 rule (six field lines, bold labels included; heading, bullet markers, Check line
   and notes outside the fields excluded; the lead's node_words.py gives the same count):
   `python -I -c "import re;t=open('argument-nodes/C13.md',encoding='utf-8').read();b=re.findall(r'^- (\*\*(?:Claim \(final\)|Warrant|Qualifiers|Strongest counterargument|Experiments|Edges):\*\*.*(?:\n  .*)*)',t,re.M);print(len(b),len(' '.join(b).split()))"`
   → `6 <= 275` (275 on 2026-12-03). Dated note 2026-12-03 (convergence T042): replaces the whole-file count (300).
3. Every work cited in the node appears in `claim-evidence-matrix.csv` with claim C13 and `counted` True, or is marked
   "pending re-review" in a qualifier only.
4. `specs/rp-130-c13-argument/trace.md` has a row for every node statement and a row per edge (kept or dropped).
5. The node names the Jazz Transformer / Sequence Tutor counterargument with a concession and states X6 and X7 results
   with their limits; it claims no better music.
6. `git status --short` shows no change to `argument-map.md`, `lit/*.json` or the manuscript.
7. From repo root: `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes.
