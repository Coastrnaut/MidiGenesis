# rr-s15 missing and partly done ideas (pin f91f77541)

Slice rr-s15: 47 files (docs/lab/reference guides, MCP, metrics, MGL, production, root, samples; E17 transition variants; experiments path map). New rows are marked "new"; the rest repeat an earlier row (dup-of in ideas.tsv).

## Recover and keep work
- R-IDEA-31502 (missing, dup 6333): no backup or restore command on `midigenesis_ws`; restoring a damaged song needs the studio.
- R-IDEA-31505 (missing, dup 6354): restoring a pre-upgrade safety copy is neither offered nor tested.
- R-IDEA-31506 (missing, dup 6352): portable archive has no compression or encryption and stops at 4 GiB.
- R-IDEA-31507 (partly done, dup 6349): crash recovery is tested by simulation only, never by a real power cut.

## Generate from the command line and MGL
- R-IDEA-31503 (missing, dup 6339): `compose` on a non-workspace folder leaves files behind.
- R-IDEA-31504 (missing, dup 6340): `compose` without `--title` uses the reference study's title.
- R-IDEA-31519 (missing, dup 6425/6611/11841): VOICING and FOLLOW TRACK are accepted but change no notes.
- R-IDEA-31521 (partly done, new): drum energy 0..0.5 gives one pattern, and section ENERGY reaches drums only as a threshold unless the plan opts in.
- R-IDEA-31522 (partly done, new): a theme cannot carry its own pickup; upbeats need PATCH on bar 0.

## Edit with metrics and ranking
- R-IDEA-31512 (missing, dup 6418): many calibrated bands are degenerate, so the fit falls back to advisory ranges.
- R-IDEA-31513 (missing, new): 25 section and arc metrics have no band because the reference pieces are 8 bars long.
- R-IDEA-31516 (partly done, new): under the exclude rule Chebyshev can favour candidates with fewer known objectives; this is reported but not corrected.

## Hear
- R-IDEA-31515 (missing, new): the Evaluation dock has no view of the rendered sound, only score proxies.
- R-IDEA-31528 (partly done, dups 6459/6460/6457): only one DAW checked, release blocked on clean-machine checks, performance measured on one host.

## Export
- R-IDEA-31523 (partly done, dup 6441): no human or scripted Ableton (second DAW) import recorded.
- R-IDEA-31524 (missing, dup 6442): muted tracks always stay in the full song file.
- R-IDEA-31525 (partly done, dup 6442): keyswitch maps are generic; library-specific maps must be written by hand.

## Assistant access over MCP
- R-IDEA-31508 (missing, dup 6390): Claude Desktop never observed.
- R-IDEA-31509 (partly done, new): the pinned real-client session used only read-only tools and did not record the negotiated protocol revision.
- R-IDEA-31510 (partly done, new): exit on a closed stdout is handled in code but has no automated test.
- R-IDEA-31511 (missing, dup 6411): discover and tools/list lack the 2026-07-28 caching hints.

## Visual companion
- R-IDEA-31500 (missing, dup 6328): VisualCore adapter not built.
- R-IDEA-31501 (missing, dup 6330): fractal-animation bridge is a design note only.

## Documentation
- R-IDEA-31520 (missing, new): the MGL README still calls an IN-block VARIATION "recorded only", which the generated coverage matrix contradicts.
- R-IDEA-31526 (missing, dups 6447/6448/6463): the contributor guide and README describe a Windows-only, Python-checked project.
- R-IDEA-31527 (missing, dup 6456): the README status block names Round 6 instead of Round 8.

## Experiment tooling
- R-IDEA-31540 (missing, new): two generators regenerate the E06/E60 lock case sets (`lab lock-cases` used, `check-set --regenerate-from` unused); one should go.
