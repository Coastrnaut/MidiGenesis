// Qt-free check of intentional exception bars in the durable critique loop (MG-2301, additions to MG-067 via the MG-374
// round record). Links only mg_core. Fixture: MG-374's inline MGL song revised offline (no provider).
//   keep      the loop run without exceptions keeps a round that changes some bar B; the same loop with an exception on
//             B rolls that round back (reason names the bars and the reason), no kept candidate changes B, every record
//             lists the exception, the findings are still counted, an interrupted run resumed later ends like an
//             uninterrupted one, and records without exceptions carry no "exceptions" field.
//   refusals  six invalid exception lists and a resume with other exceptions are refused with orch.critique.options and
//             write nothing.
//   planted   the passed behaviour (the run without exceptions) fails the same bar check.
// Contract: specs/2301-mg-2301-extends-mg-067-ai-critic/contracts/critique-exceptions.md.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/durable_critique.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::orch;

const char* kFixture =
    "MGL 1\nCOMPOSITION \"Critique loop fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\nHARMONY { C | Am | F | G }\n"
    "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";

struct World {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    mgl::Document plan;
    ws::Snapshot base;
    StableId early = 0;
};

// `earlyBar` > 0: the first note of `track` in that 1-based bar starts 2 ticks early; its id is left in w.early.
bool setup(World& w, int earlyBar = 0, const std::string& track = {}) {
    auto parsed = mgl::parseText(kFixture);
    if (!parsed.ok()) return false;
    w.plan = *parsed.document;
    auto compiled = mgl::compile(w.plan);
    if (!compiled.ok()) return false;
    if (earlyBar > 1) {
        const Tick line = compiled.composition->timeMap.barToTick(earlyBar - 1);
        for (auto& t : compiled.composition->tracks)
            for (auto& n : t.notes)
                if (t.name == track && n.start == line && !w.early) {
                    n.start -= 2;
                    n.duration += 2;
                    w.early = n.id;
                }
    }
    w.svc.emplace(ws::WorkspaceService::create(w.store, "critique").take());
    auto person = ws::DocumentBridge::attach(*w.svc).take();
    if (!person.edit(*compiled.composition, "seed").ok()) return false;
    w.base = w.svc->snapshot("main").take();
    return true;
}

CritiqueLoopConfig config(const World& w, const std::string& loop, std::vector<CritiqueException> ex = {}) {
    CritiqueLoopConfig c;
    c.loop = loop;
    c.task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
    c.base = w.base;
    c.plan = w.plan;
    c.options.maxRounds = 3;
    c.options.patience = 2;
    c.options.margin = 0.0;
    c.options.critic.flagThreshold = 0.05;
    c.options.seed = 7;
    c.exceptions = std::move(ex);
    return c;
}

std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }

