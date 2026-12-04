# Quickstart: validate the C07 node

From `C:/GIT/MidiGenesis`:
1. Fields and words (RP-002 rule, updated 2026-12-03, RP-124 T038; was a whole-file `split()` count checking the old
   `**Final wording`/`**Counterargument` labels): whitespace tokens of the six field lines, bold labels included;
   heading, bullet markers, Check line and notes outside the fields excluded (the lead's node_words.py gives the same
   count):
   `python -I -c "import re;t=open('docs/lab/paper/argument-nodes/C07.md',encoding='utf-8').read();b=re.findall(r'^- (\*\*(?:Claim \(final\)|Warrant|Qualifiers|Strongest counterargument|Experiments|Edges):\*\*.*(?:\n  .*)*)',t,re.M);print(len(b),len(' '.join(b).split()))"`
   → `6 <= 275` (275 on 2026-12-03).
2. Confirm "X4" appears with "concurren", "crash" and "AI" limits.
3. Confirm C05, C09 and C20 appear in the edges field.
4. Every author named in the node appears in `lit/C07.json` C07 links (counted per the matrix) or carries
   "(unreviewed)".
