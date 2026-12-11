# Data model: RP-194

| Entity | Fields | Rules |
|---|---|---|
| Deletion row | path, RP-189 class, RP-189 action, RP-223 wave record, readers (count and list), re-point change, approval reference (owner words, EST time, relay), decision (delete / stay), reason | protected classes never "delete" |
| Wave record | wave id W1.., date EST, commit sha, rows, counts before/after (pages, files, protected), protected-count check, archive-copy check, dangling-reader check, governance/docs ctest result | appended under "Waves" |
| Approval | quoted owner words, EST time, relay session, list or path named | a general "go ahead" without a list is not an approval |

State of a row: `listed` -> `approved` -> `readers re-pointed` -> `deleted` (or `stays` with reason at any step).
