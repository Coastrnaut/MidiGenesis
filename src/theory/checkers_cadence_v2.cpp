// MG-877 cadence entry point for theory definitions version 2 (V13 pre/1). Wraps the unchanged MG-753 checker.
#include "midigenesis/theory/checkers_cadence_v2.h"

#include <algorithm>
#include <set>

#include "midigenesis/theory/preprocess_v2.h"

namespace mg::theory {
namespace {

bool pitched(const Track& t) { return t.channel != 9 && t.role != TrackRole::Drums && t.role != TrackRole::Percussion; }

}  // namespace

Result<CadenceV2Result> checkCadencesDefinitionsV2(const Composition& c, const CadenceV2Options& o) {
    if (!o.preprocessing.empty() && o.preprocessing != kPreprocessingPre1)
        return Result<CadenceV2Result>::fail("theory.notes_invalid", "unknown preprocessing step " + o.preprocessing);
    if (o.input == CheckInput::Performed && o.preprocessing != kPreprocessingPre1)
        return Result<CadenceV2Result>::fail("theory.preprocessing_missing",
                                             "performed input " + (c.title.empty() ? std::string("(untitled)") : c.title) +
                                                 " needs the declared preprocessing step pre/1 (theory definitions version 2 V13)");
    CadenceOptions base = o.base;
    base.quantisationGuard = QuantisationGuard::V2;
    CadenceV2Result out;
    if (o.preprocessing != kPreprocessingPre1) {
        auto r = checkCadences(c, base);
        if (!r.ok()) return Result<CadenceV2Result>::fail(r.error().code, r.error().message);
        out.result = std::move(r.value());
        return out;
    }
    Composition copy = c;
    const int ppq = copy.timeMap.ppq() > 0 ? copy.timeMap.ppq() : 480;
    for (auto& t : copy.tracks) {
        if (!pitched(t)) continue;
        std::stable_sort(t.notes.begin(), t.notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
        std::vector<VoiceNote> vn;
        for (const auto& n : t.notes) vn.push_back({n.start, n.duration, n.pitch});
        const auto r = applyPre1(vn, ppq);
        std::set<Tick> offStarts;  // note starts only (research 2026-12-26): a performed note may end anywhere
        for (std::size_t i = 0; i < t.notes.size(); ++i) {
            t.notes[i].start = r.notes[i].onset;
            t.notes[i].duration = r.notes[i].duration;
            if (!snapOnsetPre1(t.notes[i].start, ppq)) offStarts.insert(t.notes[i].start);
        }
        out.offGridNotes += offStarts.size();
    }
    auto r = checkCadences(copy, base);
    if (!r.ok()) return Result<CadenceV2Result>::fail(r.error().code, r.error().message);
    out.result = std::move(r.value());
    out.preprocessing = kPreprocessingPre1;
    return out;
}

Json toJson(const CadenceV2Result& r) {
    Json j = toJson(r.result);
    JsonObject o = j.asObject();
    o["definitions_version"] = 2;
    o["definitions_sha256"] = kTheoryDefinitionsV2Sha256;
    if (!r.preprocessing.empty()) {
        o["preprocessing"] = r.preprocessing;
        o["off_grid_notes_after_pre1"] = Json(static_cast<std::uint64_t>(r.offGridNotes));
    }
    return Json(std::move(o));
}

}  // namespace mg::theory
