# Data model: MG-965

| entity | fields | rules |
|---|---|---|
| Deleted section | module, functions, replacing command, owner, equivalence row, path-map row | deleted only with both rows |
| Thin call | module, name, forwarded command | same name and arguments as before |
| Named exemption | file, name or `*`, reason, owner | reason non-empty |
| Planted copy | file, rule broken, expected FAIL line | must fail |

experiment_scripts_exemptions.txt line: `<file>|<name or *>|<reason>|<owner MG id>`; `#` comment lines; blank lines ignored.
Rules checked per analysis.py: physical line count in 50..120 inclusive; no import of smf, stats, validity, subprocess;
no `def clean|mde_at|one_sided|write`; no `.mid` byte writing; studio work through the runner context or generated client.
