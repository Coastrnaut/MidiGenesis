# Research: MG-1032

## R1 Where ids are checked by regex today

- `src/mcp/resources.cpp:292` summary URI `^midigenesis://session/(s_[0-9a-f]{32})/project/(p_[0-9a-f]{32})/summary$`;
  `:373` prompt arguments `^s_/p_/c_[0-9a-f]{32}$`.
- `src/analysis/corpus_holdout.cpp:40-41` hash line and set line.
- `src/orchestration/role.cpp:306-316` drive, `sk-` key, credential words.
- `src/mgl/schema.cpp:179` dynamic schema `pattern` (data from schema files; all shipped patterns are anchored id-like
  classes, the longest about 70 characters).
- MG/E ids are parsed by regex only in `tools/` (evidence, repo_check); those move to F46/MG-1042 and later Round 8
  features, which reuse `mg::ids`.

## R2 Regex end-anchor pitfall

- ECMAScript `$` without multiline matches only at the end, so `regex_match` refuses a trailing newline; the explicit
  checks compare full lengths, so a trailing `\n` or NUL is refused as today.

## R3 Decision: one error code with a reason

- Decision: `id.malformed` with reasons; callers map to their codes. Alternative (one code per failure kind) adds five
  registry codes with no caller that branches on them.

## R4 Schema pattern bounds

- Decision: keep `std::regex` for data-supplied patterns (a custom ECMAScript subset matcher is not simpler), but bound
  pattern length (256), value length (4,096 bytes) and refuse back-references and repeated groups made only of repeated atoms (the
  catastrophic-backtracking shapes), and bound the cache (64).
- Alternative: allow-list exact shipped patterns (too rigid for user-authored schemas).

## R5 Census reviewed-files option

- Decision: extend MG-1006's census with `--reviewed-files` rather than a second tool; one review list (the purpose
  table) stays the single source. Files not named keep today's "listed, needs review" behaviour.

## R6 Prompt minimization semantics

- `\bsk-[A-Za-z0-9_\-]{8,}`: `\b` before `s` = previous byte is not `[A-Za-z0-9_]` (or text start).
- `[A-Za-z]:[\\/]` anywhere.
- icase `(api[_-]?key|secret[_-]key|bearer\s|passw(or)?d|private\skey)` leftmost match; the reported text is the matched
  substring lower-cased (`bearer` + the whitespace byte; `private` + whitespace + `key`). Leftmost across alternatives:
  the earliest start wins; at one start the alternatives are tried in order (none shares a first letter except `p`
  forms, which do not overlap in a way that changes the reported text: `passw` vs `private`).
- Order of checks kept: size, drive, UNC, home/users/file URL, `sk-` key, credential word.

## R9 Schema-bound defaults taken at implement (converge T022, reversible lead defaults)

- **Nested plain groups.** FR-007 refuses a group repeated by `*`, `+` or `{n,}` when every top-level atom of its content
  carries a quantifier. The scan also counts a plain (unquantified) group as quantified when its own content has an
  alternative made only of quantified atoms. So `((a+))*` is refused, the same as `(a+)*`. This is stricter than the literal
  wording. It is applied per alternative too: `(a+|b)*` is refused because the alternative `a+` can repeat without a
  required atom. None of the 8 patterns of the shipped MGL schema is affected (`core.mg1032_schema_bounds`). To revert,
  count every unquantified atom as required in `scanAlternatives` (`src/mgl/schema.cpp`).
- **Cache eviction.** The compiled-pattern cache keeps at most 64 patterns per thread. When full it drops the oldest entry,
  as the spec edge case says, instead of clearing the whole cache (task T015's wording). The bound of 64 holds either way.
- **Census visibility.** The retained regex is now built as the `std::regex(p, std::regex::ECMAScript)` temporary, so the
  census lists it as a dynamic pattern (schema.cpp, digest `e95a6efc7c97`). Its reviewed purpose row sits in
  `tests/governance/r8/regex-purposes.tsv` (reviewer MG-1032). Earlier, `optional::emplace` hid it from the census.
