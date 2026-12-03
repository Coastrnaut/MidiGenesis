# Quickstart: validate RP-135 (node C18)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. Fields and words by the RP-002 rule (six field lines, bold labels included; heading, bullet markers, Check line
   and notes outside the fields excluded; the lead's node_words.py gives the same count):
   `python -I -c "import re;t=open('argument-nodes/C18.md',encoding='utf-8').read();b=re.findall(r'^- (\*\*(?:Claim \(final\)|Warrant|Qualifiers|Strongest counterargument|Experiments|Edges):\*\*.*(?:\n  .*)*)',t,re.M);print(len(b),len(' '.join(b).split()))"`
   → `6 <= 275` (273 on 2026-12-03). Dated note 2026-12-03 (convergence T053): replaces the whole-file count (a \w+ count of the whole file).
2. Every work named in the node is a `counted=True` C18 row in `claim-evidence-matrix.csv`, or a `counterarguments.md`
   C18 entry; every X named matches its result in `experiments.md`; checked in `specs/rp-135-c18-argument/trace.md`.
3. The node claims no perceived album coherence or better music and names RQ18 as blocked.
4. Each edge names a claim, a relation and a reason; none makes C18 support a claim that supports C18.
5. `git status --short` shows only `argument-nodes/C18.md` (new) and this spec directory from this feature.
6. `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes.
