# Quickstart: validate the C14 node

From `C:/GIT/MidiGenesis` (after Phase B):
1. `python -I -c "t=open('docs/lab/paper/argument-nodes/C14.md',encoding='utf-8').read();print(len(t.split()));print([f for f in ['Final wording.','Warrant.','Qualifiers.','Counterargument.','Experiments.','Edges.'] if f not in t])"`
   → word count <= 275 and an empty missing-field list.
2. `grep -c "8 of 10" docs/lab/paper/argument-nodes/C14.md` >= 1, and the node contains "0.68", "0.70" and "0.22".
3. For each author named in the node, check it is a counted C14 row in `claim-evidence-matrix.csv` or a revision-3
   entry in `lit/C14.json` followed by "(unreviewed)".
4. `git status --short docs/lab/paper/argument-map.md docs/lab/paper/counterarguments.md` shows no change from this
   feature.
