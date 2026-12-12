# Full archive PDF audit: reader brief (RP-393, owner decision C, 2026-12-12)

The owner rejected the narrowed literature audit and asked for every distinct archive PDF to be read in full before the
X06 closeout. You are the reader for one batch. The lead fills in the batch id.

- Batch: **`<BATCH>`** (the rows of `manifest.tsv` whose first column is that id, about 15 PDFs)

## Where you work

- Read-only inputs, in the worktree `C:/GIT/MidiGenesis/.claude/worktrees/research-paper` (absolute paths). Write only
  your output file, `docs/lab/research-review-audit/full-pdf-audit/<BATCH>.tsv`. No commits, no stash, no merge, no
  branch switch, no sub-agents.
- The PDFs are in `C:/GIT/MG-doc/pdf/` (column `file` of the manifest). Read only; never write, move or rename there.
- Offline: no downloads, no web or scholarly-index queries, no provider calls, no spending, no builds, no binaries
  other than `pdftotext`.
- Extract each PDF with `pdftotext -layout "<pdf>" "<scratch>/<sha256>.txt"` into your session scratchpad, never into
  the repository. If extraction gives no text (a scan), say so; do not OCR.
- Never open, list or search any path containing "holdout".

## What "read in full" means

Read every page of the extracted text, in order, in chunks. Do not stop at the abstract. Note page numbers from the
form-feed breaks in the text.

## The paper's claims

The paper's twenty claims are `docs/lab/paper/argument-nodes/C01.md` .. `C20.md`. Read the first lines of each (the
claim statement and its reasons R1-R4) once before your first PDF. The source register is `docs/lab/paper/sources.csv`
(column `cache_file` names the PDF; `work_key` is the work id). The evidence register is
`docs/lab/paper/evidence-register.json`.

## One row per PDF

Tab-separated, with a header line, these columns:

| Column | Content |
|---|---|
| sha256 | from the manifest |
| file | from the manifest |
| work_key | from sources.csv by cache_file, or `unregistered` |
| identity | first author, year, short title, as printed in the PDF |
| identity_matches_register | yes, no (say what differs), or n/a |
| pages | page count of the text |
| text | full, partial (say which pages failed) or none (scan or empty) |
| bears_on | claim and reason ids it bears on (for example `C04-R2;C11-R1`), or `none` |
| stance | per id in bears_on: supports, contrary, mixed or context, in the same order, separated by `;` |
| locator | per id: page and a section or figure name, same order |
| evidence | per id: at most 25 words of your own paraphrase, no quotation longer than 10 words |
| cited_now | whether the evidence register already uses this work for that id: yes, no, or wrong (say why) |
| contrary_new | yes if the work holds contrary evidence for a claim that the register does not record as contrary, else no |
| note | anything a reader of the paper must know (retraction notice, erratum, wrong version, duplicate content) |

Rows for byte-identical files listed in `same_bytes_as` are not needed; the first file stands for all.

## Rules

- Your own words only. No passages copied; at most one quotation under 10 words per row.
- Judge relevance by content, not by title. If a PDF bears on no claim, write `none` and a one-line reason in `note`.
- `contrary_new = yes` is the most important output: be precise about the claim, reason and page.
- Do not edit any other file. Do not edit the registers.

## Report

Under 80 words: the batch, rows written, PDFs with no text, the `contrary_new = yes` rows, and identity mismatches.
