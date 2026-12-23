// MG-3947: the locks of the open song in a composer session. Contract:
// specs/3947-mg-3947-composer-session-song-locks/contracts/session-locks.md. Fixtures are original inline MGL plans
// (PPQ 96, 4/4 = 384 ticks per bar).
#include "mg_test_main.h"
#include <QtTest>

#include <cstdlib>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/orchestration/session_locks.h"

using namespace mg;
namespace mgl = mg::mgl;
namespace orch = mg::orch;

namespace {
constexpr Tick kBar = 384;
const std::string kHead = "MGL 1\nCOMPOSITION \"Session locks\"\nPPQ 96\n";
const std::string kTime = "TEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\nHARMONY { C | Am | F | G }\n";
const std::string kLead = "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n";
const std::string kBass = "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";
const std::string kOtherBass = "TRACK BASS { ENGINE bass_walking; ROLE bass }\n";

mgl::Document plan(const std::string& text) {
    auto r = mgl::parseText(text);
    if (!r.ok()) qFatal("parse: %s", mgl::formatDiagnostic(r.diagnostics.front()).c_str());
    return *r.document;
}
Composition song() {
    auto c = mgl::compile(plan(kHead + kTime + kLead + kBass));
    if (!c.ok()) qFatal("compile: %s", mgl::formatDiagnostic(c.diagnostics.front()).c_str());
    return *c.composition;
}
Composition with(const std::function<void(Composition&)>& change) {
    Composition c = song();
    change(c);
    return c;
}
Track& track(Composition& c, const std::string& name) {
    for (auto& t : c.tracks)
        if (t.name == name) return t;
    qFatal("no track %s", name.c_str());
    std::abort();
}
void lockBars(Composition& c, int firstBar, int lastBar, std::vector<StableId> tracks) {
    RegionLock l;
    l.id = "rl1";
    l.start = (firstBar - 1) * kBar;
    l.end = lastBar * kBar;
    l.tracks = std::move(tracks);
    l.kinds = kRegionNotes;
    l.reason = "private words of the person";
    const auto st = setRegionLocks(c, {l});
    if (!st.ok()) qFatal("region: %s", st.error().message.c_str());
}
bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }
std::string dump(const Composition& c) { return toJson(c).dump(); }
}  // namespace

class TestSessionLocks : public QObject {
    Q_OBJECT
private slots:
    void namesWhatIsLocked();
    void cutsALongList();
    void compilesOverTheSong();
    void namesTheLockInTheWay();
    void takesOverLocks();
    void seesOtherDifferencesThanLocks();
};

void TestSessionLocks::namesWhatIsLocked() {
    QCOMPARE(orch::lockedMusicText(song(), 1000), std::string());
    QCOMPARE(orch::lockNote(song()), std::string());
    const Composition c = with([](Composition& s) {
        track(s, "LEAD").locked = true;
        track(s, "LEAD").notes[0].locked = true;  // a note of a locked track is not named again
        track(s, "BASS").notes[0].locked = true;
        s.sections[1].locked = true;
        s.chords[2].locked = true;
        lockBars(s, 2, 3, {track(s, "BASS").id});
    });
    QCOMPARE(orch::lockedMusicText(c, 1000),
             std::string("track 'LEAD'; section 'B' (bars 5-8); region rl1, bars 2-3 of 'BASS' (notes); chord F in bar 3; "
                         "1 single note of track 'BASS' in bar 1"));
    const std::string note = orch::lockNote(c);
    QVERIFY(has(note, "Locked music") && has(note, "track 'LEAD'"));
    QVERIFY(!has(note, "private words"));
    const Composition unreadable = with([](Composition& s) { s.metadata[kRegionLocksKey] = "{"; });
    QVERIFY(has(orch::lockedMusicText(unreadable, 1000), "the whole song"));
}

