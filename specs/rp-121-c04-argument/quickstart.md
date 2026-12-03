# Quickstart: validate RP-121 (node C04)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `python -I -c "import re;t=open('argument-nodes/C04.md',encoding='utf-8').read();print([f for f in ['Claim (final)','Warrant','Qualifiers','Strongest counterargument','Experiments','Edges'] if f not in t]);print(len(re.findall(r'\w+',t)))"`
   → `[]` and a word count of about 250 or fewer (excluding the heading and Check line).
2. Every work named in the node is a `counted=True` C04 row in `claim-evidence-matrix.csv`, or a `counterarguments.md`
   C04 entry; every X named matches its result in `experiments.md`.
3. The node contains no claim of better music and names RQ04 as blocked.
4. Each edge names a claim, a relation and a reason; none of them makes C04 support a claim that supports C04.
5. `git status --short` shows only `argument-nodes/C04.md` (new) and this spec directory from this feature.
6. `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes.
