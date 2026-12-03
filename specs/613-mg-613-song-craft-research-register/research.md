# Research: MG-613 Song craft research register

## R1. Which published sources to register

- Decision: re-verify the [V]/[P] items of `docs/lab/literature-llm-composition.md` that Round 5 decisions rest on,
  plus official documentation for the build-cache, batch-campaign, local-reasoning and guide features: ComposerX,
  MuseCoco, CoComposer, ByteComposer, ChatMusician, Zhou et al. 2024, Fang et al. 2025, CSyMR-Bench, Libretto,
  Self-Refine, Huang et al. 2024, Neto et al. 2024 and 2025, Herrmann et al. 2024, Hooked (2013), Van Balen et al.
  (2015), Margulis (2013), Zheng et al. 2023, Wang et al. 2023, Shi et al. 2024, Temperley 2007, Temperley and
  de Clercq 2013, Hunter 2004, sccache README, CMake `<LANG>_COMPILER_LAUNCHER`, CMake
  `CMAKE_MSVC_DEBUG_INFORMATION_FORMAT`, Qwen3.8-27B model card (thinking control), Claude Message Batches docs,
  Diataxis how-to guides.
- Rationale: these are the sources the lab's implications L1-L15 and the engineering plan cite; each feature needs at
  least one traceable claim with limits.
- Verification outcome (2026-12-02/03 fetches): every listed source was reached on a primary page (arXiv abstract,
  publisher, institutional repository, Crossref record, official documentation). Details not visible on the fetched
  page were dropped: Libretto's gate pass-rate figures (62% to 94%, 25% to 75%) and reference-corpus size, the number
  of albums in Neto 2024, ComposerX's listener percentages and cost (abstract does not state them), the mitigation
  method of Zheng et al.
- Alternatives considered: registering every lab citation including [U] items (rejected: unverified); citing secondary
  summaries (rejected).
- Excluded: Kyle Adams 2009 (MTO 15.5, fetched; concerns rap vocal flow, not instrumental genre presets; not relied
  on); Wickelmaier and Umbach 2009 AES paired-comparison paper (title not captured by the lab, not re-fetched); dblp
  records (automated access refused); ISMIR PDFs (binary content, metadata taken from institutional repository pages
  instead).

## R2. Lab measurements as evidence

- Decision: cite lab documents by repository path in the matrix and in an index section; never register them as
  published sources. Each indexed document carries its own stated limits (no listening, offline, one run per cell,
  heuristic bands).
- Rationale: user instruction and FR-002; the register is for published sources.

## R3. Reusing existing sources

- Decision: allow existing IDs (S002, S016, S032, S033, S037, S039, S074, S120, S313, S414, S525, S683, S745, S993,
  S1009 ...) in the matrix without editing their `informs` (prior records preserved).
- Alternative: extend their `informs` (rejected: modifies earlier rounds' records and risks merge conflicts).

## R4. Checker design

- Decision: separate `scripts/round5_research_check.py` modelled on `round4_research_check.py`: section parser,
  matrix table parser, evidence resolution (S-ID in register or existing path), source-range rule, lab index rule,
  limits rule, fabrication and hygiene rules; `--self-test` applies in-memory mutations to the real note and register
  and expects each to produce its rule's error.
- Alternatives: extend `research_check.py` (rejected: MG-612 edits it concurrently); unit tests in a separate
  `tests/scripts/test_*.py` (rejected: the built-in self-test is the established pattern for `docs.*` tests in Round 4
  owner scripts).

## R5. research_check.py scope

- Decision: add `ROUND5 = MG-612..MG-643` to `ALLOWED_SET` and to the feature-map iteration; update the two error
  strings to "MG-137..MG-643". No other change.
