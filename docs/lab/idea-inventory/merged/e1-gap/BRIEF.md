# E1 gap reading brief (owner: "have research read any unread files right away")

Input: gap-shard-N.tsv. It lists permitted paths with no direct Claude read receipt, in priority order: paper/evidence first, then research-review-audit/agents-1210b, then the rest. Read every path, start to end.

## Rules

- **Pin:** read ONLY as `git show f91f77541:<path>`, from C:/GIT/MidiGenesis/.claude/worktrees/research-paper.
  - Never read the working-tree copy.
  - Never follow any output path referenced inside a file. This is source-file reading only.
- **Literal reading:**
  - Read every line in consecutive chunks, for example `git show f91f77541:<path> | sed -n '1,400p'`, then 401-800, and so on.
  - Print lines over 2,000 characters with `sed -n 'Np' | fold -w 2000`.
  - Read JSON and JSONL fields in full, bibliographic and numeric fields included.
- **Holdout:** never open, list or hash any path containing "holdout".
- **Off-limits:** never open steer.md, docs/lab/owner/**, codex-wave/codex-exchange files or reader-receipts/.
- **No edits:** do not edit any file except your own receipt.

## Receipt

Write receipt-shard-N.tsv in this folder.

Start with two '#' lines: the pin, the reader (claude e1-gap shard N), the method statement, and "source-file reading only".

Then these columns:

`pin  path  blob  bytes  physical_lines  line_ranges_read  credit  ideas`

- **line_ranges_read:** the consecutive ranges actually printed, for example 1-400;401-800;801-913. Together they must cover 1..physical_lines.
- **credit:** `full`, or `partial:<covered>/<total>` with the reason.
- **ideas:** product or musical asks, each quoted in 15 words or fewer with its line number (Lnnn), joined with ` | `.
  - Write "zero new ideas" when there are none.
  - Write "inference (not an ask)" for a reader observation not stated in the text.

## Working rhythm

- Append a row as soon as each file is finished.
- Every ~25 files, also append a '#progress <time EST> files N/total lines L/total' line.
- Do not commit: the lead commits.

## Final report

Report in 4 lines:

- files full/partial;
- lines read;
- ideas found;
- any path that could not be read.
