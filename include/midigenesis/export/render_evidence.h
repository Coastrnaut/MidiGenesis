#pragma once
// MG-2965 (rule-8 addition to MG-098, R-IDEA-6202): render evidence. One song rendered twice with one backend and the same
// options; the report records the instruments (backend name, SoundFont name, SHA-256 and licence) and a fingerprint of each
// render, and says whether the two are the same. Qt-free, no file, network or provider access. Contract:
// specs/2965-mg-2965-additions-mg-098-eng/contracts/render-evidence.md.
#include <cstdint>
#include <optional>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/export/package.h"

namespace mg::exporter {

inline constexpr const char* kRenderEvidenceSchema = "mg.render_evidence/1";
inline constexpr const char* kRenderNotReproducible = "the second render differs from the first";

struct RenderFingerprint {
    std::string sha256;  // of the interleaved 32-bit float samples, each in little-endian byte order
    int sampleRate = 0;
    int channels = 0;
    std::uint64_t frames = 0;
};

struct RenderEvidence {
    std::string backend;                   // the name recorded with renders of this song (SynthBackend::nameFor)
    std::optional<SoundFontUse> soundFont;  // none for the oscillator
    RenderFingerprint first, second;
    bool reproducible = false;              // equal fingerprints and equal frame counts
    std::string reason;                     // "" when reproducible, else kRenderNotReproducible
    // {schema, backend, soundfont: null | {name, sha256, licence}, renders: [{sha256, sample_rate, channels, frames} x 2],
    //  reproducible, reason}; no paths, no time stamps.
    Json toJson() const;
};

RenderFingerprint renderFingerprint(const audio::Buffer& b);
// Renders `song` twice with `backend` and `opt`. A render error is returned unchanged; no partial report is made.
Result<RenderEvidence> renderEvidence(const SynthBackend& backend, const Composition& song, const audio::RenderOptions& opt);

}  // namespace mg::exporter
