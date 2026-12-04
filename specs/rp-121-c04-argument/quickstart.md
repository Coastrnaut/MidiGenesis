# Quickstart: validate RP-121 (node C04)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. Six fields and words by the RP-002 rule (six field lines, bold labels included; heading, bullet markers, Check
   line and notes outside the fields excluded; the lead's node_words.py gives the same count):
   `python -I -c "import re;t=open('argument-nodes/C04.md',encoding='utf-8').read();b=re.findall(r'^- (\*\*(?:Claim \(final\)|Warrant|Qualifiers|Strongest counterargument|Experiments|Edges):\*\*.*(?:\n  .*)*)',t,re.M);print(len(b),len(' '.join(b).split()))"`
   → `6 <= 275` (270 on 2026-12-03). Dated note 2026-12-03 (T039): replaces the `\w+` count of the whole file, which
   included the heading and Check line although the note excluded them.
2. Every work named in the node is a `counted=True` C04 row in `claim-evidence-matrix.csv`, or a `counterarguments.md`
   C04 entry; every X named matches its result in `experiments.md`.
3. The node contains no claim of better music and names RQ04 as blocked.
4. Each edge names a claim, a relation and a reason; none of them makes C04 support a claim that supports C04.
5. `git status --short` shows only `argument-nodes/C04.md` (new) and this spec directory from this feature.
6. `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes.
