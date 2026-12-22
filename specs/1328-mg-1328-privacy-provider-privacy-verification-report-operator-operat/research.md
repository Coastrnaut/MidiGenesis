# Research: MG-1328 operator payload report

## R1 What is "the cloud payload" the report measures?
- Decision: `AuditRecord.transcript->request` of records whose `providerClass` is `cloud`.
- Rationale: it is the only stored copy of what was sent (MG-180, already MG-179-redacted, so a surplus found there
  really reached the provider). Building requests again would measure the code, not what was sent.
- Alternatives: re-run the request builders on the song (measures intent, not the payload); a live capture proxy
  (needs a live call; not agent-doable).

## R2 Which fields are personal, and when are they needed?
- Decision: title (needed only with shareTitle), track names (only with shareTrackNames), metadata values (never),
  policy personal terms (never), operator account e-mail and user name (never). Names that `effectiveTrackAliases`
  leaves out (empty, already the alias, a role name) are not personal.
- Rationale: mirrors MG-179 (`minimalScoreContext` withholds title and track names unless shared; metadata never sent).
- Alternatives: count every proper-noun-like word (unbounded false positives).

## R3 Matching rule
- Decision: whole word (boundaries: start/end or a code point that is not a letter or digit), Unicode simple case
  folding for U+0000..U+058F, minimum 3 code points, no normalization; placeholders `[personal]`, `[email]`, `[path]`,
  `[secret]` and `<role> <n>` aliases are never values.
- Rationale: matches the MG-179 personal-term rule (whole word, case-insensitive, length >= 3) and extends case to the
  scripts song names commonly use; one table shared with MG-1298.
- Alternatives: full case folding (one-to-many, e.g. ß → ss) - rejected for predictability; ICU - not allowed in mg_core.

## R4 Verdict wording
- Decision: `minimal` (every cloud record measured, 0 surplus), `not_minimal` (any surplus), `minimal_for_measured`
  (0 surplus but some cloud records not measurable). Exit code 0 for all three.
- Rationale: an honest claim (constitution VI) never says minimal over records it could not read.

## R5 Plant
- Decision: the check contains a planted measuring function that skips track names; it is run on the one-surplus
  record and the check asserts that its verdict differs from the ground truth (the plant is detected).
- Rationale: AC-1 names the failing plant "payload with one surplus personal field reported as minimal".
