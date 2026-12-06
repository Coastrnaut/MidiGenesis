# Research: MG-727

## R1 Version scheme
- Decision: header integer = major; schema revision (kMglSchemaRevision, now 3) and grammar revision (grammar JSON
  `revision`, now 1) = minor, additive only; refusal or reinterpretation of a valid document = major + migration step.
- Rationale: Raemaekers et al. 2017 (doi:10.1016/j.jss.2016.04.008) found about one third of Maven releases break
  compatibility regardless of the version number; a stated policy needs a check. MGL already refuses unknown majors
  (mgl.parse.unsupported_version, mgl.migrate.newer_version).
- Alternatives: one combined revision counter (rejected: schema and grammar already have separate pinned revisions).

## R2 Historical sources
- Decision: schema revision bump commits found with `git log -G"kMglSchemaRevision = "`: 1 e45221709, 2 d18cb523e
  (MG-617 overrides theme), 3 0d10e3065 (MG-620 follow mode). Files copied with `git show`, read only.
- The constructs introduced by revisions 2 and 3 appear at those commits only as README / model-reference examples;
  the corpus holds short plans built around those examples (origin `example`).

## R3 Outcome identity
- Decision: same-build SMF SHA-256 (export version 3, seed 1). Cross-build identity is E01.
- Only error codes are recorded; new warnings are not an outcome change.

## R4 Grammar diff classification
- Decision: structural fields only (keywords, punctuation, start, terminals name/pattern, productions name/kind/rhs/
  limits); everything else editorial. Added keywords are breaking (a reserved word can no longer be an Identifier).
  Changed terminal patterns are breaking (regex containment is not decided). An alternative extended only by optional
  or repeated groups is additive.
- Alternatives: full EBNF language inclusion (rejected: undecidable in general, needless here).

## R5 Tool language
- Decision: C++ subcommand of mg_repo_check, not Python (owner tooling rule; prompt file list names a .cpp).
