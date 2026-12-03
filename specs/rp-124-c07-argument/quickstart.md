# Quickstart: validate the C07 node

From `C:/GIT/MidiGenesis`:
1. `python -I -c "t=open('docs/lab/paper/argument-nodes/C07.md',encoding='utf-8').read();print(len(t.split()));print([f in t for f in ['**Final wording','**Warrant','**Qualifiers','**Counterargument','**Experiments','**Edges']])"`
   → a number <= 275 and six `True`.
2. Confirm "X4" appears with "concurren", "crash" and "AI" limits.
3. Confirm C05, C09 and C20 appear in the edges field.
4. Every author named in the node appears in `lit/C07.json` C07 links (counted per the matrix) or carries
   "(unreviewed)".
