# R8F10 planning note: bounded parsers and privacy

Status: static planning only (no MG ids, no bind). Branch `round8/plan-g2-f02` at e2e2415c6 (cut from
`round8/integ`). Counts are from `git grep` at that revision; F05's regex census (R8F05-AC04) replaces them.

## 1. Scope from the plan

Plan handle R8F10 (master plan §6), phase 2A, entry F05, F08, F09. Owner/reviewer: parser/security and QA. Audit
regex sites and input limits; replace opaque patterns with explicit scans or typed schema where simpler; long-input
privacy W15 on MSVC; Unicode, escaped paths and secrets; bounded safe withholding; keep justified bounded regex with
review. Registration parsing is replaced by F46, not here. Exit: hand positives/negatives, long adversarial
timing/leak tests, malformed resource refusal, no unredacted fallback.

Acceptance cases: R8F10-AC01 simple ids (MG-999, MG-1000, E02; invalid prefix/sign/Unicode digit), AC02 long
redaction (1 MB+ with planted fake credentials at start/middle/end, MSVC time and memory bound, refusal placeholder,
never raw), AC03 Unicode (paths, escaped JSON, confusable separators; ambiguous form withheld), AC04 malformed
registration (field-level refusal, no Markdown fallback), AC05 boundary scanner (whole token, no pathological
backtracking), AC06 retained regex (justified, bounded, reviewed; unbounded unreviewed flagged). Old ids: W15,
30B, F04 (§9 table), L03, L05.

## 2. Current facts

- `std::regex` appears in 130 files: tools/repo_check 58, tools/evidence 24, tests ~30, product 13 (src/ai 2,
  src/analysis 3, src/mcp 3, src/mgl 2, src/orchestration 3) plus `include/midigenesis/core/platform.h` and
  `mcp/schema_pattern.h`. About 775 construction/match sites in src/include/tools. `QRegularExpression`: 24 uses in
  src/gui, src/qt.
- Redaction core: `mg::ai::redactText` in `src/ai/privacy.cpp:147`. It replaces listed and session secrets by plain
  search, then runs 13 std::regex passes (`:167-197`: JSON credential fields, sk-ant, third-party keys, bearer,
  api-key, e-mail, file URL, UNC, drive, home, absolute Unix). Safety rests on a library property: MSVC throws
  `regex_error` on long runs (`:163-166`); libstdc++/libc++ recurse per character, so on POSIX the input is bounded
  (`kMaxRedactableRun` 256, `kMaxDeepRegexText` 1 MiB, `:125-131`) and run on a sized stack
  (`platform::runWithStack`, `include/midigenesis/core/platform.h:166-176`). On failure long runs become
  `[long token]`; if it still fails, the whole text is withheld (`[text withheld: ...]`). So there is no unredacted
  fallback today, but the time bound is the library's, not ours.
- Measured fact from the existing test: `tests/core_standalone/redaction_long_input_check.cpp:24-26` notes that
  windows-ci MSVC 19.44 timed out at 600 s where 19.51 finished in 0.3 s. That is the W15 problem: the time bound
  depends on the MSVC toolset version, and the project does not pin a toolset (owner rule).
- Other redaction or secret-detection sites, each with its own patterns: `src/qt/credentials.cpp:104-112`
  (`redactSecrets`, QRegularExpression sk-ant/bearer/x-api-key), `src/ai/claude_connect.cpp:74-90` (`redactKey`),
  `src/ai/audit.cpp:41-73`, `src/orchestration/role.cpp:306-316` (drive letter, sk-, secret words),
  `src/workspace/transcripts.cpp:21` (`alreadyRedacted` = redact is identity). Patterns differ between sites (for
  example `sk-ant-...{8,}` in privacy.cpp vs `{4,}` in credentials.cpp).
- Product regex that parses structure and could be explicit scans: `src/mcp/resources.cpp:292-380` (fixed id shapes
  `s_<32 hex>`), `src/analysis/corpus_holdout.cpp:40-61` (sha256 manifest lines), `src/mgl/plan_rewrite.cpp:58-366`
  (MGL statement rewriting by regex, `.*` greedy bodies), `src/analysis/corpus_taxonomy.cpp:25-241`,
  `src/orchestration/critique_check.cpp:148-352` (natural-language heuristics, icase), `src/ai/ai.cpp:319-586` (brief
  text: key, bpm, duration, meter). User-supplied patterns: `src/mgl/schema.cpp:179-244` (JSON-schema `pattern`,
  thread_local cache, no length bound) and `src/mcp/schema_pattern.cpp` (anchor handling already made portable).
- Id parsing in tooling is hand-written today (for example `tools/ledger/premerge.cpp:176-185`, `fmt03`), with three
  fixed digits. The lead's four-digit chore (slot-6) is changing exactly this.
- Existing privacy tests: `tests/core_standalone/redaction_long_input_check.cpp`,
  `r6_tool_result_redaction_check.cpp`, `privacy_summary_check.cpp`, `key_accounts_check.cpp`,
  `provider_ops_check.cpp`, `tests/unit/test_context_minimization.cpp`, `tests/unit/test_key_accounts.cpp`.

## 3. Proposed design

1. One secret/path scanner (AC02, AC03, AC05). Replace the 13 regex passes in `redactText` with a single linear
   tokenizer: walk the text once, classify maximal runs (word, separator, quote, slash/backslash), and match the known
   shapes (prefixes `sk-ant-`, `sk-`, `ghp_`.., `AKIA`, `xox?-`; `Bearer <token>`; `api-key[:=]`; JSON credential
   key followed by a string; e-mail; file URL, UNC, drive, home and absolute Unix paths) by explicit code. Work is
   O(n) with a fixed constant; memory is the output string. A hard input cap (for example 4 MiB) withholds the whole
   text above it. Keep the same placeholders and counts in `RedactionReport` so callers and audit records do not
   change. Old and new run side by side in a parity test over the existing cases before the old code is removed.
