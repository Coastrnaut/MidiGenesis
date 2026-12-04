# Quickstart: validate Argument node C05

Prerequisites: RP-054..RP-057 implemented (Phase B).

1. File exists: `docs/lab/paper/argument-nodes/C05.md`.
2. Fields: grep finds the six bold labels from [contracts/c05-node.md](contracts/c05-node.md).
3. Length: <= 275 words (target 250) by the RP-002 rule (six field lines, bold labels included; heading, bullet markers
   and Check line excluded), from the repository root:
   `python -I -c "import re;t=open('docs/lab/paper/argument-nodes/C05.md',encoding='utf-8').read();b=re.findall(r'^- (\*\*(?:Claim \(final\)|Warrant|Qualifiers|Strongest counterargument|Experiments|Edges):\*\*.*(?:\n  .*)*)',t,re.M);print(len(b),len(' '.join(b).split()))"`
   → `6 <= 275` (275 on 2026-12-03). Dated note 2026-12-03 (T036): replaces the undefined "word count of the node body".
4. Trace: every sentence maps to a source in the scratch trace table; no unmapped sentence.
5. Wording: compare "Claim (final)" with `revised_claim` in `lit/C05.json`; nothing stronger.
6. Experiments: X4 cited with its result and scope; RQ05 stated as blocked; P1a labelled exploratory.
7. Edges: C07 and C13 each with relation and justification.
