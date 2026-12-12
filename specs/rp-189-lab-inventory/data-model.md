# Data model

## Disposition row (lab-dispositions.tsv)

| Column | Meaning | Rule |
|---|---|---|
| path | research-owned path | unique; never contains the holdout folder name |
| on_main | yes / no | present in origin/main |
| size | bytes | from the main tree when on main, else research/paper |
| last_commit | date of the last commit touching the path on research/paper | YYYY-MM-DD |
| code_readers | count of code files naming the path | see spec Terms |
| doc_readers | count of other tracked files naming or linking the path | self excluded |
| readers | code_readers + doc_readers | |
| disposition | keep-main, keep-research-only, merge-into:<path>, archive-after-X06, ask-owner | one value |
| reason | one line | plain English |
| main_action | delete-from-main, trim, move, keep, none (not on main) | protected or code-read rows are keep |

## Merge group

Target living document and the rows whose disposition is `merge-into:<target>`.

## Batch

Name, area, list of deleted paths, MB, list of edited readers with the count of fixed mentions.
State: proposed (local branch) → handed to the PM → gated by the lead → merged.
