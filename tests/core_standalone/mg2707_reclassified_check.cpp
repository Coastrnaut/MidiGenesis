// MG-2707 (extends MG-749 and MG-374): every durable critique round record lists the bars the round reclassified although
// their own measurement did not change, with the song reference (typical bar value) before and after. Qt-free, offline
// roles only, no provider. Checks:
//  - every kept round's list equals an independent recomputation from the MG-749 critic slices of the two versions;
//  - every listed bar has an unchanged local value, a changed flag, a moved reference and the fixed explanation;
//  - at least one round lists a bar (not vacuous);
//  - a stored record carries the fields exactly when the total is above 0; write-read is lossless; an older record
//    without the fields loads with an empty list.
#include "mg_test_main.h"
#include <cmath>
#include <cstdio>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/critique_check_consistency.h"
#include "midigenesis/orchestration/durable_critique.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::orch;

// Original material: eight bars, two generated parts, so a revised bar moves the song's typical bar values.
const char* kFixture =
    "MGL 1\nCOMPOSITION \"Reclassified fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";

struct World {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    mgl::Document plan;
    ws::Snapshot base;
    ws::TaskId task;
};

bool setup(World& w) {
    auto parsed = mgl::parseText(kFixture);
    if (!parsed.ok()) return false;
    w.plan = *parsed.document;
    auto compiled = mgl::compile(w.plan);
    if (!compiled.ok()) return false;
    w.svc.emplace(ws::WorkspaceService::create(w.store, "reclassified").take());
    auto person = ws::DocumentBridge::attach(*w.svc).take();
    if (!person.edit(*compiled.composition, "seed").ok()) return false;
    w.base = w.svc->snapshot("main").take();
    w.task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
    return true;
}

CritiqueLoopConfig config(const World& w) {
    CritiqueLoopConfig c;
    c.loop = "loop-r";
    c.task = w.task;
    c.base = w.base;
    c.plan = w.plan;
    c.options.maxRounds = 3;
    c.options.patience = 2;
    c.options.margin = 0.0;
    c.options.critic.flagThreshold = 0.05;
    c.options.seed = 7;
    return c;
}

using BarKey = std::tuple<std::string, int>;

// Independent recomputation from MG-749's critic slices (all slice kinds, as MG-749 compares them): the bar slices
// whose value is known on both sides and unchanged within the precision and whose flag differs.
std::set<BarKey> expectedFromSlices(const Composition& before, const Composition& after) {
    std::set<BarKey> out;
    const auto a = criticSlices(before), b = criticSlices(after);
    for (const auto& s : a) {
        if (s.kind != "bar" || !s.known) continue;
        for (const auto& t : b)
            if (t.kind == "bar" && t.metric == s.metric && t.bar == s.bar && t.known &&
                std::abs(s.value - t.value) <= kConsistencyPrecision + 1e-12 && s.flagged != t.flagged)
                out.insert({s.metric, s.bar});
    }
    return out;
}

std::string explanationFor(double before, double after) {
    char text[160];
    std::snprintf(text, sizeof text, "local value unchanged; the song reference moved from %.4f to %.4f", before, after);
    return text;
}

Json without(const Json& j, std::initializer_list<const char*> drop) {
    Json out = Json::object();
    for (const auto& [k, v] : j.asObject()) {
        bool skip = false;
        for (const char* d : drop) skip = skip || k == d;
        if (!skip) out[k] = v;
    }
    return out;
}

