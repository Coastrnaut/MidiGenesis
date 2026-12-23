# Data model: MG-4052

No stored data changes. In memory, per InstrumentPreviewPanel:

| Field | Meaning |
|---|---|
| res_ | the current backend result (MG-294, MG-514): backend, code, banner, fingerprint and licence when FluidSynth is used |
| lastSettings_ | the library, SoundFont path, source and gain of the last resolution (used by the check) |
| seen_ | the SoundFont's fingerprint at the last resolution, or "missing:<code>", or empty when nothing is checked (no library, no SoundFont, oscillator chosen) |

Transitions at each use: seen_ empty → nothing. Fingerprint now == seen_ → nothing. Otherwise → resolve with lastSettings_
(res_ and seen_ replaced, banner and status set, backendChanged emitted).
