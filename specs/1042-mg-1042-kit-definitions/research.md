# Research: MG-1042 typed kit definitions

R1. Definition storage. Decision: dev definitions and catalogs as test fixtures under `tests/evidence/kit/`; the
schema document in `resources/kit/` (MG-1018 tree, MANIFEST mode data). Rationale: F46 note section 8 item 1 named
tests/ as the pre-F07 default; F07 (MG-1018) has landed, so the schema goes to resources. Alternatives: definitions
in resources (rejected: dev definitions are test inputs, not product resources); docs (forbidden, AC05).

R2. Validation approach. Decision: hand-written strict reader over mg::Json with a field table per object (required,
type, bounds), refusing unknown fields; the JSON Schema document is reference text for humans and is checked by a
test to list the same field names (one source of truth: the field table; the test keeps the document in step).
Alternatives: a JSON Schema engine (rejected: new dependency, tooling rule).

R3. Old version. Decision: no earlier kit schema exists; the legacy registry entry is the only older form and is
handled by `kit migrate` into a draft. Rationale: master 5.1 ("explicit schema migration or exact historical release
reproduction"); AC04 "no coercion". Alternative: a fake `/0` schema (rejected: invents history).

R4. Operation catalog. Decision: explicit `--operations` file; MG-1043 generates it. Rationale: keeps MG-1042
independent of MG-1043 and hard-codes no ids (clarification Q5).

R5. Money. Decision: exact decimal string, at most 6 decimals, parsed to integer micro-USD; numbers refused.
Rationale: matches the project's exact money arithmetic rule (master 5.2); avoids float.

R6. Duplicate keys. Decision: refuse. mg::Json last-wins behaviour is not acceptable; MG-1024 adds the duplicate-key
check to the parser path used here (if MG-1024 does not, the kit reader runs a key scan before parsing).

R7. No-docs proof. Decision: `--trace-opens` plus the MG-1022 docs-literal scan over the kit sources. Rationale:
AC05 needs both a runtime trace and a planted dependency; the scan is shared with R8F42-AC02.

R8. Successor equivalence. Decision: `not_claimed` default; `equivalent` only with a signoff reference; a non-empty
person-written difference list is required. Rationale: AC06 "no false equivalence", evidence "research signoff".

R9. Ids. Decision: MG-1032's simple-id check (no regex); characters `a-z0-9-_.`, 1-64, no `..`. Rationale: F10
retains no regex for ids; path-like ids refused as `path`.
