# W3 slice 03: missing and partly-done ideas

Pin f91f77541. Rows come from ideas.tsv in this folder. The six files are versions v6 and v6.5 to v6.9 of one study design (b105 part 1, the 400 USD GEN vs P+ study), so each idea is listed once with sources in every version that holds it. The design's money rules (pots X, D and V, the n_G formula, billing pauses, key headroom, the tax basis and the allowance grid) are funding and spend items and get no idea rows here.

## Generating a song (what the model is asked to write and how it is checked)

- R-IDEA-10304 (missing): nothing checks that each 8-bar span of a song has at least one sounding note-on. A song can pass with a silent span, and the model gets no issue text telling it so.
- R-IDEA-10301 (partly done): validation exists and `window_check_draft` is a model-callable tool in real_validation. There is no harness mode that feeds the full issue text back as a plain user turn after every draft, the same for tool and no-tool routes.
- R-IDEA-10302 (partly done): curated per-role tool subsets exist. The census that rejects planted over-cap, hidden-state, hidden-range and write-capable helpers, or a readable earlier candidate, is not built (named as MG-1133 work).
- R-IDEA-10308 (partly done): the provider layer maps the API refusal stop reason. Nothing shows that refusal-like text without that signal goes to the ordinary repair path.
- R-IDEA-10311 (partly done): local pacing and bounded rate-limit retries exist. Pacing from the provider's rate-limit headers, with a 429 treated as a stop and never a key switch, does not.
- R-IDEA-10317 (partly done): the profile extraction and manifest scripts exist. The 40-path-per-arm zero-send run on the candidate binary waits on the MG-1127 mock adapter.

## Exporting and checking the MIDI

- R-IDEA-10305 (partly done): the SMF contract oracle and the NE5 multiset rebuild exist as tests. No single checker reports the eight file checks Q1-Q8 by name for one exported song. MG-1037 and MG-1038 are still pending.
- R-IDEA-10306 (partly done): the Q10 lineage checker and planted sidecars exist in tests. The product writes no per-note origin sidecar, so a musician cannot see which notes the model wrote and which an engine filled.

## Recovering from crashes and outages

- R-IDEA-10313 (partly done): the project lock records the holder's process id. Stale-lock takeover after replay, and halting with no send on a corrupt journal, have no fixtures (RP-202 pending).
- R-IDEA-10312 (missing): no code reads a provider status feed or counts consecutive transport or 5xx failures as an outage, and none applies a restart rule.

## Experiment and repository tooling

- R-IDEA-10314 (missing): there is no fresh, isolated workspace per study cell with a hashed clean listing and unreadable earlier candidates. The design lists it as an engineering prerequisite without an MG id.
- R-IDEA-10324 (partly done): the LF rule in .gitattributes covers only the h1-record folder. The b105 design files have no rule, so a Windows checkout may not hash like the blob.
