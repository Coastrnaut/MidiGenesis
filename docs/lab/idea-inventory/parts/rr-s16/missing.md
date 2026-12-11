# rr-s16: missing and partly-done ideas

Slice rr-s16 (pin f91f77541): docs/lab/round6/experiments-r6.md and docs/lab/round6/inventory.md, both read in full.
Rows are in ideas.tsv. Most rows from these two files are now implemented or ledgered as Round 6 features. The rows below are what is still open.

## Generate (plan and model path)

- R-IDEA-31648 (missing): MGL has no genre statement, so an LLM-written plan cannot carry the brief's genre. The plan route and the parser route treat genre differently.
- R-IDEA-31661 (missing): plan requests are free text that is checked after the reply. The MGL grammar exists (MG-724) but is never sent as a decoding constraint.
- R-IDEA-31665 (partly done): brief and recurrence checks exist outside plan lint (MG-668, MG-671, MG-674). The lint and repair turn still pass a plan that cannot meet the brief's form.
- R-IDEA-31625 (partly done): autonomous runs use measured stop rules, but the full-song workflow still stops critique at a fixed 0..3 rounds.
- R-IDEA-31696 (missing): evolve.search caps (population 16, evaluations 64) keep pools too small for Pareto retention to matter.
- R-IDEA-31695 (partly done): QD search is reachable (`studio lab qd`), but the similarity measure is not yet validated (E32 pending).

## Hear (checks a musician reads)

- R-IDEA-31645 (missing): the realised-key check has no low-confidence marker for short or ambiguous passages.
- R-IDEA-31673 (missing): there is no upper "too much" alarm for chord-tone fit, although snap steering pushes towards 1.0.
- R-IDEA-31672 (partly done): bands come from listed literature numbers. Musicians cannot derive bands from their own lawful MIDI folder (MG-1117 pending).

## Edit (workspace contracts)

- R-IDEA-31652 (partly done): candidates are rebased, but a stale disjoint direct edit is still refused and has to be prepared again.
- R-IDEA-31608 (partly done): a part written against an older harmony commits on the same branch without a warning. Only the merge/promote semantic list flags it.
- R-IDEA-31685 (partly done): replaceRegion drops overlapping same-pitch notes without listing them in the edit result.
- R-IDEA-31679 (partly done): role proposals are checked for scope and locks, not for adherence to the plan. No plan-perturbation ablation exists.
- R-IDEA-31681 (partly done): critique statements are checked against facts (MG-747). Role findings need not cite a tool-result id.
- R-IDEA-31688 (partly done): promote and merge are scriptable (MG-654, MG-690). No experiment measures the merge conflict rate.

## Export and recover

- R-IDEA-31610 (partly done): no product MusicXML import. The only reader is in the evidence audit tool.
- R-IDEA-31612 (missing): no independent third-party reader checks the exported MIDI.
- R-IDEA-31698 (partly done): history search and provenance badges exist, but no diff of two revisions' provenance.

## Provider and privacy

- R-IDEA-31691 (partly done): a served-model mismatch is recorded but not refused. Capability probes are always `not_probed`.
- R-IDEA-31690 (missing): no relay or user-content audit of the allowlisted hosts.

## Research arms and accounting (no product change implied)

- R-IDEA-31658 (partly done), R-IDEA-31660 (missing), R-IDEA-31678 (missing): there are no live model arms, no direct-notes arm and no single-agent or uncoordinated-roles arm. Only recorded-data reanalysis is registered.
- R-IDEA-31680 (partly done): the seeded-fault set exists (MG-681), but the three-arm LLM diagnosis study does not.
- R-IDEA-31683 (partly done): failures in tool-loop traces are not classified with coded categories.
- R-IDEA-31692 (missing): no spread over prompt wordings, repeats or local runtime and quantisation settings is reported.
- R-IDEA-31666 (missing): nobody has counted how many constraints hold by construction and how many only by checks.
- R-IDEA-31699 (missing): there is no base-rate overlap audit of LLM-planned outputs against the project's own fixtures.
- R-IDEA-31677 (partly done): the paper-side wording fixes are owned by research and were not checked here.
