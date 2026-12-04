# Quickstart: validate the C03 node

From `C:/GIT/MidiGenesis/docs/lab/paper`:
1. Six fields and words by the RP-002 rule (six field lines, bold labels included; heading, bullet markers, Check
   line and notes outside the fields excluded; the lead's node_words.py gives the same count):
   `python -I -c "import re;t=open('argument-nodes/C03.md',encoding='utf-8').read();b=re.findall(r'^- (\*\*(?:Claim \(final\)|Warrant|Qualifiers|Strongest counterargument|Experiments|Edges):\*\*.*(?:\n  .*)*)',t,re.M);print(len(b),len(' '.join(b).split()))"`
   → `6 <= 275` (275 on 2026-12-03). Dated note 2026-12-03 (T055): replaces the whole-file `split()` count (288)
   and the old labels `Final wording`/`Counterargument`; the node uses `Claim (final)` and `Strongest counterargument`.
2. Each author-year cited in the node appears in `lit/C03.json`.
3. X1 and X3 figures match `experiments.md` sections X1 and X3.
4. `git diff --stat argument-map.md counterarguments.md manuscript.md` shows no change from this feature.
