# Data model

| Item | Fields | Rule |
|---|---|---|
| Include | file, line, name, quoted or angle | comments and strings are removed first |
| Chain | start file and line, intermediate files, last line, forbidden name | shortest; first path order among equals |
| Finding | rule id, chain | makes the check fail |
| Note | rule id, chain that starts with an approved include | printed only; dropped when the same include is a finding |
| Link edge | target, item | conditional items unwrapped; an alias is an edge to its target |
