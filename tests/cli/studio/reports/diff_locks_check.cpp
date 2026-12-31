// MG-3017: the lock and request sections of `studio branch diff`. locks: drums and bass locked, the lead edited in bars
// 9-16: both locks identical; a planted pair where one drum controller event moved (same count) is reported changed with
// controls_changed 1, and so is one whose value alone differs; a locked chord changed, a locked section with a note changed in
// its bars, a locked track removed and a track unlocked but edited are each reported, in the fixed order. request: the
// request "lead, bars 9-16" took effect with nothing outside; a planted pair with nothing changed inside
// took no effect; a pad note changed in bar 3 is named outside {pad, 3}, and so is a note of the requested track outside the bars; a bad --request-bars is refused (studio.usage.request,
// exit 2) and a report without locks or request keeps the old fields byte for byte plus "locks": []. combined (SC-001): both locks
// identical, took_effect true, changed_outside 0, through the studio command. renumbered: notes made again with new ids and
// equal content are no change, in the request, a locked track, a locked note and a locked section; changed track settings,
// the number of region locks and what else changed are named. sections: two locked sections of one name are told apart by
// their bars, and both are identical when nothing is edited. Read only: nothing is stored.
#include "mg_test_main.h"

#include "midigenesis/core/region_locks.h"
#include "midigenesis/workspace/diff_locks.h"
#include "reports_common.h"

using namespace reports;
using namespace mg;

