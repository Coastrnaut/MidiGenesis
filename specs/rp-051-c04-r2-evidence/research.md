# Research: Evidence C04-R2

Pre-check (2026-12-03, read-only): all 4 candidates' `cache_sha256` match files in `docs/pdf/` (Self-Planning ->
`arxiv-2303.06689.pdf`; MapCoder -> `acl-2024.acl-long.269.pdf`; CodePlan -> `arxiv-2309.12499.pdf`; HMAS ->
`arxiv-2309.15943.pdf`). `search-log-C04.jsonl` already holds 2 C04-R2 music queries (OpenAlex: LLM agents music plan
structure; hierarchical whole-song cascaded).

## D1 Identity
- **Decision**: Crossref for all four DOIs (TOSEM, ACL 2024, FSE 2024, ICRA 2024); OpenAlex to link the arXiv
  preprints whose PDFs are cached.
- **Rationale**: worker brief; preprint PDF for a published DOI recorded with both IDs.

## D2 Bearing and directness
- **Decision**: all four indirect links. Self-Planning (same-model plan step; ground-truth plan helps more), MapCoder
  (planning-agent ablation, 16.7 calls on average), CodePlan (deterministic planner sequencing dependent edits), HMAS
  (central plan primes concurrent robot agents).
- **Alternatives**: HMAS as contrary (rejected: it reports the hybrid with a central plan doing best).

## D3 No-direct trail
- **Decision**: add at least 4 queries so the trail has >= 6 over >= 2 sources: OpenAlex "symbolic music generation
  plan conditioned large language model agent", OpenAlex "music composition agents planner composer roles ablation",
  Crossref "multi-agent music composition plan", Crossref "LLM music generation structure plan conditioning",
  plus one chaining step (OpenAlex `cites:` on ComposerX) if budget allows.
- **Rationale**: umbrella closure rule; ComposerX/CoComposer/ByteComposer already screened.

## D4 Reason text
- **Decision**: if HMAS verifies, `revised_text` ends "... ; whether this coordinates parallel music tracks is
  untested (one robotics study shows a shared plan helping concurrent agents)"; `text` keeps the original.

## D5 Argument note
- **Decision**: <= 4 sentences: code evidence (MetaGPT, Self-collaboration, Self-Planning, MapCoder) for plan
  handoff; Whole-Song by analogy (chord and accompaniment ILS only); concede MAST misalignment, Tran and Kiela
  information loss and MapCoder's extra calls; no music test of role handoff.

## D6 Concurrency
- **Decision**: reload `lit/C04.json` before each edit; change only C04-R2 keys; Phase B only after "proceed".