void TestSessionLocks::cutsALongList() {
    Composition c = song();
    for (int i = 0; i < 200; ++i) {
        Track t;
        t.id = c.allocateId();
        t.name = "Part number " + std::to_string(i);
        t.locked = true;
        c.tracks.push_back(t);
    }
    for (const std::size_t most : {std::size_t(60), std::size_t(200), std::size_t(1000)}) {
        const std::string text = orch::lockedMusicText(c, most);
        QVERIFY2(text.size() <= most, text.c_str());
        QVERIFY2(has(text, " and ") && has(text, " more"), text.c_str());
    }
    QVERIFY(orch::lockNote(c).size() <= orch::kMaxLockNote);
    QCOMPARE(orch::lockedMusicText(c, 20), std::string("200 locked parts"));
}

void TestSessionLocks::compilesOverTheSong() {
    const auto other = plan(kHead + kTime + kLead + kOtherBass);
    // Without locks: the plan alone, note for note.
    const auto free = orch::compileOverSong(other, {}, song());
    QVERIFY(free.made.ok() && free.lockReason.empty());
    QCOMPARE(dump(*free.made.composition), dump(*mgl::compile(other).composition));

    Composition locked = with([](Composition& s) {
        track(s, "LEAD").locked = true;
        track(s, "LEAD").notes[0].pitch += 1;  // edited by hand, so the plan alone would not make it again
    });
    const auto kept = orch::compileOverSong(other, {}, locked);
    QVERIFY2(kept.made.ok() && kept.lockReason.empty(), kept.lockReason.c_str());
    Composition made = *kept.made.composition;
    QVERIFY(track(made, "LEAD") == track(locked, "LEAD"));
    QVERIFY(!(track(made, "BASS").notes == track(locked, "BASS").notes));

    // Every kind of lock is in the starting score, with the music that it protects.
    const std::vector<std::pair<const char*, std::function<void(Composition&)>>> kinds{
        {"track", [](Composition& s) { track(s, "BASS").locked = true; }},
        {"note", [](Composition& s) { track(s, "BASS").notes[1].locked = true; }},
        {"chord", [](Composition& s) { s.chords[2].locked = true; }},
        {"section", [](Composition& s) { s.sections[1].locked = true; }},
        {"region", [](Composition& s) { lockBars(s, 2, 3, {track(s, "BASS").id}); }},
    };
    for (const auto& [what, lock] : kinds) {
        const Composition from = with(lock);
        const auto start = orch::compileOverSong(plan(kHead + kTime + kLead + kBass), {}, from);
        QVERIFY2(start.made.ok() && start.lockReason.empty(), (std::string(what) + ": " + start.lockReason).c_str());
        QVERIFY2(orch::brokenLocks(from, *start.made.composition).empty(), what);
        QCOMPARE(orch::lockedMusicText(*start.made.composition, 1000), orch::lockedMusicText(from, 1000));
    }

    // A plan with an error of its own: no word on locks.
    const auto wrong = orch::compileOverSong(plan(kHead + kTime + kLead + "TRACK BASS { ENGINE no_such_engine; ROLE bass }\n"), {}, locked);
    QVERIFY(!wrong.made.ok() && !wrong.made.diagnostics.empty());
    QCOMPARE(wrong.lockReason, std::string());
}

void TestSessionLocks::namesTheLockInTheWay() {
    struct Case {
        const char* what;
        std::string text;
        std::function<void(Composition&)> lock;
        std::string named;
    };
    const std::vector<Case> cases{
        {"the plan lacks the locked track", kHead + kTime + kLead, [](Composition& s) { track(s, "BASS").locked = true; }, "BASS"},
        {"the plan changes a locked section", kHead + kTime + kLead + kOtherBass, [](Composition& s) { s.sections[1].locked = true; }, "section 'B' (bars 5-8)"},
        {"the plan changes a region", kHead + kTime + kLead + kOtherBass, [](Composition& s) { lockBars(s, 2, 3, {track(s, "BASS").id}); }, "region lock rl1 (bars 2-3"},
        {"the plan has another tempo", kHead + "TEMPO 140\n" + kTime.substr(10) + kLead + kBass, [](Composition& s) { track(s, "LEAD").locked = true; }, "track 'LEAD'"},
        {"the region locks cannot be read", kHead + kTime + kLead + kBass, [](Composition& s) { s.metadata[kRegionLocksKey] = "{"; }, "cannot be read"},
    };
    for (const auto& c : cases) {
        const auto r = orch::compileOverSong(plan(c.text), {}, with(c.lock));
        QVERIFY2(!r.made.ok(), c.what);
        QVERIFY2(has(r.lockReason, c.named), (std::string(c.what) + ": " + r.lockReason).c_str());
    }
}

