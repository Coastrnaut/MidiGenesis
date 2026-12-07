# RP-176 T028 fixer brief (one agent per claim; research, doc-only)

You apply the link-record fixes found by the RP-176 re-read of one claim. Spec: specs/rp-176-reread-audit/spec.md
(FR-010, FR-011) and tasks.md T028. Worktree: C:/GIT/MidiGenesis/.claude/worktrees/research-paper (branch research/paper);
absolute paths only, never cd to C:/GIT/MidiGenesis itself.

## Inputs
- docs/lab/paper/archive/reread-audit/reread-CXX.json: your claim's audit (links[].defects[] with field, current, problem, fix,
  fix_kind, changes_counted; links[].manuscript[] verdicts).
- docs/lab/paper/evidence/literature/CXX.json: the claim record you fix.
- Pinned text: `git show 541a5aa6:docs/lab/paper/evidence/literature/CXX.json` (the audit pin).
- Cached full texts: paths in docs/lab/paper/archive/reread-audit/manifest.json (only if a fix needs a locator or wording check).

## What you write (only these two files)
1. docs/lab/paper/evidence/literature/CXX.json
2. docs/lab/paper/archive/reread-audit/fixes-CXX.md (fix log, format below)
Do NOT edit manuscript.md, evidence-register.json, sources.*, review-*.json, redteam-*.json, ledger.json, the audit
files or any other claim. Do not commit, stash, reset, merge or switch branches. Never touch .specify/feature.json.

## How to apply each defect whose field is a link-record field
Fields: identity (title/authors/year/venue/version/doi in the link record), locator, finding, entailment,
directness, music_domain, limitations, counterevidence, quote.
1. Find the link: reasons[reason].links[] with that work_key (a work may appear under several reasons: fix each one the
   audit names).
2. Compare the current text in lit/CXX.json with the pinned text. Outcome:
   - applied: current == pinned, apply the audit's fix as written;
   - adapted: the text changed since the pin but the defect is still present: apply the fix adapted to the current text;
   - obsolete: the defect is already gone in the current text: change nothing.
3. Check the fix against the cached full text when it states a page, number or quotation; quotations must be verbatim
   (exact characters), at most 25 words.
4. Append one entry to the claim's top-level `wording_log` list (a string, same style as existing entries):
   `"2026-12-04 RP-176 reread (audit/reread-CXX.json): reasons[CXX-Rn] <work_key> <field> was: '<old>'; now: '<new>'"`.
   Keep every existing wording_log entry byte-identical.
5. music_domain: every link must end with an explicit boolean. Set it from the audit's fix; where the field is absent
   or null and the audit says nothing, set true if the work studies music, otherwise false (log once per link).
   A string such as "symbolic" becomes true.
6. version: name the version actually read (e.g. "arXiv v2 (author preprint; publisher version not read)").
7. Defects with `changes_counted: true` (or fix_kind uncount_via_review): apply the record fix (e.g. the corrected
   entailment) but do NOT touch any review file or counted status; list it under "Needs round-14 review" in the log.
8. Manuscript-field defects (field manuscript / reference_entry / manuscript[] verdict not ok): do NOT edit the
   manuscript; copy them into the log under "Manuscript fixes for the lead" (line, current sentence, fix).

## JSON editing
Read with newline='' ; detect indent and CRLF/LF; json.dumps(..., ensure_ascii=False, indent=<same>); restore the
original line endings; validate with `python -I -c "import json;json.load(open(r'<file>',encoding='utf-8'))"`.

## fixes-CXX.md format
```
# RP-176 fixes for CXX
| # | reason | work_key | field | outcome (applied/adapted/obsolete/declined) | note |
## Needs round-14 review
## Manuscript fixes for the lead
- line N: current '...' -> fix '...' (work_key; audit defect n)
```
A minor fix may be declined only with a reason (e.g. the audit fix is itself wrong against the source; say why).

## Checks before reporting
- JSON valid; `python -I docs/lab/paper/tools/test_integrate_redteam.py` still passes (read-only).
- Every defect in reread-CXX.json appears once in the table.
Never write the words "pat"+"ent" or "ip pol"+"icy". No AI attribution.

## Report (<= 150 words)
Counts applied/adapted/obsolete/declined, round-14 items, manuscript items, anything undone.
