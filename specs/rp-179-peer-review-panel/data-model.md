# Data model: RP-179

## CallRecord (peer-review/oa-calls.jsonl, one JSON object per line)
- ts (UTC ISO), reviewer (mir|agents|hci|stats|systems|ethics|verifier-N|lead), kind (search|filter|lookup),
  path (endpoint path and query without the key), status (HTTP code or "refused"), cost_usd (from header, 0 for
  refused), remaining_usd (daily, from header), pass_total_usd (after the call), reason (for refusals).
- Rules: key and Authorization header never present; refused calls logged with reason
  (pass_cap|reviewer_cap|floor).

## ReviewerReport (peer-review/<field>.json)
- field, reviewer_persona (venue type), claims_covered[], summary, strengths[], recommendation
  (accept|minor|major|reject), grade_proposals{CXX: A-D with one-line reason}, questions[],
- objections[]: id (<field>-NN), target (CXX or CXX-Rn or section), severity (major|minor), kind (contrary
  evidence|missing comparison|overclaim|method|construct validity|framing|ethics), text, basis (work_key list or
  "reasoning"), prior_status (new|already_answered|answer_insufficient), prior_ref, proposed_answer
  (defend|narrow|concede|drop), proposed_wording.
- candidates[]: work_key (doi:/arxiv:/openalex:), title, authors, year, venue, type (journal|conference|preprint|
  position|thesis), access (full_text|abstract_only), url, locator, finding, side (contrary|support), target
  (CXX-Rn), directness (direct|indirect), how_found (cites:<id>|search:<query>).
- Validation: every major objection with basis other than "reasoning" names at least one candidate; abstract_only
  candidates cannot support a finding.

## VerificationEntry (lit/review-round15-<field>.json, schema of earlier review rounds)
- reviewer, date, scope, method, full_text[], links[] (reason, work_key, identity, locator_checked,
  finding_accurate, verdict supports|partial|irrelevant|contradicts, directness, note), contrary_reviews[],
  missed_contrary[], totals{..., openalex_requests}.

## StrengthEntry (peer-review/claim-strength.md table row)
- claim, grade_before, grade_after, strongest_objection (id), answer type, change made (file and field),
  remaining weakness.

## State transitions
candidate (reviewer) -> verified|rejected (verifier) -> counted|contrary entry (lead, claim file) -> integrated.
objection: raised -> answered (defend|narrow|concede|drop) -> recorded (claim file + objections.md + strength row).
