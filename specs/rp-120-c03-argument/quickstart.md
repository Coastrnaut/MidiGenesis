# Quickstart: validate the C03 node

From `C:/GIT/MidiGenesis/docs/lab/paper`:
1. `python -I -c "t=open('argument-nodes/C03.md',encoding='utf-8').read();print(len(t.split()),[k in t for k in ('Final wording','Warrant','Qualifiers','Counterargument','Experiments','Edges')])"`
   → `<=275 [True]*6`.
2. Each author-year cited in the node appears in `lit/C03.json`.
3. X1 and X3 figures match `experiments.md` sections X1 and X3.
4. `git diff --stat argument-map.md counterarguments.md manuscript.md` shows no change from this feature.
