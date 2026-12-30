// Qt-free agent overlay check (MG-444): links only mg_core and runs in every preset incl. core-only.
// Real records on an in-memory workspace: two agent candidates stored with saveCandidate, a composer-session record
// stored in the checkpoint draft bundle, a person-made alternative branch. Per-cell counts and items against
// hand-computed values; listed ids equal the stored ids and resolve; task coverage by role and "scope not recorded";
// missing candidate; stale marking; unreadable record; no percentages; and reading writes nothing.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/arrange/agent_overlay.h"
#include "midigenesis/core/json.h"
#include "midigenesis/timeline/cues.h"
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
        s.startBar = i * 4;
        s.bars = 4;
        c.sections.push_back(s);
    }
    for (int t = 0; t < 2; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = t == 0 ? "lead" : "bass";
        tr.role = t == 0 ? TrackRole::Lead : TrackRole::Bass;
        tr.channel = t;
        for (int bar = 0; bar < 12; ++bar) tr.notes.push_back({c.allocateId(), bar * B, 480, (t == 0 ? 60 : 36) + bar, 80});
        c.tracks.push_back(tr);
    }
    for (int i = 0; i < 3; ++i) {
        ChordEvent ch;
        ch.start = i * 4 * B;
        ch.duration = 4 * B;
        ch.symbol = "C";
        c.chords.push_back(ch);
    }
    return c;
}

bool noPercent(const std::string& s) { return s.find('%') == std::string::npos; }

}  // namespace

