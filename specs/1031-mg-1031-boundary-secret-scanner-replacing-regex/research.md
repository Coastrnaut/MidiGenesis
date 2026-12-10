# Research: MG-1031 boundary secret scanner

## R1 Why the old redaction is slow or fails

- Decision: replace every pass by an anchor-driven linear scanner.
- Rationale: MSVC's `std::regex` is a backtracking engine that re-tries each start position; on long runs it either
  throws `error_complexity` (the MG-488 retry path) or takes very long (windows-ci 48192522761: 150 s for one
  200,000-character case; case 4 had to be skipped on Windows). libstdc++/libc++ recurse per matched character (F6-1
  stack overflow, worked around with `runWithStack` and a 1 Mi bound that withholds the whole text).
- Alternatives: RE2 or another linear engine (new third-party dependency, rejected: core stays dependency-free and the
  patterns are simple); keep regex with chunking (still slow on MSVC and changes semantics at chunk borders).

## R2 Exact parity with the regular expressions

- Decision: each scanner reproduces the regex's leftmost-first, greedy, non-overlapping semantics, including the
  consumed boundary character of `(^|[...])` groups and the passes' sequential order over the evolving text.
- Rationale: identical outputs on ordinary input keep every existing expected string (SC-005) and make the parity test
  strong: outside the reviewed new rules, old and new outputs must be byte-identical, not only "no leak".
- Notes per family (details in the contract): e-mail = local run ending at `@` starting at max(run start, last match end),
  domain = largest `k` with `.` followed by two letters inside the domain run, then the letter run; home path = the
  named prefix with no word boundary after it (`/homework` -> `[path]work`, as today); `AKIA` takes exactly 16 and
  needs no end boundary; `Bearer` and `sk-ant-` need no start boundary.

## R3 Long-run rule on every platform

- Decision: apply the run rule (separators: ASCII whitespace, `"`, `'`, `<`, `>`, `|`, `,`, `;`; runs > 256 ->
  `[long token]`, one secret each) before the passes on every platform.
- Rationale: POSIX already always applies it (its attempt refuses runs > 256), so this unifies platforms and is a
  superset of Windows (where it was applied only after an engine error). A long unbroken run can be an unknown secret
  shape (base64 key, JWT); replacing it is the conservative choice.
- Consequence: on Windows, outputs for text with runs > 256 characters change (more is replaced); these are reviewed
  differences in the parity list (family `long_run`).

## R4 Size limit

- Decision: 8 MiB (8,388,608 bytes) after the listed-secret replacement; above it the whole text is withheld with the
  existing placeholder and one secret is counted.
- Rationale: per-turn caps (`maxTurnChars`) apply after redaction and are far smaller; the bound limits memory (several
  copies of the text during the passes) and time. Old POSIX withheld above 1 Mi; Windows had no bound.

## R5 Unicode handling

- Decision: byte-level scanning (UTF-8 in, UTF-8 out); helpers recognise the UTF-8 encodings of the invisible format
  characters (U+00AD, U+200B..U+200D, U+2060, U+FEFF) and Unicode spaces (U+00A0, U+1680, U+2000..U+200A, U+202F,
  U+205F, U+3000) and full-width `:` (U+FF1A) and `=` (U+FF1D). Invalid UTF-8 bytes inside a key token continue the
  token. No NFKC folding (full-width Latin letters in key prefixes are out of scope and listed as a limitation).
- Rationale: R8F10-AC03 names zero-width splits, confusable separators and escaped JSON; NFKC would need Unicode tables
  in core for little gain.

## R6 Parity method and oracle

- Decision: the old `regexPasses` (and the old `redactKey` and `redactSecrets` rules, translated to `std::regex` with
  `icase`) are copied into a test-only header and run on a short corpus: about 120 hand cases plus a deterministic
  generated corpus (fixed seed, 3,000 texts of up to 4 KiB combined from fragments). Fragments are tagged; a text
  without a new-rule fragment must give byte-identical output; a text with one is checked for "no value the old
  redaction removed survives" and its difference is reported. Hand cases with differences must be listed in
  `mg1031-expected-differences.tsv` (case id, reason).
- Rationale: brief: "show the new scanner redacts at least everything the old regex did; report every difference".

## R7 Key-masking profiles

- Decision: keep per-caller token-end sets and prefixes (`Connect`: ends at whitespace, `"`, `'`, `,`, `}`; `sk-ant-` of
  any length; `bearer` + one space; `Credential`: `sk-ant-` + at least 4 of `[A-Za-z0-9_-]`; `bearer` + whitespace kept,
  value `[^\s"',;]+`; `x-api-key` + `[:=]` kept, value `[^\s"',;]+`), share token scanners.
- Rationale: identical outputs for the existing connect and credential tests; one definition of the token grammar.
  `redactKey` also masks registered session secrets (more masking, never less).

## R8 MG-1029 dependency

- Finding: MG-1029 moves `privacy.cpp`, `audit.cpp`, `context_scope.cpp` into `src/ai/consent/` and `claude_connect.cpp`
  into `src/ai/provider/` with pure `git mv` commits (its data-model.md). MG-1031 needs nothing from it semantically;
  the dependency is only where the new files go and avoiding rename conflicts. Git's rename detection carries edits to
  moved files in a merge, so implementing on the old paths and merging MG-1029 afterwards would also work; waiting is
  the lead's call.

## R9 Motivating findings: forms the retired regular expressions leak

Found by reading `src/ai/privacy.cpp` (branch base 74acb434b); each is a hand fixture of `core.secret_scan_unicode` and a
reviewed difference of `core.redaction_parity`. Reported to the lead for the PM and research on 2026-12-09; no change to
frozen-build behaviour or evidence is made by this feature (Round 8 branch only).

1. `api_key="value"` / `api_key='value'`: the api-key form needs an unquoted value (`[^\s,;"']+`), so a quoted value is
   not redacted (and `"api_key"` with the quote only after the value is not the JSON form either).
2. A JSON credential value that only starts with `"[secret]"` (for example `"[secret]abc"`) is skipped by the negative
   lookahead `(?!"\[secret\]")`, so the rest of the value leaks.
3. JSON credential names written with escapes (`"api_key"`, `"password"`) do not match the literal name list.
4. A credential value without a closing quote (a truncated JSON text) does not match `"(?:[^"\]|\.)*"` and passes.
5. A key split by an invisible character (`sk-ant-` + 4 characters + U+200B + the rest) is either not matched (fewer than
   8 class characters before the split) or only partly replaced (the part after the split survives).

## R10 Two stages instead of one extended grammar (implement finding)

- Decision: run the retired grammar of each secret pass first (stage 1, byte-identical to the old passes), the path and
  e-mail passes as before, then the added forms (stage 2) over the result, then a split-tail rule.
- Why: the first implementation extended each pass in place (invisible continuation, Unicode spaces, full-width
  separators, quoted values). `core.redaction_parity` found 34 generated texts where that was weaker than the old code:
  an extended match swallowed the start of a following form the old code caught, for example
  `sk-ant-ab` U+200B `cdefghij-Bearer <token>` (the extended key took `cdefghij-Bearer`, the token stayed) and
  `api_key` U+FF1A `v=x-api-key: <value>` (the full-width form took `x-api-key:` into its value, the value stayed).
  With two stages every old match is made first, so no added form can consume one. A tail of a key split by an invisible
  character after an old match (`Bearer abcdefgh` U+200B `tail`) is joined by the split-tail rule.
- Alternatives rejected: stopping extended tokens before known prefixes (an open-ended list, still order-dependent).
