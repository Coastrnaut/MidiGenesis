// MG-3561 T020 (FR-010, SC-003): ten songs without locks go through the same changes as in the studio (edits of notes,
// key, tempo, metre and controllers, two sections of one name, an approval, constraints, a draft branch and its merge,
// undo, redo and restore) in a memory workspace with a fixed clock and fixed ids. The program prints every version with its
// fingerprints (envelope, score, lock, constraint and plan hashes, parents) and the answer to every change. Built from the
// revision before MG-3561 and from a revision with it, the two listings must be equal: a song without locks gets the
// same versions and fingerprints. In the suite it checks that no change of a song without locks is refused.
// Usage: mg_core_tests lockfree_versions_check [--list]
#include "mg_test_main.h"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"

using namespace mg;

namespace {

constexpr Tick kBar = 1920;  // 4/4, 480 ppq

// Song i: 8 + i bars, 1 + i % 3 pitched tracks plus drums for odd i, four sections (two called "Chorus" when i is even),
// a chord in every bar.
Composition song(int i) {
    Composition c;
    c.title = "Song " + std::to_string(i);
    const int bars = 8 + i;
    const char* labels[] = {"Intro", "Chorus", "Verse", i % 2 == 0 ? "Chorus" : "Outro"};
    for (int s = 0; s < 4; ++s) {
        Section sec;
        sec.label = labels[s];
        sec.type = "custom";
        sec.startBar = s * bars / 4;
        sec.bars = (s + 1) * bars / 4 - s * bars / 4;
        c.sections.push_back(sec);
    }
    const TrackRole roles[] = {TrackRole::Lead, TrackRole::Bass, TrackRole::Chords};
    for (int t = 0; t < 1 + i % 3; ++t) {
        Track track;
        track.id = c.allocateId();
        track.name = std::string("Track ") + char('A' + t);
        track.role = roles[t];
        track.channel = t;
        for (int bar = 0; bar < bars; ++bar)
            for (int k = 0; k < 2; ++k) {
                Note n;
                n.id = c.allocateId();
                n.start = bar * kBar + k * kBar / 2;
                n.duration = kBar / 2;
                n.pitch = 48 + 12 * (t == 0) - 12 * (t == 1) + (bar * 5 + k * 7 + i) % 12;
                n.velocity = 70 + (bar + t + i) % 40;
                track.notes.push_back(n);
            }
        c.tracks.push_back(track);
    }
    if (i % 2 == 1) {
        Track drums;
        drums.id = c.allocateId();
        drums.name = "Drums";
        drums.role = TrackRole::Drums;
        drums.channel = 9;
        for (int bar = 0; bar < bars; ++bar)
            for (int k = 0; k < 4; ++k) {
                Note n;
                n.id = c.allocateId();
                n.start = bar * kBar + k * kBar / 4;
                n.duration = kBar / 8;
                n.pitch = k % 2 ? 38 : 36;
                n.velocity = 100;
                drums.notes.push_back(n);
            }
        c.tracks.push_back(drums);
    }
    const int roots[] = {0, 5, 7, 9};
    for (int bar = 0; bar < bars; ++bar) {
        ChordEvent ch;
        ch.start = bar * kBar;
        ch.duration = kBar;
        ch.root = roots[bar % 4];
        ch.symbol = "chord";
        ch.pitchClasses = {roots[bar % 4], (roots[bar % 4] + 4) % 12, (roots[bar % 4] + 7) % 12};
        c.chords.push_back(ch);
    }
    return c;
}

struct Clock {
    std::int64_t ms = 1700000000000;
    ws::UtcTime operator()() {
        ms += 1000;
        return ws::UtcTime{ms};
    }
};

std::string listing(int i, int& refusals) {
    std::int64_t now = 1700000000000;
    std::uint64_t counter = 0;
    ws::IdGenerator ids([&now] { return now += 7; },
                        [&counter](std::uint8_t* out, std::size_t n) {
                            for (std::size_t k = 0; k < n; ++k) out[k] = static_cast<std::uint8_t>((counter * 131 + k * 17 + 3) & 0xff);
                            ++counter;
                            return true;
                        });
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "lock-free " + std::to_string(i), ids, Clock{}).take();
    auto person = ws::DocumentBridge::attach(svc).take();
    std::string out = "song " + std::to_string(i) + "\n";
    auto answer = [&](const char* what, const auto& r) {
        out += std::string("  ") + what + ": " + (r.ok() ? "stored" : r.error().code) + "\n";
        if (!r.ok()) ++refusals;
    };
    auto with = [&](auto change) {
        Composition c = person.score();
        change(c);
        return c;
    };
    answer("song", person.edit(song(i), "song"));
    answer("notes", person.edit(with([](Composition& c) { for (auto& n : c.tracks[0].notes) if (n.start / kBar == 2) n.pitch += 2; }), "notes"));
    answer("key", person.edit(with([](Composition& c) { c.keyChanges.push_back({2, {7, "major"}}); }), "key"));
    answer("tempo", person.edit(with([](Composition& c) { c.timeMap.setTempo(3 * kBar, 96); }), "tempo"));
    answer("metre", person.edit(with([](Composition& c) { c.timeMap.setMeter(5, 3, 4); }), "metre"));
    answer("controller", person.edit(with([](Composition& c) { c.tracks[0].controls.push_back({kBar, ControlType::ControlChange, 7, 80}); c.tracks[0].sortEvents(); }), "volume"));
    answer("sections", person.edit(with([](Composition& c) { c.sections[2].label = c.sections[1].label; }), "two of one name"));
    answer("approve", person.approve(with([](Composition& c) { c.tracks[0].notes[1].velocity = 50; }), person.token(), "approve"));
    {
        auto env = ws::envelopeWithScore(person.head().envelope, with([](Composition& c) { c.tracks[0].notes[2].duration /= 2; }), "constraints");
        if (env.ok()) answer("constraints", person.commitEnvelope(std::move(env).take(), ws::ChangeKind::Constraints, person.token(), "constraints"));
    }
    // A draft branch with one change, merged back.
    const auto base = person.head();
    const auto agent = ws::Actor::agent("arranger");
    answer("branch", svc.createBranch("draft/idea", ws::BranchKind::Draft, base.revision.id.str(), agent));
    ws::ChangeRequest r;
    r.branch = "draft/idea";
    r.baseToken = base.token.str();
    Composition idea = base.envelope.score;
    idea.tracks.back().notes.front().pitch += 1;
    r.proposed = ws::envelopeWithScore(base.envelope, idea, "idea").take();
    r.kind = ws::ChangeKind::AgentPatch;
    r.reason = "idea";
    const auto committed = svc.commit(r, agent);
    answer("idea", committed);
    if (committed.ok()) answer("merge", person.merge(r.proposed, base.token.str(), {committed.value().revision}, "merge"));
    answer("undo", person.undo());
    answer("redo", person.redo());
    answer("restore", person.restoreTo(base, "back"));
    for (const auto& branch : {std::string("main"), std::string("draft/idea")}) {
        auto h = svc.history(branch, 1000);
        if (!h.ok()) continue;
        out += "  branch " + branch + "\n";
        for (const auto& v : h.value()) {
            out += "    " + std::to_string(v.record.sequence) + " " + v.record.id.str() + " env=" + v.record.envelopeHash + " score=" + v.record.scoreHash +
                   " locks=" + v.record.lockHash + " constraints=" + v.record.constraintHash + " plan=" + v.record.planHash.value_or("-") + " parents=";
            for (const auto& p : v.record.parents) out += p.str() + ",";
            out += " token=" + v.token.str() + " reason=" + v.record.reason + "\n";
        }
    }
    return out;
}

}  // namespace

MG_TEST_MAIN_ARGS(lockfree_versions_check, int argc, char** argv) {
    const bool list = argc > 1 && std::strcmp(argv[1], "--list") == 0;
    int refusals = 0;
    std::string all;
    for (int i = 0; i < 10; ++i) all += listing(i, refusals);
    if (list) std::fputs(all.c_str(), stdout);
    if (refusals != 0) {
        std::fprintf(stderr, "%d change(s) of songs without locks were refused\n", refusals);
        return 1;
    }
    std::printf("lockfree_versions_check: OK\n");
    return 0;
}
