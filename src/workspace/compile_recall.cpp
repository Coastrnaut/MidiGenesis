// MG-3053: see include/midigenesis/workspace/compile_recall.h.
#include "midigenesis/workspace/compile_recall.h"

#include <algorithm>
#include <tuple>
#include <vector>

#include "midigenesis/core/project.h"

namespace mg::ws {

Status validateCompileRecall(const CompileRecall& r) {
    auto bad = [](std::string m) { return Status::fail("ws.service.recall", std::move(m)); };
    if (r.source.empty() || r.source.size() > kMaxRecallSourceBytes)
        return bad("the source identity must be 1 to " + std::to_string(kMaxRecallSourceBytes) + " bytes");
    for (unsigned char c : r.source)
        if (c < 0x20 || c == 0x7F) return bad("the source identity holds a control character");
    if (r.input.empty() || r.input.size() > kMaxRecallInputBytes)
        return bad("the compiled input must be 1 to " + std::to_string(kMaxRecallInputBytes) + " bytes");
    return okStatus();
}

std::string canonicalEventDigest(const Composition& score) {
    std::string text = "ppq=" + std::to_string(score.timeMap.ppq()) + "\n";
    for (std::size_t t = 0; t < score.tracks.size(); ++t) {
        const Track& tr = score.tracks[t];
        text += "track " + std::to_string(t) + " ch=" + std::to_string(tr.channel) + " prog=" + std::to_string(tr.program) + "\n";
        std::vector<std::tuple<Tick, int, Tick, int>> notes;
        notes.reserve(tr.notes.size());
        for (const Note& n : tr.notes) notes.emplace_back(n.start, n.pitch, n.duration, n.velocity);
        std::sort(notes.begin(), notes.end());
        for (const auto& [start, pitch, duration, velocity] : notes)
            text += std::to_string(start) + " " + std::to_string(duration) + " " + std::to_string(pitch) + " " + std::to_string(velocity) + "\n";
    }
    return sha256Hex(text);
}

}  // namespace mg::ws
