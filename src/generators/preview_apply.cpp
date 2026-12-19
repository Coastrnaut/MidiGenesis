// MG-1608 exact preview apply. See midigenesis/generators/preview_apply.h.
#include "midigenesis/generators/preview_apply.h"

#include <algorithm>
#include <string>
#include <tuple>
#include <vector>

namespace mg::gen {
namespace {

auto noteKey(const Note& n) { return std::make_tuple(n.start, n.pitch, n.duration, n.velocity); }

std::vector<Note> canonical(std::vector<Note> notes) {
    std::sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return noteKey(a) < noteKey(b); });
    return notes;
}

}  // namespace

Result<PreviewApplyReport> applyPreviewExact(Composition& song, const StrategyPreview& preview, StableId target) {
    Pipeline pipe = preview.pipeline;
    if (pipe.outputs.size() != 1) return Error{"preview.differs", "the preview does not hold exactly one output"};
    if (target != 0) {
        const Track* t = nullptr;
        for (const auto& trk : song.tracks)
            if (trk.id == target) t = &trk;
        if (!t) return Error{"pipeline.unknown_track", "no track with id " + std::to_string(target)};
        pipe.outputs[0].track = target;
        pipe.outputs[0].role = t->role;
    }
    Composition work = song;
    const StableId firstNew = work.nextId;
    auto applied = applyPipeline(work, pipe, preview.result);
    if (!applied) return applied.error();
    const ApplyOutputReport out = applied->outputs.at(0);
    std::vector<Note> written;
    if (const Track* t = work.findTrack(out.track))
        for (const auto& n : t->notes)
            if (n.id >= firstNew) written.push_back(n);
    const std::vector<Note> want = canonical(preview.notes);
    written = canonical(std::move(written));
    std::size_t changed = 0;
    for (std::size_t i = 0; i < std::min(want.size(), written.size()); ++i)
        if (noteKey(want[i]) != noteKey(written[i])) ++changed;
    changed += want.size() > written.size() ? want.size() - written.size() : written.size() - want.size();
    if (out.dropped || out.clipped || changed) {
        return Error{"preview.differs", std::to_string(out.dropped) + " previewed notes would be dropped and " + std::to_string(out.clipped) +
                                            " shortened (" + std::to_string(changed) + " of " + std::to_string(want.size()) +
                                            " would differ from the preview); nothing was written - preview again"};
    }
    PreviewApplyReport rep;
    rep.apply = std::move(applied).take();
    rep.track = out.track;
    rep.notes = written.size();
    song = std::move(work);
    return rep;
}

}  // namespace mg::gen
