# Research: Songwriter guide in role prompts (MG-628)

Sources are project-internal research evidence (docs/lab, owned by the research lead) and the merged MG-625/MG-614
code. No external sources were added.

## R1 - What the guide adds beyond plan.system v2

- Decision: carry the guide's craft reasons and part rules that v2 lacks: why a theme must equal its loop (it loops
  verbatim at fixed pitch; a 3-bar hook over a 4-bar loop measured 49% chord fit), the 60-75% step band with its two
  failure ends (about 0.3 arpeggio outlines, about 0.9 dull), interval entropy at least 0.5 together with range, the
  measured synthwave layout (bass A1..A2, pad/chords C3..G4, lead C4..C6, arpeggio A5..A6; collisions 0.68 -> 0.11),
  range minimums (24 semitones; `bi_*` 15; gv_ghost_variation, at_ostinato_development 24), the gate's E1 bass floor,
  `af_*` failure under 5 bars, REGISTER always on engine melodies, chord-blind motif engines, drum engine switch per
  section, revise the plan rather than notes.
- Rationale: docs/lab/songwriter-guide.md and docs/lab/engineering-plan.md EP-18; the prompt-kit README gap table names
  role prompts without part rules.
- Alternatives: copy the whole guide verbatim (rejected: CLI loop steps and lab helper paths do not apply to in-app
  models; the guide's "one track cannot switch THEME per section" contradicts the product reference, which documents
  `IN <SECTION> { THEME ... }`).

## R2 - Where the model-reference rules go

- Decision: a new catalogue entry `mgl.reference.songwriting` appended after the MGL model reference in v3 only.
- Rationale: `mgl::modelReference()` is pinned (`kModelReferenceSha256`) and served by the CLI, the MCP resource and the
  comparative benchmark control arm; changing it would alter plan v1/v2 system prompts and the benchmark baseline, and
  src/mcp is being edited by MG-627.
- Alternatives: `modelReference(int version)` in mgl (rejected: a second versioned prompt text outside the catalogue).

## R3 - Default versions

- Decision: specialists in the AI song flow use role prompt v2 now; planner default stays v2, v3 opt-in.
- Rationale: commentary requests are short (600-character answers) and lacked any part rules; the planner prompt is the
  object of the plan-quality A/B and grows by about 3 KB, which matters for the 8,192-token local context
  (docs/lab/prompt-kit/test-protocol.md Qwen note).
- Alternatives: v3 default (rejected: changes shipped plan behaviour before the A/B); role v2 opt-in (rejected: the
  feature would add no guidance to any prompt actually sent).

## R4 - Size budget

- Decision: composed v3 <= 12,000 bytes; each excerpt <= 700 bytes.
- Rationale: at about 4 bytes per token, 12,000 bytes is about 3,000 tokens; with the 4,096-token default output budget
  and a brief of a few hundred tokens the request stays under 8,192 tokens.

## R5 - A/B design

- Decision: reuse the MG-625 protocol shape (6 briefs B1..B6, Claude + local Qwen, seeds 1-3, guard metrics, stop
  rules, no-claim statement) with arms plan v2 (control) and plan v3 (guide), add guide-specific guards (theme/loop
  match, step share band, strong-beat chord tones, bass floor, chorus peak, avoided engines, system prompt bytes) and an
  "Owner-capped real runs" section with request counts and token upper bounds; USD is computed from reported usage and
  the price page at run time (no price is assumed here).
- Rationale: offline baselines exist for those briefs; MG-642 holds the spend cap scope; the owner has approved no cap
  for this A/B.
