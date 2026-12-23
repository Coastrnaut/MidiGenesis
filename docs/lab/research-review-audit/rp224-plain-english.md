# RP-224: plain English in the research documents read today

Research group R33, 2026-12-22 (EST). The checklist, the order of work and the proof were written and committed
before the first document was changed. This page reports wording work only. No result, grade, count or claim changes.

Older preparation: [rp-224/README.md](rp-224/README.md) (first plan, 2026-12-10), [rp-224/checklist.md](rp-224/checklist.md)
(ten checks) and [rp-224/review-form.md](rp-224/review-form.md) (form for the second reader). This page uses those ten
checks and adds the rules below.

## Checklist for one document

| Check | Question | How it is answered |
|---|---|---|
| A | Is every short form or special term explained where it is first used, or in a list the first lines point to? | by reading |
| B | Is there no search pattern (regular expression) that a reader must understand? | by reading |
| C | Are the sentences in running text at most 30 words long? Tables, quotes and records are exempt. | script counts, before and after |
| D | Is a plain word used where one exists? | by reading |
| E | Does every number, date and id stand on the same line as before, unchanged? | script, line by line |
| F | Does every command, file name, link and quoted sentence read exactly as before? | script, line by line |
| G | Does every claim keep its strength: no lost "not", "only", "untested", "about"? | script lists each changed line with such a word; the writer reads each one |
| H | Do signed, dated and copied parts keep their bytes? | script, with the line ranges named |

A document passes for the writer when A to H are yes. It passes RP-224 only after a second reader, who wrote none of it,
fills the review form. That second reading is not part of this group.

## Rules for the edit

1. No line is added or removed between existing lines, because at least 1,000 records point to these documents by line
   number. New explanations go into an existing line or into a list at the end of the file.
2. An explanation comes from the document itself, from the glossary proposal or from the source it names. If the meaning
   is not known, the term is listed as open here. It is never guessed.
3. A signed record, a dated record and a part marked "holds the full text as it stood" keep their bytes.
4. Fewer documents done well is better than all documents touched.

## Proof

`compare.py` (sha256 29c46abe3ff161a33298063b7c2d6971dee40683a33e05052f947c9619ce67bc) and its test `try_compare.py`
(8b9185e4abf2a2f525d3d673414618cfa0b2d4eaf31a558dbd15cf6b6b915f3e) are in `C:/GIT/MidiGenesis-tmp/research-r/runs-33/`.
The script reads the old text (commit 4df3238a41) and the new text. It stops with an error when a number, id, word in
capitals, command, link or quote is missing from its line, when a line is missing, or when a protected line differs. It
lists everything that was added. The test uses made-up text: eight planted changes were all reported, and two
unchanged or reworded texts gave no alarm.

## Documents and order

Target list: the 22 living documents of rulings section 211, named in
[lab-dispositions.md](../idea-inventory/lab-dispositions.md). Newcomer documents come first.

| Order | Document | Plan |
|---:|---|---|
| 1 | docs/lab/README.md | rewrite |
| 2 | docs/lab/paper/README.md | rewrite lines 1 to 113; the signed closeout record and the copied part keep their bytes |
| 3 | docs/lab/songwriter-guide.md | rewrite lines 1 to 159; the copied parts keep their bytes |
| 4 | docs/lab/engine-cookbook.md | rewrite the text; the tables are data |
| 5 | docs/lab/production-strategy.md | rewrite |
| 6 | docs/lab/history-words/README.md, docs/lab/process/speckit.md, docs/lab/agents/README.md | small edits |
| 7 | docs/lab/literature-llm-composition.md, docs/lab/paper/protocol.md, docs/lab/paper/argument-map.md | if time allows |
| 8 | docs/lab/paper/experiments.md, candidate-studies.md, findings-backlog.md, reviews.md, docs/lab/research-review.md | if time allows |
| - | docs/lab/paper/manuscript.md, technical-report.md | left out by the brief |
| - | docs/lab/paper/SOURCES.md | left: a script writes it |
| - | docs/lab/macos.md | left: the message channel to the Mac session, a dated log |
| - | docs/lab/research-review-audit/x06-research-closeout-checklist.md | left: dated closeout record |
| - | docs/lab/design/orchestration.md | does not exist yet |
