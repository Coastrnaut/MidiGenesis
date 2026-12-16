// MG-1633 Qt-free check backlog.cap_0228.ac04_disjoint_stale_edit_rebased: an out-of-date part whose surroundings did not
// change is prepared on the current song with the same notes, also when another edit took the number of its new track;
// nothing is stored until the caller commits it, against the current version only. Refused when what the part read
// changed, a track of its role was added, its track is gone or locked, or it would add a clash it did not have before.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/orchestration/state.h"
#include "midigenesis/core/engine_record.h"
#include "midigenesis/theory/checkers.h"
#include "midigenesis/workspace/stale_edit.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) do { const auto& r_ = (r); if (r_.ok() || r_.error().code != (c)) { \
    std::fprintf(stderr, "expected %s, got %s (%s:%d)\n", c, r_.ok() ? "ok" : r_.error().code.c_str(), __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
using mg::Composition;
using mg::StableId;
using mg::Tick;
using mg::TrackRole;

mg::Track& track(Composition& c, StableId id) {
    for (auto& t : c.tracks)
        if (t.id == id) return t;
    return c.tracks.front();
}

StableId addTrack(Composition& c, const std::string& name, TrackRole role, const std::vector<int>& pitchPerBar) {
    mg::Track t;
    t.id = c.allocateId();
    t.name = name;
    t.role = role;
    t.channel = static_cast<int>(c.tracks.size());
    for (std::size_t b = 0; b < pitchPerBar.size(); ++b)
        t.notes.push_back(mg::Note{c.allocateId(), c.timeMap.barToTick(static_cast<int>(b)), 960, pitchPerBar[b], 90});
    c.tracks.push_back(t);
    return t.id;
}

mg::ChordEvent chord(const Composition& c, int bar, const std::string& symbol, int root) {
    mg::ChordEvent e;
    e.start = c.timeMap.barToTick(bar);
    e.duration = c.timeMap.ticksPerBar(bar);
    e.symbol = symbol;
    e.root = root;
    e.pitchClasses = {root % 12, (root + 4) % 12, (root + 7) % 12};
    return e;
}

// Four bars with a lead.
Composition song(const std::vector<int>& lead = {72, 74, 76, 77}) {
    Composition c;
    c.title = "Reapply";
    c.timeMap = mg::TimeMap(480);
    for (int b = 0; b < 4; ++b) c.chords.push_back(chord(c, b, "C", 0));
    addTrack(c, "Lead", TrackRole::Lead, lead);
    return c;
}

struct Part {
    mg::edit::ScopedProposal proposal;
    std::vector<StableId> added, read;
};

// A bass part for the whole song, as the Develop idea panel makes it: the base gets an empty new track.
Part bassPart(const Composition& score, const std::string& token) {
    Part p;
    p.read = {score.tracks[0].id};
    Composition base = score;
    p.added = {addTrack(base, "Bass", TrackRole::Bass, {})};
    Composition result = base;
    for (int b = 0; b < 4; ++b)
        track(result, p.added[0]).notes.push_back(mg::Note{result.allocateId(), result.timeMap.barToTick(b), 960, 48, 88});
    p.proposal = mg::edit::makeScopedProposal(base, token, result, mg::edit::RegenScope{p.added, 0, base.timeMap.barToTick(4)}).take();
    return p;
}

mg::Result<Reapplication> again(const Part& p, const Composition& head) {
    return prepareReapplication(p.proposal, p.added, p.read, head, "now");
}

using Key = std::tuple<Tick, Tick, int, int>;
std::vector<Key> notes(const Composition& c, const std::string& name) {
    std::vector<Key> out;
    for (const auto& t : c.tracks)
        if (t.name == name)
            for (const auto& n : t.notes) out.emplace_back(n.start, n.duration, n.pitch, n.velocity);
    return out;
}

int sameNotesOnTheCurrentSong() {
    const Composition base = song();
    const Part p = bassPart(base, "then");
    Composition head = base;
    const StableId pad = addTrack(head, "Pad", TrackRole::Other, {84, 84, 84, 84});
    CHECK(pad == p.added[0]);  // the other edit took the number of the part's new track
    auto r = again(p, head);
    CHECK(r.ok());
    const auto& q = r->proposal;
    CHECK(q.baseToken == "now" && q.scope.begin == p.proposal.scope.begin && q.scope.end == p.proposal.scope.end);
    CHECK(r->newTracks.size() == 1 && r->newTracks[0] != pad && q.scope.tracks == r->newTracks);
    CHECK(r->notesAdded == 4 && r->notesRemoved == 0);
    CHECK(notes(q.result, "Bass") == notes(p.proposal.result, "Bass"));
    CHECK(notes(q.result, "Pad") == notes(head, "Pad") && notes(q.result, "Lead") == notes(head, "Lead"));
    CHECK(q.result.tracks.size() == 3);
    CHECK(q.result.metadata == head.metadata);  // without a plan there is no record of engines
    // MG-2232: in a song that came from a plan, the record goes to the track of the current song.
    Part planned = p;
    planned.proposal.report.strategies = {{p.added[0], mg::edit::ResolvedStrategy{"bass_walking"}}};
    Composition plannedHead = head;
    plannedHead.metadata[mg::kPlanCompilerMetadata] = "test";
    auto r3 = again(planned, plannedHead);
    CHECK(r3.ok() && r3->proposal.result.metadata.at(mg::engineRecordKey(r3->newTracks[0])) == "plan;1-4=bass_walking");
    // Prepared once more after another edit: the new track ids of the first time are the part's own.
    Composition later = head;
    addTrack(later, "Bell", TrackRole::Other, {96});
    auto r2 = prepareReapplication(q, r->newTracks, p.read, later, "later");
    CHECK(r2.ok() && r2->proposal.baseToken == "later" && notes(r2->proposal.result, "Bass") == notes(q.result, "Bass"));
    return 0;
}

int refusals() {
    const Composition base = song();
    const Part p = bassPart(base, "then");
    Composition head = base;
    head.chords[2] = chord(head, 2, "F", 5);
    CODE(again(p, head), "ws.proposal.context_stale");
    CHECK(again(p, head).error().message.find("chords bars 3") != std::string::npos);
    head = base;
    head.key.tonic = (head.key.tonic + 2) % 12;
    CODE(again(p, head), "ws.proposal.context_stale");
    head = base;
    head.timeMap.setTempo(head.timeMap.barToTick(2), 90.0);
    CODE(again(p, head), "ws.proposal.context_stale");
    CHECK(again(p, head).error().message.ends_with("changed: meter or tempo bars 3-4"));
    head = base;
    head.timeMap.setMeter(3, 3, 4);
    CODE(again(p, head), "ws.proposal.context_stale");
    CHECK(again(p, head).error().message.find("meter or tempo bars 4") != std::string::npos);
    head = base;
    head.tracks[0].notes[1].pitch += 1;  // the lead the part was made around
    CODE(again(p, head), "ws.proposal.context_stale");
    CHECK(again(p, head).error().message.ends_with("changed: track \"Lead\" bars 2"));
    head = base;
    head.sections.push_back({"intro", "intro", 2, 2, 0.5, 0.5, false});
    CODE(again(p, head), "ws.proposal.context_stale");
    CHECK(again(p, head).error().message.ends_with("changed: sections bars 3"));
    head = base;
    addTrack(head, "My bass", TrackRole::Bass, {40});
    CODE(again(p, head), "ws.proposal.context_stale");
    CHECK(again(p, head).error().message.find("My bass") != std::string::npos);

    // A part on a track the song already has: gone, locked, edited in its bars.
    Composition withBass = song();
    const StableId bass = addTrack(withBass, "Bass", TrackRole::Bass, {48, 48, 48, 48});
    Part own;
    own.read = {withBass.tracks[0].id};
    Composition result = withBass;
    for (int b = 0; b < 2; ++b) track(result, bass).notes[static_cast<std::size_t>(b)].velocity = 70;
    auto made = mg::edit::makeScopedProposal(withBass, "then", result, mg::edit::RegenScope{{bass}, 0, withBass.timeMap.barToTick(2)});
    CHECK(made.ok());
    own.proposal = made.value();
    Composition other = withBass;
    addTrack(other, "Pad", TrackRole::Other, {84});
    track(other, bass).notes[3].velocity = 50;  // outside the part's bars
    auto fine = again(own, other);
    CHECK(fine.ok() && fine->notesAdded == 2 && fine->notesRemoved == 2 && fine->newTracks.empty());
    CHECK(std::get<3>(notes(fine->proposal.result, "Bass")[3]) == 50);
    other = withBass;
    track(other, bass).locked = true;
    CODE(again(own, other), "ws.service.locked");
    other = withBass;
    track(other, bass).notes[0].pitch = 50;
    CODE(again(own, other), "ws.proposal.context_stale");
    other = withBass;
    std::erase_if(other.tracks, [&](const mg::Track& t) { return t.id == bass; });
    CODE(again(own, other), "ws.proposal.context_stale");
    return 0;
}

int clashes() {
    // The current song has a low part that crosses the bass in bar 3: new with the part, so no offer.
    const Composition base = song();
    const Part p = bassPart(base, "then");
    Composition head = base;
    addTrack(head, "Low", TrackRole::Other, {40, 40, 55, 40});
    CODE(again(p, head), "ws.proposal.semantic");
    // The lead dips below the bass in bar 2: the person already had that clash in the part they chose.
    const Composition dip = song({72, 40, 76, 77});
    const Part q = bassPart(dip, "then");
    Composition moved = dip;
    addTrack(moved, "Pad", TrackRole::Other, {84});
    CHECK(again(q, moved).ok());
    // Two tracks of the current song cross each other, away from the part: the person made that clash, not the part.
    Composition crossing = base;
    addTrack(crossing, "High", TrackRole::Other, {60, 60, 60, 60});
    addTrack(crossing, "Middle", TrackRole::Other, {55, 55, 65, 55});
    const auto clashesIn = [](const Composition& c) { return mg::theory::checkVoiceLeadingMetric(c).findings.size(); };
    CHECK(clashesIn(crossing) > clashesIn(base));
    CHECK(again(p, crossing).ok());
    return 0;
}

int storedOnlyByTheCaller() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "reapply").take();
    auto put = [&](const Composition& score, const std::string& token) {
        ChangeRequest r;
        r.branch = "main";
        r.baseToken = token;
        r.proposed = svc.snapshot("main").value().envelope;
        r.proposed.score = score;
        r.proposed.locks = mg::orch::lockSummaryOf(score);
        r.kind = ChangeKind::ManualEdit;
        r.reason = "edit";
        return svc.commit(r, Actor::user());
    };
    auto token = [&] { return svc.snapshot("main").value().token.str(); };
    CHECK(put(song(), token()).ok());
    const Part p = bassPart(svc.snapshot("main").value().envelope.score, token());
    Composition next = svc.snapshot("main").value().envelope.score;
    addTrack(next, "Pad", TrackRole::Other, {84, 84, 84, 84});
    CHECK(put(next, token()).ok());
    const std::size_t versions = svc.history("main", 100).value().size();
    const auto head = svc.snapshot("main").value();
    auto r = prepareReapplication(p.proposal, p.added, p.read, head.envelope.score, head.token.str());
    CHECK(r.ok());
    CHECK(svc.history("main", 100).value().size() == versions && token() == head.token.str());
    CODE(put(r->proposal.result, p.proposal.baseToken), "ws.service.stale");  // the old version is never accepted
    CHECK(svc.history("main", 100).value().size() == versions);
    CHECK(put(r->proposal.result, r->proposal.baseToken).ok());
    CHECK(svc.history("main", 100).value().size() == versions + 1);
    const Composition stored = svc.snapshot("main").value().envelope.score;
    CHECK(notes(stored, "Bass") == notes(p.proposal.result, "Bass") && notes(stored, "Pad") == notes(next, "Pad"));
    return 0;
}
}  // namespace

MG_TEST_MAIN(stale_reapply_check) {
    if (sameNotesOnTheCurrentSong() || refusals() || clashes() || storedOnlyByTheCaller()) return 1;
    std::puts("stale_reapply_check: OK");
    return 0;
}
