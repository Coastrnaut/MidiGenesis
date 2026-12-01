# Contract: instrument source (MG-514)

Core: `midigenesis/export/instrument_source.h`
- `instrumentSourceName`
- `instrumentSourceFromName` (`instrument.bad_source`)
- `approvedSoundFonts`
- `describeRights`
- `decideInstrumentSource` (see the data-model table)

Qt: `midigenesis/qt/fluidsynth_loader.h`
- `AudioBackendSettings::source` (`exporter::InstrumentSource`, persisted as `audio/instrumentSource`)
- `BackendResolution` adds `requested`, `fellBack`, `banner`, `soundFontLicense` and `soundFontApprover`
- `std::vector<exporter::SoundFontRights> approvedSoundFonts(const QStringList& manifestFiles)`

GUI object names, each with an accessible name:
- `instrumentSource` (items: automatic, oscillator, fluidsynth as item data)
- `instrumentFallback` (hidden unless `fellBack`)
- `soundFontRights`
- `approvedSoundFonts`
