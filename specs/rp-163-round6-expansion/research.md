# Research: RP-163 Round 6 expansion

## D1 - Integrate blocks rather than redesign

- Decision: RP-163 integrates the blocks a0..a9 written by design agents; it fixes only clear defects (spec
  Clarifications).
- Rationale: the owner asked for an expanded, research-backed design; the design work is done per block with its own
  sources; redesigning in an integration feature would lose provenance.
- Alternatives: rewrite features centrally (rejected: duplicate effort, unverifiable sources).

## D2 - Autonomy and studio-CLI enforcement in the validator

- Decision: rely on `validate_round6.py` checks already present: cost offline, blocker None, real_validation
  not_applicable, banned owner-run wording, experiment cost class offline, every experiment feature reaching R6-061,
  1:1 experiment ownership; plus plan keywords "Round 6 evidence release", "Full autonomy", "Scriptable studio CLI".
- Rationale: these were added for the owner's 2026-12-03 requests; reusing them keeps one source of truth.
- Alternatives: separate checker script (rejected: duplicate rule set).

## D3 - Theme coverage beyond T1-T14

- Decision: one-off scratch check that every theme in the rendered `themes` map has a feature; the validator's plan
  check already requires a plan section for every theme.
- Rationale: validator edits are outside RP-163's permitted edits.

## D4 - DOI spot-check source

- Decision: Crossref works endpoint, one GET per DOI, compare `author[0].family` and the issued year with the
  citation text; never OpenAlex (project memory: OpenAlex only with the bearer key file; brief: do not call it).
- Rationale: Crossref is the registration agency for most DOIs; arXiv/DataCite DOIs fall back to DataCite
  (`https://api.datacite.org/dois/<doi>`) if Crossref returns 404.
- Alternatives: doi.org resolution only (rejected: no metadata to match).

## D5 - Ledger entry schema

- Decision: same keys as RP-158..RP-162 (id, title, kind "plan", priority "P1", acceptance, status, evidence,
  blockers, spec, progress.speckit) plus a history line; `current` updated to include RP-163.
- Rationale: schema parity; blockers carry the same note as RP-159..RP-162 ("waits for Round 5 to reach about 75%
  passed") because it gates starting Round 6, not the research deliverable.
