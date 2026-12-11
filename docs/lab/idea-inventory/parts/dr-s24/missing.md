# dr-s24 missing and partly-done ideas

Slice: five agents-1210b files, read directly at f91f77541 (b1 merge map, b100 minors log, b104 coverage rows, b105
design v6.2 and v6.3). Spend and funding rows were left out on purpose.

## Full-song generation route
- R-IDEA-42427 (partly done): the GEN census and serialized caps exist (gen_census.h, tests/qt/gen); MG-1145..1147 are
  still pending, so the curated per-role tool set is not yet offered on the study route.
- R-IDEA-42430 (missing): no check that every 8-bar span of a 32-bar song starts a note; the owner has not decided the
  rule, and neither the product nor the NE5 oracle checks silent spans.

## Recovering and tracing a song
- R-IDEA-42425 (partly done): the NE5 lineage checker reads a per-note sidecar, but no product code writes one, so a
  musician cannot see which notes came from the model, a tool or an offline fallback.
- R-IDEA-42426 (partly done): NE6 test driver and order fixtures exist; isolated per-cell workspaces are not ledgered
  as passed (MG-1150/1151 pending).

## Keeping and exporting songs
- R-IDEA-42419 (partly done): MG-1134 keeps every song as .mid with sha256; keeping the .mgproj project beside it is in
  no acceptance.
- R-IDEA-42404 (partly done): song keeping already runs inside mg_evidence; keep_songs.py is not retired and no
  keep-songs command exists.

## Checking and scoring
- R-IDEA-42424 (partly done): the independent NE5 harness exists; the Q1-Q8 edge rules (tail silence, end-of-track,
  role mapping without track names) are in no acceptance.
- R-IDEA-42410 (partly done): mg_evidence runs are journaled; studio analyze calls outside the runner leave no record,
  which is how 360 analyze runs behind X6/X7 went unlogged.

## Reproducing a build
- R-IDEA-42405 (partly done): the release manifest can carry the Qt version, but the freeze environment record has no
  Qt field.
- R-IDEA-42406 (partly done): /Brepro is on and repro_manifest can compare folders; a same-commit rebuild check in CI
  is still pending (MG-1012).

## Research records and process
- R-IDEA-42412 (partly done): the integrator prints not-counted reasons; whether the C01-R2 empty-bibkey row gets one is
  unconfirmed.
- R-IDEA-42413 (missing): the interval-width numbers in manuscript Section 10.3 have no located calculation.
- R-IDEA-42437 (partly done): the two ledgers exist and read-only views are planned (MG-1175); the compact Spec Kit
  skill-profile pilot has no id.
- R-IDEA-42439 (missing): no research item owns the songwriter-guide evidence patch.
