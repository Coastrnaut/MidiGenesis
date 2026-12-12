// MG-1238 Qt-free check core.workspace_proposal_context: a scoped proposal records the context it read (base revision,
// scope, read set). Chords rewritten under its bars after the base are named and its acceptance is refused with nothing
// stored; a renamed track or section is not a context change; key, meter, tempo, form and in-scope note changes are
// named with their bars; changes outside the range are ignored; a missing base is refused.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/stale_proposal.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;
using mg::Composition;
using mg::Tick;
using mg::Result;
using mg::StableId;

constexpr int kBars = 16;

mg::ChordEvent chord(const Composition& c, int bar, const std::string& sym, int root) {
    mg::ChordEvent e;
    e.start = c.timeMap.barToTick(bar);
    e.duration = c.timeMap.ticksPerBar(bar);
    e.symbol = sym;
    e.root = root;
    e.pitchClasses = {root % 12, (root + 4) % 12, (root + 7) % 12};
    return e;
}

Composition song() {
    Composition c;
    c.title = "Context";
    c.timeMap = mg::TimeMap(480);
    c.sections = {mg::Section{"A", "verse", 0, 8, 0.5, 0.5, false}, mg::Section{"B", "chorus", 8, 8, 0.5, 0.5, false}};
    const char* syms[] = {"C", "Am", "F", "G"};
    const int roots[] = {0, 9, 5, 7};
    for (int b = 0; b < kBars; ++b) c.chords.push_back(chord(c, b, syms[b % 4], roots[b % 4]));
    mg::Track bass;
    bass.id = c.allocateId();
    bass.name = "bass";
    mg::Track drums;
    drums.id = c.allocateId();
    drums.name = "drums";
    drums.channel = 9;
    for (int b = 0; b < kBars; ++b) {
        const Tick t = c.timeMap.barToTick(b);
        bass.notes.push_back(mg::Note{c.allocateId(), t, 960, 36 + roots[b % 4], 90});
        drums.notes.push_back(mg::Note{c.allocateId(), t, 120, 36, 100});
    }
    c.tracks = {bass, drums};
    return c;
}

StableId bassId(const Composition& c) { return c.tracks[0].id; }
StableId drumsId(const Composition& c) { return c.tracks[1].id; }

// Commits `score` on `branch` as the next version.
Result<CommitResult> put(WorkspaceService& svc, const std::string& branch, const Composition& score, const char* why) {
    auto head = svc.snapshot(branch);
    if (!head) return head.error();
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = head->token.str();
    r.proposed = head->envelope;
    r.proposed.score = score;
    r.proposed.locks = mg::orch::lockSummaryOf(score);
    r.kind = ChangeKind::ManualEdit;
    r.reason = why;
    return svc.commit(r, Actor::user());
}

// A bass proposal for bars 9-16 on the branch head.
std::optional<std::pair<mg::edit::ScopedProposal, ProposalContext>> bassProposal(WorkspaceService& svc, const std::string& branch) {
    auto snap = svc.snapshot(branch);
    if (!snap) return std::nullopt;
    const Composition& base = snap->envelope.score;
    Composition result = base;
    const Tick begin = base.timeMap.barToTick(8), end = base.timeMap.barToTick(kBars);
    for (auto& n : result.tracks[0].notes)
        if (n.start >= begin && n.start < end) n.pitch += 12;
    auto p = mg::edit::makeScopedProposal(base, snap->token.str(), result, mg::edit::RegenScope{{bassId(base)}, begin, end});
    if (!p) {
        std::fprintf(stderr, "proposal refused: %s\n", p.error().message.c_str());
        return std::nullopt;
    }
    return std::make_pair(p.value(), contextOf(snap.value(), p.value()));
}

struct Fixture {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    Fixture() {
        svc.emplace(WorkspaceService::create(store, "context").take());
        (void)put(*svc, "main", song(), "song");
        Composition second = song();
        second.title = "Context v2";
        (void)put(*svc, "main", second, "retitle");  // a second version so the base is not the first
    }
    std::size_t versions() { return svc->history("main", 100).value().size(); }
};

int checkChordRewriteNamed() {  // AC-1
    Fixture f;
    CHECK(f.versions() >= 2);
    auto prop = bassProposal(*f.svc, "main");
    CHECK(prop.has_value());
    const auto& [proposal, ctx] = *prop;
    CHECK(ctx.scopeTracks.size() == 1 && ctx.baseToken == proposal.baseToken);
    Composition next = f.svc->snapshot("main")->envelope.score;
    for (int b = 8; b < 12; ++b) next.chords[b] = chord(next, b, "Bb", 10);
    CHECK(put(*f.svc, "main", next, "chords rewritten").ok());
    const std::size_t before = f.versions();
    auto findings = checkProposalContext(*f.svc, ctx, "main");
    CHECK(findings.ok() && findings->size() == 1);
    CHECK(findings->front().kind == ContextKind::Chords && findings->front().bars == (std::vector<int>{9, 10, 11, 12}));
    auto res = acceptWithContext(*f.svc, proposal, ctx, "main", Actor::user());
    CHECK(CODE(res, "ws.proposal.context_stale"));
    CHECK(res.error().message.find("chords bars 9-12") != std::string::npos);
    CHECK(f.versions() == before);

    // A base on another branch is compared the same way.
    CHECK(f.svc->createBranch("alt", BranchKind::Alternative, "main", Actor::user()).ok());
    Composition alt = f.svc->snapshot("alt")->envelope.score;
    alt.title = "Context alt";
    CHECK(put(*f.svc, "alt", alt, "alt title").ok());
    auto altProp = bassProposal(*f.svc, "alt");
    CHECK(altProp.has_value());
    Composition back = f.svc->snapshot("main")->envelope.score;
    for (int b = 12; b < 14; ++b) back.chords[b] = chord(back, b, "Eb", 3);
    CHECK(put(*f.svc, "main", back, "more chords").ok());
    auto cross = checkProposalContext(*f.svc, altProp->second, "main");
    CHECK(cross.ok() && cross->size() == 1 && cross->front().bars == (std::vector<int>{13, 14}));
    return 0;
}

