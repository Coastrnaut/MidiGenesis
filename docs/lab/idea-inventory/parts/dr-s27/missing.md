# dr-s27 missing and partly-done ideas

Slice: the b105 study design v7.1, six b130 listening-draw fixture keys and five H1 registration drafts (b141, b143,
b151, b160, b191), all read directly at f91f77541, every line.

## Song validation and export checks
- R-IDEA-42701 (missing): no validator flags an 8-bar span with no new note-on; only album duplicate checks and section-contrast metrics measure onsets per span.
- R-IDEA-42732 (partly done): brief role ranges (MG-1054) and GM drum names exist, but no frozen, hashed song-form requirement table or GM drum table is shared by the prompt text, the validator and the checker.
- R-IDEA-42705 (partly done): the reference-leak rule (empty start, no injected reference, overlap alarm, tool screen) exists only as research rule files; no checker and no id.

## Drafting and repair loop
- R-IDEA-42706 (partly done): the refusal stop signal is mapped (MG-168), but no test shows that refusal-like text without the signal goes to the repair path.
- R-IDEA-42712 (partly done): two repairs per window exist; the 'previous answer verbatim' repair payload and the listed defect classes are not checked.
- R-IDEA-42711 (missing): no scan proves that no prompt, fact block or issue text carries elapsed or remaining time or budget.
- R-IDEA-42717 (partly done): model metadata knows whether effort is supported (MG-588), but nothing enforces an explicit effort value on every request or compares it across routes.

## Provider robustness and recovery
- R-IDEA-42707 (partly done): fixed pacing and retry-after exist; pacing from remaining-capacity rate-limit headers does not.
- R-IDEA-42708 (partly done): an 'outage' connection cause exists (MG-590); a k = 3 consecutive-failure counter and a 24-hour restart rule do not.
- R-IDEA-42709 (partly done): kill and restart keep the hold (MG-1151 pending); disk-full, corrupt-journal and counter-overflow halts have no id.

## Listening tests
- R-IDEA-42730 (partly done): studio listen accepts the published default seeds and only flags them as defaulted; the fixture keys in the repository already show the side pattern a real draw with those seeds and the same pair count would get.

## Study method and records
- R-IDEA-42716 (partly done): only Newcombe method 10 is ledgered (MG-1129); exact McNemar and the missing-pair bound tables are not.
- R-IDEA-42720 (missing): no prefix-equivalence replay test for capped runs.
- R-IDEA-42722 (missing): no append-only, per-entry-hashed deviation log format or writer.
- R-IDEA-42724 (missing): .gitattributes has no eol=lf rule for the b105 design files.
- R-IDEA-42728 (missing): the optional owner-only listening appendix is not authorised and has no id.
