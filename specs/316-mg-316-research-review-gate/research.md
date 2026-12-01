# Research: MG-316 Research review gate

## R1 Where the decision map lives

- Decision: Markdown tables inside `docs/round3/research/research-review.md`, parsed by the checker.
- Rationale: one reviewable document; matches MG-303/MG-313 pattern of doc plus checker.
- Alternatives: separate JSON (rejected: duplicates the prose and drifts).

## R2 What counts as verified

- Decision: `verification_level` in {full text, abstract, official page, publisher page}; "bibliographic record"
  is listed but not counted.
- Rationale: matches the existing register vocabulary (research_check.py LEVELS).

## R3 Matching the section-3 table

- Decision: the checker extracts every URL from the section-3 table of `autocreator.md` and requires each to equal
  (after normalising scheme, trailing slash and fragment) the `url` of some Round 3 source, or to be listed in the
  review's "URL equivalences" table that maps a plan URL to a source ID (for redirected or versioned URLs such as
  the Logic Pro locale page).
- Rationale: the plan URLs are the authority; redirects are recorded explicitly rather than silently accepted.

## R4 Primary co-creation studies

- Decision: a review table lists at least five source IDs with study design and population; the checker requires
  each to exist, be Round 3, and be full text, abstract or publisher page.
- Candidates: AI Song Contest (Huang et al. 2020), Louie et al. CHI 2020 (novice AI steering), plus further
  empirical studies found by read-only search (e.g., Cococo, Suh et al. 2021 AI as social glue, Frid et al.,
  Ben-Tal/ Sturm folk-rnn studies) verified before adding.

## R5 Logic Pro S322 gap

- Decision: retry fetching the Apple support page; if body still unreadable, keep the bibliographic level, do not
  count it, and add a separate readable Apple page (e.g., Logic Pro project alternatives in current user guide) if
  one can be verified, in S450-S469.

## R6 CTest placement

- Decision: new `tests/round3_research.cmake` included from `tests/CMakeLists.txt` to avoid editing the UX file
  other agents append to.
