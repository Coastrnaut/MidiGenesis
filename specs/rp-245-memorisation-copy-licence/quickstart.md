# Quickstart checks: RP-245 (RP-372..RP-375)

Run from the worktree root (Git Bash). All read-only.

1. Outcome lines: `tail -n +2 docs/lab/paper/findings/RP-245-outcomes.tsv | wc -l` gives 16.
2. Outcome values: `cut -f2 docs/lab/paper/findings/RP-245-outcomes.tsv | tail -n +2 | sort | uniq -c` shows only
   closed, proposed, reopened, owner.
3. No empty evidence: `awk -F'\t' 'NR>1 && $3==""' docs/lab/paper/findings/RP-245-outcomes.tsv` prints nothing.
4. Rules file: `grep -c "^[0-9]\+\. " docs/lab/paper/rules/RP-245-memorisation-copy-licence.md` is 5-25 and
   `wc -c` is under 8192.
5. E04 recount (read-only): the counts in status.md equal a count of `screen.flag` in
   `C:/GIT/MidiGenesis-out/rc1/offline/E04-r2/E-04/cases.json` under research.md D2.
6. status.md names a proposed status for each of RP-372, RP-373, RP-374, RP-375.
