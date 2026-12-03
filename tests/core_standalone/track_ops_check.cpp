// Qt-free track management check (MG-438): links only mg_core and runs in every preset incl. core-only.
// Every operation keeps existing track identities, is exactly reversible through UndoHistory and leaves the song
// unchanged on refusal; removal needs a confirmation bound to the track and the current song; locks; channel choice;
// the optional group survives JSON round trips and songs without groups serialize byte-identically to before; colours
// are layer-model preferences with a contrast check.
#include "mg_test_main.h"
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/arrange/track_ops.h"
#include "midigenesis/core/project.h"
#include "midigenesis/timeline/hierarchy.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::arrange;

namespace {

std::string dump(const Composition& c) { return toJson(c).dump(); }

Composition fixture() {
    Composition c;
    const char* names[] = {"lead", "bass", "drums"};
    const TrackRole roles[] = {TrackRole::Lead, TrackRole::Bass, TrackRole::Drums};
    for (int i = 0; i < 3; ++i) {
        Track t;
        t.id = c.allocateId();
        t.name = names[i];
        t.role = roles[i];
        t.channel = i == 2 ? kPercussionChannel : i;
        t.program = i * 10;
        for (int n = 0; n < 4; ++n) t.notes.push_back({c.allocateId(), Tick(n) * 480, 240, 40 + i * 10 + n, 90});
        t.controls.push_back({0, ControlType::ControlChange, 7, 100});
        c.tracks.push_back(t);
    }
    return c;
}

std::vector<StableId> ids(const Composition& c) {
    std::vector<StableId> v;
    for (const auto& t : c.tracks) v.push_back(t.id);
    return v;
}

// Applies op to a copy; on success checks undo exactness and identity preservation (no existing id lost or changed
// except the removed one, contents of untouched tracks identical by id).
template <class Op>
int applyUndo(const Composition& c, Op op, Composition* out) {
    Composition work = c;
    UndoHistory h;
    h.push(work, "start");
    CHECK(op(work).ok());
    h.push(work, "op");
    const Composition* back = h.undo();
    CHECK(back && dump(*back) == dump(c));
    *out = work;
    return 0;
}

template <class Op>
int refused(const Composition& c, Op op, const char* code) {
    Composition work = c;
    auto st = op(work);
    CHECK(!st.ok());
    if (st.error().code != code) std::fprintf(stderr, "got %s: %s\n", st.error().code.c_str(), st.error().message.c_str());
    CHECK(st.error().code == code);
    CHECK(dump(work) == dump(c));
    return 0;
}

int checkOrganise() {
    const Composition c = fixture();
    const auto before = ids(c);
    Composition out;
    // Rename (trimmed), identity and content unchanged.
    CHECK(applyUndo(c, [&](Composition& s) { return renameTrack(s, before[2], "  Kit\t"); }, &out) == 0);
    CHECK(out.tracks[2].name == "Kit" && out.tracks[2].id == before[2] && out.tracks[2].notes == c.tracks[2].notes);
    CHECK(refused(c, [&](Composition& s) { return renameTrack(s, before[0], "   "); }, "track.bad_name") == 0);
    CHECK(refused(c, [&](Composition& s) { return renameTrack(s, before[0], std::string(65, 'x')); }, "track.bad_name") == 0);
    CHECK(refused(c, [&](Composition& s) { return renameTrack(s, before[0], "a\x01" "b"); }, "track.bad_name") == 0);
    CHECK(refused(c, [&](Composition& s) { return renameTrack(s, before[0], "lead"); }, "track.no_change") == 0);
    CHECK(refused(c, [&](Composition& s) { return renameTrack(s, 999, "x"); }, "track.unknown") == 0);
    CHECK(applyUndo(c, [&](Composition& s) { return renameTrack(s, before[0], std::string(64, 'y')); }, &out) == 0);

    // Move: order changes, the set of ids and every track's content are unchanged.
    CHECK(applyUndo(c, [&](Composition& s) { return moveTrack(s, before[2], 0); }, &out) == 0);
    CHECK((ids(out) == std::vector<StableId>{before[2], before[0], before[1]}));
    for (const auto& t : c.tracks)
        for (const auto& u : out.tracks)
            if (u.id == t.id) CHECK(u == t);
    CHECK(applyUndo(c, [&](Composition& s) { return moveTrack(s, before[0], 99); }, &out) == 0);  // clamped to the end
    CHECK((ids(out) == std::vector<StableId>{before[1], before[2], before[0]}));
    CHECK(refused(c, [&](Composition& s) { return moveTrack(s, before[1], 1); }, "track.no_change") == 0);
    CHECK(refused(c, [&](Composition& s) { return moveTrack(s, before[2], 7); }, "track.no_change") == 0);  // already last

    // Group: set, list, clear; validation.
    CHECK(applyUndo(c, [&](Composition& s) { return setTrackGroup(s, {before[0], before[1]}, " Melody "); }, &out) == 0);
    CHECK(out.tracks[0].group == "Melody" && out.tracks[1].group == "Melody" && out.tracks[2].group.empty());
    CHECK((trackGroups(out) == std::vector<std::string>{"Melody"}));
    Composition cleared;
    CHECK(applyUndo(out, [&](Composition& s) { return setTrackGroup(s, {before[0], before[1]}, ""); }, &cleared) == 0);
    CHECK(dump(cleared) == dump(c));  // clearing every group restores the exact song bytes
    CHECK(refused(out, [&](Composition& s) { return setTrackGroup(s, {before[0]}, "Melody"); }, "track.no_change") == 0);
    CHECK(refused(c, [&](Composition& s) { return setTrackGroup(s, {before[0]}, std::string(65, 'g')); }, "track.bad_group") == 0);
    CHECK(refused(c, [&](Composition& s) { return setTrackGroup(s, {before[0], 999}, "G"); }, "track.unknown") == 0);
    CHECK(refused(c, [&](Composition& s) { return setTrackGroup(s, {}, "G"); }, "track.unknown") == 0);

    // Group persistence: JSON round trip keeps it; songs without groups have no "group" key at all.
    auto back = compositionFromJson(toJson(out));
    CHECK(back.ok() && back->tracks[0].group == "Melody" && dump(back.value()) == dump(out));
    CHECK(dump(c).find("\"group\"") == std::string::npos);

    // Locks: rename refused; move and group allowed.
    Composition locked = c;
    locked.tracks[1].locked = true;
    CHECK(refused(locked, [&](Composition& s) { return renameTrack(s, before[1], "x"); }, "track.locked") == 0);
    CHECK(applyUndo(locked, [&](Composition& s) { return moveTrack(s, before[1], 0); }, &out) == 0);
    CHECK(applyUndo(locked, [&](Composition& s) { return setTrackGroup(s, {before[1]}, "Low"); }, &out) == 0);
    return 0;
}

int checkRemoval() {
    const Composition c = fixture();
    const auto before = ids(c);
    auto conf = prepareRemoval(c, before[1]);
    CHECK(conf.ok() && conf->track == before[1] && conf->notes == 4 && conf->controls == 1 && conf->name == "bass");
    CHECK(conf->fingerprint == tl::songFingerprint(c));
    CHECK(conf->text().find("'bass'") != std::string::npos && conf->text().find("4 notes") != std::string::npos);

    // No confirmation, a confirmation for another track or for a changed song: refused, song unchanged.
    CHECK(refused(c, [&](Composition& s) { return removeTrack(s, RemovalConfirmation{}); }, "track.confirmation_required") == 0);
    RemovalConfirmation other = conf.value();
    other.track = before[0];
    CHECK(refused(c, [&](Composition& s) { return removeTrack(s, other); }, "track.stale_confirmation") == 0);
    Composition changed = c;
    changed.tracks[0].notes[0].velocity = 5;
    CHECK(refused(changed, [&](Composition& s) { return removeTrack(s, conf.value()); }, "track.stale_confirmation") == 0);

    Composition out;
    CHECK(applyUndo(c, [&](Composition& s) { return removeTrack(s, conf.value()); }, &out) == 0);
    CHECK((ids(out) == std::vector<StableId>{before[0], before[2]}));
    CHECK(out.tracks[0] == c.tracks[0] && out.tracks[1] == c.tracks[2]);
    // The removed identity is never reissued, also after a save/load round trip.
    auto reloaded = compositionFromJson(toJson(out));
    CHECK(reloaded.ok());
    Composition r = reloaded.value();
    auto added = addTrack(r, NewTrack{"new", TrackRole::Pad, 88});
    CHECK(added.ok() && added->id != before[1] && added->id >= c.nextId);

    // Locked: preparation and removal refused.
    Composition locked = c;
    locked.tracks[1].locked = true;
    CHECK(!prepareRemoval(locked, before[1]).ok() && prepareRemoval(locked, before[1]).error().code == "track.locked");
    RemovalConfirmation forged = conf.value();
    forged.fingerprint = tl::songFingerprint(locked);
    CHECK(refused(locked, [&](Composition& s) { return removeTrack(s, forged); }, "track.locked") == 0);
    CHECK(!prepareRemoval(c, 999).ok());

    // Removing the last track is allowed.
    Composition one;
    Track t;
    t.id = one.allocateId();
    t.name = "solo";
    one.tracks.push_back(t);
    auto c1 = prepareRemoval(one, t.id);
    CHECK(c1.ok());
    CHECK(applyUndo(one, [&](Composition& s) { return removeTrack(s, c1.value()); }, &out) == 0);
    CHECK(out.tracks.empty());
    return 0;
}

int checkAddAndInstrument() {
    const Composition c = fixture();
    Composition out;
    StableId newId = 0;
    int channel = -1;
    CHECK(applyUndo(c, [&](Composition& s) {
              auto a = addTrack(s, NewTrack{" Pad ", TrackRole::Pad, 89});
              if (!a) return Status(a.error());
              newId = a->id;
              channel = a->channel;
              return okStatus();
          }, &out) == 0);
    CHECK(out.tracks.size() == 4 && out.tracks.back().id == newId && newId == c.nextId && out.tracks.back().name == "Pad");
    CHECK(channel == 2 && out.tracks.back().channel == 2 && out.tracks.back().program == 89);  // 0 and 1 used, 9 = drums
    for (std::size_t i = 0; i < 3; ++i) CHECK(out.tracks[i] == c.tracks[i]);
    CHECK(chooseChannel(c, TrackRole::Percussion) == kPercussionChannel);
    {
        Composition s = c;
        auto a = addTrack(s, NewTrack{"  ", TrackRole::Pad, 0});
        CHECK(!a.ok() && a.error().code == "track.bad_name" && dump(s) == dump(c));
    }
    {
        Composition s = c;
        auto a = addTrack(s, NewTrack{"x", TrackRole::Pad, 128});
        CHECK(!a.ok() && a.error().code == "track.bad_program" && dump(s) == dump(c));
    }
    // All 15 melodic channels used: the lowest least-used one is shared, with a notice.
    Composition full;
    for (int ch = 0; ch < 16; ++ch) {
        if (ch == kPercussionChannel) continue;
        Track t;
        t.id = full.allocateId();
        t.name = "t" + std::to_string(ch);
        t.channel = ch;
        full.tracks.push_back(t);
        if (ch != 0) {  // channel 0 used once, every other channel twice except 0
            Track u = t;
            u.id = full.allocateId();
            full.tracks.push_back(u);
        }
    }
    std::string notice;
    CHECK(chooseChannel(full, TrackRole::Lead, &notice) == 0 && notice.find("channel 1 is shared") != std::string::npos);

    // Ids are unique and increasing across several adds.
    Composition many = c;
    const auto existing = ids(c);
    std::set<StableId> seen(existing.begin(), existing.end());
    StableId last = 0;
    for (int i = 0; i < 20; ++i) {
        auto a = addTrack(many, NewTrack{"n" + std::to_string(i), TrackRole::Other, 0});
        CHECK(a.ok() && seen.insert(a->id).second && a->id > last);
        last = a->id;
    }

    // Instrument.
    CHECK(applyUndo(c, [&](Composition& s) { return setTrackInstrument(s, c.tracks[0].id, 41); }, &out) == 0);
    CHECK(out.tracks[0].program == 41);
    CHECK(refused(c, [&](Composition& s) { return setTrackInstrument(s, c.tracks[0].id, 0); }, "track.no_change") == 0);
    CHECK(refused(c, [&](Composition& s) { return setTrackInstrument(s, c.tracks[0].id, -1); }, "track.bad_program") == 0);
    Composition locked = c;
    locked.tracks[0].locked = true;
    CHECK(refused(locked, [&](Composition& s) { return setTrackInstrument(s, c.tracks[0].id, 41); }, "track.locked") == 0);
    return 0;
}

int checkColor() {
    const Composition c = fixture();
    auto layers = roll::TrackLayerModel::fromSong(c);
    CHECK(layers.ok());
    roll::TrackLayerModel m = layers.value();
    const auto& p = roll::TrackPalette::builtin();
    const roll::TrackLayerModel original = m;
    // Near-white on the light theme fails contrast: refused, model unchanged.
    auto st = setTrackColor(m, p, roll::Theme::Light, c.tracks[0].id, std::string("#FEFEFE"));
    CHECK(!st.ok() && st.error().code == "pianoroll.color_low_contrast" && m == original);
    st = setTrackColor(m, p, roll::Theme::Light, c.tracks[0].id, std::string("red"));
    CHECK(!st.ok() && st.error().code == "pianoroll.color_malformed" && m == original);
    st = setTrackColor(m, p, roll::Theme::Light, 999, std::string("#1F3A93"));
    CHECK(!st.ok() && m == original);
    CHECK(setTrackColor(m, p, roll::Theme::Light, c.tracks[0].id, std::string("#1F3A93")).ok());
    CHECK(m.find(c.tracks[0].id)->color == std::optional<std::string>("#1F3A93"));
    CHECK(setTrackColor(m, p, roll::Theme::Light, c.tracks[0].id, std::nullopt).ok());
    CHECK(!m.find(c.tracks[0].id)->color.has_value());
    return 0;
}

}  // namespace

MG_TEST_MAIN(track_ops_check) {
    CHECK(checkOrganise() == 0);
    CHECK(checkRemoval() == 0);
    CHECK(checkAddAndInstrument() == 0);
    CHECK(checkColor() == 0);
    std::printf("track_ops_check: OK\n");
    return 0;
}