int ac01() {
    World w;
    CHECK(setup(w));
    DurableCritiqueLoop loop(*w.svc);
    auto st = loop.run(config(w));
    if (!st.ok()) std::fprintf(stderr, "%s: %s\n", st.error().code.c_str(), st.error().message.c_str());
    CHECK(st.ok());
    const auto& rounds = st.value().rounds;
    CHECK(!rounds.empty());

    // Stored payloads by round number (the store lists events in its own order).
    std::vector<std::string> payloads(rounds.size());
    const auto events = w.store.read().value()->events(100000).value();
    std::size_t stored = 0;
    for (const auto& e : events)
        if (e.kind == kCritiqueRoundEvent) {
            const auto n = static_cast<std::size_t>(Json::parse(e.payload).value()["round"].asInt());
            CHECK(n >= 1 && n <= payloads.size() && payloads[n - 1].empty());
            payloads[n - 1] = e.payload;
            ++stored;
        }
    CHECK(stored == rounds.size());

    Composition before = w.base.envelope.score;
    int withBars = 0, keptChecked = 0;
    std::size_t listed = 0;
    for (std::size_t i = 0; i < rounds.size(); ++i) {
        const auto& r = rounds[i];
        CHECK(r.reclassified.size() == std::min(r.reclassifiedTotal, kMaxReclassifiedBars));
        // Fields present in the stored record exactly when the total is above 0.
        CHECK((payloads[i].find("\"reclassified\"") != std::string::npos) == (r.reclassifiedTotal > 0));
        CHECK((payloads[i].find("\"reclassified_total\"") != std::string::npos) == (r.reclassifiedTotal > 0));
        if (r.reclassifiedTotal > 0) ++withBars;
        listed += r.reclassified.size();
        std::string lastMetric;
        int lastBar = 0;
        for (const auto& b : r.reclassified) {
            CHECK(b.flaggedBefore != b.flaggedAfter);
            CHECK(b.referenceBefore != b.referenceAfter);  // the flag moved because the reference moved
            CHECK(b.explanation == explanationFor(b.referenceBefore, b.referenceAfter));
            CHECK(b.bar >= 1);
            CHECK(b.metric > lastMetric || (b.metric == lastMetric && b.bar > lastBar));  // metric, then bar
            lastMetric = b.metric;
            lastBar = b.bar;
        }
        if (r.kept) {
            auto rev = ws::RevisionId::parse(*r.candidateRevision);
            CHECK(rev.ok());
            auto env = ws::loadStoredCandidate(*w.svc, rev.value(), *r.candidateHash);
            CHECK(env.ok());
            const Composition after = env.value().score;
            std::set<BarKey> got;
            for (const auto& b : r.reclassified) got.insert({b.metric, b.bar});
            const auto expected = expectedFromSlices(before, after);
            if (r.reclassifiedTotal <= kMaxReclassifiedBars && got != expected) {
                std::fprintf(stderr, "round %d: %zu listed, %zu recomputed\n", r.round, got.size(), expected.size());
                CHECK(got == expected);
            }
            ++keptChecked;
            before = after;
        }
        // Lossless write-read of every record.
        auto back = critiqueRoundFromJson(critiqueRoundToJson(r));
        CHECK(back.ok() && back.value() == r);
    }
    CHECK(keptChecked > 0);
    CHECK(withBars > 0);  // not vacuous

    // An older record without the fields loads with an empty list; a record without bars writes none.
    const CritiqueRoundRecord* any = nullptr;
    for (const auto& r : rounds)
        if (r.reclassifiedTotal > 0) any = &r;
    CHECK(any);
    auto old = critiqueRoundFromJson(without(critiqueRoundToJson(*any), {"reclassified", "reclassified_total"}));
    CHECK(old.ok() && old.value().reclassified.empty() && old.value().reclassifiedTotal == 0);
    CritiqueRoundRecord plain = *any;
    plain.reclassified.clear();
    plain.reclassifiedTotal = 0;
    const Json pj = critiqueRoundToJson(plain);
    CHECK(!pj.contains("reclassified") && !pj.contains("reclassified_total"));
    CHECK(pj.dump() == without(critiqueRoundToJson(*any), {"reclassified", "reclassified_total"}).dump());

    std::printf("ac01: %zu round(s), %d with reclassified bars, %zu bar(s) listed, %d kept round(s) recomputed\n", rounds.size(), withBars,
                listed, keptChecked);
    std::printf("mg2707_reclassified_check ac01: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2707_reclassified_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which == "ac01") return ac01();
    std::fprintf(stderr, "usage: mg2707_reclassified_check ac01\n");
    return 2;
}
