# Quickstart: validate RP-128 (C11 node)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `test -f argument-nodes/C11.md` and it contains the six labels: Claim (final), Warrant, Qualifiers, Strongest
   counterargument (with Response), Experiments, Edges.
2. Word count of the six field bodies:
   `python -I -c "import re;t=open('argument-nodes/C11.md',encoding='utf-8').read();b=[l for l in t.splitlines() if re.match(r'- \*\*(Claim|Warrant|Qualifiers|Strongest|Response|Experiments|Edges)',l) or l.startswith('  ')];print(sum(len(re.sub(r'\*\*[^*]+\*\*','',l).split()) for l in b))"`
   → <= 250 (hard 275).
3. Trace check: every work named appears in `claim-evidence-matrix.csv` C11 rows with `counted=True` or in the C11
   section of `counterarguments.md`; every experiment statement matches `experiments.md` (no provider in X1-X7; RQ11
   blocked; X1 72/72 and 60/60; P1a figures).
4. `grep -i -E "outperform|better model|layer (was|is) evaluated" argument-nodes/C11.md` → no match.
5. `git diff --stat argument-map.md` → empty.
6. `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes.

Rules: [contracts/c11-node.md](contracts/c11-node.md).
