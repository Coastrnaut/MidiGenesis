# Contract: energy candidate

`Result<EnergyCandidate> mg::arrange::makeEnergyCandidate(const Composition& song, std::size_t section, double target)`

Errors (code: message):
- `energy.bad_section`, `energy.locked`: as requestEnergyGeneration.
- `energy.not_above`: "The target is not above the measured energy; nothing to raise."
- `energy.no_material`: "No notes in this section can be changed."
- `energy.no_headroom`: "This section cannot get louder or busier without changing the energy scale."

`double mg::arrange::sectionMeasuredEnergy(const Composition& song, int startBar, int endBar, double scale)`: mean of
the bars' raw values divided by `scale` (0 when scale is 0).

GUI: `EnergyCandidateBox` (object name `energyCandidateBox`) shows "<label>: measured <before> now, <after> in the
candidate (target <target>)" plus "reached X of target Y" when short; buttons `energyCandidateAccept` ("Accept") and
`energyCandidateDiscard` ("Discard"). Accept applies "Energy candidate: <label>" as one undo step or, when the song's
fingerprint differs, shows "The song changed since this candidate was made; request it again." Refusals appear in the
box's status label.
