# Contract: audio level per bar

`std::vector<BarAudioLevel> mg::exporter::barAudioLevels(const Composition& song, const audio::Buffer& render)`
`Result<AudioLevelMeasurement> mg::exporter::measureAudioLevel(const Composition& song, const SynthBackend& backend,
audio::RenderOptions options = {})`: sets `respectMute = false`; errors `audio_level.no_soundfont` ("Audio level needs
the FluidSynth render with an approved SoundFont: <reason>") when the backend is unavailable or has no SoundFont, and
`audio_level.render_failed` ("Audio level not measured: <reason>") when the render fails.
`std::string AudioLevelMeasurement::settingsText()`: "Render: <backend>; SoundFont <name> (<sha256 first 12>); <rate>
Hz; master gain <g>; limiter on|off; tail <t> s; all tracks".
`kAudioLevelCaption` = "audio level of this render, not listener energy".

GUI `AudioLevelView` (object name `audioLevelView`): `audioLevelCaption`, `audioLevelMeasure` ("Measure audio
level"), `audioLevelSettings`, `audioLevelStatus`, `audioLevelCurve`, `audioLevelList` (lines "bar N: -12.0 dBFS" or
"bar N: silent"). Out of date text: "Out of date: the song changed since this render; measure again."
