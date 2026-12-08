# Data model: MG-963

| entity | fields | rules |
|---|---|---|
| Command form | file, form, options, exit codes, output contract, forwards-to | every form in plan.md's table has one O9 case per exit 0, 2, 3, 5, 7 (1 listed) |
| Context method | name, arguments, return shape, step verb | same names and shapes as today; body only builds argv, starts the step, parses the answer |
| Moved function | file, name, owner feature, C++ command, equivalence row, path-map row | listed in moved.txt only with a passing row and a path-map row |
| Named exemption | file, name, reason, owner feature | in thin_wrappers_retained.txt; reason non-empty |
| Importer | file, names, disposition | converted, oracle export (load-path-only diff) or exemption, in the same commit |
| O9 case | form, argv, expected exit, expected error code, output form | old and new give the same three; 5.3 fields excepted |

moved.txt line: `<file>|<name>|<owner MG id>|<mg_evidence command>[|stub]`; `#` starts a comment; blank lines ignored.
cases.txt line: `<id>|<file>|<argv words separated by spaces>|<exit>|<error code or ->`.
