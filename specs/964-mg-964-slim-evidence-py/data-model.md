# Data model: MG-964

| entity | fields | rules |
|---|---|---|
| Subcommand form | verb, options, exit codes, written files, mg_evidence command, owner | one O9 case per listed exit |
| Moved function | name, owner, command, equivalence row, path-map row | removed only with both rows |
| Named exemption | name, reason, owner | in thin_wrappers_retained.txt, reason non-empty |
| Importer | file, names, disposition | converted, oracle export or exemption, same commit |
| O9 case | id, argv, exit, error code, output form | old == new, 5.3 fields excepted |

cases.txt line: `<id>|<argv words>|<exit>|<error code or ->`; `#` comment lines; exit 1 only as a comment with its reason.
