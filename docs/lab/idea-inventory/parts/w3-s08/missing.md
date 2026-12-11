# w3 slice 08: missing and partly done ideas

Pin f91f77541. Grouped by what a musician (or the study run on their behalf) does. One or two lines each; full
evidence is in ideas.tsv.

## Generate a song with AI

- R-IDEA-10802 (missing): write long plans in two steps, section outline first, then details per section.
- R-IDEA-10809 (missing): record a route failure after a valid plan (for example HTTP 503) as its own class, apart
  from a refused plan.
- R-IDEA-10817 (missing), R-IDEA-10857 (missing, dup): report acceptance by repairs used and make the
  continue-or-halt choice after a window runs out of repairs a fixed, recorded setting.
- R-IDEA-10850 (partly done): stop a song at the first of several limits and record which one; missing are a
  wall-clock song limit, the "which limit stopped it" field and per-request running totals (MG-1127 covers the USD cap).
- R-IDEA-10852 (partly done): curated per-role generation tools in full-song windows; missing are the final selector
  (gen-t is a stand-in), the role binding per window and a metric-leak check per set.
- R-IDEA-10819 (partly done): strict fixed tool subset per arm; missing are the final selector, metric-tool removal
  and a per-window tool-call log with ids.
- R-IDEA-10806 (partly done): a frozen provider-side versus model-side stop classifier; only rate-limit retries exist.
- R-IDEA-10820 (missing): local Qwen runs record model id, quantisation, model file hash and server version, and mark
  settings the server ignores as declared only.

## Inspect and check a song

- R-IDEA-10854 (missing): registry score readers that can read a workflow draft branch, so the song route and the MCP
  server share one handler set.
- R-IDEA-10824 (partly done): a declared-versus-realised form verdict; only self-similarity metrics and a heatmap exist.
- R-IDEA-10825 (partly done): motif recurrence measured from the exported notes rather than the in-memory song.

## Album

- R-IDEA-10843 (partly done): `studio album links` does not exist; the album revision itself is ledgered (MG-1111).

## Export and keep songs

- R-IDEA-10827 (partly done): an export loss list of everything SMF export drops or changes.
- R-IDEA-10800 (partly done): checks for split evidence bundles (parts, rejoined whole, zip manifest); one-index
  checks are ledgered (MG-1044).
- R-IDEA-10830 (partly done): a binary hash at every invocation and per-attempt folders in the product run record.
- R-IDEA-10808 (missing): an explicit process status per bench cell (run, failed, not run for cap, not started).

## Listening

- R-IDEA-10839 (partly done): route each listening defect line to the findings backlog or engineering by a fixed
  rule; unblind already writes the lines.

## Research method and reporting

- R-IDEA-10848 (missing): a pinned, rerunnable power simulation script for the study's probability table.
- R-IDEA-10804 (missing): before a pilot, run every arm end to end on the study build through the outcome checker,
  with a request-hash test and interval-method minimum checks.
- R-IDEA-10807 (missing): count a lesson as addressed only when its named check passed on the build that uses it.
- R-IDEA-10831 (partly done), R-IDEA-10832 (partly done): entry follow-ups and redesigns before reuse (corpus source,
  split route, velocity relation, cluster minimum, independent key finder).
- R-IDEA-10803 (missing): a manuscript section on what RC1 could not show and the rule each lesson becomes.
- R-IDEA-10834 (missing): two possible later methods papers, each a separate decision.
- R-IDEA-10840 (missing): a version 2 research ledger schema with a read-only check.
