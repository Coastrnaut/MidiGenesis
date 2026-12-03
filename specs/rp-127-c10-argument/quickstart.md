# Quickstart: validate RP-127 (C10 node)

From `C:/GIT/MidiGenesis/docs/lab/paper`:

1. `python -I -c "import re;s=open('argument-nodes/C10.md',encoding='utf-8').read();b=s.split('**Sources')[0];print([f in b for f in ['**Final wording','**Warrant','**Qualifiers','**Counterargument','**Experiments','**Edges']],len(re.findall(r'\S+',b.split('## C10',1)[1])))"`
   should print six True values and a word count of 275 or fewer.
2. Compare each cited work in the node with `claim-evidence-matrix.csv`. Each must be counted, or marked provisional.
3. Each X statement must match `experiments.md` (Setup: no network and no provider; logged command count) and
   `preregistration.json` (RQ10 arm deferred).
4. `git status --short docs/lab/paper/argument-map.md` should show no change from this feature.
