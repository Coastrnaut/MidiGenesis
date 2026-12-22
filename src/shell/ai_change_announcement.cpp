#include "midigenesis/shell/ai_change_announcement.h"

#include <algorithm>
#include <iterator>
#include <tuple>

namespace mg::shell {
namespace {

auto key(const Note& n) {
    return std::tie(n.start, n.pitch, n.duration, n.velocity, n.id, n.articulation, n.locked, n.releaseVelocity, n.motifId);
}
bool less(const Note& a, const Note& b) { return key(a) < key(b); }

// Notes of `a` with no equal note in `b`, and the other way round.
std::vector<Note> changedNotes(std::vector<Note> a, std::vector<Note> b) {
    std::sort(a.begin(), a.end(), less);
    std::sort(b.begin(), b.end(), less);
    std::vector<Note> out;
    std::set_symmetric_difference(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(out), less);
    return out;
}

std::string trackName(const Track& t, std::size_t index) {
    return t.name.empty() ? "Track " + std::to_string(index + 1) : t.name;
}

}  // namespace

AiChangeFacts aiChangeFacts(const Composition& before, const Composition& after, std::string role, std::string author,
                            std::uint64_t version) {
    AiChangeFacts f{std::move(role), {}, 0, 0, std::move(author), version};
    Tick first = -1, last = -1;
    auto take = [&](const std::vector<Note>& notes, const std::string& name) {
        if (notes.empty()) return;
        f.tracks.push_back(name);
        for (const Note& n : notes) {
            if (first < 0 || n.start < first) first = n.start;
            const Tick endTick = n.duration > 0 ? n.end() - 1 : n.start;
            if (last < 0 || endTick > last) last = endTick;
        }
    };
    auto findById = [](const Composition& c, StableId id) -> const Track* {
        for (const Track& t : c.tracks)
            if (t.id == id) return &t;
        return nullptr;
    };
    for (std::size_t i = 0; i < after.tracks.size(); ++i) {
        const Track& t = after.tracks[i];
        const Track* old = t.id != 0 ? findById(before, t.id) : (i < before.tracks.size() ? &before.tracks[i] : nullptr);
        take(changedNotes(old ? old->notes : std::vector<Note>{}, t.notes), trackName(t, i));
    }
    for (std::size_t i = 0; i < before.tracks.size(); ++i) {  // tracks the change removed
        const Track& t = before.tracks[i];
        const bool kept = t.id != 0 ? findById(after, t.id) != nullptr : i < after.tracks.size();
        if (!kept) take(t.notes, trackName(t, i));
    }
    if (first >= 0) {
        f.firstBar = after.timeMap.tickToBar(first).bar + 1;
        f.lastBar = after.timeMap.tickToBar(last).bar + 1;
    }
    return f;
}

std::string aiChangeAppliedText(const AiChangeFacts& f) {
    std::string what;
    if (f.tracks.empty() || f.firstBar == 0) {
        what = "song settings";
    } else {
        const std::size_t shown = std::min<std::size_t>(f.tracks.size(), 3);
        for (std::size_t i = 0; i < shown; ++i) {
            if (i > 0) what += (i + 1 == shown && f.tracks.size() <= 3) ? " and " : ", ";
            what += f.tracks[i];
        }
        if (f.tracks.size() > 3) what += " and " + std::to_string(f.tracks.size() - 3) + " more";
        what += f.firstBar == f.lastBar ? ", bar " + std::to_string(f.firstBar)
                                        : ", bars " + std::to_string(f.firstBar) + "-" + std::to_string(f.lastBar);
    }
    std::string text = "AI change applied: " + (f.role.empty() ? std::string("AI role") : f.role) + " changed " + what +
                       ", by " + (f.author.empty() ? std::string("offline engines") : f.author);
    if (f.version > 0) text += "; version " + std::to_string(f.version);
    return text + ". Undo reverts it.";
}

std::string aiChangeRefusedText(const std::string& role, const std::string& code, const std::string& reason) {
    std::string why = code;
    if (!reason.empty()) why += (why.empty() ? "" : " ") + reason;
    while (!why.empty() && (why.back() == '.' || why.back() == ' ')) why.pop_back();
    return "AI change not applied: " + (role.empty() ? std::string("AI role") : role) + (why.empty() ? "" : "; " + why) + ".";
}

std::string aiChangeAuthorLabel(bool offlineEngine, const std::string& provider, const std::string& model, bool mock) {
    if (offlineEngine) return "offline engines";
    std::string label = (provider.empty() ? std::string("AI provider") : provider) + " " + (model.empty() ? "unreported" : model);
    return mock ? label + " (mock)" : label;
}

}  // namespace mg::shell
