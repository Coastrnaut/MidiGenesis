# Research: MG-304 Human-AI guidelines

## Decision 1: primary source and verification level
- Decision: Cite Amershi et al. CHI 2019 (DOI 10.1145/3290605.3300233) as S310 at verification level "full text" via the author-hosted Microsoft Research camera-ready copy (Sections 3-7, Table 1); the ACM page returned HTTP 403 to automated fetch and is not claimed as read.
- Rationale: The paper holds the method, the phase grouping and the stated limitations.
- Alternatives: abstract-only via Crossref (too weak for method claims); MSR blog (secondary).

## Decision 2: current guideline wording
- Decision: S311 = HAX Toolkit Design Library guideline entries (official page) for current titles/descriptions; S312 = HAX Toolkit guidelines/patterns overview pages for the toolkit components (patterns, workbook, playbook).
- Rationale: the toolkit is Microsoft's maintained presentation; phase grouping is not shown on fetched toolkit pages, so phase comes from S310 Table 1.

## Decision 3: register extension
- Decision: allow MG-302..MG-581 in `informs`; keep feature_map coverage scoped to MG-137..MG-301; add categories `hci`, `accessibility`, `daw-practice`.
- Rationale: minimal change; Round 2 assertions (165/165) unchanged.
- Alternatives: new register file for Round 3 (duplicates tooling, splits source IDs).

## Decision 4: checker shape
- Decision: one `scripts/round3_research_check.py` with common rules (sections, evidence-status marker, forbidden observed-evidence phrases, source existence, Round 3 fields, feature range) plus per-feature profile functions.
- Alternatives: one script per feature (duplication).

## Decision 5: status vocabulary
- Decision: `planned` or `partially present (baseline)`; the latter needs an existing repository path in the row.
- Rationale: prevents claiming compliance without evidence.
