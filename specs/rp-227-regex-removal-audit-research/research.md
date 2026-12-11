# Research: RP-227 decisions

- **D1 Finding Python sites.** Decision: parse each file's syntax tree, collect the names the regex module is imported
  under, and list every call on those names with its line and call kind (compile, match, search, sub, findall, split,
  and others). Rationale: exact, and no pattern needs reading. Alternative: a text search for the module name; rejected
  (comments and strings give false hits).
- **D2 Finding typed patterns.** Decision: read each tracked `.md` under docs/lab outside engineering line by line and
  flag a line when it names a pattern-reading tool together with that tool's pattern option: the test runner with its
  select, exclude or label option; the text-search tool with its extended or Perl option or an explicit pattern option
  (skipping fixed-string searches); the pattern search tools rg, egrep, findstr and Select-String. Rationale: these are
  the commands a reader types. Lower bound: prose that describes a pattern without a command is not flagged.
- **D3 Dispositions.** Decision, first match wins: scripts under `scripts/experiments` are engineering-owned (route
  MG-1170 via RP-226, checker parts MG-1166); docs/lab scripts take RP-225's eligibility (port-list → Round 8;
  engineering-owned → MG-1166 or engineering's map; hash-pinned → frozen kept; eligible → replace). Docs: dated record →
  frozen kept; engineering owner → MG-1164; research living → replace, blocked on MG-1164 for test patterns.
- **D4 Replacements in words.** Decision: for each research "replace" row, give what the pattern matches in words and
  the plain-string steps (split on a separator, check a prefix, check length and allowed characters, convert digits)
  that do the same, plus one planted input that passes and one that fails.
