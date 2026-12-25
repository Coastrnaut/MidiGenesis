// MG-3060 (backlog.mg_3060.ac01_*): the lock check names the channel. A locked track whose only change is its channel is
// refused and the text names each changed setting with its old and new value after the existing words; an unlocked
// track sounding in locked bars that changes channel "would enter bar N with another channel" (also the merge question);
// planted cases (a channel-blind check, a report naming a setting that did not change) are rejected by the oracle.
// Usage: channel_lock_check locked|entering|planted. Qt-free, offline.
#include "mg_test_main.h"
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/orchestration/state.h"

using namespace mg;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

constexpr Tick kBar = 1920;

// Bass (channel index 1, program 33) and Melody (channel index 0), 16 bars with a note in every bar; sections Verse
// (bars 1-8) and Chorus (bars 9-16).
Composition song() {
    Composition c;
    c.title = "Channel locks";
    for (int t = 0; t < 2; ++t) {
        Track track;
        track.id = c.allocateId();
        track.name = t == 0 ? "Bass" : "Melody";
        track.role = t == 0 ? TrackRole::Bass : TrackRole::Lead;
        track.channel = t == 0 ? 1 : 0;
        track.program = t == 0 ? 33 : 0;
        for (int bar = 0; bar < 16; ++bar) {
            Note n;
            n.id = c.allocateId();
            n.start = bar * kBar;
            n.duration = kBar / 2;
            n.pitch = (t == 0 ? 40 : 72) + bar % 5;
            track.notes.push_back(n);
        }
        c.tracks.push_back(track);
    }
    for (int s = 0; s < 2; ++s) {
        Section sec;
        sec.label = s ? "Chorus" : "Verse";
        sec.type = s ? "chorus" : "verse";
        sec.startBar = s * 8;
        sec.bars = 8;
        c.sections.push_back(sec);
    }
    return c;
}

std::string refusal(const Composition& before, const std::function<void(Composition&)>& edit) {
    Composition after = before;
    edit(after);
    const Status st = orch::checkLocksBeforeSaving(before, after);
    return st.ok() ? std::string() : st.error().code + ": " + st.error().message;
}

// The oracle of SC-001: a channel-only change of the locked Bass is refused and the text names "channel 2 to 3".
bool channelOracle(const std::function<std::string(const Composition&, const std::function<void(Composition&)>&)>& check_) {
    Composition c = song();
    c.tracks[0].locked = true;
    const std::string r = check_(c, [](Composition& x) { x.tracks[0].channel = 2; });
    return has(r, "locks.refused") && has(r, "channel 2 to 3");
}

// The oracle of FR-002: every setting the report names really differs.
bool namedSettingsDiffer(const Track& was, const Track& now, const std::vector<orch::SettingChange>& named) {
    for (const auto& c : named) {
        if (c.setting == "channel" && was.channel == now.channel) return false;
        if (c.setting == "program" && was.program == now.program) return false;
        if (c.setting == "muted" && was.muted == now.muted) return false;
        if (c.setting == "solo" && was.solo == now.solo) return false;
        if (c.before == c.after) return false;
    }
    return true;
}

void locked() {
    Composition c = song();
    c.tracks[0].locked = true;
    const std::string chan = refusal(c, [](Composition& x) { x.tracks[0].channel = 2; });
    check(has(chan, "locks.refused") && has(chan, "track 'Bass' is locked (its settings would change): channel 2 to 3"),
          "channel only: refused, names channel 2 to 3: " + chan);
    const std::string both = refusal(c, [](Composition& x) {
        x.tracks[0].channel = 2;
        x.tracks[0].program = 34;
    });
    check(has(both, ": channel 2 to 3, program 33 to 34"), "channel and program: both named in order: " + both);
    check(refusal(c, [](Composition&) {}).empty(), "no change passes");
    const std::string mute = refusal(c, [](Composition& x) { x.tracks[0].muted = true; });
    check(has(mute, "(its settings would change): muted off to on"), "muted named: " + mute);
    // The person changed the lock itself: the exemption lets the channel change through, as before.
    Composition after = c;
    after.tracks[0].channel = 2;
    check(orch::lockViolations(c, after, {"track:Bass"}).empty(), "the exemption track:Bass passes the channel-only change");
    // Bars changed: the old text, no settings list.
    const std::string bars = refusal(c, [](Composition& x) { x.tracks[0].notes[0].pitch += 1; });
    check(has(bars, "track 'Bass' is locked (bar 1 would change)") && !has(bars, "): "), "a note change keeps its old text: " + bars);
    // A change only to the import source track is refused with the old words and no list (nothing to name).
    const std::string src = refusal(c, [](Composition& x) { x.tracks[0].sourceTrack = 3; });
    check(has(src, "track 'Bass' is locked (its settings would change)") && !has(src, "would change):"), "sourceTrack only: old words, no list: " + src);
}

