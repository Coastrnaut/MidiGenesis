#pragma once
// MG-3522: the small record beside a sound file made with a SoundFont. It names the SoundFont (file name and SHA-256)
// and the licence text recorded when it was approved, or "unknown", and it names the sound file by SHA-256 and size,
// so a record that sits beside another sound file is found. Qt-free, no I/O except writeSoundFontRecord, no time stamp,
// no folder path. Contract: specs/3522-mg-3522-audio-export-soundfont-licence/contracts/soundfont-record.md.
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/export/package.h"

namespace mg::exporter {

inline constexpr const char* kSoundFontRecordSchema = "midigenesis.soundfont_record/1";
inline constexpr const char* kSoundFontRecordSuffix = ".soundfont.json";  // "<sound file name>.soundfont.json"
inline constexpr std::size_t kSoundFontLicenceMaxBytes = 65536;          // longer text is cut there (licence_truncated)

// The record text: canonical JSON (sorted keys, indent 1, final newline). Equal inputs give equal bytes.
std::string soundFontRecordText(const SoundFontUse& use, const std::string& rendererName, const std::string& soundFileName,
                                const std::vector<std::uint8_t>& soundBytes);
// OK when the record names these sound bytes (SHA-256 and size). Errors: soundfont_record.mismatch (another sound file;
// the message names both), soundfont_record.invalid (not a record of this schema).
Status checkSoundFontRecord(const std::string& recordText, const std::vector<std::uint8_t>& soundBytes);
// Writes "<soundPath>.soundfont.json" atomically when `backend` plays a SoundFont; does nothing otherwise (no file, no
// change). Error soundfont_record.io.
Status writeSoundFontRecord(const SynthBackend& backend, const std::string& rendererName, const std::string& soundPath,
                            const std::vector<std::uint8_t>& soundBytes);

}  // namespace mg::exporter
