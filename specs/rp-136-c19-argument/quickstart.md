# Quickstart: validate RP-136 (C19 node)

From `C:/GIT/MidiGenesis/docs/lab/paper`:

1. `cat argument-nodes/C19.md`: heading, six bold-labelled fields (Claim (final), Warrant, Qualifiers, Strongest
   counterargument with Response, Experiments, Edges) and a Check line.
2. Word count of the six fields (heading and Check line excluded) is at most 275:
   `python -I -c "import re;t=open('argument-nodes/C19.md',encoding='utf-8').read().splitlines();b=[l for l in t if not l.startswith('###') and 'Check:' not in l];print(len(re.findall(r'\S+',' '.join(b))))"`.
3. Every sentence of the node appears in `../../../specs/rp-136-c19-argument/trace.md` with a source; sources marked
   counted exist in `claim-evidence-matrix.csv` with `counted` True.
4. The Experiments field contains "RQ19" (deferred) and no claim that a screen was evaluated.
5. `git diff --stat -- argument-map.md` is empty.
