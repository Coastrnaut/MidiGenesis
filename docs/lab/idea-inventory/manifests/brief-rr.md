RE-READ SLICE BRIEF (owner 14:12: re-read every earlier "full" file with receipts, as unread). Earlier rows for these files exist in parts a-e, w1, w2: do not open them before sealing your own reading; afterwards grep them only to add dup-of notes. Read these first and follow them (the receipts addendum overrides where they differ):
 C:/GIT/MidiGenesis/.claude/worktrees/research-paper/docs/lab/idea-inventory/manifests/brief-base.md
 C:/GIT/MidiGenesis/.claude/worktrees/research-paper/docs/lab/idea-inventory/manifests/brief-base-w.md
 C:/GIT/MidiGenesis/.claude/worktrees/research-paper/docs/lab/idea-inventory/manifests/brief-base-r.md
- Your slice file (one path per line) is named in your prompt. Read EVERY file in it in full, in ranges, at pin f91f77541, and give each one a receipt. No sub-agents. Keep tool output small (sed -n ranges of about 150-250 lines).
- To avoid duplicates, check existing ideas first: grep (never open them whole) docs/lab/idea-inventory/parts/*/ideas.tsv for the MG/RP id or key words. If an idea already has a row, add your source to a "dup-of" note in your row instead of making a new id.
- Output under docs/lab/idea-inventory/parts/rr-sNN/ (NN = your slice number): coverage.tsv, receipts.tsv, ideas.tsv (with the 4 extra columns), missing.md. Write after every ~10 files.
- Use only your id block. Report in under 3 lines: files read/total, ideas by status.
- NEVER open, list or hash docs/lab/engineering/protocol/prompts/holdout.json (sealed evaluation prompts). If any search or list would touch it, exclude it; record it only as "not read: holdout boundary".
- ROW FORMAT (agreed with Codex, steer §11.7.15/16): ideas.tsv adds three columns after disproof_example: proposed_behaviour (what the software should do), acceptance_example (one concrete check), remaining_behaviour (when the nearest existing feature covers only part: exactly what is still missing; else "-"). True duplicates keep both citations.