int checkRenameIsNoFinding() {  // AC-2
    Fixture f;
    auto prop = bassProposal(*f.svc, "main");
    CHECK(prop.has_value());
    const auto& [proposal, ctx] = *prop;
    auto same = checkProposalContext(*f.svc, ctx, "main");
    CHECK(same.ok() && same->empty());  // head unmoved
    Composition next = f.svc->snapshot("main")->envelope.score;
    next.tracks[1].name = "percussion";
    next.sections[1].label = "Hook";
    CHECK(put(*f.svc, "main", next, "rename").ok());
    auto findings = checkProposalContext(*f.svc, ctx, "main");
    CHECK(findings.ok() && findings->empty());
    auto res = acceptWithContext(*f.svc, proposal, ctx, "main", Actor::user());
    CHECK(CODE(res, "ws.service.stale"));  // the whole-head rule still applies; never a context finding

    // An unmoved head accepts.
    Fixture g;
    auto fresh = bassProposal(*g.svc, "main");
    CHECK(fresh.has_value());
    const std::size_t before = g.versions();
    CHECK(acceptWithContext(*g.svc, fresh->first, fresh->second, "main", Actor::user()).ok());
    CHECK(g.versions() == before + 1);
    return 0;
}

int checkOtherKinds() {
    const Composition base = song();
    ProposalContext ctx;
    ctx.scopeTracks = {bassId(base)};
    ctx.begin = base.timeMap.barToTick(8);
    ctx.end = base.timeMap.barToTick(kBars);
    CHECK(contextFindings(base, base, ctx).empty());

    Composition h = base;  // chord change outside the range: nothing
    h.chords[0] = chord(h, 0, "Db", 1);
    CHECK(contextFindings(base, h, ctx).empty());

    h = base;  // key change at bar 13
    h.keyChanges.push_back(mg::KeyChange{12, mg::KeySignature{9, "minor"}});
    auto k = contextFindings(base, h, ctx);
    CHECK(k.size() == 1 && k[0].kind == ContextKind::Key && k[0].bars == (std::vector<int>{13, 14, 15, 16}));

    h = base;  // moved section boundary 9 -> 11
    h.sections[0].bars = 10;
    h.sections[1].startBar = 10;
    h.sections[1].bars = 6;
    auto fm = contextFindings(base, h, ctx);
    CHECK(fm.size() == 1 && fm[0].kind == ContextKind::Form && fm[0].bars == (std::vector<int>{9, 11}));

    h = base;  // tempo change at bar 10
    h.timeMap.setTempo(h.timeMap.barToTick(9), 90.0);
    auto tp = contextFindings(base, h, ctx);
    CHECK(tp.size() == 1 && tp[0].kind == ContextKind::Meter && tp[0].bars.front() == 10);

    h = base;  // a bass note inside the range, and a drum note (drums read)
    h.tracks[0].notes[10].pitch += 1;
    h.tracks[1].notes[12].velocity = 60;
    ProposalContext withDrums = ctx;
    withDrums.readTracks = {drumsId(base)};
    auto sc = contextFindings(base, h, withDrums);
    CHECK(sc.size() == 2 && sc[0].kind == ContextKind::Scope && sc[0].bars == (std::vector<int>{11}) &&
          sc[0].tracks == (std::vector<StableId>{bassId(base)}));
    CHECK(sc[1].kind == ContextKind::Track && sc[1].bars == (std::vector<int>{13}));
    CHECK(contextFindings(base, h, ctx).size() == 1);  // drums not read: only the scope finding
    CHECK(describeFindings(sc) == "scope T" + std::to_string(bassId(base)) + " bars 11; track T" +
                                      std::to_string(drumsId(base)) + " bars 13");
    return 0;
}

int checkBaseRefusals() {
    Fixture f;
    auto prop = bassProposal(*f.svc, "main");
    CHECK(prop.has_value());
    ProposalContext wrong = prop->second;
    wrong.baseToken = "w1-1-0000";
    CHECK(CODE(checkProposalContext(*f.svc, wrong, "main"), "ws.proposal.base"));
    CHECK(CODE(acceptWithContext(*f.svc, prop->first, wrong, "main", Actor::user()), "ws.proposal.base"));
    ProposalContext missing = prop->second;
    missing.baseRevision = RevisionId{};
    CHECK(CODE(checkProposalContext(*f.svc, missing, "main"), "ws.proposal.base"));
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_proposal_context_check) {
    if (checkChordRewriteNamed() || checkRenameIsNoFinding() || checkOtherKinds() || checkBaseRefusals()) return 1;
    std::puts("workspace_proposal_context_check: OK");
    return 0;
}
