# Research: Song and album guide (MG-640)

## R1 Source of the stages

- Decision: follow `docs/lab/production-strategy.md` sections 3, 4 and 7 (stages S0-S8, S1.5 lint, S1+S2 merged into
  "plan with hook", album bible additions, arc and energy definition, budget estimates).
- Rationale: the Round 5 plan names it as the strategy every feature serves; MG-613 registered it.
- Alternatives: writing new stages (rejected: research owns the method).

## R2 What exists on main (2c8ff09e)

- Decision: describe only shipped features: specialist roles (MG-614), theme recurrence (MG-615), whole-melody and
  song metrics (MG-617, MG-623), gate reasons (MG-618), `mgl validate --lint` (MG-619), harmony-aware themes and
  chord_snap (MG-620, MG-621), anti-gaming guards (MG-622), refused plan drafts (MG-624), prompt kit (MG-625), MCP
  authoring (MG-626, MG-627), songwriter guide prompts (MG-628), album layer and metrics (MG-629, MG-630), pairwise
  judge (MG-631), listening loop (MG-632), aliases (MG-634), presets (MG-635).
- Pending (only in "Not yet available"): MG-633, MG-636, MG-637, MG-638, MG-641, MG-642.

## R3 Verification approach

- Decision: a dedicated checker over live tool output, not hand-written allowlists.
- Rationale: acceptance "every step names a reachable command or tool" needs the actual catalogues; the existing
  `docs.check` verifies only `mg-verify` blocks and counts.
- Alternatives: extend `docs_check.py` (rejected: shared file owned by MG-300; minimal-edit rule), mg-verify blocks
  only (rejected: AI stages cannot be executed offline).

## R4 Quality-claim denylist

- Decision: case-insensitive phrases: "sounds good", "sounds great", "great-sounding", "good-sounding",
  "high-quality music", "high quality music", "better music", "better songs", "better song", "hit song",
  "radio-ready", "professional-sounding", "beautiful", "catchy", "guaranteed".
- Rationale: constitution VI; metrics are guards (Round 5 plan section 3).

## R5 Policy phrases

- Decision: required phrases (case-insensitive): "nothing connects", "consent", "reserve", "never silent",
  "never resent automatically", "never switches", "guards", "blind", "both orders", "spend cap",
  plus the human-control and failure-path phrases of FR-013/FR-015: "approve", "locked", "stale", "draft",
  "every reason", plus the durability phrases of FR-007 (save before send, no provider contact on reopen):
  "cannot be saved, nothing is sent", "reopening a workspace never contacts a provider". A phrase must sit on one
  line of the guide (the check does not join wrapped lines).
- Rationale: CLAUDE.md hard rules and the Round 4 owner amendment.

## R6 Test registration

- Decision: register only when `midigenesis_ws` and `midigenesis_ws_mcp` targets exist (Qt build), same Qt runtime
  environment as `docs.check`.