void TestSessionLocks::takesOverLocks() {
    QCOMPARE(dump(orch::withLocksOf(song(), song())), dump(song()));
    const Composition locked = with([](Composition& s) {
        track(s, "LEAD").locked = true;
        track(s, "BASS").notes[1].locked = true;
        s.sections[1].locked = true;
        s.chords[2].locked = true;
        lockBars(s, 2, 3, {track(s, "BASS").id});
    });
    QCOMPARE(dump(orch::withLocksOf(locked, song())), dump(locked));

    // MG-4044: exactly the locks of the song; each one that it no longer has is taken away.
    QCOMPARE(dump(orch::withLocksOf(song(), locked)), dump(song()));
    const Composition other = with([](Composition& s) {
        track(s, "BASS").locked = true;
        s.sections[0].locked = true;
        s.chords[0].locked = true;
        track(s, "LEAD").notes[0].locked = true;
        lockBars(s, 1, 1, {});
    });
    QCOMPARE(dump(orch::withLocksOf(other, locked)), dump(other));

    // Another number, the same name: found by its name. Then its notes are other notes, and the rule sees that.
    Composition renumbered = song();
    track(renumbered, "LEAD").id = 900;
    const Composition byName = orch::withLocksOf(locked, renumbered);
    for (const auto& t : byName.tracks) QCOMPARE(t.locked, t.name == "LEAD");

    // No counterpart: the lock stays missing, so that the rule can name it.
    Composition without = song();
    std::erase_if(without.tracks, [](const Track& t) { return t.name == "LEAD"; });
    const auto broken = orch::brokenLocks(locked, orch::withLocksOf(locked, without));
    QVERIFY(!broken.empty());
    QVERIFY2(has(broken.front(), "track 'LEAD' is locked"), broken.front().c_str());
}

// MG-4044: locks that were set, taken away or replaced leave the song the same; one note more, less or louder does not.
void TestSessionLocks::seesOtherDifferencesThanLocks() {
    const Composition base = song();
    const std::vector<std::pair<const char*, std::function<void(Composition&)>>> locks{
        {"track", [](Composition& s) { track(s, "LEAD").locked = true; }},
        {"note", [](Composition& s) { track(s, "LEAD").notes[0].locked = true; }},
        {"chord", [](Composition& s) { s.chords[0].locked = true; }},
        {"section", [](Composition& s) { s.sections[0].locked = true; }},
        {"region", [](Composition& s) { lockBars(s, 1, 2, {}); }},
    };
    const Composition bassLocked = with([](Composition& s) { track(s, "BASS").locked = true; });
    QVERIFY(orch::onlyLocksDiffer(base, base));
    for (const auto& [what, lock] : locks) {
        const Composition locked = with(lock);
        QVERIFY2(orch::onlyLocksDiffer(base, locked), what);
        QVERIFY2(orch::onlyLocksDiffer(locked, base), what);
        QVERIFY2(orch::onlyLocksDiffer(bassLocked, locked), what);
        Composition edited = locked;
        track(edited, "BASS").notes[0].velocity -= 1;
        QVERIFY2(!orch::onlyLocksDiffer(base, edited), what);
        QVERIFY2(!orch::onlyLocksDiffer(edited, base), what);
    }
    Composition fewerNotes = bassLocked;
    track(fewerNotes, "BASS").notes.pop_back();
    QVERIFY(!orch::onlyLocksDiffer(base, fewerNotes));
    Composition renamed = base;
    renamed.title = "Another title";
    QVERIFY(!orch::onlyLocksDiffer(base, renamed));
}

MG_QTEST_MAIN(test_session_locks, TestSessionLocks)
#include "test_session_locks.moc"
