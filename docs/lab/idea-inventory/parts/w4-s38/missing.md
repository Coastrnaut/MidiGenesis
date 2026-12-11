# w4-s38 missing and partly done

## Paper evidence and screening
- R-IDEA-23800 (missing): eight opposing C20 works were excluded only because no copy was retrieved; list them as unread contrary evidence.
- R-IDEA-23801 (missing): the C20 screen labels one work differently across reasons and preprint versions; add a consistency check.
- R-IDEA-23825 (partly done): the literature search client should refuse keyless, HTTP and over-limit calls and keep raw responses; only bearer-key reruns and throttling exist.

## Model runs and provenance
- R-IDEA-23802 (partly done): offline seed variance exists; no repeated-run spread for Claude or local Qwen at fixed settings.
- R-IDEA-23803 (partly done): the model id is pinned and recorded, but nothing refuses to send when the served id changes.
- R-IDEA-23804 (missing): local runs do not record quantisation, runtime version or weights checksum.
- R-IDEA-23824 (partly done): latency and served model are recorded; capabilities are declared, not probed.
- R-IDEA-23813 (partly done): per-role providers exist; no warning when the critic shares the generator's model family.

## Briefs and generation quality
- R-IDEA-23805 (missing): brief adherence is not reported by number of simultaneous targets.
- R-IDEA-23806 (partly done): no accuracy measure for LLM extraction of targets from prose briefs, and no confirm step.
- R-IDEA-23808 (partly done): no per-phrase check for a lengthened final note and cadential harmony.
- R-IDEA-23810 (missing): no budget-matched single-agent comparison with the role pipeline.

## Editing and recovery
- R-IDEA-23811 (partly done): the workspace refuses every stale base, even disjoint edits; rebase exists only in orchestration.
- R-IDEA-23812 (partly done): no agreement-checked labelling of failures in musical tool traces, no replay from the faulty step.
- R-IDEA-23814 (partly done): no per-edit report of non-target changes when no lock is set.
- R-IDEA-23817 (partly done): save path tested with process kills only, not fsync failure or power loss.
- R-IDEA-23819 (missing): no archive transfer test between two machines.
- R-IDEA-23820 (partly done): newer-version archives in older apps untested; no bundled MIDI copy.

## Privacy
- R-IDEA-23822 (missing): offline-default check uses in-process counters, not OS packet capture.
- R-IDEA-23823 (partly done): imported text (names, markers, lyrics) sent in prompts is not delimited or screened for instructions.
