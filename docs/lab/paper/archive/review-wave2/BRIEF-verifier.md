# RP-180 verifier brief, second review wave (task T018)

You independently verify the candidate works that RP-180 second-wave referees proposed. A candidate counts in the paper only if
your entry confirms it. You did not write the reports you verify; do not trust their wording.

Feature: RP-180 (`docs/lab/paper/ledger.json`), spec `specs/rp-180-review-wave-fact-audit/`. Work only in
`C:/GIT/MidiGenesis/.claude/worktrees/research-paper`, commands from `docs/lab/paper`. Commit nothing.

## Input

`review2/<lens>.json` for each lens in your launch message: `candidates[]` and the `objections[]` that cite
them. For context read the targeted reasons in `lit/CXX.json` and `assertionoutline.md`.

## For every candidate

1. Identity: resolve the DOI or arXiv id (Crossref, arXiv page, or `python -I tools/oa.py --pass review2 --who verifier-<x> get
   <id>`, which is free). Record title, authors, year, venue and type as resolved; flag mismatches.
2. Full text: open the open-access copy yourself (download into
   `C:/GIT/MidiGenesis/.claude/worktrees/research-paper/out/rp180/verify/`, `pdftotext -layout`; arXiv at least 3 s
   apart; no paywall or bot-check bypass). If no full text is reachable, verdict `irrelevant` with note
   "no full text" (it cannot count).
3. Locator: find the cited section/table/page. Finding: does the paper report what the candidate's finding says,
   numbers included? Correct it if partly wrong.
4. Verdict for the target reason: `supports`, `partial`, `contradicts` (for contrary candidates this confirms the
   contrary finding), or `irrelevant`; directness `direct` or `indirect`; and a note on scope limits (models, data,
   setting) that a referee would raise.
5. Check the objection that uses the candidate: does the candidate actually bear on it as stated? Record
   `objection_check` (holds, overstated, does_not_follow) with one sentence.

Do no keyword searches; `get` lookups only. Quotes under 15 words.

## Output (only your files)

`lit/review-round16-<lens>.json` per lens, with the keys of earlier rounds (see `lit/review-round14-C05.json`):
reviewer (`independent-review-round16-<lens>`), date, scope, method, full_text (work_key, file, sha256, pages read),
links (support-side candidates: reason, work_key, reviewer, identity, locator_checked, finding_accurate, verdict,
directness, corrected_finding, note, objection_check), not_added (candidates rejected, with reason),
contrary_reviews (contrary-side candidates: scope = target reason, work_key, identity, locator_checked,
finding_accurate, verdict, corrected_finding, note, objection_check), missed_contrary [], reasons [], argument_notes
[], claims [], totals (links_reviewed, supports, partial, irrelevant, contradicts, added 0, contrary_entries_reviewed,
false_statements_found, locator_fixes, openalex_requests).

Validate the JSON parses. Rules: no edits elsewhere; no product changes; no paid calls; do not use the word for
exclusive invention rights, nor the phrase made of "IP" and the word "policy"; no attribution lines. Final message:
per field counts by verdict, false statements found, and candidates that could not be read.

## Code checks (second wave)

Several objections state what the code does at the pinned build (file:line@f30c9b8d). For every major objection whose
basis includes a code statement, check it with `git show f30c9b8d:<path>` from the worktree root and record it in
`argument_notes` as {"objection": "<lens>-NN", "code_check": "holds|partly|wrong", "evidence": "path:line@f30c9b8d",
"note": "..."}. Objections are not counted evidence; this check tells the lead whether to concede, narrow or rebut.
