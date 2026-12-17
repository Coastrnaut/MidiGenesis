# Research: Experiment target card schema (MG-3626)

## D1 Card fixed before comparisons (decision 113)
- Decision: validate and pin the card (sha256 of canonical JSON) before any row runs.
- Rationale: prevents choosing the target after seeing gains.

## D2 Labels are report-only (decisions 128, 136)
- Decision: velocity_only, timing labels, card_missed, gain_off_card and the hook guard never refuse a row.
- Rationale: owner decision 128 allows timing, length, register and lead re-pitch, and counts timing-only gains; 136 makes the hook guard report-only.
- Alternatives: research's first draft made R1-R4 ineligibility rules (superseded).

## D3 Menu per profile
- Decision: only menu terms may be named; velocity range, timing terms and chromaticism are report-only (research target-card-schema.md section 3); industrial menu from the MG-3636 proposal section 4.
- Rationale: these terms are easy to move without musical change.

## D4 Protections before scoring
- Decision: frozen fields and locked lanes refuse the choice as invalid before scoring.
- Rationale: a breach must never reach the scorer or the shortlist.

## D5 Hidden guards
- Decision: guards bound by profile and sha256, removed from the editor view.
- Rationale: the editor must not tune to the guards.

## D6 Card refusal against the parent empties the shortlist
- Decision: an unreachable or clamped term refuses the recommendation once (`card_refused`).
- Rationale: the card's question cannot be answered on this parent; reporting rows stays useful.

## D7 No separate spec at implementation time
- Decision recorded in b960f0b50 (lead, speed rule 2026-12-16): focused diff plus tests; research reviewed the schema at that commit. This folder adds the spec afterwards at the owner's request.
