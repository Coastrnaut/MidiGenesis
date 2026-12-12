# Quickstart: validate RP-251 outputs

1. Child coverage: `cut -f1 docs/lab/paper/findings/RP-251-outcomes.tsv` lists RP-495..RP-500 once each (7 lines with header).
2. Outcome values: `cut -f2` of the outcomes table (minus header) contains only closed, proposed, reopened, owner.
3. Rules file: `wc -c` under 8192; each numbered rule has a `Why:` and a `From:` line.
4. Status: proposed rows each appear once in status.md.
