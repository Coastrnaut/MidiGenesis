# w4-s18 missing and partly done ideas (red-team records C11-C18)

Pin f91f77541. Nine files, all read in full. Most rows repeat ideas already in the inventory; each row names its duplicates.

## Model providers and AI calls
- R-IDEA-21801 (partly done): compare local and remote models over several brief wordings and repeats. Paraphrase templates exist, but matched provider comparisons do not use them.
- R-IDEA-21802 (partly done): record hardware, cache state and load beside local-model latency. Runtime and quantisation are already recorded.
- R-IDEA-21803 (missing): label hidden reasoning tokens as reported by the provider, and give cost per song rather than per token.
- R-IDEA-21804 (partly done): run empirical capability probes. The fingerprint check exists, but every record says not_probed.
- R-IDEA-21805 (partly done): report MGL format failures both separately and inside each model's results. Separate counting is ledgered (MG-1128).
- R-IDEA-21806 (missing): run the same open weights both locally and through a hosted provider, so locality is not confounded with the model.
- R-IDEA-21807 (missing): on third-party compatible endpoints, mark the served model name as an unverified claim.

## Budget, recovery and completion
- R-IDEA-21809 (partly done): the share precheck exists. Still missing are the behaviour when a share runs out mid-plan and adaptive or work-conserving allocation.
- R-IDEA-21810 (partly done): no-resend is implemented and tested. Still missing are a measurement of how much work it leaves incomplete (MG-777/778 pending) and a delayed resend the person can see and approve.
- R-IDEA-21811 (partly done): check that every role answer is complete against the workspace state (sections and bars). Today this check exists only in the evidence tool.

## Metrics, bands and selection
- R-IDEA-21814 (partly done): bands should name their reference corpus and say whether they depend on the encoding. When no matched reference exists, show 'no matched reference'.
- R-IDEA-21815 (partly done): limit the search pool size and confirm gains on a held-out measure.
- R-IDEA-21816 (partly done): seed intervals exist. Still missing is the smallest difference each metric can detect at a given sample size.
- R-IDEA-21820 (partly done): chord-relative ratios need human bands with the same measure definition (like for like), and should never be maximised.
- R-IDEA-21822, R-IDEA-21831 (partly done): repetition measures should tell loops from planned returns, and need a per-style recurrence ceiling.
- R-IDEA-21824, R-IDEA-21825 (partly done, missing): cross-part metrics need shuffled-pairing and real-music anchors, and engine alignment should be labelled as conformance. No study yet measures part-to-part coordination.

## Timing, velocity and sound
- R-IDEA-21826, R-IDEA-21829 (partly done): give sources for the style timing ranges, add notes on genre-label quality, and use the wording 'fidelity to a reference'.
- R-IDEA-21827, R-IDEA-21835 (partly done): velocity, energy and palette checks should state that they assume one named SoundFont and measure program numbers or velocity, not heard timbre or loudness.
- R-IDEA-21828 (partly done): add per-style limits on humanised microtiming.
- R-IDEA-21823 (missing): warn when parts that overlap in register also share a GM timbre family.

## Form and plans
- R-IDEA-21832 (partly done): seam reports should say that a pass means conformance to the declared convention.
- R-IDEA-21834 (missing): compare TENSION curves written by the LLM with style template curves.
