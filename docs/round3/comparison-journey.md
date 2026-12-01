# Comparison journey (MG-511): phase gate of "Musical candidate comparison and audition"

The gate for MG-497..MG-511, run on 2026-12-01 after `git merge main` brought MG-497..MG-506 onto the MG-507..MG-510
branch. Specification: specs/511-mg-511-comparison-journey/. Evidence: .autonomy/evidence/MG-511/.

## What the journey does (test_comparison_journey_sqlite, real SQLite song file)

| Step | Feature | Check |
|---|---|---|
| Two scripted candidates of the intro bass task (labelled mock) | MG-363 | stored, transcripts disabled |
| Browse | MG-497 | two undecided rows |
| Note diff | MG-498 | one added note each |
| Metrics side by side | MG-502 | reference + two candidate columns, fingerprint |
| Listen | MG-500 | A/B switch plan lands on the same tick (logical plan check; no audio played, no listening claim) |
| Annotate, choose, save a view setting | MG-503, MG-504, MG-404 | two annotation versions, one choice, one view preference |
| Revise offline | MG-505 | child candidate of the same task; parent still verifies |
| Rank | MG-506 | three candidates ranked by the person's own choices |
| Keep as alternative | MG-507 | main unchanged, origin recorded |
| Accept part of the child | MG-508 | exact previewed version; main changes exactly once, by the person |
| Reject the other | MG-509 | music kept |
| Export the alternative | MG-510 | MIDI + WAV + manifest |
| Close, reopen, reopen read-only | MG-511 | fingerprint, browser rows, raw candidate blobs, export manifest identities identical; zero provider attempts; read-only writes refused |

`core.comparison_journey_standalone` checks the fingerprint itself (equal after reopening the service and read-only;
each planted change detected by name).

## Divergences (recorded, not hidden)

- The MG-497..MG-506 panels (candidate browser, note diff, side-by-side roll, A/B audition, compare metrics, annotations,
  preferences, revision request, variant ranking) are still undocked: they are not yet placed in the Studio 2.0 shell with
  View commands and access keys. The journey is therefore verified at the workspace level on a real song file and by each
  panel's own offscreen test, not through one studio window.
- The MG-500 A/B audition controller is not wired to MainWindow's single transport owner, mixer and backend in this
  branch; the journey checks the A/B switch plan only.
- The MG-499 side-by-side roll and MG-501 loop region are GUI/transport features covered by their own tests and not
  repeated in the journey.
- The MG-507..MG-510 candidate decisions window is reachable from Edit > Candidate decisions... (keyboard: Alt+E, D), not
  yet from a shell workspace tab.
- No human listening, owner walkthrough or real provider revision was performed; scripted candidates are labelled mock.