2. One pattern table (AC03). `credentials.cpp`, `role.cpp`, `claude_connect.cpp` and `audit.cpp` call the same scanner
   (or a narrow `findSecrets` view of it), so the patterns cannot drift. Any intended difference (for example the
   `{4,}` vs `{8,}` lengths) is a reviewed decision recorded in the feature, not an accident; widening redaction is
   allowed, narrowing it needs explicit approval.
3. Unicode and escapes (AC03). Treat JSON `\uXXXX` and `\/` escapes and percent-encoding in a candidate credential or
   path as the decoded form for matching; a form the scanner cannot decode safely is withheld. Confusable separators
   (fullwidth solidus, division slash) count as separators.
4. Fixed-shape parsers (AC01, AC05). Replace regex where the grammar is fixed: MCP ids, sha256 manifest lines, MG/E
   ids, dates. A small `parseFixedId(prefix, digits-range)` with ASCII digits only. For MG ids use whatever the
   four-digit chore lands in mg_ledger; F10 only removes regex copies elsewhere, it does not redefine the id grammar.
5. Bounded user patterns (AC06). `mgl/schema.cpp` patterns come from schema resources: add a pattern length cap and a
   subject length cap with a clear `mgl.jsonschema.pattern_too_long` refusal. Retain regex where it is simplest and the
   input is bounded (critique heuristics, brief text after a length cap); each retained pattern gets a one-line
   inventory row (site, purpose, input bound, reviewer).
6. Tooling regex (tools/repo_check, tools/evidence). Out of scope for rewriting: F03 retires most repo_check text
   police, F46 replaces registration/Markdown parsing (`tools/evidence/experiments.cpp`). F10 only adds inventory
   rows and bounds for any that survive F03/F46.

## 4. File ownership

F10 owns: `src/ai/privacy.cpp`, `include/midigenesis/ai/privacy.h`, a new scanner unit (for example
`src/ai/secret_scan.cpp` + header), `src/ai/claude_connect.cpp` and `src/ai/audit.cpp` (redaction calls only),
`src/qt/credentials.cpp` (`redactSecrets` only), `src/orchestration/role.cpp` (`:306-316` only),
`src/mcp/resources.cpp` id checks, `src/analysis/corpus_holdout.cpp` line parser, `src/mgl/schema.cpp` pattern
bounds, and new tests under `tests/core_standalone/` and `tests/unit/`.
Not F10: tools/ledger id parsing (four-digit chore, then F02), tools/repo_check and tools/evidence parsers (F03/F46),
`platform.h` stack seam (keep as is until the scanner removes its last regex caller; then F09 may delete
`runWithStack` use under its dead-code rule), `src/mgl/plan_rewrite.cpp` (F15 scoped regeneration touches MGL
rewriting; sequence with it), resources and docs readers (F07), shared JSON/hash helpers (F08).

## 5. Predecessors

F05 regex census (classification by purpose and worst-case risk), F08 shared utilities (bounded process/JSON helpers),
F09 layout for the subsystem that holds the scanner (so files are not moved twice). F39 consent/no-send reuses the
scanner for payload minimization; F10 should land first or define the interface F39 calls.

## 6. Independent oracle and tests

- Hand-written expected table (AC01, AC05): ids and tokens at start/end/adjacent punctuation, repeated delimiters,
  invalid prefix, sign, Unicode digits (Arabic-Indic, fullwidth). Expected outputs written by the reviewer, not
  produced by the code under test.
- Leak tests (AC02): synthetic text of 1 MiB, 4 MiB and cap+1, with fake credentials of every shape at start, middle
  and end, inside JSON, URL-encoded and with Unicode escapes. Assertion: no planted secret substring survives
  (checked by plain `find`, an oracle independent of the scanner), placeholder counts as expected, output for cap+1
  is the withheld placeholder.
- Bound tests: adversarial inputs (long `a-a-a-...`, `////`, `"\\\\...`, 1 MiB without separators). Time is checked
  as a generous ceiling on the CI host and as operation counts (scanner steps per byte <= a constant) so the test
  does not depend on host speed or the MSVC version. Real timing samples only in a released quiet window (no timing
  during the paid window).
- Parity (mechanical part): every existing privacy test case gives the same redacted text before and after, except
  cases listed as intended widening, which a reviewer approves.
- AC04 and AC06: malformed manifest rows and over-long schema patterns are refused with field-level errors; a planted
  unbounded unreviewed pattern in product code is flagged by the inventory check.

## 7. Risks

- Redaction is a privacy guard. Any narrowing is a defect. The parity test plus leak tests must pass before the old
  regex passes are removed, and the old code stays until a full gate on the integration branch.
- Real secret material must never appear in fixtures; use obviously fake values (for example `sk-ant-FAKE...`).
- Behavior on non-UTF-8 bytes must be defined (treat as opaque, never as separators that split a token).
- Changing placeholder text or counts would change audit records and goldens; keep them byte-identical.

## 8. Open questions (recommended defaults)

1. Input cap for redaction? Default: 4 MiB, above that the text is withheld whole (today's POSIX bound is 1 MiB of
   regex text; the linear scanner can afford more). Owner/security reviewer confirms.
2. Unify `credentials.cpp` (Qt) with the core scanner? Default: yes, Qt code calls the Qt-free scanner through a
   QString adapter.
3. Keep regex in critique heuristics? Default: yes, with a length cap and inventory rows; rewriting natural-language
   heuristics as scanners is not simpler.
