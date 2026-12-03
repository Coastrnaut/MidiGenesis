// Qt-free accessible arrangement check (MG-531): links only mg_core and runs in every preset incl. core-only.
// Real records on an in-memory workspace (an agent candidate saved with saveCandidate and a composer-session record),
// read through the MG-444 overlay. For every track x section cell the spoken text names the track, its position, the
// section and its bars, and exactly the stored items of the overlay cell (or says none / no workspace); stale items are
// marked; the listing contains every track, section and unscoped item; the parity table is complete; the keyboard bar
// cursor starts and clamps as specified. Nothing is written by reading.
#include "mg_test_main.h"
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/arrange/accessible_arrangement.h"
#include "midigenesis/core/json.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::arrange;

namespace {

constexpr Tick B = 1920;

Composition seed() {
    Composition c;
    const char* labels[] = {"verse", "chorus", "bridge"};
    for (int i = 0; i < 3; ++i) {
        Section s;
        s.label = labels[i];
        s.type = labels[i];
        s.startBar = i * 4;
        s.bars = 4;
        c.sections.push_back(s);
    }
    const char* names[] = {"lead", "bass", "pad"};
    const TrackRole roles[] = {TrackRole::Lead, TrackRole::Bass, TrackRole::Pad};
    for (int t = 0; t < 3; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = names[t];
        tr.role = roles[t];
        tr.channel = t;
        for (int bar = 0; bar < 12; ++bar) tr.notes.push_back({c.allocateId(), bar * B, 480, 40 + 10 * t + bar, 80});
        c.tracks.push_back(tr);
    }
    return c;
}

bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

}  // namespace

