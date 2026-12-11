# w3 slice 04: missing and partly done ideas

Pin f91f77541. Rows in ideas.tsv of this folder.

## Hearing and listening

- R-IDEA-10432 (missing): the 15 ms fade-in of listening excerpts has no cited source, and the render path match was never confirmed. A short source note would close it.
- R-IDEA-10433 (missing): excerpts rated garbage should become tracked defect rows; the rule exists only in the protocol.

## Generating songs

- R-IDEA-10425 (partly done): role tools are read/analyse/propose only, but no test plants a wrong tool conclusion to see whether a role follows it.
- R-IDEA-10427 (partly done): lint already finds duplicate names and channel overflow, but the repair turn does not get those hints and not every failed plan has a diagnostic.
- R-IDEA-10430 (partly done): adherence checks a JSON brief, but cannot read the stated form (with ranges) from a free-text brief.
- R-IDEA-10436 (missing): no check that each 8-bar span of the fixed form has a new note.

## Recovering from trouble

- R-IDEA-10437 (partly done): local pacing and rate-limit retries exist; status-feed outage detection and header-based pacing do not.
- R-IDEA-10438 (partly done): project locks record the holder pid, but no request journal has fault fixtures (disk full, corrupt journal, killed child).

## Study analysis and setup tooling

- R-IDEA-10402 (partly done): roots record, manifest and extraction scripts exist; the reviewer's completeness check and the ceiling receipt do not.
- R-IDEA-10407 (missing): no offline profile of E44's analysis step to tell slow from hung.
- R-IDEA-10421 (missing): the stats library has the exact McNemar test but no mid-p value beside it.
- R-IDEA-10435 (partly done): the provider maps the refusal stop reason; the study scoring rule for refusals is only in the design.
- R-IDEA-10444 (partly done): the LF rule in .gitattributes covers h1-record only, not the b105 design files.

## Documentation

- R-IDEA-10408 (partly done): the Terminology line is in the paper; the wider removal of round wording is still pending.
- R-IDEA-10422 (partly done): Newcombe is in the References, but the source register has no entries for the statistics methods.
- R-IDEA-10423 (partly done): most review findings were applied; the 531 note in fact-fixes.md, the O2 reason and the cost-gap breakdown remain.
- R-IDEA-10429 (partly done): gate test counts are marked as ledger-only because the gate logs are not committed.
