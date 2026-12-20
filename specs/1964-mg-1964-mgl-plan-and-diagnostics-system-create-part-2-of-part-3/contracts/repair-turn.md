# Contract: plan repair turn v3 (prompt versions 2 and 3)

The user turn = the brief text as before, then two blank lines, then `plan.repair` v3 rendered with:

- `FAILED_CHECKS`: one line per refusal reason: `- CODE | WHERE | MESSAGE | required: HINT` (HINT defaults to
  "a plan that passes this check").
- `CONFLICT_SET`: `- hard: CODE at WHERE` lines, then `- soft: CODE at WHERE` lines (" at WHERE" left out when empty);
  "- soft: none" when there are no soft lines; "... N more hard|soft left out" past 20.
- `REJECTED_PLAN`: the rejected text in a ``` fence, cut at 16384 bytes (UTF-8 boundary) followed by
  "(N bytes left out)"; or "The reply held no MGL plan." when empty.
- `LINT_REPORT`: as v2 ("No lint report: the reply held no plan that loaded." when empty).

v1 repair turns (MG-593) are byte for byte unchanged. Catalogue: `plan.repair` v1, v2 unchanged; v3 new, source MG-1964.
