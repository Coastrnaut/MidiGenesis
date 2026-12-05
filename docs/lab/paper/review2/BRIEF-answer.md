# RP-180 answer brief, second review wave (task T020; one agent per claim group)

You apply the lead's answers to the referee objections for the claims of your group. The decisions are made: they are
in `review2/objections.md` (column "Lead decision", your group in column "Group"). You carry them out faithfully
against the verified evidence; you do not invent new positions. If a decision cannot be carried out as written (the
verifier rejected its evidence, or the claim text already says it), do the closest honest thing and say so in your
log.

Feature RP-180 (`docs/lab/paper/ledger.json`), spec `specs/rp-180-review-wave-fact-audit/`. Worktree
`C:/GIT/MidiGenesis/.claude/worktrees/research-paper` (branch research/paper); absolute paths; commands from
`docs/lab/paper`. Do not commit, stash, reset, merge or switch branches.

## Inputs
- `review2/objections.md` (your group's rows) and the referee reports `review2/<lens>.json|md`.
- Verifier files `lit/review-round16-<lens>.json`: they are the authority on identity, locator, corrected numbers and
  verdict. Use the verifier's corrected finding, not the referee's, wherever they differ.
- Your claim files `lit/CXX.json` and their sections in `assertionoutline.md`, `redteam-register.md`.
- Full texts: `out/rp180/<lens>/` and `out/rp180/verify/` (only to check a number or locator).

## What you write (only these files)
1. `lit/CXX.json` for each claim of your group.
2. `review2/answers-<group>.md` (log, format below).
Nothing else: not the manuscript, not other claims, not review files, not objections.md, not integration outputs.

## How to apply
1. **New counted links**: for a candidate whose round-16 links entry (reason, work_key) has identity "ok...",
   locator_checked "yes...", finding_accurate "yes..." and verdict "supports", add a link record to
   `reasons[CXX-Rn].links` with the fields used by existing links (work_key, title, authors, year, venue, doi, arxiv,
   openalex, url, version, access, locator, finding, entailment, context, limitations, directness, counterevidence,
   music_domain true/false), taking identity, locator and finding from the verifier. Mark the version honestly
   ("arXiv v1 preprint", "workshop paper"). The link counts through the round-16 entry; do not touch review files.
2. **Contrary and context entries**: for contrary-side candidates and support-side "partial" candidates, add an entry
   to `reasons[CXX-Rn].contrary` (fields as existing entries: work_key, title, locator, finding, bearing, revision (integer 5),
   redteam_note "RP-180 <objection id>"). Rejected or irrelevant candidates are not added; list them in your log.
3. **Narrowing** (answer b) and **concession** (c): edit `revised_claim` (claim level) or `reasons[].revised_text`
   so the change is visible in the argument; keep the "because" form of reasons; keep sentences plain and short;
   numbers must match the verifier. Do not delete reasons (owner rule: 20 claims x 4 reasons). Answer d is not used.
4. **Record the answer** for every objection of your group, including "-" (already answered): append one item to the
   targeted reason's `redteam_response` list (or the claim's top-level `redteam_response` for claim-level targets):
   `{"finding": "RP-180 <objection id> (<lens> referee): <one-sentence objection>", "response": "<what changed or why
   it already holds>", "action": "<field changed>", "answer_type": "<a|b|c|b+c ...>"}`. Use letters only in
   answer_type (for "-" use the letter of the existing answer it points to, usually b or c).
5. **wording_log**: for every changed text field append one string
   `"2026-12-05 RP-180 <objection id>: <field path> was: '<old>'; now: '<new>'"`. Keep existing entries byte-identical.
6. If a decision's evidence was rejected by the verifier, answer by narrowing or concession without it, and log it.

## JSON editing
Read with newline='', detect indent and line endings, `json.dumps(..., ensure_ascii=False, indent=<same>)`, restore
line endings, validate with `python -I -c "import json;json.load(open(r'<file>',encoding='utf-8'))"`. Run
`python -I tools/test_integrate_redteam.py` (read only) after your edits; it must pass.

## Log `review2/answers-<group>.md`
```
# RP-180 answers, <group> (<claims>)
| Objection | Claim/reason | Answer | Fields changed | New links (work_key, reason) | Contrary entries | Note |
## Not applied as decided (with reason)
## Manuscript items for the lead (claim text the manuscript repeats, if any; line and fix)
## Grade proposal after answers (A-D rubric in peer-review/claim-strength.md)
```

Rules: quotes under 15 words; no product changes; no paid calls (no OpenAlex calls are needed); do not use the word
for exclusive invention rights nor the phrase made of "IP" and "policy"; no AI attribution lines. Final message (under
150 words): objections answered by type, links added, contrary entries added, decisions not applied, test result.

## Second-wave notes
- Several objections ask for manuscript text; you do not edit the manuscript. List the manuscript fix under "Manuscript
  items for the lead" with line and proposed wording.
- Code facts: use the verifier's `argument_notes` code_check; where it says `wrong` or `partly`, narrow the claim only
  as far as the code check supports.
- Keep earlier RP-179 answers and narrowings; build on the current text, do not revert it.
