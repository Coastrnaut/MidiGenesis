// See export/render_evidence.h (MG-2965).
#include "midigenesis/export/render_evidence.h"

#include <bit>
#include <cstdint>
#include <string>

#include "midigenesis/core/project.h"

namespace mg::exporter {

RenderFingerprint renderFingerprint(const audio::Buffer& b) {
    std::string bytes;
    bytes.reserve(b.samples.size() * 4);
    for (float v : b.samples) {
        const auto u = std::bit_cast<std::uint32_t>(v);
        for (int shift = 0; shift < 32; shift += 8) bytes.push_back(static_cast<char>((u >> shift) & 0xffu));
    }
    RenderFingerprint f;
    f.sha256 = sha256Hex(bytes);
    f.sampleRate = b.sampleRate;
    f.channels = b.channels;
    f.frames = static_cast<std::uint64_t>(b.frames());
    return f;
}

Result<RenderEvidence> renderEvidence(const SynthBackend& backend, const Composition& song, const audio::RenderOptions& opt) {
    auto first = backend.render(song, opt);
    if (!first) return first.error();
    auto second = backend.render(song, opt);
    if (!second) return second.error();
    RenderEvidence e;
    e.backend = backend.nameFor(song, opt);
    e.soundFont = backend.soundFont();
    e.first = renderFingerprint(first.value());
    e.second = renderFingerprint(second.value());
    e.reproducible = e.first.sha256 == e.second.sha256 && e.first.frames == e.second.frames;
    if (!e.reproducible) e.reason = kRenderNotReproducible;
    return e;
}

Json RenderEvidence::toJson() const {
    Json j = Json::object();
    j["schema"] = kRenderEvidenceSchema;
    j["backend"] = backend;
    if (soundFont) {
        Json s = Json::object();
        s["name"] = soundFont->name;
        s["sha256"] = soundFont->sha256;
        s["licence"] = soundFont->licence;
        j["soundfont"] = s;
    } else {
        j["soundfont"] = Json();
    }
    Json renders = Json::array();
    for (const RenderFingerprint* f : {&first, &second}) {
        Json r = Json::object();
        r["sha256"] = f->sha256;
        r["sample_rate"] = Json(static_cast<std::int64_t>(f->sampleRate));
        r["channels"] = Json(static_cast<std::int64_t>(f->channels));
        r["frames"] = Json(f->frames);
        renders.push(r);
    }
    j["renders"] = renders;
    j["reproducible"] = reproducible;
    j["reason"] = reason;
    return j;
}

}  // namespace mg::exporter
