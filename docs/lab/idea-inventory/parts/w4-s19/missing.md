# w4-s19 missing and partly-done ideas

Slice w4-s19 (19 literature red-team and review files, pin f91f77541). Rows grouped by theme; full text in ideas.tsv.

## Originality and similarity screening
- R-IDEA-21900 (missing): screen LLM-written themes and progressions for memorised melodies; the screen covers references only.
- R-IDEA-21902 (missing): show a base rate of ordinary borrowing beside each screen result so a flag can be read.
- R-IDEA-21903 (partly done): provenance labels are user declarations; label them unverified in reports.
- R-IDEA-21939 (partly done): report detector, window and measured error with every similarity flag.

## Plan format, decoding and repair
- R-IDEA-21911, R-IDEA-21961 (missing): grammar- or schema-constrained decoding of MGL against post-hoc validation; no path exists.
- R-IDEA-21912 (missing): measure whether strict MGL lowers plan quality against a freer plan format.
- R-IDEA-21919 (partly done): count reply-format failures apart from content failures; fence extraction exists.
- R-IDEA-21941 (missing): let the LLM check easily verifiable omissions before compile.
- R-IDEA-21965 (partly done): label one product repair turn against two benchmark turns in reported figures (MG-806 pending).

## Revision loop and critic soundness
- R-IDEA-21914, R-IDEA-21922 (partly done): separate self-feedback and critique content from external verification plus resampling.
- R-IDEA-21957, R-IDEA-21958 (partly done): stop gating on gameable or misassigned metrics; theme recurrence and energy arc still pending (MG-1058, MG-1104, MG-1070).
- R-IDEA-21966 (missing): let a repair loop dispute an alert it judges false rather than being forced to resolve every alert.
- R-IDEA-21956 (partly done): detect bounded edits that apply cleanly at the wrong place (MG-771 pending).

## Engine rules and musical measures
- R-IDEA-21952 (missing): tell the musician which rules hold by construction and which are only optimised, with soft-rule violation counts.
- R-IDEA-21913, R-IDEA-21934, R-IDEA-21940 (partly done): measure realised structure, variation and form adherence, not only plan requests.
- R-IDEA-21935 (missing): check whether register bounds reduce collisions and crossings.
- R-IDEA-21936, R-IDEA-21937, R-IDEA-21949, R-IDEA-21950, R-IDEA-21951 (partly done): coupling as ranges, humanised timing, timbre-aware crossing, rhythm alignment against other parts, soft tempo ranges.
- R-IDEA-21938 (partly done): person-set album order arcs.

## Reproducibility and export
- R-IDEA-21906, R-IDEA-21943 (partly done): publish output hashes of the seeded path; claim reproducibility only per verified run.
- R-IDEA-21916 (missing): test whether local Qwen repeats under greedy decoding.
- R-IDEA-21927, R-IDEA-21947 (partly done): check exported MIDI in other programs; score export losses per dimension.
- R-IDEA-21926 (partly done): crash fault-injection of the song store.

## Providers, budget and privacy
- R-IDEA-21920 (partly done): several prompt wordings per evaluation.
- R-IDEA-21921 (missing): compare cost per song, not per token.
- R-IDEA-21930, R-IDEA-21931, R-IDEA-21960 (partly done): keyed idempotent resend; show reservation bounds spend; tokenizer-based input bound.
- R-IDEA-21959 (partly done): refuse to send when the served model changes (MG-1155 pending).
- R-IDEA-21929 (partly done): state full-plan disclosure after consent and measure plan personal content.
- R-IDEA-21954 (missing): measure LM Studio prompt-log default on Windows.
- R-IDEA-21925 (partly done): rebase stale non-conflicting proposals.

## Study design and reporting
- R-IDEA-21908 (partly done): report each negative result.
- R-IDEA-21918, R-IDEA-21962 (missing): budget-matched single agent against role agents; which roles gatekeep.
- R-IDEA-21964 (missing): crossed model-by-harness design.
