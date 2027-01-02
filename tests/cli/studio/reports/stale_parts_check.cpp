// MG-3050 through the studio commands: proposals (six waiting proposals, six states), accept (what may not be accepted is still
// refused), merge_flags (a merge names the parts that now sound over other chords, and only those).
#include "mg_test_main.h"

#include <map>

#include "../../../core_standalone/moved_section_song.h"
#include "midigenesis/workspace/stale_parts.h"
#include "reports_common.h"
#include "studio_proposal_records.h"

using namespace reports;
using namespace mg;

namespace {

Composition bandSong() {
    Composition c;
    addTrack(c, "Bass", TrackRole::Bass);
    addTrack(c, "Lead", TrackRole::Lead);
    addTrack(c, "Drums", TrackRole::Drums);
    play(c, 0, 1, 8, 4, 36);
    play(c, 1, 1, 8, 4, 72);
    play(c, 2, 1, 8, 4, 42);
    for (int bar = 1; bar <= 8; ++bar) addChord(c, bar, 0);
    return c;
}
Note& noteAt(Composition& c, std::size_t track, int bar) {
    for (Note& n : c.tracks[track].notes)
        if (n.start == c.timeMap.barToTick(bar - 1)) return n;
    throw std::runtime_error("no note at the start of bar " + std::to_string(bar));
}
void otherChords(Composition& c, int first, int last) {
    for (ChordEvent& e : c.chords)
        if (e.start >= c.timeMap.barToTick(first - 1) && e.start < c.timeMap.barToTick(last)) {
            e.root = 9;
            e.pitchClasses = {9, 0, 4};
        }
}

// A waiting proposal on its own draft branch, recorded as `studio role run` records it.
std::string propose(Song& song, const std::string& name, const std::function<void(Composition&)>& change, const std::string& recordedHash = {}) {
    auto svc = song.service();
    const std::string base = svc.snapshot("main").value().revision.id.str(), branch = "proposal-" + name;
    EXPECT(svc.createBranch(branch, ws::BranchKind::Draft, "main", ws::Actor::user()).ok(), "a draft for " + name);
    Composition c = song.notes(branch);
    change(c);
    const ws::ChangeRequest req{branch, svc.snapshot(branch).value().token.str(), ws::envelopeFromScore(c).value(), ws::ChangeKind::AgentPatch, name, "song", {}};
    const auto done = svc.commit(req, ws::Actor::agent("bass_specialist"));
    EXPECT(done.ok(), "the proposal " + name + " is stored" + (done.ok() ? std::string() : ": " + done.error().message));
    if (!done.ok()) return {};
    const std::string id = done->revision.str();
    st::ProposalRecord r;
    r.id = id;
    r.role = "bass_specialist";
    r.task = name;
    r.baseRevision = base;
    r.candidateBranch = branch;
    r.candidateHash = recordedHash.empty() ? song.head(branch).revision.envelopeHash : recordedHash;
    r.tool = "song_propose";
    const Json none = Json::object();
    auto fresh = song.service();
    st::Invocation inv(fresh, none);
    EXPECT(st::appendProposalEvent(inv, st::kProposalStagedEvent, r).ok(), "the proposal " + name + " waits");
    return id;
}

void proposals(bool accept) {
    Song song(bandSong());
    EXPECT(song.studio({"proposals", "check"}).result()["count"].asInt() == 0, "nothing waits yet");
    const std::string reviewed = song.head().revision.id.str();
    std::map<std::string, std::string> id;
    id["fits"] = propose(song, "fits", [](Composition& c) { noteAt(c, 1, 1).pitch += 2; });
    id["stale"] = propose(song, "stale", [](Composition& c) { noteAt(c, 0, 5).pitch += 2; });
    id["conflict"] = propose(song, "conflict", [](Composition& c) { noteAt(c, 0, 3).pitch += 2; });
    id["locked"] = propose(song, "locked", [](Composition& c) { noteAt(c, 0, 7).pitch += 2; });
    id["unknown"] = propose(song, "unknown", [](Composition& c) { noteAt(c, 1, 2).pitch += 2; }, std::string(64, '0'));
    // The song moves on: another chord in bar 5, the same note in bar 3, a lock in bar 7.
    song.edit("newer", [](Composition& c) {
        otherChords(c, 5, 5);
        noteAt(c, 0, 3).pitch += 4;
    });
    song.edit("lock", [](Composition& c) { noteAt(c, 0, 7).locked = true; }, "main", ws::ChangeKind::LockChange);
    id["current"] = propose(song, "current", [](Composition& c) { noteAt(c, 1, 8).pitch += 2; });
    const std::string head = song.head().revision.id.str();

    if (accept) {  // No refusal is weaker: really accepting is refused and leaves the song alone, with and without the merge option.
        const auto refused = [&](const std::string& state, std::vector<std::string> more, const std::string& code) {
            std::vector<std::string> args{"proposals", "accept", id.at(state), "--base", reviewed};
            args.insert(args.end(), more.begin(), more.end());
            const Answer a = song.studio(args);
            EXPECT(a.code == 7 && a.error() == code && song.head().revision.id.str() == head, state + " is refused with " + code + " and the song stays: " + a.text());
        };
        for (const char* state : {"fits", "stale", "conflict", "locked"}) refused(state, {}, "ws.service.stale");
        refused("conflict", {"--merge-stale"}, "ws.merge.conflicts");
        refused("locked", {"--merge-stale"}, "ws.merge.locked");
        refused("stale", {"--merge-stale"}, "ws.proposal.context_stale");
        const Answer a = song.studio({"proposals", "accept", id["fits"], "--base", reviewed, "--merge-stale"});
        EXPECT(a.code == 0 && a.result()["applied"].asBool(), "an unrelated older proposal is admitted: " + a.text());
        return;
    }

    const std::size_t versions = song.versions(), events = song.events();
    const Answer r = song.studio({"proposals", "check"});
    EXPECT(r.code == 0 && r.result()["count"].asInt() == 6 && r.result()["admitted"].asInt() == 2 && r.result()["stale"].asInt() == 4, "the counts: " + r.text());
    EXPECT(r.result()["head"].asString() == head, "checked against the newest version");
    EXPECT(song.versions() == versions && song.events() == events, "the check stores nothing");
    const std::map<std::string, std::string> codes{{"current", ""}, {"fits", ""}, {"stale", "ws.proposal.context_stale"}, {"conflict", "ws.merge.conflicts"}, {"locked", "ws.merge.locked"}};
    for (const auto& [state, proposal] : id) {
        const Json* row = nullptr;
        for (const Json& p : r.result()["proposals"].asArray())
            if (p["proposal"].asString() == proposal) row = &p;
        EXPECT(row != nullptr, state + " is listed");
        if (!row) continue;
        EXPECT((*row)["state"].asString() == state, "state " + state + ": " + row->dump());
        if (const auto want = codes.find(state); want != codes.end()) EXPECT((*row)["code"].asString() == want->second, state + " has the code '" + want->second + "': " + row->dump());
        else EXPECT(!(*row)["code"].asString().empty(), "unknown says why: " + row->dump());
        // The acceptance agrees with the state, code for code.
        const std::string base = state == "current" ? head : reviewed;
        const Answer a = song.studio({"proposals", "accept", proposal, "--base", base, "--merge-stale", "--dry-run"});
        if (state == "current" || state == "fits") EXPECT(a.code == 0, state + " would be accepted: " + a.text());
        else if (state == "conflict" || state == "locked")  // a dry run lists the conflicts; `accept` below shows the refusal and its code
            EXPECT(!a.result()["applied"].asBool() && a.result()["report"]["conflicts"].size() > 0, state + " would not be accepted: " + a.text());
        else EXPECT(a.code != 0 && a.error() == (*row)["code"].asString(), state + " would be refused with the same code: " + a.text());
    }
    for (const Json& p : r.result()["proposals"].asArray())
        if (p["state"].asString() == "stale") EXPECT(p["detail"].asString().find("chords bars 5") != std::string::npos, "it names what changed and where: " + p.dump());
}

// MG-4967: the bass was made for C in bars 9-12. After B and C have changed places it is refused; after another name for C it is accepted.
void movedSection() {
    for (const bool swapped : {true, false}) {
        Song song(moved_song::song());
        const std::string reviewed = song.head().revision.id.str();
        const std::string id = propose(song, "bass", moved_song::addBass);
        song.edit(swapped ? "B and C change places" : "another name", [&](Composition& c) {
            if (swapped) moved_song::swapSections(c, 1, 2);
            else c.sections[2].label = "Refrain";
        });
        const std::string head = song.head().revision.id.str();
        const std::size_t versions = song.versions(), events = song.events();
        const Json row = song.studio({"proposals", "check"}).result()["proposals"].asArray().at(0);
        EXPECT(row["state"].asString() == (swapped ? "stale" : "fits"), "the list knows it before: " + row.dump());
        if (swapped) EXPECT(row["detail"].asString().find(moved_song::kSwapped) != std::string::npos, "and says where: " + row.dump());
        const Answer a = song.studio({"proposals", "accept", id, "--base", reviewed, "--merge-stale"});
        if (swapped) {
            EXPECT(a.code == 7 && a.error() == "ws.proposal.context_stale" && a.out.find(moved_song::kSwapped) != std::string::npos, "it is refused: " + a.text());
            // MG-1260: the refusal itself is recorded (so its spend stays visible); the song has no new version.
            const auto all = song.store->read().value()->events(100000).value();
            EXPECT(song.head().revision.id.str() == head && song.versions() == versions && song.events() == events + 1 && !all.empty() &&
                       all.front().kind == "studio.proposal.refused",
                   "nothing is stored but the refusal");
        } else {
            EXPECT(a.code == 0 && a.result()["applied"].asBool() && song.notes().tracks.size() == 2, "a name is no reason: " + a.text());
        }
    }
}

// A merge of the whole song takes notes and tracks; chords come with a bar range.
Json mergeReport(Song& song, const std::string& from, const std::string& bars = {}) {
    std::vector<std::string> args{"branch", "merge", "--branch", "main", "--from", from, "--dry-run"};
    if (!bars.empty()) args.insert(args.end(), {"--bars", bars});
    const Answer r = song.studio(args);
    EXPECT(r.code == 0, "the merge of " + from + " is possible: " + r.text());
    return r.result();
}

// The song and four drafts. In this test's host a dry run works on the store itself, so every report gets its own copy.
Song withDrafts(bool newChords) {
    Song song(bandSong());
    {
        auto svc = song.service();
        for (const char* name : {"lead", "chords", "spelling", "bass"}) (void)svc.createBranch(name, ws::BranchKind::Draft, "main", ws::Actor::user());
    }
    song.edit("one lead note", [](Composition& c) { noteAt(c, 1, 2).pitch += 2; }, "lead");
    song.edit("new chords", [](Composition& c) { otherChords(c, 5, 6); }, "chords");
    song.edit("another name", [](Composition& c) { c.chords[4].symbol = "Cmaj"; }, "spelling");
    song.edit("bass", [](Composition& c) { noteAt(c, 0, 5).pitch += 2; }, "bass");
    song.edit("a bass note", [](Composition& c) { noteAt(c, 0, 1).pitch += 2; });
    if (newChords) song.edit("new chords", [](Composition& c) { otherChords(c, 5, 6); });
    return song;
}

void mergeFlags() {
    Song song = withDrafts(false), one = withDrafts(false), other = withDrafts(false);

    // Nothing that the draft changed touches another part: no flag, and the report has no new field.
    EXPECT(!mergeReport(one, "lead").contains("stale_parts"), "an unrelated merge names no part");
    EXPECT(!mergeReport(other, "spelling", "5-6").contains("stale_parts"), "a chord written another way is no change");
    // New chords under the parts the song already has: both pitched parts, bars 5-6; the drums follow no chord.
    const std::string flagged = mergeReport(song, "chords", "5-6")["stale_parts"].dump();
    const auto part = [&](std::size_t i, const char* name, const char* from, const char* bars) {
        return "{\"bars\":" + std::string(bars) + ",\"from\":\"" + from + "\",\"kinds\":[\"chords\"],\"track\":" + std::to_string(song.notes().tracks[i].id) +
               ",\"track_name\":\"" + name + "\"}";
    };
    const auto same = [](const std::string& got, const std::string& want) { return Json::parse(got).value().dump() == Json::parse(want).value().dump(); };
    EXPECT(same(flagged, "[" + part(0, "Bass", "song", "[5,6]") + "," + part(1, "Lead", "song", "[5,6]") + "]"), "the two parts over the new chords: " + flagged);
    // The song has other chords now: the bass of the older draft was written for the old ones.
    Song moved = withDrafts(true), again = withDrafts(true);
    const std::string bass = mergeReport(moved, "bass")["stale_parts"].dump();
    EXPECT(same(bass, "[" + part(0, "Bass", "draft", "[5]") + "]"), "the draft's bass in the changed bar: " + bass);

    // A warning blocks nothing: the merge is still done.
    const Answer done = again.studio({"branch", "merge", "--branch", "main", "--from", "bass", "--base-revision", again.head().revision.id.str()});
    EXPECT(done.code == 0 && done.result()["applied"].asBool(), "the flagged merge is possible: " + done.text());
    EXPECT(ws::describeStaleParts({{1, "Bass", "song", {"chords"}, {5, 6, 9}}, {2, "Lead", "draft", {"chords", "key"}, {3}}}) ==
               "Bass, bars 5-6, 9 (chords); Lead, bar 3 (chords, key)",
           "as the merge window says it");
}

}  // namespace

MG_TEST_MAIN_ARGS(stale_parts_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    try {
        if (mode == "proposals") proposals(false);
        else if (mode == "accept") proposals(true);
        else if (mode == "merge_flags") mergeFlags();
        else if (mode == "moved_section") movedSection();
        else {
            std::printf("usage: stale_parts_check proposals|accept|merge_flags|moved_section\n");
            return 2;
        }
    } catch (const std::exception& e) {
        std::printf("FAIL exception: %s\n", e.what());
        return 1;
    }
    return finish("stale_parts_check", mode);
}
