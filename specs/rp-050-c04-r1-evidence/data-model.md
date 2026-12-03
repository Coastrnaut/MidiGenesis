# Data model: Evidence C04-R1 (RP-050)

Reuses `specs/rp-001-evidence-round2/data-model.md` (Reason, Link, Review verdict). Additions for this task:

## Link or contrary item (merged from a scout)
Fields kept from the scout candidate as given (identity, `access`, `locator`, `finding`, `entailment` or `bearing`,
`context`, `limitations`, `directness`, `counterevidence`, `cache_sha256`, `url`, `version` and any scout-specific
field). Set or added: `revision: 3`, `merged_from: "scout-hci" | "scout-llm" | "scout-contra"`,
`verified: {identity, hash_match, locator_read, date}`; for a work offered by two scouts, `also_offered_by`.
Validation: `access == "full_text"`; recomputed sha256 equals `cache_sha256`; `work_key` absent from both C04-R1
lists before merging; never in both `links` and `contrary`.

## Reason C04-R1 (after)
- `links`: 4 counted (ComposerX, ChatDev, Self-collaboration, SPP) + verified AI Chains, AI Song Contest,
  Novice-AI Music Co-Creation, AgentVerse (unreviewed, indirect).
- `contrary`: CoComposer, Tran and Kiela + verified Scaling Agent Systems, Single-or-Multi, Personas.
- `argument_note`: <= 4 sentences; names only counted or newly merged items; SPP "without extra agents or calls".

## Screening row
`work_key,title,year,stage=full_text,decision=include|exclude,reason,claim_reason=C04-R1`.

## Search-log line
`{"date","source","query","filters","returned","examined","notes"}` per registry call.

## State
candidate → verified (merged, unreviewed) → re-reviewed (lead) | candidate → dropped (logged).
