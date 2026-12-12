# Contract: shared path map

File `docs/lab/history-words/engineering-path-map.tsv`, tab-separated, UTF-8, LF, header `old_path	new_path	feature`.
One row per moved file. Features append rows at the end in the same commit as the move. A reader resolves an old path
by a plain string match on the first column. MG-1186 appends 22 rows with feature `MG-1186`.
