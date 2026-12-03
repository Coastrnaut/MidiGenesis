# Quickstart: validate RP-119 (C02 node)

From `C:/GIT/MidiGenesis/docs/lab/paper`:

1. `python -I -c "import re;s=open('argument-nodes/C02.md',encoding='utf-8').read();b=s.split('**Sources')[0];print([f in b for f in ['**Final wording','**Warrant','**Qualifiers','**Counterargument','**Experiments','**Edges']],len(re.findall(r'\S+',b.split('## C02',1)[1])))"`
   should print six True values and a word count of 275 or fewer.
2. Compare each cited work in the node with `claim-evidence-matrix.csv`. Each must be counted, or marked provisional.
3. Each X number in the node must match `experiments.md`.
4. `git status --short docs/lab/paper/argument-map.md` should show no change from this feature.

## Results (2026-12-03)

- docs/lab/paper/argument-nodes/C02.md written: 6 fields, 275 words; X numbers match experiments.md (X6 24/24 and 19/24; X1 60/60; X2 24/24 vs 6/24).
- Edge conflict with the C01 node flagged for the lead. Status: implemented, awaiting the lead's adversarial check.
