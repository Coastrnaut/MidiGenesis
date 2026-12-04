# Quickstart: validate RP-136 (C19 node)

From `C:/GIT/MidiGenesis/docs/lab/paper`:

1. `cat argument-nodes/C19.md`: heading, six bold-labelled fields (Claim (final), Warrant, Qualifiers, Strongest
   counterargument with Response, Experiments, Edges) and a Check line.
2. Fields and words by the RP-002 rule (six field lines, bold labels included; heading, bullet markers, Check line
   and notes outside the fields excluded; the lead's node_words.py gives the same count):
   `python -I -c "import re;t=open('argument-nodes/C19.md',encoding='utf-8').read();b=re.findall(r'^- (\*\*(?:Claim \(final\)|Warrant|Qualifiers|Strongest counterargument|Experiments|Edges):\*\*.*(?:\n  .*)*)',t,re.M);print(len(b),len(' '.join(b).split()))"`
   → `6 <= 275` (275 on 2026-12-03). Dated note 2026-12-03 (convergence T046): replaces the whole-file count (281: the old one-liner also counted the six bullet markers).
3. Every sentence of the node appears in `../../../specs/rp-136-c19-argument/trace.md` with a source; sources marked
   counted exist in `claim-evidence-matrix.csv` with `counted` True.
4. The Experiments field contains "RQ19" (deferred) and no claim that a screen was evaluated.
5. `git diff --stat -- argument-map.md` is empty.

## Results (2026-12-03)

- Step 1: `argument-nodes/C19.md` has the heading, six bold-labelled fields in parent order and the Check line.
- Step 2: the six fields total 275 words (limit 275).
- Step 3: 24 statements traced in `trace.md`; 0 untraced; 1 provisional link (Flexer 2014) used beside the counted
  Velardo et al., never as sole support.
- Step 4: Experiments names RQ19 as deferred and claims no screen was evaluated.
- Step 5: `argument-map.md` unchanged.
- Strongest counterargument: false assurance (counterarguments.md C19), conceded; residual answered.
- Edges: C09 (audit trail of in-workspace changes only) and C13 confirmed; C20 and C18 "related to (proposed)".
- Evidence: R1 counted 2 + merged pending 2; R2 counted 3 + merged pending 1 (plus 2 contrary); R3 counted 3 + merged
  pending 2; R4 counted 3 + merged pending 3. R1 has no direct support. Implemented, awaiting the lead's adversarial
  check.
