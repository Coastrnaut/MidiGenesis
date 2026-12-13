// MG-438 track management (see include/midigenesis/arrange/track_ops.h). Qt-free.
#include "midigenesis/arrange/track_ops.h"

#include <algorithm>
#include <array>
#include <set>

#include "midigenesis/core/engine_record.h"
#include "midigenesis/core/preview_sound.h"
#include "midigenesis/timeline/hierarchy.h"

namespace mg::arrange {

namespace {

Status unknown(StableId id) { return Status::fail("track.unknown", "no track with id " + std::to_string(id)); }

std::string label(const Track& t) { return "'" + t.name + "' (track " + std::to_string(t.id) + ")"; }

Status locked(const Track& t, const char* what) {
    return Status::fail("track.locked", "track " + label(t) + " is locked; unlock it to " + what);
}

std::string trim(const std::string& s) {
    const auto b = s.find_first_not_of(" \t");
    if (b == std::string::npos) return {};
    const auto e = s.find_last_not_of(" \t");
    return s.substr(b, e - b + 1);
}

bool hasControl(const std::string& s) {
    return std::any_of(s.begin(), s.end(), [](char ch) { return static_cast<unsigned char>(ch) < 0x20; });
}

Track* find(Composition& c, StableId id) {
    for (auto& t : c.tracks)
        if (t.id == id) return &t;
    return nullptr;
}
const Track* find(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        if (t.id == id) return &t;
    return nullptr;
}

bool isDrums(TrackRole r) { return r == TrackRole::Drums || r == TrackRole::Percussion; }

}  // namespace

Result<std::string> normalizeTrackName(const std::string& name) {
    std::string n = trim(name);
    if (n.empty()) return Result<std::string>::fail("track.bad_name", "a track name cannot be empty");
    if (n.size() > kMaxTrackNameBytes)
        return Result<std::string>::fail("track.bad_name", "a track name can have at most " + std::to_string(kMaxTrackNameBytes) + " bytes");
    if (hasControl(n)) return Result<std::string>::fail("track.bad_name", "a track name cannot contain control characters");
    return n;
}

Status renameTrack(Composition& c, StableId id, std::string name) {
    Track* t = find(c, id);
    if (!t) return unknown(id);
    if (t->locked) return locked(*t, "rename it");
    auto n = normalizeTrackName(name);
    if (!n) return n.error();
    if (n.value() == t->name) return Status::fail("track.no_change", "the track already has that name");
    t->name = n.value();
    return okStatus();
}

Status moveTrack(Composition& c, StableId id, std::size_t index) {
    auto it = std::find_if(c.tracks.begin(), c.tracks.end(), [&](const Track& t) { return t.id == id; });
    if (it == c.tracks.end()) return unknown(id);
    const std::size_t from = static_cast<std::size_t>(it - c.tracks.begin());
    const std::size_t to = std::min(index, c.tracks.size() - 1);
    if (from == to) return Status::fail("track.no_change", "the track is already at that position");
    Track moved = std::move(*it);
    c.tracks.erase(it);
    c.tracks.insert(c.tracks.begin() + static_cast<std::ptrdiff_t>(to), std::move(moved));
    return okStatus();
}

int chooseChannel(const Composition& c, TrackRole role, std::string* notice) {
    if (notice) notice->clear();
    if (isDrums(role)) return kPercussionChannel;
    std::array<int, 16> uses{};
    for (const auto& t : c.tracks)
        if (t.channel >= 0 && t.channel < 16) ++uses[static_cast<std::size_t>(t.channel)];
    int best = -1;
    for (int ch = 0; ch < 16; ++ch) {
        if (ch == kPercussionChannel) continue;
        if (uses[static_cast<std::size_t>(ch)] == 0) return ch;
        if (best < 0 || uses[static_cast<std::size_t>(ch)] < uses[static_cast<std::size_t>(best)]) best = ch;
    }
    if (notice) *notice = "every melodic MIDI channel is in use; channel " + std::to_string(best + 1) + " is shared";
    return best;
}

Result<AddedTrack> addTrack(Composition& c, const NewTrack& nt) {
    using R = Result<AddedTrack>;
    auto n = normalizeTrackName(nt.name);
    if (!n) return n.error();
    if (nt.program < 0 || nt.program > 127) return R::fail("track.bad_program", "the instrument must be a General MIDI program 1..128");
    AddedTrack a;
    a.channel = chooseChannel(c, nt.role, &a.notice);
    Track t;
    t.id = c.allocateId();
    t.name = n.value();
    t.role = nt.role;
    t.channel = a.channel;
    t.program = nt.program;
    a.id = t.id;
    c.tracks.push_back(std::move(t));
    return a;
}

std::string RemovalConfirmation::text() const {
    return "Remove track '" + name + "' (track " + std::to_string(track) + ")? Its " + std::to_string(notes) + " notes and " +
           std::to_string(controls) + " controller events will be removed from the song. You can undo this.";
}

Result<RemovalConfirmation> prepareRemoval(const Composition& c, StableId id) {
    using R = Result<RemovalConfirmation>;
    const Track* t = find(c, id);
    if (!t) return unknown(id).error();
    if (t->locked) return locked(*t, "remove it").error();
    RemovalConfirmation r;
    r.track = id;
    r.fingerprint = tl::songFingerprint(c);
    r.name = t->name;
    r.notes = t->notes.size();
    r.controls = t->controls.size();
    return R(r);
}

Status removeTrack(Composition& c, const RemovalConfirmation& conf) {
    if (conf.track == 0 || conf.fingerprint.empty())
        return Status::fail("track.confirmation_required", "removing a track needs a confirmation; nothing was removed");
    auto it = std::find_if(c.tracks.begin(), c.tracks.end(), [&](const Track& t) { return t.id == conf.track; });
    if (it == c.tracks.end()) return unknown(conf.track);
    if (it->locked) return locked(*it, "remove it");
    if (conf.fingerprint != tl::songFingerprint(c) || conf.name != it->name || conf.notes != it->notes.size() ||
        conf.controls != it->controls.size())
        return Status::fail("track.stale_confirmation", "the confirmation does not match this track in the current song; confirm again");
    c.metadata.erase(engineRecordKey(it->id));  // MG-2232
    forgetPreviewSound(c, *it);                 // MG-3552
    c.tracks.erase(it);
    return okStatus();
}

Status setTrackInstrument(Composition& c, StableId id, int program) {
    Track* t = find(c, id);
    if (!t) return unknown(id);
    if (t->locked) return locked(*t, "change its instrument");
    if (program < 0 || program > 127) return Status::fail("track.bad_program", "the instrument must be a General MIDI program 1..128");
    // MG-3552: a sound that the app chose for listening can be chosen too; then MIDI files name it.
    if (t->program == program && !hasOnlyPreviewSound(c, *t)) return Status::fail("track.no_change", "the track already uses that instrument");
    chooseSound(c, *t, program);
    return okStatus();
}

Status leaveInstrumentOut(Composition& c, StableId id) {
    Track* t = find(c, id);
    if (!t) return unknown(id);
    if (t->locked) return locked(*t, "change its instrument");
    if (hasOnlyPreviewSound(c, *t)) return Status::fail("track.no_change", "MIDI files already name no instrument for the track");
    markPreviewSound(c, *t);
    return okStatus();
}

Status setTrackGroup(Composition& c, const std::vector<StableId>& ids, std::string group) {
    if (ids.empty()) return Status::fail("track.unknown", "no track selected");
    group = trim(group);
    if (group.size() > kMaxGroupBytes || hasControl(group))
        return Status::fail("track.bad_group", "a group name can have at most " + std::to_string(kMaxGroupBytes) + " bytes and no control characters");
    for (StableId id : ids)
        if (!find(c, id)) return unknown(id);
    bool change = false;
    for (StableId id : ids) change = change || find(c, id)->group != group;
    if (!change) return Status::fail("track.no_change", "the tracks already have that group");
    for (StableId id : ids) find(c, id)->group = group;
    return okStatus();
}

std::vector<std::string> trackGroups(const Composition& c) {
    std::set<std::string> s;
    for (const auto& t : c.tracks)
        if (!t.group.empty()) s.insert(t.group);
    return {s.begin(), s.end()};
}

Status setTrackColor(roll::TrackLayerModel& layers, const roll::TrackPalette& p, roll::Theme t, StableId id,
                     std::optional<std::string> color) {
    if (!layers.find(id)) return Status::fail("pianoroll.unknown_track", "no layer for track " + std::to_string(id));
    if (color) {
        auto rgba = roll::parseHexColor(*color);
        if (!rgba) return Status::fail("pianoroll.color_malformed", "track colour must be #RRGGBB");
        double ratio = 0.0;
        auto ok = roll::checkCustomColor(p, rgba.value(), t, &ratio);
        if (!ok) return ok;
    }
    return layers.setColor(id, std::move(color));
}

}  // namespace mg::arrange
