# Quickstart: validate the C08 node

From `C:/GIT/MidiGenesis/docs/lab/paper`:
1. `python -I -c "t=open('argument-nodes/C08.md',encoding='utf-8').read();print(len(t.split()),[k in t for k in ('Final wording','Warrant','Qualifiers','Counterargument','Experiments','Edges')])"`
   → `<=275 [True]*6`.
2. Each author-year cited in the node appears in `lit/C08.json`; revision 3 works are marked "(unreviewed)".
3. X5 (21/44, 19/20, 2/24, 2,521 dropped overlaps, MIDI re-import not run) and X1 figures match `experiments.md`.
4. `git diff --stat argument-map.md counterarguments.md manuscript.md` shows no change from this feature.
