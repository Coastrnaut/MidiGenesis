# Data model: RP-225

**Census row** (`census.tsv`, tab-separated, header line names the commit): path, lines, functions, rp189_class,
rp189_action, port_group, hash_pin_files, hash_pinned_by, code_readers, code_reader_paths, imports_re, re_call_lines,
long_functions (name:first-last), branchy_functions (name:line(decision points)), sha256_16, eligibility, reason.

Eligibility values: `eligible`; or not eligible with one reason, first match wins: `engineering-owned`, `port-list`,
`frozen-or-registered`, `hash-pinned`, `code-reader`, `parse-failed`.

**Planned edit**: script, findings addressed, change in words, equivalence check (fixture or planted input, run with
`python -I` before and after, byte comparison of all outputs), blocker, state (planned, blocked, done).
