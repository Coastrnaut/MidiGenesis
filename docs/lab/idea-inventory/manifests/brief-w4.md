W4 SLICE BRIEF (owner decision "option c": every line of docs/lab/paper/evidence/ is read, record by record).
Read and follow:
 C:/GIT/MidiGenesis/.claude/worktrees/research-paper/docs/lab/idea-inventory/manifests/brief-base.md
 C:/GIT/MidiGenesis/.claude/worktrees/research-paper/docs/lab/idea-inventory/manifests/brief-base-w.md
 C:/GIT/MidiGenesis/.claude/worktrees/research-paper/docs/lab/idea-inventory/manifests/brief-base-r.md
OVERRIDES: no schema, sample or filtered reads at all. Read EVERY record of every json/csv/jsonl file in context, free text included, in consecutive line ranges (for one-line json, pretty-print it first with python -m json.tool, read every line of the result, and say so in the receipt). Receipts list consecutive ranges covering line 1 to the last line. No sub-agents. Keep tool output to about 150-250 lines per call.
These are literature search and screening records. Ideas come mainly from limitations, future-work notes, red-team findings and proposals about the product or studies. Citation metadata alone is no idea: give the zero-idea reason.
Never open codex-wave-*.tsv, codex-exchange-*.tsv, any reader-receipts/ file or docs/lab/engineering/steer.md. Pin f91f77541. Check for duplicates with grep on docs/lab/idea-inventory/parts/*/ideas.tsv.
Output: docs/lab/idea-inventory/parts/w4-sNN/ (coverage.tsv, receipts.tsv, ideas.tsv with the 4 extra columns, missing.md). Write after every few files. Only your id block. Report in under 3 lines.
- NEVER open, list or hash docs/lab/engineering/protocol/prompts/holdout.json (sealed evaluation prompts). If any search or list would touch it, exclude it; record it only as "not read: holdout boundary".
- ROW FORMAT (agreed with Codex, steer §11.7.15/16): ideas.tsv adds three columns after disproof_example: proposed_behaviour (what the software should do), acceptance_example (one concrete check), remaining_behaviour (when the nearest existing feature covers only part: exactly what is still missing; else "-"). True duplicates keep both citations.
