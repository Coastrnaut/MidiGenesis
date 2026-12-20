# Contract: outline then detail (MG-1974)

1. Outline request = the one-shot plan request (same system, same first user turn) with `plan.outline` v1 appended to
   the user turn after a blank line; maxTokens = outlineMaxTokens.
2. Harmony names: for each line starting `SECTION`, every `HARMONY <name>` inside it; names defined in the outline by a
   line starting `HARMONY <name> {` are skipped; order of first use; more than maxHarmonies stops (`too_many_harmonies`).
3. Detail request per name: same system; user turn = `plan.detail` v1 with {{OUTLINE}}, {{HARMONY_NAME}}, {{SECTIONS}};
   maxTokens = detailMaxTokens. The reply's first line starting `HARMONY <name>` with `{`..`}` is taken.
4. Assembly: the HARMONY lines, in order, inserted before the first SECTION line of the outline; checked with
   `checkLlmPlanReply(text, base, {lintErrorsRefuse = true, enforceKit = prompt.enforceKit})`.
5. Before each send `record(request)` is called; false stops with `record_refused`. A reply with stop reason MaxTokens
   stops with `outline_truncated` / `detail_truncated`; a failed reply with `send_failed`. Nothing is re-sent.