namespace {

// Drums (0), bass (1), lead (2), pad (3), 16 bars, a chord per bar, two sections of 8 bars.
Composition band(bool locks) {
    Composition c;
    addTrack(c, "Drums", TrackRole::Drums);
    addTrack(c, "Bass", TrackRole::Bass);
    addTrack(c, "Lead", TrackRole::Lead);
    addTrack(c, "Pad", TrackRole::Pad);
    play(c, 0, 1, 16, 4, 36);
    play(c, 1, 1, 16, 2, 40);
    play(c, 2, 1, 16, 4, 72);
    play(c, 3, 1, 16, 1, 60);
    for (int bar = 0; bar < 16; ++bar) c.tracks[0].controls.push_back({c.timeMap.barToTick(bar), ControlType::ControlChange, 7, 100});
    for (int bar = 1; bar <= 16; ++bar) addChord(c, bar, 0);
    c.sections.push_back({"verse", "verse", 0, 8, 0.5, 0.5, false});
    c.sections.push_back({"chorus", "chorus", 8, 8, 0.7, 0.5, false});
    if (locks) c.tracks[0].locked = c.tracks[1].locked = true;
    return c;
}

void editLead(Composition& c) {
    const Tick from = c.timeMap.barToTick(8), to = c.timeMap.barToTick(16);
    for (auto& n : c.tracks[2].notes)
        if (n.start >= from && n.start < to) n.pitch += 2;
}

// The oracles: every lock identical; a request with an effect inside and nothing outside.
bool locksHold(const Json& locks) {
    for (const Json& l : locks.asArray())
        if (l["state"].asString() != "identical") return false;
    return true;
}
bool requestHeld(const Json& r) { return r["took_effect"].asBool(false) && r["changed_outside"].asInt() == 0; }

const Json* entry(const Json& locks, const std::string& subject, const std::string& identity) {
    for (const Json& l : locks.asArray())
        if (l["subject"].asString() == subject && l["identity"].asString() == identity) return &l;
    return nullptr;
}

Json core(const Composition& a, const Composition& b, std::optional<ws::DiffRequest> r = std::nullopt) {
    const auto d = ws::checkLocksAndRequest(a, b, r);
    Json j = Json::object();
    j["locks"] = ws::diffLocksJson(d);
    j["region_locks_not_checked"] = d.regionLocks ? Json(static_cast<std::uint64_t>(*d.regionLocks)) : Json(nullptr);
    if (d.request) j["request"] = ws::diffRequestJson(*d.request);
    return j;
}

void locks() {
    const Composition before = band(true);
    Composition after = before;
    editLead(after);
    const Json ok = core(before, after);
    std::printf("honest locks %s\n", ok["locks"].dump().c_str());
    EXPECT(ok["locks"].size() == 2 && locksHold(ok["locks"]), "drums and bass identical: " + ok["locks"].dump());

    Composition moved = after;  // planted: one drum controller event moved, the count unchanged
    moved.tracks[0].controls[3].tick += 120;
    const Json bad = core(before, moved);
    const Json* drums = entry(bad["locks"], "track", std::to_string(before.tracks[0].id));
    std::printf("planted moved controller %s\n", bad["locks"].dump().c_str());
    EXPECT(drums && (*drums)["state"].asString() == "changed" && (*drums)["controls_changed"].asInt() == 1 && (*drums)["notes_changed"].asInt() == 0,
           "the moved drum controller event is counted once");

    Composition quieter = after;  // planted: only the value of one drum controller event differs (volume 100 becomes 90)
    quieter.tracks[0].controls[3].b = 90;
    const Json value = core(before, quieter);
    const Json* kit = entry(value["locks"], "track", std::to_string(before.tracks[0].id));
    EXPECT(kit && (*kit)["state"].asString() == "changed" && (*kit)["controls_changed"].asInt() == 1, "a changed controller value is a change: " + value["locks"].dump());

    // A locked chord, a locked section and a locked note on an unlocked track, then each kind of change.
    Composition b2 = band(true);
    b2.chords[2].locked = true;
    b2.sections[1].locked = true;
    b2.tracks[3].notes[0].locked = true;
    Composition a2 = b2;
    a2.chords[2].root = 5;
    a2.chords[2].pitchClasses = {5, 9, 0};
    a2.tracks[2].notes.back().velocity = 50;  // a lead note in bar 16: inside the locked chorus
    a2.tracks.erase(a2.tracks.begin() + 1);   // the locked bass removed
    a2.tracks[0].locked = false;              // drums unlocked in the newer version and edited: still changed
    a2.tracks[0].notes[0].pitch += 1;
    a2.tracks[2].notes[0].pitch += 1;  // the locked pad note
    const Json all = core(b2, a2)["locks"];
    std::printf("kinds %s\n", all.dump().c_str());
    const std::vector<std::pair<std::string, std::string>> want = {
        {"track", std::to_string(b2.tracks[0].id)}, {"track", std::to_string(b2.tracks[1].id)}, {"note", std::to_string(b2.tracks[3].notes[0].id)},
        {"chord", std::to_string(b2.chords[2].start)}, {"section", "9"}};
    EXPECT(all.size() == want.size(), "five lock entries: " + all.dump());
    for (std::size_t i = 0; i < want.size() && i < all.size(); ++i)
        EXPECT(all.asArray()[i]["subject"].asString() == want[i].first && all.asArray()[i]["identity"].asString() == want[i].second,
               "entry " + std::to_string(i) + " in the fixed order: " + all.dump());
    if (all.size() == want.size()) {
        const auto& l = all.asArray();
        EXPECT(l[0]["state"].asString() == "changed" && l[0]["notes_changed"].asInt() == 1, "drums unlocked but edited: changed");
        EXPECT(l[1]["state"].asString() == "removed", "the bass is removed");
        EXPECT(l[2]["state"].asString() == "changed", "the locked pad note changed");
        EXPECT(l[3]["state"].asString() == "changed", "the locked chord changed");
        EXPECT(l[4]["state"].asString() == "changed" && l[4]["notes_changed"].asInt() >= 1, "the locked chorus has a changed note");
    }
    if (!failures) std::printf("diff_locks_check: OK locks\n");
}

void request() {
    const Composition before = band(false);
    Composition after = before;
    editLead(after);
    const StableId lead = before.tracks[2].id, pad = before.tracks[3].id;
    const ws::DiffRequest req{{lead}, 9, 16};
    const Json ok = core(before, after, req)["request"];
    std::printf("honest request %s\n", ok.dump().c_str());
    EXPECT(requestHeld(ok) && ok["changed_inside"].asInt() == 32, "the lead changed in bars 9-16 and nowhere else: " + ok.dump());

    const Json none = core(before, before, req)["request"];  // planted: the requested change never happened
    EXPECT(!none["took_effect"].asBool(true) && none["changed_inside"].asInt(-1) == 0, "a request with nothing changed inside took no effect: " + none.dump());

    Composition stray = after;
    stray.tracks[3].notes[2].pitch += 1;  // the pad note in bar 3
    const Json out = core(before, stray, req)["request"];
    std::printf("stray %s\n", out.dump().c_str());
    EXPECT(out["changed_outside"].asInt() == 1 && out["outside"].size() == 1 && out["outside"].asArray()[0]["track"].asInt() == static_cast<std::int64_t>(pad) &&
               out["outside"].asArray()[0]["bar"].asInt() == 3,
           "the pad note is named outside in bar 3: " + out.dump());

    Composition early = after;
    for (auto& n : early.tracks[2].notes)
        if (n.start == before.timeMap.barToTick(2)) n.pitch += 1;  // the requested track, but bar 3 is outside the requested bars
    const Json leadEarly = core(before, early, req)["request"];
    EXPECT(leadEarly["changed_inside"].asInt() == 32 && leadEarly["changed_outside"].asInt() == 1 && leadEarly["outside"].size() == 1 &&
               leadEarly["outside"].asArray()[0]["track"].asInt() == static_cast<std::int64_t>(lead) && leadEarly["outside"].asArray()[0]["bar"].asInt() == 3,
           "a lead note in bar 3 is named outside: " + leadEarly.dump());

    Song song(before);  // through the studio command
    const std::string from = song.head().revision.id.str();
    song.save(stray, "lead edit and a stray pad note");
    const std::size_t events = song.events();
    const Answer r = song.studio({"branch", "diff", "--from", from, "--request-tracks", std::to_string(lead), "--request-bars", "9-16"});
    EXPECT(r.code == 0 && r.result()["request"]["changed_outside"].asInt() == 1, "the command reports the stray note: " + r.text());
    const Answer reversed = song.studio({"branch", "diff", "--from", from, "--request-bars", "16-9"});
    EXPECT(reversed.code == 2 && reversed.error() == "studio.usage.request", "--request-bars 16-9 is refused: " + reversed.text());
    const Answer word = song.studio({"branch", "diff", "--from", from, "--request-tracks", "lead"});
    EXPECT(word.code == 2 && word.error() == "studio.usage.request", "a track name is refused: " + word.text());
    const Answer unknown = song.studio({"branch", "diff", "--from", from, "--request-tracks", "999999"});
    EXPECT(unknown.code == 2 && unknown.error() == "studio.usage.request", "an unknown track is refused: " + unknown.text());
    // SC-004: without locks or request, the old fields and "locks": [] only.
    const Answer plain = song.studio({"branch", "diff", "--from", from});
    EXPECT(plain.code == 0 && plain.result()["locks"].dump() == "[]" && !plain.result().contains("request"), "no request section: " + plain.text());
    Json old = plain.result();
    EXPECT(old.contains("region_locks_not_checked") && old["region_locks_not_checked"].asInt(-1) == 0, "no region lock: " + old.dump());
    old.mutObject().erase("locks");
    old.mutObject().erase("region_locks_not_checked");
    // The report before this feature, written down here: 32 lead notes and one pad note differ. The hashes are the stored ones.
    Json want = Json::object(), counts = Json::object();
    want["from"] = Json(from);
    want["to"] = Json("main");
    want["from_hash"] = Json(song.service().snapshotAt(from).value().revision.envelopeHash);
    want["to_hash"] = Json(song.head().revision.envelopeHash);
    want["empty"] = Json(false);
    for (const char* k : {"notes_added", "notes_removed", "notes_modified", "notes_moved", "notes_renumbered", "tracks", "chords", "sections", "constraints", "locks"})
        counts[k] = Json(std::string(k) == "notes_modified" ? 33 : 0);
    counts["plan"] = Json(false);
    counts["song"] = Json(0);
    want["counts"] = counts;
    want["summary"] = Json("Notes: 0 added, 0 removed, 0 moved, 33 changed. Tracks: 0 changed. Chords: 0 changed. Sections: 0 changed. Constraints: 0 changed. "
                           "Locks: 0 changed.");
    EXPECT(old.dump() == want.dump(), "every old field byte for byte: " + old.dump());
    EXPECT(song.events() == events, "reading stores nothing");
    if (!failures) std::printf("diff_locks_check: OK request\n");
}

void combined() {
    Song song(band(false));
    song.edit("lock the drums and the bass", [](Composition& c) { c.tracks[0].locked = c.tracks[1].locked = true; }, "main", ws::ChangeKind::LockChange);
    const Composition stored = song.notes();
    EXPECT(stored.tracks.size() == 4 && stored.tracks[0].locked && stored.tracks[1].locked, "the band is stored with two locked tracks");
    if (stored.tracks.size() != 4) return;
    const std::string from = song.head().revision.id.str();
    const StableId lead = stored.tracks[2].id;
    song.edit("lead in bars 9-16", editLead);
    const Answer r = song.studio({"branch", "diff", "--from", from, "--request-tracks", std::to_string(lead), "--request-bars", "9-16"});
    std::printf("combined %s\n", r.text().c_str());
    EXPECT(r.code == 0, "the diff runs: " + r.text());
    EXPECT(r.result()["locks"].size() == 2 && locksHold(r.result()["locks"]), "drums and bass identical");
    EXPECT(requestHeld(r.result()["request"]), "took effect, nothing outside");
    if (!failures) std::printf("diff_locks_check: OK combined\n");
}

std::vector<std::string> words(const Json& list) {
    std::vector<std::string> out;
    for (const Json& w : list.asArray()) out.push_back(w.asString());
    return out;
}

// Gives the notes of `track` in [from, to) new ids and leaves everything else as it is.
std::size_t makeAgain(Composition& c, std::size_t track, Tick from, Tick to) {
    std::size_t made = 0;
    for (auto& n : c.tracks[track].notes)
        if (n.start >= from && n.start < to) {
            n.id = c.allocateId();
            ++made;
        }
    return made;
}

void renumbered() {
    Composition before = band(true);
    before.sections[1].locked = true;          // the chorus, bars 9-16
    before.tracks[3].notes[8].locked = true;   // the pad note of bar 9, on an unlocked track
    const StableId lead = before.tracks[2].id;
    const Tick bar9 = before.timeMap.barToTick(8), bar10 = before.timeMap.barToTick(9);
    const ws::DiffRequest req{{lead}, 9, 16};

    Composition after = before;
    EXPECT(makeAgain(after, 2, bar9, bar10) == 4, "four lead notes are made again");
    EXPECT(makeAgain(after, 0, bar9, bar10) == 4, "four notes of the locked drums are made again");
    EXPECT(makeAgain(after, 3, bar9, bar10) == 1, "the locked pad note is made again");
    const Json same = core(before, after, req);
    std::printf("made again %s\n", same.dump().c_str());
    EXPECT(same["request"]["changed_inside"].asInt(-1) == 0 && !same["request"]["took_effect"].asBool(true), "equal notes with new ids don't count inside: " + same.dump());
    EXPECT(same["request"]["changed_outside"].asInt(-1) == 0, "nor outside: " + same.dump());
    EXPECT(same["locks"].size() == 4 && locksHold(same["locks"]), "nor for the locked tracks, note and section: " + same.dump());
    EXPECT(words(same["request"]["other_changes"]).empty(), "nothing else changed: " + same.dump());

    // One of the four differs in velocity: it is a change again (one note gone, one new).
    Composition louder = after;
    for (auto& n : louder.tracks[2].notes)
        if (n.start == bar9) n.velocity += 5;
    const Json one = core(before, louder, req);
    EXPECT(one["request"]["changed_inside"].asInt() == 2 && one["request"]["took_effect"].asBool(false), "a different velocity is a change: " + one.dump());
    // The same note on another track is no pair.
    Composition elsewhere = before;
    Note moved = elsewhere.tracks[2].notes.back();
    elsewhere.tracks[2].notes.pop_back();
    moved.id = elsewhere.allocateId();
    elsewhere.tracks[3].notes.push_back(moved);
    const Json other = core(before, elsewhere, req);
    EXPECT(other["request"]["changed_inside"].asInt() == 1 && other["request"]["changed_outside"].asInt() == 1, "another track is no pair: " + other.dump());

    // Only settings of the locked drums and the lock itself changed: identical, with the settings named.
    Composition settings = before;
    settings.tracks[0].locked = false;
    settings.tracks[0].muted = true;
    settings.tracks[0].name = "Kit";
    settings.tracks[0].engine = "another";
    settings.tracks[3].notes[8].locked = false;
    settings.sections[1].locked = false;
    const Json s = core(before, settings, req);
    const Json* drums = entry(s["locks"], "track", std::to_string(before.tracks[0].id));
    std::printf("settings %s\n", s.dump().c_str());
    EXPECT(locksHold(s["locks"]), "settings and lock marks aren't music: " + s.dump());
    EXPECT(drums && words((*drums)["settings_changed"]) == std::vector<std::string>({"locked", "muted", "name", "other"}), "the settings are named: " + s.dump());
    EXPECT(words(s["request"]["other_changes"]) == std::vector<std::string>({"sections", "tracks"}), "what else changed is named: " + s.dump());

    // Tempo, metre, key and a chord; nothing among them is a note.
    Composition frame = before;
    frame.timeMap.setTempoMicros(0, 400000);
    frame.key.tonic = (frame.key.tonic + 2) % 12;
    frame.chords[4].root = 7;
    const Json f = core(before, frame, req);
    EXPECT(words(f["request"]["other_changes"]) == std::vector<std::string>({"tempo", "key", "chords"}), "tempo, key and chords are named: " + f.dump());
    EXPECT(f["request"]["changed_outside"].asInt(-1) == 0, "changed_outside counts notes and controller events only: " + f.dump());

    // Region locks are counted, not checked; unreadable ones have no number.
    EXPECT(same["region_locks_not_checked"].asInt(-1) == 0, "no region lock");
    Composition region = before;
    RegionLock l;
    l.id = "rl1";
    l.start = 0;
    l.end = bar9;
    l.reason = "keep";
    EXPECT(setRegionLocks(region, {l}).ok(), "a region lock is set");
    EXPECT(core(region, region)["region_locks_not_checked"].asInt(-1) == 1, "one region lock is counted");
    region.metadata[kRegionLocksKey] = "not a list";
    EXPECT(core(region, region)["region_locks_not_checked"].isNull(), "unreadable region locks have no number");
    if (!failures) std::printf("diff_locks_check: OK renumbered\n");
}

void sections() {
    Composition before = band(false);
    play(before, 2, 17, 32, 4, 72);
    before.sections = {{"Verse", "verse", 0, 8, 0.5, 0.5, false},
                       {"Chorus", "chorus", 8, 8, 0.7, 0.5, true},
                       {"Verse", "verse", 16, 8, 0.5, 0.5, false},
                       {"Chorus", "chorus", 24, 8, 0.7, 0.5, true}};
    const Json unedited = core(before, before)["locks"];  // two locked sections of one name, and nothing changed
    EXPECT(unedited.size() == 2 && locksHold(unedited), "both choruses are identical when nothing is edited: " + unedited.dump());
    Composition after = before;
    const Tick bar26 = before.timeMap.barToTick(25);
    std::size_t edited = 0;
    for (auto& n : after.tracks[2].notes)
        if (n.start == bar26) {
            n.pitch += 2;
            ++edited;
        }
    EXPECT(edited == 1, "one note of bar 26 is edited");
    const Json locks = core(before, after)["locks"];
    std::printf("two of one name %s\n", locks.dump().c_str());
    const Json* nine = entry(locks, "section", "9");
    const Json* twentyFive = entry(locks, "section", "25");
    EXPECT(locks.size() == 2 && nine && (*nine)["state"].asString() == "identical" && (*nine)["notes_changed"].asInt(-1) == 0, "the chorus at bar 9 is identical: " + locks.dump());
    EXPECT(twentyFive && (*twentyFive)["state"].asString() == "changed" && (*twentyFive)["notes_changed"].asInt() == 1, "the chorus at bar 25 has one changed note: " + locks.dump());
    if (!failures) std::printf("diff_locks_check: OK sections\n");
}

}  // namespace

MG_TEST_MAIN_ARGS(diff_locks_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "locks") locks();
    else if (mode == "request") request();
    else if (mode == "combined") combined();
    else if (mode == "renumbered") renumbered();
    else if (mode == "sections") sections();
    else {
        std::printf("usage: diff_locks_check locks|request|combined|renumbered|sections\n");
        return 2;
    }
    if (failures) std::printf("diff_locks_check: %d failure(s)\n", failures);
    return failures ? 1 : 0;
}
