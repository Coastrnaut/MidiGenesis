# Data model: MG-1083c1

- **Assertion map row**: id (OP-nnn), old op_check.py line, old check, new check, subject old -> new, expected source
  (hand / oracle output).
- **Step outputs**: (exit code, stdout LF, stderr LF) per labelled tool call; compared per label between old and new.
- **Tree**: {relative posix path: bytes} of a folder, compared per key (optionally filtered).
- **Mutant**: name, oracle copy, one literal replacement in studio.py, the cases expected to fail.
