// MG-3017: the lock and request sections of `studio branch diff`. locks: drums and bass locked, the lead edited in bars
// 9-16: both locks identical; a planted pair where one drum controller event moved (same count) is reported changed with
// controls_changed 1 and the oracle locksHold rejects it; a locked chord changed, a locked section with a note changed in
// its bars, a locked track removed and a track unlocked but edited are each reported, in the fixed order. request: the
// request "lead, bars 9-16" took effect with nothing outside; a planted pair with nothing changed inside is rejected by
// requestHeld; a pad note changed in bar 3 is named outside {pad, 3}; a bad --request-bars is refused (studio.usage.request,
// exit 2) and a report without locks or request keeps the old fields plus "locks": []. combined (SC-001): both locks
// identical, took_effect true, changed_outside 0, through the studio command. Read only: nothing is stored.
#include "mg_test_main.h"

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
    EXPECT(!locksHold(bad["locks"]), "planted: locksHold rejects a moved locked controller event");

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
    EXPECT(!none["took_effect"].asBool(true) && !requestHeld(none), "planted: requestHeld rejects a request with nothing changed inside");

    Composition stray = after;
    stray.tracks[3].notes[2].pitch += 1;  // the pad note in bar 3
    const Json out = core(before, stray, req)["request"];
    std::printf("stray %s\n", out.dump().c_str());
    EXPECT(out["changed_outside"].asInt() == 1 && out["outside"].size() == 1 && out["outside"].asArray()[0]["track"].asInt() == static_cast<std::int64_t>(pad) &&
               out["outside"].asArray()[0]["bar"].asInt() == 3 && !requestHeld(out),
           "the pad note is named outside in bar 3: " + out.dump());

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
    old.mutObject().erase("locks");
    for (const char* k : {"from", "to", "from_hash", "to_hash", "empty", "counts", "summary"}) EXPECT(old.contains(k), std::string("old field ") + k);
    EXPECT(old.size() == 7, "nothing else is added: " + old.dump());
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

}  // namespace

MG_TEST_MAIN_ARGS(diff_locks_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "locks") locks();
    else if (mode == "request") request();
    else if (mode == "combined") combined();
    else {
        std::printf("usage: diff_locks_check locks|request|combined\n");
        return 2;
    }
    if (failures) std::printf("diff_locks_check: %d failure(s)\n", failures);
    return failures ? 1 : 0;
}
