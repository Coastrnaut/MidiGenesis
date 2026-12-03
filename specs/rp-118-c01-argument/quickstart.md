# Quickstart: validate RP-118 (C01 node)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `test -f argument-nodes/C01.md` and it contains the six labels: Claim (final), Warrant, Qualifiers, Strongest
   counterargument (with Response), Experiments, Edges.
2. Word count of the six field bodies:
   `python -I -c "import re;t=open('argument-nodes/C01.md',encoding='utf-8').read();b=[l for l in t.splitlines() if re.match(r'- \*\*(Claim|Warrant|Qualifiers|Strongest|Experiments|Edges)',l) or l.startswith('  ')];print(sum(len(re.sub(r'\*\*[^*]+\*\*','',l).split()) for l in b))"`
   → <= 250 (hard 275).
3. Trace check: every work named in the node appears in `claim-evidence-matrix.csv` rows for C01 (counted) or in the
   C01 section of `counterarguments.md`; every number matches `experiments.md` (X1 72/72, 60/60; X2 ties, 24/24 vs
   6/24 exploratory).
4. `grep -i -E "better music|higher quality|sounds better" argument-nodes/C01.md` → no match.
5. `git diff --stat argument-map.md` → empty.
6. `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes.
