// MG-4053 AC-3 (Qt-free): every way of applying music follows the studio edit's plan rule (envelopeWithScore). The kept
// candidate, the re-imported candidate and the MIDI/MusicXML re-import share applyManualEdit (candidate_flow.cpp,
// reimport_candidate.cpp, midi_reimport.cpp); the command line and MCP propose a score through change.stage/change.commit.
// Attached + changed music -> detached, reason recorded, the score's plan text removed; attached + the same music ->
// attached with its text; detached -> detached with its first reason and no text; no plan -> nothing added. Locks and a
// stale base are refused as before. An old stored detached version that still holds the plan text reads back unchanged.
// Planted fault (the MG-4053 plant, scratch patch): the plan text stays and this check fails.
#include "mg_test_main.h"
#include <cstdio>
#include <map>
#include <optional>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/workbench.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
namespace wb = mg::orch::wb;

const char* kPlan = "MGL 1\nCOMPOSITION \"Apply rule\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
                    "SECTION A 2 BARS\nHARMONY { C | G | F | C }\nTHEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                    "TRACK MEL { ROLE lead; THEME T }\nTRACK BASS { ENGINE bass_octave; ROLE bass }\n";

std::map<std::string, std::string> storeOf(const ws::EncodedEnvelope& enc) {
    std::map<std::string, std::string> m;
    for (const auto& b : enc.all()) m[b.hash] = b.bytes;
    return m;
}

ws::BlobLookup lookupIn(const std::map<std::string, std::string>& m) {
    return [&m](const std::string& h) -> std::optional<std::string> {
        auto it = m.find(h);
        if (it == m.end()) return std::nullopt;
        return it->second;
    };
}

bool hasMirror(const Composition& c) { return c.metadata.count(wb::kPlanMetadataKey) != 0; }

Composition moved(const Composition& c, int semitones) {
    Composition r = c;
    for (auto& t : r.tracks)
        if (!t.notes.empty()) {
            t.notes.front().pitch += semitones;
            break;
        }
    return r;
}

Json commitScore(ws::WorkspaceService& svc, const std::string& base, const Composition& score, const std::string& reason,
                 const std::string& kind = "manual_edit") {
    Json p = Json::object();
    p["branch"] = std::string("main");
    p["base"] = base;
    p["kind"] = kind;
    p["reason"] = reason;
    p["score"] = toJson(score);
    return ws::executeCommand(svc, ws::makeCommand("change.commit", p), ws::hostActor(ws::Host::Cli));
}

// A workspace whose main branch holds the compiled plan (attached), as the command line and MCP find it.
ws::WorkspaceService compiledService(ws::MemoryWorkspaceStore& store, const ws::RevisionEnvelope& attached) {
    auto svc = ws::WorkspaceService::create(store, "apply rule").take();
    ws::ChangeRequest req;
    req.branch = "main";
    req.baseToken = svc.snapshot("main").value().token.str();
    req.proposed = attached;
    req.kind = ws::ChangeKind::MglCompile;
    req.reason = "compile";
    (void)svc.commit(req, ws::Actor::user());
    return svc;
}
}  // namespace

