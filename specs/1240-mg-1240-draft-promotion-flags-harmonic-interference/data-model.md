# Data model: MG-1240

HarmonicInterference
- kind: "harmonic_interference"
- track: StableId, trackName: string
- bars: sorted 1-based bars
- draftChords, mainChords: per bar (same order as bars), list of chord symbols ("" list = no chord)
- key: "harmonic_interference:<track id>"

Rules
- changedBars = bars b where symbols(base,b) != symbols(current,b) and symbols(incoming,b) == symbols(base,b).
- written(track) = notes of incoming track (channel != 9) whose id is absent in base or whose pitch/start/duration differ.
- merged part: stagePromotion passes the draft with only the notes the merge applied (StagedMerge.applied, renumbered ids
  resolved), so tracks and bars outside the merge give no finding.
- finding per track where some written note sounds in a changedBars bar; bars = those bars.

StagedPromotion.interference: vector<HarmonicInterference>, sorted by track id.
PromotionStageOptions.checkHarmony: bool, default true.