// Independent oracle: the notes starting in bars [bar, bar + bars) (1-based), per track, ordered by id.
std::vector<std::pair<StableId, std::vector<Note>>> barNotes(const Composition& c, int bar, int bars) {
    const Tick from = c.timeMap.barToTick(bar - 1), to = c.timeMap.barToTick(bar - 1 + bars);
    std::vector<std::pair<StableId, std::vector<Note>>> out;
    for (const auto& t : c.tracks) {
        std::vector<Note> in;
        for (const auto& n : t.notes)
            if (n.start >= from && n.start < to) in.push_back(n);
        std::sort(in.begin(), in.end(), [](const Note& a, const Note& b) { return a.id < b.id; });
        out.emplace_back(t.id, std::move(in));
    }
    std::sort(out.begin(), out.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    return out;
}

// Number of kept candidates of `st` whose bars differ from the base in [bar, bar + bars).
int changedCandidates(World& w, const CritiqueLoopState& st, int bar, int bars) {
    int n = 0;
    for (const auto& r : st.rounds) {
        if (!r.kept || !r.candidateRevision) continue;
        auto snap = w.svc->snapshotAt(*r.candidateRevision);
        if (!snap.ok() || barNotes(snap.value().envelope.score, bar, bars) != barNotes(w.base.envelope.score, bar, bars)) ++n;
    }
    return n;
}

bool sameContent(const CritiqueRoundRecord& a, const CritiqueRoundRecord& b) {
    return a.round == b.round && a.seed == b.seed && a.kept == b.kept && a.reason == b.reason && a.findingId == b.findingId &&
           a.citation == b.citation && a.loadBefore == b.loadBefore && a.loadAfter == b.loadAfter && a.findingsBefore == b.findingsBefore &&
           a.findingsAfter == b.findingsAfter && a.patchHash == b.patchHash && a.revisionAfter == b.revisionAfter &&
           a.candidateHash == b.candidateHash && a.exceptions == b.exceptions;
}

struct Reference {
    CritiqueLoopState state;
    int bar = 0;  // the first bar the first kept round changes
};

// The passed behaviour: the loop without exceptions, and the first bar its first kept round changes.
bool reference(World& w, Reference& out) {
    auto st = DurableCritiqueLoop(*w.svc).run(config(w, "ref"));
    if (!st.ok()) return false;
    out.state = st.value();
    for (const auto& r : out.state.rounds) {
        if (!r.kept || !r.candidateRevision) continue;
        const Composition after = w.svc->snapshotAt(*r.candidateRevision).value().envelope.score;
        for (int b = 1; b <= w.base.envelope.score.totalBars(); ++b)
            if (barNotes(after, b, 1) != barNotes(w.base.envelope.score, b, 1)) {
                out.bar = b;
                return true;
            }
    }
    std::fprintf(stderr, "the reference loop kept no round that changes a bar\n");
    return false;
}

int checkKeep() {
    World w;
    CHECK(setup(w));
    Reference ref;
    CHECK(reference(w, ref));
    for (const auto& r : ref.state.rounds) {
        CHECK(r.exceptions.empty());
        CHECK(!critiqueRoundToJson(r).contains("exceptions"));  // records without exceptions are unchanged
    }
    const std::vector<CritiqueException> ex{{ref.bar, 1, "written on purpose"}};
    auto st = DurableCritiqueLoop(*w.svc).run(config(w, "exc-a", ex));
    CHECK(st.ok() && !st->rounds.empty() && st->stop);
    CHECK(changedCandidates(w, st.value(), ref.bar, 1) == 0);
    const std::string bars = std::to_string(ref.bar) + "-" + std::to_string(ref.bar);
    bool rolledBack = false;
    for (const auto& r : st->rounds) {
        CHECK(r.exceptions == ex);
        if (!r.kept && r.reason.rfind("keeps intentional exception bars " + bars + " (written on purpose)", 0) == 0) rolledBack = true;
        auto back = critiqueRoundFromJson(critiqueRoundToJson(r));
        CHECK(back.ok() && back.value() == r);
    }
    CHECK(rolledBack);
    CHECK(st->rounds.front().findingsBefore == ref.state.rounds.front().findingsBefore);  // findings still counted
    // Interrupted after one round, resumed later: the same records.
    auto cfg = config(w, "exc-b", ex);
    CHECK(DurableCritiqueLoop(*w.svc).run(cfg, 1).ok());
    auto resumed = DurableCritiqueLoop(*w.svc).run(cfg);
    CHECK(resumed.ok() && resumed->rounds.size() == st->rounds.size());
    for (std::size_t i = 0; i < st->rounds.size(); ++i) CHECK(sameContent(resumed->rounds[i], st->rounds[i]));
    int kept = 0;
    for (const auto& r : st->rounds) kept += r.kept ? 1 : 0;
    std::printf("critique_exception_check: OK keep (%d kept rounds, exception bars unchanged, rollback named, no-exception records unchanged, resume equal)\n",
                kept);
    return 0;
}

int checkRefusals() {
    World w;
    CHECK(setup(w));
    const int total = w.base.envelope.score.totalBars();
    std::vector<std::vector<CritiqueException>> bad = {
        {{0, 1, "x"}}, {{1, 0, "x"}}, {{total, 2, "x"}}, {{1, 1, ""}}, {{1, 1, std::string(201, 'r')}},
        std::vector<CritiqueException>(17, CritiqueException{1, 1, "x"})};
    int refused = 0;
    for (const auto& ex : bad) {
        const std::size_t before = events(w.store);
        auto r = DurableCritiqueLoop(*w.svc).run(config(w, "bad", ex));
        if (r.ok()) std::fprintf(stderr, "invalid exceptions accepted\n");
        CHECK(!r.ok() && r.error().code == "orch.critique.options");
        CHECK(events(w.store) == before);
        ++refused;
    }
    // A resume with other exceptions.
    auto cfg = config(w, "exc-r", {{1, 1, "first"}});
    auto first = DurableCritiqueLoop(*w.svc).run(cfg, 1);
    CHECK(first.ok() && !first->rounds.empty());
    cfg.exceptions = {{2, 1, "second"}};
    const std::size_t before = events(w.store);
    auto again = DurableCritiqueLoop(*w.svc).run(cfg);
    CHECK(!again.ok() && again.error().code == "orch.critique.options");
    CHECK(events(w.store) == before);
    ++refused;
    std::printf("critique_exception_check: OK refusals (%d invalid cases, 0 events written)\n", refused);
    return 0;
}

// MG-5404: a round writes bar B again and takes B's early first note with it. That changes nothing in bar B - 1, although the note started
// there: an exception on bar B - 1 keeps the round. The critic picks the bars, so loops of several
// seeds are searched until one writes such a bar.
int checkEarly() {
    int rounds = 0;
    const std::string track = "LEAD";
    for (std::uint64_t seed = 1; seed <= 20 && rounds == 0; ++seed)
        for (int bar = 2; bar <= 8 && rounds == 0; ++bar) {
            const auto longer = [seed](CritiqueLoopConfig c) {
                c.options.maxRounds = 8;
                c.options.patience = 3;
                c.options.seed = seed;
                return c;
            };
            World plain;
            CHECK(setup(plain, bar, track));
            if (!plain.early) continue;
            const auto free = DurableCritiqueLoop(*plain.svc).run(longer(config(plain, "free")));
            CHECK(free.ok());
            // The bar before without the early note: no round up to the one looked for may change it.
            auto rest = barNotes(plain.base.envelope.score, bar - 1, 1);
            for (auto& [id, notes] : rest) std::erase_if(notes, [&](const Note& n) { return n.id == plain.early; });
            int found = 0;
            for (const auto& r : free->rounds) {
                if (!r.kept || !r.candidateRevision) continue;
                auto now = barNotes(plain.svc->snapshotAt(*r.candidateRevision).value().envelope.score, bar - 1, 1);
                bool there = false;
                for (auto& [id, notes] : now) there = std::erase_if(notes, [&](const Note& n) { return n.id == plain.early; }) > 0 || there;
                if (now != rest) break;
                if (!there) {
                    found = r.round;
                    break;
                }
            }
            if (!found) continue;
            World w;
            CHECK(setup(w, bar, track));
            const auto kept = DurableCritiqueLoop(*w.svc).run(longer(config(w, "early", {{bar - 1, 1, "wanted as it is"}})), found);
            CHECK(kept.ok() && kept->rounds.size() == static_cast<std::size_t>(found));
            std::printf("  seed %d, %s bar %d, round %d: %s\n", static_cast<int>(seed), track.c_str(), bar, found, kept->rounds.back().reason.c_str());
            CHECK(kept->rounds.back().kept);
            ++rounds;
        }
    CHECK(rounds > 0);
    std::printf("critique_exception_check: OK early (%d rounds)\n", rounds);
    return 0;
}

int checkPlanted() {
    World w;
    CHECK(setup(w));
    Reference ref;
    CHECK(reference(w, ref));
    // The passed MG-374 behaviour honours no exception: the bar check must see bar B changed.
    CHECK(changedCandidates(w, ref.state, ref.bar, 1) > 0);
    std::printf("critique_exception_check: OK planted (passed behaviour caught)\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(critique_exception_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "keep") return checkKeep();
    if (mode == "refusals") return checkRefusals();
    if (mode == "planted") return checkPlanted();
    if (mode == "early") return checkEarly();
    std::fprintf(stderr, "usage: critique_exception_check keep|refusals|planted|early\n");
    return 2;
}