MG_TEST_MAIN(mg4053_apply_rule_check) {
    auto loaded = wb::loadPlan(kPlan, 3);
    CHECK(loaded.ok());
    auto ps = wb::planState(*loaded.composition);
    CHECK(ps.project.has_value());
    auto attachedR = ws::envelopeFromProject(*ps.project);
    CHECK(attachedR.ok());
    const ws::RevisionEnvelope attached = attachedR.value();
    CHECK(attached.planState == ws::PlanState::Attached && hasMirror(attached.score));
    const Composition changed = moved(attached.score, 2);

    // 1. Attached + changed music: the apply equals the studio edit; detached, the reason, no plan text, plan kept.
    const std::string why = "candidate c-1 applied";
    auto viaApply = ws::applyManualEdit(attached, changed, why);
    auto viaStudio = ws::envelopeWithScore(attached, changed, why);
    CHECK(viaApply.ok() && viaStudio.ok());
    CHECK(viaApply->planState == ws::PlanState::Detached && viaApply->detachReason == why);
    CHECK(!hasMirror(viaApply->score));
    CHECK(viaApply->plan && mg::mgl::sameAst(*viaApply->plan, ps.project->plan));
    CHECK(ws::envelopeHash(viaApply.value()) == ws::envelopeHash(viaStudio.value()));

    // 2. Attached + the same music: stays attached with its plan text.
    auto same = ws::applyManualEdit(attached, attached.score, "candidate c-2 applied");
    CHECK(same.ok() && same->planState == ws::PlanState::Attached && hasMirror(same->score));
    CHECK(ws::envelopeHash(same.value()) == ws::envelopeHash(attached));

    // 3. An old stored detached version that still holds the plan text (stored before MG-4053): it reads back unchanged,
    // and its next version loses the text and keeps the first reason.
    ws::RevisionEnvelope old = attached;
    old.score = changed;
    old.planState = ws::PlanState::Detached;
    old.detachReason = "candidate c-0 applied";
    CHECK(hasMirror(old.score));
    auto enc = ws::encodeEnvelope(old);
    CHECK(enc.ok());
    const auto blobs = storeOf(enc.value());
    auto dec = ws::decodeEnvelope(enc->envelope.bytes, lookupIn(blobs));
    CHECK(dec.ok() && ws::envelopeHash(dec.value()) == ws::envelopeHash(old) && toJson(dec->score).dump() == toJson(old.score).dump());
    auto next = ws::applyManualEdit(old, moved(changed, 1), "reimport midi a.mid against #3");
    CHECK(next.ok() && next->planState == ws::PlanState::Detached && next->detachReason == "candidate c-0 applied");
    CHECK(!hasMirror(next->score));

    // 4. No plan: nothing is added.
    Composition plain = attached.score;
    plain.metadata.erase(wb::kPlanMetadataKey);
    auto plainEnv = ws::envelopeFromScore(plain);
    CHECK(plainEnv.ok());
    auto plainNext = ws::applyManualEdit(plainEnv.value(), moved(plain, 1), "import midi b.mid");
    CHECK(plainNext.ok() && plainNext->planState == ws::PlanState::None && !hasMirror(plainNext->score));

    // 5. Locked material is still refused.
    Composition lockedBase = changed;
    lockedBase.metadata.erase(wb::kPlanMetadataKey);
    lockedBase.tracks.front().notes.front().locked = true;
    auto lockedEnv = ws::envelopeFromScore(lockedBase);
    CHECK(lockedEnv.ok());
    CHECK(ws::applyManualEdit(lockedEnv.value(), moved(lockedBase, 2), "x").error().code == "ws.envelope.locked");

    // 6. The command line and MCP (change.commit with a score) follow the same rule; a stale base is refused.
    // The same music keeps the plan attached: a version that changes only a lock (an unchanged score stores no version
    // at all: ws.service.noop).
    {
        ws::MemoryWorkspaceStore store;
        auto svc = compiledService(store, attached);
        const auto compiled = svc.snapshot("main").take();
        CHECK(compiled.envelope.planState == ws::PlanState::Attached && hasMirror(compiled.envelope.score));
        Composition sameMusic = compiled.envelope.score;
        sameMusic.tracks.back().notes.back().locked = true;
        Json r = commitScore(svc, compiled.token.str(), sameMusic, "cli lock", "lock_change");
        if (!r["ok"].asBool(false)) std::fprintf(stderr, "%s\n", r.dump().c_str());
        CHECK(r["ok"].asBool(false));
        auto h1 = svc.snapshot("main").take();
        CHECK(h1.token.str() != compiled.token.str());
        CHECK(h1.envelope.planState == ws::PlanState::Attached && hasMirror(h1.envelope.score));
    }
    {
        ws::MemoryWorkspaceStore store;
        auto svc = compiledService(store, attached);
        auto h1 = svc.snapshot("main").take();
        CHECK(h1.envelope.planState == ws::PlanState::Attached && hasMirror(h1.envelope.score));

        // Changed music detaches it and removes the plan text, as the studio edit would.
        Json r = commitScore(svc, h1.token.str(), changed, "cli edit");
        if (!r["ok"].asBool(false)) std::fprintf(stderr, "%s\n", r.dump().c_str());
        CHECK(r["ok"].asBool(false));
        auto h2 = svc.snapshot("main").take();
        CHECK(h2.envelope.planState == ws::PlanState::Detached && h2.envelope.detachReason == "cli edit");
        CHECK(!hasMirror(h2.envelope.score));
        CHECK(ws::envelopeHash(h2.envelope) == ws::envelopeHash(ws::envelopeWithScore(h1.envelope, changed, "cli edit").value()));

        // A stale base is refused and nothing is stored.
        r = commitScore(svc, h1.token.str(), moved(changed, 1), "late");
        CHECK(!r["ok"].asBool(false) && r["error"]["code"].asString() == "ws.service.stale");
        CHECK(svc.snapshot("main").value().token.str() == h2.token.str());
    }

    std::printf("mg4053_apply_rule ac03: OK\n");
    return 0;
}
