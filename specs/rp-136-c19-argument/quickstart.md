# Quickstart: validate RP-136 (C19 node)

From `C:/GIT/MidiGenesis/docs/lab/paper`:

1. `cat argument-nodes/C19.md`: heading, six bold-labelled fields (Claim (final), Warrant, Qualifiers, Strongest
   counterargument with Response, Experiments, Edges) and a Check line.
2. Word count of the six fields (heading and Check line excluded) is at most 275:
   `python -I -c "import re;t=open('argument-nodes/C19.md',encoding='utf-8').read().splitlines();b=[l for l in t if not l.startswith('###') and 'Check:' not in l];print(len(re.findall(r'\S+',' '.join(b))))"`.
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