MG_TEST_MAIN(agent_overlay_check) {
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "song").take();
    auto person = ws::DocumentBridge::attach(svc).take();
    CHECK(person.edit(seed(), "seed").ok());
    auto head = svc.snapshot("main").take();

    // Candidate A (workbench): changes 3 lead notes in the chorus (bars 4..6), adds 2 bass notes in the verse.
    Composition a = head.envelope.score;
    for (int bar = 4; bar < 7; ++bar) a.tracks[0].notes[static_cast<std::size_t>(bar)].pitch += 1;
    for (int k = 0; k < 2; ++k) a.tracks[1].notes.push_back({a.allocateId(), k * B + 960, 240, 40 + k, 70});
    a.tracks[1].sortEvents();
    auto ea = ws::candidateEnvelope(head.envelope, a, "candidate A").take();
    auto ca = ws::saveCandidate(svc, head, "workbench/test", ea, "workbench", "candidate A").take();
    // Candidate B (harmony): changes the bridge chord.
    Composition b = head.envelope.score;
    b.chords[2].symbol = "Am";
    auto eb = ws::candidateEnvelope(head.envelope, b, "candidate B").take();
    auto cb = ws::saveCandidate(svc, head, "session/harmony", eb, "harmony", "candidate B").take();
    // A person-made alternative branch (not AI work).
    auto alt = svc.createBranch("template/pop-9", ws::BranchKind::Alternative, head.revision.id.str(), ws::Actor::user()).take();
    {
        Composition p = head.envelope.score;
        p.tracks[0].notes[0].pitch += 5;
        ws::ChangeRequest req;
        req.branch = alt.name;
        req.baseToken = head.token.str();
        req.proposed = ws::envelopeWithScore(head.envelope, p, "person").take();
        req.kind = ws::ChangeKind::ManualEdit;
        CHECK(svc.commit(req, ws::Actor::user()).ok());
    }
    // Composer-session record: tasks and proposals pointing at the real candidates.
    ws::SessionRecord rec;
    rec.origin = "brief";
    rec.status = "waiting_review";
    rec.providerMode = "offline";
    rec.baseToken = head.token.str();
    rec.tasks = {{"workbench", "running"}, {"harmony", "waiting_review"}, {"bass", "queued"}};
    ws::SessionProposalRecord p1;
    p1.id = "p1";
    p1.role = "workbench";
    p1.summary = "brighten the chorus melody";
    p1.status = "staged";
    p1.baseToken = head.token.str();
    p1.candidateRevision = ca.revision;
    p1.candidateHash = ca.hash;
    p1.candidateBranch = ca.branch;
    ws::SessionProposalRecord p2 = p1;
    p2.id = "p2";
    p2.role = "harmony";
    p2.summary = "minor bridge";
    p2.candidateRevision = cb.revision;
    p2.candidateHash = cb.hash;
    p2.candidateBranch = cb.branch;
    ws::SessionProposalRecord p3 = p1;
    p3.id = "p3";
    p3.role = "bass";
    p3.summary = "walking bass";
    p3.candidateRevision = head.revision.id;  // a stored revision that is not an agent candidate
    p3.candidateBranch = "";
    rec.proposals = {p1, p2, p3};
    CHECK(ws::saveDraft(svc, "main", ws::kSessionDraftKey, ws::sessionRecordToJson(rec).dump()).ok());

    // Read-only proof: everything identical before/after.
    auto headsOf = [&] {
        std::vector<std::string> v;
        auto all = svc.branches().take(); for (const auto& br : all) v.push_back(br.name + "=" + (br.head ? br.head->str() : ""));
        return v;
    };
    const auto headsBefore = headsOf();
    CHECK(headsBefore.size() == 4);  // main, two candidate drafts, the person-made alternative
    const auto histBefore = svc.history("main", 1000).value().size();
    const auto cpBefore = svc.latestCheckpoint("main").value()->record.id.str();

    auto o = agentOverlayFor(svc, "main").take();
    CHECK(headsOf() == headsBefore);
    CHECK(svc.history("main", 1000).value().size() == histBefore);
    CHECK(svc.latestCheckpoint("main").value()->record.id.str() == cpBefore);

    // Items: p1, p2, p3 (proposals), then no extra candidate (both used by proposals), then 3 tasks.
    CHECK(o.items.size() == 6);
    CHECK(o.items[0].id == "p1" && o.items[0].revision && *o.items[0].revision == ca.revision && o.items[0].branch == ca.branch);
    CHECK(o.items[1].id == "p2" && *o.items[1].revision == cb.revision);
    CHECK(o.items[2].id == "p3" && o.items[2].note == "stored candidate not found");
    CHECK(o.items[0].added == 2 && o.items[0].changed == 3 && o.items[0].removed == 0 && !o.items[0].harmonyChanged);
    CHECK(o.items[1].harmonyChanged && o.items[1].added == 0 && o.items[1].changed == 0);
    // Cells.
    const auto* leadChorus = o.cellAt(0, 1);
    CHECK(leadChorus && leadChorus->changed == 3 && leadChorus->added == 0);
    const auto* bassVerse = o.cellAt(1, 0);
    CHECK(bassVerse && bassVerse->added == 2);
    const auto* harmonyBridge = o.cellAt(-1, 2);
    CHECK(harmonyBridge != nullptr);
    CHECK(o.cellAt(0, 0) == nullptr && o.cellAt(1, 2) == nullptr);
    // Ids listed in a cell are the stored ones and resolve; the same-role task is listed there too.
    {
        std::set<std::string> ids;
        for (auto i : leadChorus->items) ids.insert(o.items[i].id);
        CHECK(ids == (std::set<std::string>{"p1", "task:0"}));
        CHECK(svc.snapshotAt(o.items[0].revision->str()).ok());
        CHECK(svc.snapshotAt(o.items[1].revision->str()).ok());
        std::set<std::string> hids;
        for (auto i : harmonyBridge->items) hids.insert(o.items[i].id);
        CHECK(hids == (std::set<std::string>{"p2", "task:1"}));
    }
    // Task without proposals in a cell: scope not recorded (bass proposal has no candidate).
    CHECK(o.items[5].id == "task:2" && o.items[5].note == "scope not recorded");
    {
        std::set<std::string> un;
        for (auto i : o.unscoped) un.insert(o.items[i].id);
        CHECK(un == (std::set<std::string>{"p3", "task:2"}));
    }
    // Person-made alternative not shown.
    for (const auto& it : o.items) CHECK(it.branch != "template/pop-9");
    // No percentages anywhere.
    CHECK(noPercent(o.text()));
    for (const auto& c : o.cells) CHECK(noPercent(o.cellText(c)));
    CHECK(o.cellText(*leadChorus).find("proposal p1 [workbench, staged]") != std::string::npos);
    CHECK(!o.items[0].stale);

    // Stale: the person edits main; proposals and candidates were prepared against the older version.
    {
        Composition edited = svc.snapshot("main").value().envelope.score;
        edited.tracks[1].notes[11].velocity = 90;
        CHECK(person.edit(edited, "tweak").ok());
        auto o2 = agentOverlayFor(svc).take();
        CHECK(o2.items[0].stale && o2.items[1].stale);
        CHECK(o2.text().find("prepared against an older version") != std::string::npos);
        // MG-5345: the words that the colour check holds for this state are the ones listed here.
        std::string words;
        for (const auto& s : tl::cueCatalog(roll::TrackPalette::builtin(), roll::Theme::Light))
            if (s.surface == "overlay.status" && s.state == "stale") words = s.text;
        CHECK(words.rfind("staged", 0) == 0 && words.size() > 6 && o2.text().find(words.substr(6)) != std::string::npos);
        // Candidate A now also differs from the head in the bass outro note (the person's change is not in it).
        CHECK(o2.items[0].changed == 4);
    }
    // A candidate outside the session is listed by its branch with status "candidate".
    {
        Composition c = svc.snapshot("main").value().envelope.score;
        c.tracks[0].notes[9].pitch -= 1;  // bridge
        auto h = svc.snapshot("main").take();
        auto ec = ws::candidateEnvelope(h.envelope, c, "assistant").take();
        auto cc = ws::saveCandidate(svc, h, "assistant/test", ec, "assistant", "assistant proposal").take();
        auto o3 = agentOverlayFor(svc).take();
        bool found = false;
        for (const auto& it : o3.items)
            if (it.kind == OverlayItemKind::Candidate && it.branch == cc.branch) {
                found = true;
                CHECK(it.status == "candidate" && it.role == "assistant" && *it.revision == cc.revision && !it.stale);
            }
        CHECK(found);
        const auto* cell = o3.cellAt(0, 2);
        CHECK(cell && cell->changed >= 1);
    }
    // Unreadable session record: reported, candidates still shown.
    {
        CHECK(ws::saveDraft(svc, "main", ws::kSessionDraftKey, "{not json").ok());
        auto o4 = agentOverlayFor(svc).take();
        bool reported = false, anyCandidate = false;
        for (const auto& it : o4.items) {
            reported = reported || it.status == "unreadable";
            anyCandidate = anyCandidate || it.kind == OverlayItemKind::Candidate;
        }
        CHECK(reported && anyCandidate);
    }
    // T011: notes on a track the song lacks go to the new-tracks row (-2); notes after the last section to column -1.
    {
        const Composition base = seed();
        Composition c = base;
        Track extra;
        extra.id = c.allocateId();
        extra.name = "strings";
        extra.notes.push_back({c.allocateId(), 0, 480, 70, 80});
        c.tracks.push_back(extra);
        c.tracks[0].notes.push_back({c.allocateId(), 13 * B, 480, 90, 80});  // bar 14, outside every section
        CandidateInput in;
        in.branch = "draft/x";
        in.author = "agent:orchestrator";
        in.revision = head.revision.id;
        in.score = c;
        auto x = buildAgentOverlay(base, "w1-1-x", std::nullopt, {in});
        const auto* nt = x.cellAt(-2, 0);
        CHECK(nt && nt->added == 1);
        const auto* out = x.cellAt(0, -1);
        CHECK(out && out->added == 1);
        CHECK(x.items.size() == 1 && x.items[0].added == 2 && x.items[0].role == "orchestrator");
    }
    // Pure build: no session, no candidates.
    {
        auto e = buildAgentOverlay(seed(), "w1-1-x", std::nullopt, {});
        CHECK(e.items.empty() && e.cells.empty() && noPercent(e.text()));
    }

    std::printf("agent_overlay_check: OK\n");
    return 0;
}