MG_TEST_MAIN(accessible_arrangement_check) {
    // ---- parity table ----
    {
        const auto& t = timelineKeyEquivalents();
        std::set<std::string> ids;
        for (const auto& e : t) {
            CHECK(!e.id.empty() && !e.pointer.empty() && !e.keys.empty() && !e.endState.empty());
            CHECK(ids.insert(e.id).second);
        }
        for (const char* need : {"marker.click", "lane.click", "lane.ctrl_click", "bar.click", "bar.shift_click", "overview.click",
                                 "wheel", "ctrl_wheel", "tooltip", "escape"})
            CHECK(ids.count(need) == 1);
        std::printf("parity table: %zu pointer actions, each with keys\n", t.size());
    }

    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "song").take();
    auto person = ws::DocumentBridge::attach(svc).take();
    CHECK(person.edit(seed(), "seed").ok());
    auto head = svc.snapshot("main").take();
    // Candidate A: changes 3 lead notes in the chorus, adds 2 bass notes in the verse.
    Composition a = head.envelope.score;
    for (int bar = 4; bar < 7; ++bar) a.tracks[0].notes[static_cast<std::size_t>(bar)].pitch += 1;
    for (int k = 0; k < 2; ++k) a.tracks[1].notes.push_back({a.allocateId(), k * B + 960, 240, 30 + k, 70});
    a.tracks[1].sortEvents();
    auto ea = ws::candidateEnvelope(head.envelope, a, "candidate A").take();
    auto ca = ws::saveCandidate(svc, head, "workbench/test", ea, "workbench", "candidate A").take();
    ws::SessionRecord rec;
    rec.origin = "brief";
    rec.status = "waiting_review";
    rec.providerMode = "offline";
    rec.baseToken = head.token.str();
    rec.tasks = {{"workbench", "running"}, {"bass", "queued"}};
    ws::SessionProposalRecord p1;
    p1.id = "p1";
    p1.role = "workbench";
    p1.summary = "brighten the chorus";
    p1.status = "staged";
    p1.baseToken = head.token.str();
    p1.candidateRevision = ca.revision;
    p1.candidateHash = ca.hash;
    p1.candidateBranch = ca.branch;
    rec.proposals = {p1};
    CHECK(ws::saveDraft(svc, "main", ws::kSessionDraftKey, ws::sessionRecordToJson(rec).dump()).ok());

    const Composition song = svc.snapshot("main").value().envelope.score;
    auto tlr = tl::Timeline::build(song);
    CHECK(tlr.ok());
    const tl::Timeline timeline = std::move(tlr).take();
    const auto heads = svc.branches().value().size();
    auto ov = agentOverlayFor(svc, "main");
    CHECK(ov.ok());
    const AgentOverlay overlay = std::move(ov).take();
    CHECK(svc.branches().value().size() == heads);

    // ---- every cell: exactly the overlay's stored items ----
    int cellsWithWork = 0;
    for (std::size_t t = 0; t < song.tracks.size(); ++t) {
        for (std::size_t s = 0; s < song.sections.size(); ++s) {
            const std::string text = cellStatusText(song, timeline, song.tracks[t].id, s, &overlay);
            CHECK(has(text, song.tracks[t].name + " (track " + std::to_string(t + 1) + " of 3)"));
            CHECK(has(text, song.sections[s].label));
            const int first = song.sections[s].startBar + 1, last = song.sections[s].startBar + song.sections[s].bars;
            CHECK(has(text, "bars " + std::to_string(first) + "-" + std::to_string(last)));
            CHECK(!has(text, "%"));
            const OverlayCell* cell = overlay.cellAt(int(t), int(s));
            if (cell) {
                ++cellsWithWork;
                CHECK(has(text, overlay.cellText(*cell)));
                for (auto i : cell->items) CHECK(has(text, overlay.items[i].id));
            } else {
                CHECK(has(text, kNoWorkText));
            }
            // Without an overlay: never a status, always the workspace sentence.
            const std::string none = cellStatusText(song, timeline, song.tracks[t].id, s, nullptr);
            CHECK(has(none, kNoOverlayText) && !has(none, "pending"));
        }
    }
    CHECK(cellsWithWork == 2);  // lead x chorus, bass x verse
    {
        const std::string leadChorus = cellStatusText(song, timeline, song.tracks[0].id, 1, &overlay);
        CHECK(has(leadChorus, "proposal p1 [workbench, staged]"));
        std::printf("cell: %s\n", leadChorus.c_str());
        const std::string padWhole = cellStatusText(song, timeline, song.tracks[2].id, tl::kNoSection, &overlay);
        CHECK(has(padWhole, "whole song") && has(padWhole, kNoWorkText));
        const std::string leadWhole = cellStatusText(song, timeline, song.tracks[0].id, tl::kNoSection, &overlay);
        CHECK(has(leadWhole, "whole song: 1 section with AI work"));
        const std::string unknown = cellStatusText(song, timeline, 999999, 0, &overlay);
        CHECK(has(unknown, "not a track of this song"));
    }

    // ---- listing ----
    {
        const std::string listing = arrangementListing(song, timeline, &overlay);
        for (const auto& t : song.tracks) CHECK(has(listing, t.name));
        for (const auto& s : song.sections) CHECK(has(listing, s.label));
        for (auto i : overlay.unscoped) CHECK(has(listing, overlay.items[i].id));
        CHECK(has(listing, "12 notes") || has(listing, "4 notes"));
        CHECK(has(listing, "Not tied to a track or section"));
        CHECK(!has(listing, "%"));
        const std::string bare = arrangementListing(song, timeline, nullptr);
        CHECK(has(bare, kNoOverlayText) && !has(bare, "pending"));
        std::printf("listing: %zu characters\n", listing.size());
    }

    // ---- stale after a person edit ----
    {
        Composition edited = song;
        edited.tracks[2].notes[0].velocity = 90;
        CHECK(person.edit(edited, "tweak").ok());
        const Composition song2 = svc.snapshot("main").value().envelope.score;
        const tl::Timeline t2 = tl::Timeline::build(song2).take();
        const AgentOverlay o2 = agentOverlayFor(svc, "main").take();
        const std::string text = cellStatusText(song2, t2, song2.tracks[0].id, 1, &o2);
        CHECK(has(text, "stale: p1"));
    }

    // ---- bar cursor start ----
    {
        CHECK(keyboardStartBar(timeline, std::size_t(1), 0) == 4);
        CHECK(keyboardStartBar(timeline, std::nullopt, 7) == 7);
        CHECK(keyboardStartBar(timeline, std::nullopt, -3) == 0);
        CHECK(keyboardStartBar(timeline, std::nullopt, 500) == timeline.endBar() - 1);
        CHECK(keyboardStartBar(timeline, std::size_t(99), 2) == 2);  // unknown section: visible bar
    }

    // ---- empty song ----
    {
        Composition empty;
        const tl::Timeline te = tl::Timeline::build(empty).take();
        const std::string l = arrangementListing(empty, te, nullptr);
        CHECK(has(l, "0 tracks"));
        CHECK(keyboardStartBar(te, std::nullopt, 5) == 0);
    }

    std::printf("accessible_arrangement_check: OK\n");
    return 0;
}
