# Quickstart: validate the C08 node

From `C:/GIT/MidiGenesis/docs/lab/paper`:
1. Six fields and words by the RP-002 rule (six field lines, bold labels included; heading, bullet markers, Check
   line and notes outside the fields excluded; the lead's node_words.py gives the same count):
   `python -I -c "import re;t=open('argument-nodes/C08.md',encoding='utf-8').read();b=re.findall(r'^- (\*\*(?:Claim \(final\)|Warrant|Qualifiers|Strongest counterargument|Experiments|Edges):\*\*.*(?:\n  .*)*)',t,re.M);print(len(b),len(' '.join(b).split()))"`
   → `6 <= 275` (274 on 2026-12-03). Dated note 2026-12-03 (T032): replaces the whole-file `split()` count (290)
   and the old labels `Final wording`/`Counterargument`; the node uses `Claim (final)` and `Strongest counterargument`.
2. Each author-year cited in the node appears in `lit/C08.json`; revision 3 works are marked "(unreviewed)".
3. X5 (21/44, 19/20, 2/24, 2,521 dropped overlaps, MIDI re-import not run) and X1 figures match `experiments.md`.
4. `git diff --stat argument-map.md counterarguments.md manuscript.md` shows no change from this feature.