void entering() {
    Composition c = song();
    c.sections[1].locked = true;
    const std::string r = refusal(c, [](Composition& x) { x.tracks[0].channel = 2; });
    check(has(r, "track 'Bass' would enter bar 9 with another channel"), "checkLocksBeforeSaving: entering with another channel: " + r);
    Composition after = c;
    after.tracks[0].channel = 2;
    const Status heard = orch::checkHeardAsBefore(c, after);
    check(!heard.ok() && has(heard.error().message, "track 'Bass' would enter bar 9 with another channel"), "checkHeardAsBefore names the channel");
    check(orch::trackHeardOtherwise(c, after.tracks[0]), "the merge question counts the channel");
    // A track with no notes in the locked bars may change channel.
    Composition quiet = song();
    quiet.sections[1].locked = true;
    std::erase_if(quiet.tracks[1].notes, [](const Note& n) { return n.start >= 8 * kBar; });
    check(refusal(quiet, [](Composition& x) { x.tracks[1].channel = 5; }).empty(), "a track silent in the locked bars may change channel");
    // A region lock without controller protection does not flag it.
    Composition notesOnly = song();
    RegionLock l;
    l.id = "rl1";
    l.start = 8 * kBar;
    l.end = 16 * kBar;
    l.kinds = kRegionNotes;
    l.reason = "approved melody";
    l.tracks = {notesOnly.tracks[0].id};
    check(setRegionLocks(notesOnly, {l}).ok(), "the notes-only region lock is valid");
    check(!has(refusal(notesOnly, [](Composition& x) { x.tracks[0].channel = 2; }), "another channel"), "a notes-only region lock does not flag the channel");
}

void planted() {
    // (a) a channel-blind check: the real check run on copies whose channels were set equal first.
    auto blind = [](const Composition& before, const std::function<void(Composition&)>& edit) {
        Composition after = before;
        edit(after);
        Composition b = before;
        for (std::size_t i = 0; i < b.tracks.size() && i < after.tracks.size(); ++i) after.tracks[i].channel = b.tracks[i].channel;
        const Status st = orch::checkLocksBeforeSaving(b, after);
        return st.ok() ? std::string() : st.error().code + ": " + st.error().message;
    };
    check(channelOracle(refusal), "the real check meets the channel oracle");
    check(!channelOracle(blind), "planted channel-blind check is rejected by the oracle");
    // (b) a report naming a setting that did not change.
    Track was = song().tracks[0], now = was;
    now.channel = 2;
    const auto real = orch::settingChanges(was, now);
    check(real.size() == 1 && real[0].setting == "channel" && real[0].before == "2" && real[0].after == "3" && namedSettingsDiffer(was, now, real),
          "the real list names only the channel");
    std::vector<orch::SettingChange> wrong = real;
    wrong.push_back({"program", "33", "33"});
    check(!namedSettingsDiffer(was, now, wrong), "planted report naming program is rejected by the oracle");
    check(orch::settingChanges(was, was).empty(), "equal tracks: no setting change");
}
}  // namespace

MG_TEST_MAIN_ARGS(channel_lock_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[argc - 1] : "all";
    if (mode == "locked" || mode == "all") locked();
    if (mode == "entering" || mode == "all") entering();
    if (mode == "planted" || mode == "all") planted();
    if (failures) {
        std::printf("channel_lock_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("channel_lock_check: OK %s\n", mode.c_str());
    return 0;
}
