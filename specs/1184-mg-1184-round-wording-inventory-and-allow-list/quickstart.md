# Quickstart: validating MG-1184

1. `ctest --preset windows-msvc-release -R "^governance\.round_wording_inventory$"` passes on the planted tree.
2. Plain recount (FR-010). In words: list every line of a tracked text file where one of the whole words appears
   (any case), and every line where one of the joined prefixes appears; count distinct lines. Command (Git Bash, from
   the repository root):
   `{ git grep -n -I -i -w -F -f docs/lab/history-words/research-terms.txt; git grep -n -I -i -F -f docs/lab/history-words/engineering-joined-terms.txt; } | cut -d: -f1,2 | sort -u | wc -l`
   The inventory's `distinct_lines` total (all classes) equals this number, less the lines where a joined prefix
   only follows a letter or digit (for example `af_ground_bass`), which the plain `-F` search cannot tell apart; the
   implement run lists them in evidence.md (74 lines on the first run).
3. Path recount (FR-010). In words: list every tracked path that holds one of the whole words or one of the joined
   prefixes, and count distinct paths. Command:
   `{ git ls-files | grep -i -w -F -f docs/lab/history-words/research-terms.txt; git ls-files | grep -i -F -f docs/lab/history-words/engineering-joined-terms.txt; } | sort -u | wc -l`
   The inventory's distinct path rows (all classes) equal this number.
4. `mg_repo_check round-wording --summary` twice gives byte-equal output.
