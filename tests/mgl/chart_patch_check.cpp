// MG-3596 (design v2 F3 with F2): chart_patch and the two-attempt repair loop. Cases: core (stories 1-3), repair
// (story 4's 8 scenarios), mcp and cli (the same objects through MCP chart.patch and studio chart patch / repair).
// Captured replies only: no provider, no network.
#include "mg_test_main.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <set>
#include <stdexcept>
#include <sstream>
#include <string>
#include <vector>
#include "midigenesis/core/project.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/orchestration/chart_patch.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"
#include "../../src/orchestration/chart_patch_internal.h"

using namespace mg;
using namespace mg::orch::chartpatch;
using mg::chart::Dialect;
namespace fs = std::filesystem;

namespace {

#define CK(x) do { if (!(x)) { std::printf("chart_patch_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

std::string song(const std::string& keys, const std::string& lead, const std::string& kick, const std::string& section = "1-2 keys, lead, kit") {
    return "SONG \"Patch Check\"\nTEMPO 100\nMETRE 4/4\nSWING 55\nSEED 7\n\nPAT keys CLAV\n" + keys + "\n\nPAT lead TPT\n" + lead +
           "\n\nPAT kit KIT\n" + kick + "\n\nSECTION \"A\" bars=2\n" + section + "\n\nEND OF SONG\n";
}
const std::string kKeys = "N 1:0.4:E3:56 5:1:A3:80";
const std::string kLead = "M A4 4 B4 4 r 8";
const std::string kKick = "kick X... x... x... ....";
const std::string kLeadBlock = "PAT lead TPT\n" + kLead;

struct Song {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
};
bool open(Song& s, const std::string& text) {
    auto created = ws::WorkspaceService::create(s.store, "Patch Check");
    if (!created.ok()) return false;
    s.svc.emplace(std::move(created).take());
    return ws::chartproj::importChart(*s.svc, "main", text, Dialect::Funk, "test-writer", ws::Actor::user()).ok();
}
ws::Snapshot head(Song& s) { return s.svc->snapshot("main").value(); }

// The lane (track) id that holds the notes of a pattern: motifId "chart:<pattern>#n@use".
StableId laneOf(const Composition& c, const std::string& pattern) {
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.motifId.rfind("chart:" + pattern + "#", 0) == 0) return t.id;
    return 0;
}
const Track* track(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        if (t.id == id) return &t;
    return nullptr;
}

ChartPatch patchOf(Song& s, const BlockRef& ref, const std::string& newBlock, std::vector<StableId> lanes, std::vector<std::string> fields) {
    const auto h = head(s);
    const std::string text = ws::chartproj::chartSourceOf(h.envelope.score).value();
    ChartPatch p;
    p.baseRevision = h.revision.id.str();
    p.sourceSha256 = sha256Hex(text);
    p.block = ref;
    auto b = findBlock(text, Dialect::Funk, ref);
    p.oldBlockSha256 = b.ok() ? sha256Hex(blockText(text, b.value())) : std::string(64, '0');
    p.newBlock = newBlock;
    p.scope.lanes = std::move(lanes);
    p.scope.begin = 0;
    p.scope.end = 1'000'000;
    p.fields = std::move(fields);
    return p;
}
std::string firstCode(const PatchResult& r) { return r.refusals.empty() ? std::string() : r.refusals[0].code; }
int openCandidates(orch::CandidateFlow& f) {
    int n = 0;
    for (const auto& c : f.list())
        if (c.state == orch::CandidateState::Open) ++n;
    return n;
}

// A user edit of the head (a lock, or a note change the chart text does not carry).
template <class F>
bool userEdit(Song& s, F change, ws::ChangeKind kind = ws::ChangeKind::LockChange) {
    const auto h = head(s);
    Composition c = h.envelope.score;
    change(c);
    auto env = kind == ws::ChangeKind::LockChange ? ws::envelopeFromScore(c) : ws::applyManualEdit(h.envelope, c, "test edit");
    if (!env.ok()) {
        std::printf("chart_patch_check: edit %s %s\n", env.error().code.c_str(), env.error().message.c_str());
        return false;
    }
    ws::ChangeRequest req;
    req.branch = "main";
    req.baseToken = h.token.str();
    req.proposed = std::move(env).take();
    req.reason = "test edit";
    req.kind = kind;
    auto done = s.svc->commit(req, ws::Actor::user());
    if (!done.ok()) std::printf("chart_patch_check: edit %s %s\n", done.error().code.c_str(), done.error().message.c_str());
    return done.ok();
}

int caseCore() {
    // block location: header to the line before the next header, trailing blank and comment lines excluded
    {
        const std::string t = song(kKeys, kLead, kKick);
        const auto blocks = blocksOf(t, Dialect::Funk);
        CK(blocks.size() == 4);
        CK(blocks[1].ref == (BlockRef{"PAT", "lead"}) && blockText(t, blocks[1]) == kLeadBlock);
        CK(blocks[3].ref == (BlockRef{"SECTION", "A"}) && blockText(t, blocks[3]) == "SECTION \"A\" bars=2\n1-2 keys, lead, kit");
        CK(findBlock(t, Dialect::Funk, {"PAT", "nope"}).error().code == "chart.patch.block_missing");
        const std::string twice = song(kKeys, kLead, kKick) + "";
        const std::string dup = twice.substr(0, twice.find("PAT kit")) + kLeadBlock + "\n\n" + twice.substr(twice.find("PAT kit"));
        CK(findBlock(dup, Dialect::Funk, {"PAT", "lead"}).error().code == "chart.patch.block_ambiguous");
        CK(singleBlock("PAT lead TPT\nM A4 4\n\nPAT kit KIT\nkick X...", Dialect::Funk, nullptr).error().code == "chart.patch.block_shape");
        CK(singleBlock("M A4 4", Dialect::Funk, nullptr).error().code == "chart.patch.block_shape");
        CK(singleBlock("PAT lead TPT\nM A4 4\nEND OF SONG", Dialect::Funk, nullptr).error().code == "chart.patch.block_shape");
        CK(singleBlock("SECTION \"A\" bars=2\nTEMPO 90\n1 lead", Dialect::Funk, nullptr).ok());  // a section's own TEMPO line
        // CRLF text keeps its line ends when a block is spliced in
        std::string crlf;
        for (char ch : t) crlf += ch == '\n' ? std::string("\r\n") : std::string(1, ch);
        auto b = findBlock(crlf, Dialect::Funk, {"PAT", "lead"});
        CK(b.ok() && spliceBlock(crlf, b.value(), "PAT lead TPT\nM A4 8 r 8").find("PAT lead TPT\r\nM A4 8 r 8\r\n") != std::string::npos);
    }
    // the request
    {
        Json j = Json::object();
        CK(patchFromJson(j).error().code == "chart.patch.request");
        j["base_revision"] = Json("rev_x");
        j["source_sha256"] = Json("a");
        j["old_block_sha256"] = Json("b");
        j["new_block"] = Json("PAT lead TPT\nM A4 4");
        Json b = Json::object();
        b["kind"] = Json("PAT");
        b["name"] = Json("lead");
        j["block"] = b;
        Json sc = Json::object();
        Json lanes = Json::array();
        lanes.push(Json(3));
        sc["lanes"] = lanes;
        sc["begin"] = Json(0);
        sc["end"] = Json(480);
        j["scope"] = sc;
        Json f = Json::array();
        f.push(Json("pitch"));
        j["fields"] = f;
        CK(patchFromJson(j).ok());
        Json bad = j;
        bad["scope"]["end"] = Json(0);
        CK(patchFromJson(bad).error().code == "chart.patch.request");
        bad = j;
        bad["fields"].push(Json("tempo"));
        CK(patchFromJson(bad).error().code == "chart.patch.request");
        bad = j;
        bad["scope"]["placement"] = Json("s1.l1.p2");
        CK(patchFromJson(bad).error().code == "chart.patch.request");  // placement without iteration
        bad = j;
        bad["block"]["kind"] = Json("KEY");
        CK(patchFromJson(bad).error().code == "chart.patch.request");
    }
    // US1: a pitch patch of PAT lead is staged as one candidate; the song does not change
    Song s;
    CK(open(s, song(kKeys, kLead, kKick)));
    const auto h0 = head(s);
    const Composition& base = h0.envelope.score;
    const StableId lead = laneOf(base, "lead"), keys = laneOf(base, "keys");
    CK(lead != 0 && keys != 0 && lead != keys);
    auto flowR = orch::CandidateFlow::open(*s.svc, "main");
    CK(flowR.ok());
    auto flow = std::move(flowR).take();
    const std::string pitchBlock = "PAT lead TPT\nM A4 4 C5 4 r 8";
    {
        const ChartPatch p = patchOf(s, {"PAT", "lead"}, pitchBlock, {lead}, {"pitch"});
        const PatchResult r = stagePatch(*s.svc, flow, p, orch::CandidateSource::Tool);
        CK(r.verdict == "staged" && !r.candidate.empty() && r.refusals.empty());
        CK(head(s).revision.id.str() == h0.revision.id.str());  // nothing committed
        CK(openCandidates(flow) == 1);
        const Json j = toJson(r);
        CK(j["schema"].asString() == "mg.chart.patch/1" && j["changes"]["notes_changed"].asInt() == 2);  // one note in each of 2 bars
        CK(j["check"]["new_errors"].size() == 0 && j["block"].size() == 1 && j["block"].asArray()[0]["line"].asInt() == 10);
        const Composition* res = flow.resultOf(r.candidate);
        CK(res && ws::chartproj::chartSourceOf(*res).value().find("C5 4") != std::string::npos);
        // FR-008: the kept parameters are the patch's facts only
        const auto* c = flow.find(r.candidate);
        CK(c && c->record.details.tool == "chart.patch" && c->record.details.parameters.at("block.1") == "PAT lead");
        CK(c->record.details.parameters.at("fields") == "pitch" && c->record.details.parameters.count("new_block") == 0);
        CK(flow.discard(r.candidate).ok());
    }
    // refusals: each leaves no candidate
    const auto refused = [&](const ChartPatch& p, const std::string& code) {
        const PatchResult r = stagePatch(*s.svc, flow, p, orch::CandidateSource::Tool);
        if (r.verdict != "refused" || firstCode(r) != code || openCandidates(flow) != 0) {
            std::printf("chart_patch_check: expected %s, got %s %s %s\n", code.c_str(), r.verdict.c_str(), firstCode(r).c_str(),
                        r.refusals.empty() ? "" : r.refusals[0].message.c_str());
            return false;
        }
        return true;
    };
    CK(refused(patchOf(s, {"PAT", "lead"}, pitchBlock, {lead}, {"velocity"}), "chart.patch.field_not_permitted"));
    CK(refused(patchOf(s, {"PAT", "lead"}, pitchBlock, {keys}, {"pitch"}), "chart.patch.out_of_scope"));
    {
        ChartPatch p = patchOf(s, {"PAT", "lead"}, pitchBlock, {lead}, {"pitch"});
        p.scope.end = 1920;  // bar 1 only; bar 2's note changes too
        CK(refused(p, "chart.patch.out_of_scope"));
        p = patchOf(s, {"PAT", "lead"}, pitchBlock, {lead}, {"pitch"});
        p.baseRevision = "rev_00000000000000000000000000";
        CK(refused(p, "chart.patch.stale_base"));
        p = patchOf(s, {"PAT", "lead"}, pitchBlock, {lead}, {"pitch"});
        p.sourceSha256 = std::string(64, 'a');
        CK(refused(p, "chart.patch.source_mismatch"));
        p = patchOf(s, {"PAT", "lead"}, pitchBlock, {lead}, {"pitch"});
        p.oldBlockSha256 = std::string(64, 'b');
        CK(refused(p, "chart.patch.block_changed"));
        p = patchOf(s, {"PAT", "lead"}, pitchBlock, {lead, 999}, {"pitch"});
        CK(refused(p, "chart.patch.scope"));
    }
    CK(refused(patchOf(s, {"PAT", "nope"}, pitchBlock, {lead}, {"pitch"}), "chart.patch.block_missing"));
    CK(refused(patchOf(s, {"PAT", "lead"}, "PAT keys CLAV\n" + kKeys, {lead}, {"pitch"}), "chart.patch.block_shape"));
    CK(refused(patchOf(s, {"PAT", "lead"}, kLeadBlock, {lead}, {"pitch"}), "chart.patch.no_op"));
    CK(refused(patchOf(s, {"PAT", "lead"}, "PAT lead TPT\nM A4 4 B4 4 r 8  # same notes", {lead}, {"pitch"}), "chart.patch.no_op"));
    CK(refused(patchOf(s, {"PAT", "lead"}, "PAT lead TPT\nM A4 4 Z4 4 r 8", {lead}, {"pitch", "notes"}), "chart.patch.new_errors"));
    CK(refused(patchOf(s, {"PAT", "lead"}, "PAT lead TPT\nM A4 4 B4 8 r 4", {lead}, {"pitch"}), "chart.patch.field_not_permitted"));
    // One more note draws one more number from the song's seeded humanising, so later lanes move too: the whole-score
    // comparison names that as out of scope rather than staging a change the patch did not declare.
    CK(refused(patchOf(s, {"PAT", "lead"}, "PAT lead TPT\nM A4 4 B4 4 C5 4 r 4", {lead}, {"pitch", "notes"}), "chart.patch.out_of_scope"));
    // a swapped error is new: the head's chart.syntax.note is fixed, a note out of range takes its place
    {
        Song e;
        CK(open(e, song(kKeys, "M A4 4 Z4 4 r 8", kKick)));
        auto fe = orch::CandidateFlow::open(*e.svc, "main").take();
        const StableId el = laneOf(head(e).envelope.score, "lead");
        const PatchResult r = stagePatch(*e.svc, fe, patchOf(e, {"PAT", "lead"}, "PAT lead TPT\nM A4 4 A9 4 r 8", {el},
                                                             {"notes", "pitch", "start", "length", "velocity", "articulation", "controls"}),
                                         orch::CandidateSource::Tool);
        if (firstCode(r) != "chart.patch.new_errors") std::printf("chart_patch_check: swapped %s %s %s\n", r.verdict.c_str(), firstCode(r).c_str(), toJson(r)["check"].dump().c_str());
        CK(r.verdict == "refused" && firstCode(r) == "chart.patch.new_errors" && openCandidates(fe) == 0);
        CK(toJson(r)["check"]["new_errors"].size() == 1 && toJson(r)["check"]["fixed"].size() == 1);
    }
    // MG-4253: a kick row of 20 steps is filled with rests, no error: the patch is staged and names the row; the repair has
    // nothing to ask an AI for. Planted fault: the row not named (the check of the patch would say nothing).
    {
        Song e;
        CK(open(e, song(kKeys, kLead, "kick X... x... x... .... x...")));
        auto fe = orch::CandidateFlow::open(*e.svc, "main").take();
        const PatchResult r = stagePatch(*e.svc, fe, patchOf(e, {"PAT", "lead"}, pitchBlock, {laneOf(head(e).envelope.score, "lead")}, {"pitch"}),
                                         orch::CandidateSource::Tool);
        const Json check = toJson(r)["check"];
        CK(r.verdict == "staged" && check["new_errors"].size() == 0 && check["warnings"].size() == 1);
        CK(check["warnings"].asArray()[0].asString().rfind("chart.count.bar_steps: line 14: the drum row stops inside a bar: 20 steps, bars here have 16;", 0) == 0);
        CK(fe.discard(r.candidate).ok());
        int sends = 0;
        RepairOptions o;
        o.branch = "main";
        const Json rec = repairChart(*e.svc, fe, [&](const std::string&) { ++sends; return Dispatch{DispatchStatus::Failed, {}}; }, o);
        CK(rec["outcome"].asString() == "nothing_to_repair" && sends == 0);
        const PatchResult plain = stagePatch(*s.svc, flow, patchOf(s, {"PAT", "lead"}, pitchBlock, {lead}, {"pitch"}), orch::CandidateSource::Tool);
        CK(plain.verdict == "staged" && !toJson(plain)["check"].contains("warnings") && flow.discard(plain.candidate).ok());
    }
    // a section change that alters the song's bars is out of scope
    CK(refused(patchOf(s, {"SECTION", "A"}, "SECTION \"A\" bars=3\n1-3 keys, lead, kit", {lead, keys, laneOf(base, "kit")},
                       {"notes", "pitch", "start", "length", "velocity", "articulation", "controls"}),
               "chart.patch.out_of_scope"));
    // US2: a pass of a placement. Bars 1-2 of "1-2 lead" are passes 0 and 1 of placement s1.l2.p1.
    {
        Song s2;
        CK(open(s2, song(kKeys, kLead, kKick, "1-2 keys, kit\n1-2 lead")));
        auto f2 = orch::CandidateFlow::open(*s2.svc, "main").take();
        const StableId l2 = laneOf(head(s2).envelope.score, "lead");
        const std::string doc = ws::chartproj::chartSourceOf(head(s2).envelope.score).value();
        std::string placement;
        for (const auto& sec : chart::readChart(doc, Dialect::Funk).sections)
            for (const auto& u : sec.uses)
                if (u.pattern == "lead") placement = u.id;
        CK(!placement.empty());
        const std::string skipBar2 = "SECTION \"A\" bars=2\n1-2 keys, kit\n1-2 lead skip=2";
        ChartPatch p = patchOf(s2, {"SECTION", "A"}, skipBar2, {l2}, {"notes"});
        p.scope.placement = placement;
        p.scope.iteration = 1;
        PatchResult r = stagePatch(*s2.svc, f2, p, orch::CandidateSource::Tool);
        if (r.verdict != "staged") std::printf("chart_patch_check: pass %s %s\n", firstCode(r).c_str(), r.refusals.empty() ? "" : r.refusals[0].message.c_str());
        CK(r.verdict == "staged");
        CK(toJson(r)["scope"]["pass_begin"].asInt() == 1920 && toJson(r)["scope"]["pass_end"].asInt() == 3840);
        CK(toJson(r)["scope"]["placement"].asString() == placement && toJson(r)["scope"]["iteration"].asInt() == 1);
        CK(f2.discard(r.candidate).ok());
        p.scope.iteration = 0;  // bar 1 does not change: the pass-0 scope cannot hold bar 2's removal
        r = stagePatch(*s2.svc, f2, p, orch::CandidateSource::Tool);
        CK(r.verdict == "refused" && firstCode(r) == "chart.patch.out_of_scope");
        p.scope.iteration = 5;
        r = stagePatch(*s2.svc, f2, p, orch::CandidateSource::Tool);
        CK(r.verdict == "refused" && firstCode(r) == "chart.patch.scope");
        p.scope.iteration = 1;
        p.scope.placement = "s9.l9.p9";
        r = stagePatch(*s2.svc, f2, p, orch::CandidateSource::Tool);
        CK(r.verdict == "refused" && firstCode(r) == "chart.patch.scope");
    }
    // M2: pass membership is by the note's trace, not its humanised tick. The only note of each pass is its downbeat; the
    // build may move pass 1's downbeat before the bar line, but a patch of pass 0 still may not remove it.
    {
        Song s3;
        CK(open(s3, song(kKeys, "M A4 4 r 12", kKick, "1-2 keys, kit\n1-2 lead")));
        auto f3 = orch::CandidateFlow::open(*s3.svc, "main").take();
        const StableId l3 = laneOf(head(s3).envelope.score, "lead");
        std::string placement;
        for (const auto& sec : chart::readChart(ws::chartproj::chartSourceOf(head(s3).envelope.score).value(), Dialect::Funk).sections)
            for (const auto& u : sec.uses)
                if (u.pattern == "lead") placement = u.id;
        ChartPatch p = patchOf(s3, {"SECTION", "A"}, "SECTION \"A\" bars=2\n1-2 keys, kit\n1-2 lead skip=2", {l3}, {"notes"});
        p.scope.placement = placement;
        p.scope.iteration = 0;
        PatchResult r = stagePatch(*s3.svc, f3, p, orch::CandidateSource::Tool);
        CK(r.verdict == "refused" && firstCode(r) == "chart.patch.out_of_scope" && openCandidates(f3) == 0);
        p.scope.iteration = 1;
        r = stagePatch(*s3.svc, f3, p, orch::CandidateSource::Tool);
        CK(r.verdict == "staged" && openCandidates(f3) == 1);
        // MG-3597 L: a seed whose build humanises pass 1's downbeat before the pass's first tick (1920); that note is still
        // pass 1's by its trace, so the same pass-1 patch stages, and a pass-0 patch still may not touch it.
        int seed = 0;
        std::string early;
        for (int k = 1; k <= 400 && seed == 0; ++k) {
            std::string t = song(kKeys, "M A4 4 r 12", kKick, "1-2 keys, kit\n1-2 lead");
            t.replace(t.find("SEED 7"), 6, "SEED " + std::to_string(k));
            Song probe;
            if (!open(probe, t)) continue;
            const ws::Snapshot hp = head(probe);
            const Track* lt = track(hp.envelope.score, laneOf(hp.envelope.score, "lead"));
            if (lt && lt->notes.size() == 2 && std::max(lt->notes[0].start, lt->notes[1].start) < 1920) {
                seed = k;
                early = t;
            }
        }
        CK(seed != 0);
        Song s4;
        CK(open(s4, early));
        auto f4 = orch::CandidateFlow::open(*s4.svc, "main").take();
        ChartPatch p4 = patchOf(s4, {"SECTION", "A"}, "SECTION \"A\" bars=2\n1-2 keys, kit\n1-2 lead skip=2", {laneOf(head(s4).envelope.score, "lead")}, {"notes"});
        p4.scope.placement = placement;
        p4.scope.iteration = 1;
        r = stagePatch(*s4.svc, f4, p4, orch::CandidateSource::Tool);
        CK(r.verdict == "staged" && openCandidates(f4) == 1);
        p4.scope.iteration = 0;
        r = stagePatch(*s4.svc, f4, p4, orch::CandidateSource::Tool);
        CK(r.verdict == "refused" && firstCode(r) == "chart.patch.out_of_scope");
        p4.scope.iteration = 1;
        r = stagePatch(*s4.svc, f4, p4, orch::CandidateSource::Tool);
        CK(toJson(r)["scope"]["pass_begin"].asInt() == 1920);
    }
    // Two placements sound in the same bar. Naming the lead lane does not give the
    // keys placement ownership of the lead's controller, even at the same tick.
    {
        Song overlap;
        CK(open(overlap, song(kKeys, kLead, kKick, "1-2 keys, kit\n1 lead")));
        auto candidates = orch::CandidateFlow::open(*overlap.svc, "main").take();
        const auto& score = head(overlap).envelope.score;
        const auto doc = chart::readChart(ws::chartproj::chartSourceOf(score).value(), Dialect::Funk);
        std::string keysPlacement, leadPlacement;
        for (const auto& u : doc.sections.front().uses) {
            if (u.pattern == "lead") leadPlacement = u.id;
            if (u.pattern == "keys") keysPlacement = u.id;
        }
        CK(!leadPlacement.empty() && !keysPlacement.empty());
        auto p = patchOf(overlap, {"PAT", "lead"}, "PAT lead TPT\nCC 11 1 50 80 1\n" + kLead, {laneOf(score, "lead")}, {"controls"});
        p.scope.iteration = 0;
        p.scope.placement = keysPlacement;
        auto wrong = stagePatch(*overlap.svc, candidates, p, orch::CandidateSource::Tool);
        if (firstCode(wrong) != "chart.patch.out_of_scope")
            std::printf("overlap: %s %s\n", wrong.verdict.c_str(), wrong.refusals.empty() ? "" : wrong.refusals.front().message.c_str());
        CK(wrong.verdict == "refused" && firstCode(wrong) == "chart.patch.out_of_scope");
        p.scope.placement = leadPlacement;
        const auto controlsOnly = stagePatch(*overlap.svc, candidates, p, orch::CandidateSource::Tool);
        // MG-4133: a change of controllers only is a change; the store keeps it (it was candidate.unchanged)
        if (controlsOnly.verdict != "staged")
            std::printf("controls only: %s %s\n", controlsOnly.verdict.c_str(), firstCode(controlsOnly).c_str());
        CK(controlsOnly.verdict == "staged" && !controlsOnly.candidate.empty());
        // The same controller alongside a permitted edit to the owner's note is staged as well.
        p.fields.push_back("pitch");
        p.newBlock.replace(p.newBlock.find("B4"), 2, "C5");
        const auto right = stagePatch(*overlap.svc, candidates, p, orch::CandidateSource::Tool);
        if (right.verdict != "staged")
            std::printf("control owner: %s %s\n", firstCode(right).c_str(), right.refusals.empty() ? "" : right.refusals.front().message.c_str());
        CK(right.verdict == "staged");
    }
    // MG-3597 L: a trace-matched note belongs to the pass only inside the pass ticks widened by its lane's allowance.
    {
        Composition a;
        Track t;
        t.id = 5;
        t.name = "lead";
        Note n;
        n.id = 9;
        n.start = 1900;
        n.duration = 120;
        n.pitch = 69;
        n.velocity = 90;
        t.notes.push_back(n);
        a.tracks.push_back(t);
        Composition b = a;
        a.tracks.front().engine = "editor";
        a.tracks.front().notes.front().motifId = "hand label";
        const auto carried = mg::orch::chartpatch::detail::carryOver(a, b);
        CK(carried.tracks.front().engine == "editor");
        CK(carried.tracks.front().notes.front().motifId == "hand label");
        b = a;
        mg::orch::chartpatch::detail::Scope sc;
        sc.lanes = {5};
        sc.begin = 0;
        sc.end = mg::orch::chartpatch::detail::kSongEnd;
        sc.placement = "s1.l1.p1";
        sc.iteration = 1;
        sc.passBegin = 1920;
        sc.passEnd = 3840;
        sc.allowance[5] = 60;
        mg::orch::chartpatch::detail::Traces tr;
        tr[9].placement = "s1.l1.p1";
        tr[9].repeat = 1;
        const std::set<std::string> fields = {"start", "velocity"};
        b.tracks[0].notes[0].velocity = 80;  // early by 20 ticks, inside the allowance: in the pass, the change is allowed
        CK(mg::orch::chartpatch::detail::compareScores(a, b, sc, fields, nullptr, &tr, &tr).ok());
        b.tracks[0].notes[0].start = 4000;  // the pass-1 note moved into pass 2's bars: out of scope
        const auto st = mg::orch::chartpatch::detail::compareScores(a, b, sc, fields, nullptr, &tr, &tr);
        CK(!st.ok() && st.error().code == "chart.patch.out_of_scope");
        a.tracks[0].notes[0].start = 1800;  // a base note outside the allowance is not the pass's note
        b.tracks[0].notes[0] = a.tracks[0].notes[0];
        b.tracks[0].notes[0].velocity = 80;
        const auto st2 = mg::orch::chartpatch::detail::compareScores(a, b, sc, fields, nullptr, &tr, &tr);
        CK(!st2.ok() && st2.error().code == "chart.patch.out_of_scope");
    }
    // M1: the kept candidates panel applies through CandidateFlow::apply, which runs the same rechecks: a staged patch
    // applies; a forged chart candidate (its stored score is not the build of its recorded blocks) is refused.
    {
        Song s4;
        CK(open(s4, song(kKeys, kLead, kKick)));
        auto f4 = orch::CandidateFlow::open(*s4.svc, "main").take();
        const StableId l4 = laneOf(head(s4).envelope.score, "lead");
        const auto h4 = head(s4);
        const std::string text4 = ws::chartproj::chartSourceOf(h4.envelope.score).value();
        edit::ScopedProposal forged;
        forged.baseToken = h4.token.str();
        forged.base = h4.envelope.score;
        forged.result = h4.envelope.score;
        for (auto& t : forged.result.tracks)
            if (t.id == l4) t.notes[0].velocity = t.notes[0].velocity == 90 ? 91 : 90;
        forged.scope.tracks = {l4};
        forged.scope.begin = 0;
        forged.scope.end = 1'000'000;
        edit::CandidateDetails d;
        d.tool = "chart.patch";
        d.parameters["base_revision"] = h4.revision.id.str();
        d.parameters["source_sha256"] = sha256Hex(text4);
        d.parameters["block.1"] = "PAT lead";
        d.parameters["block.1.old_sha256"] = sha256Hex(kLeadBlock);
        d.parameters["block.1.new_sha256"] = sha256Hex(pitchBlock);
        auto fake = f4.keep(forged, d, orch::CandidateSource::AiVerb, "forged");
        CK(fake.ok());
        auto refusedApply = f4.apply(fake.value(), ws::Actor::user(), "panel");
        CK(!refusedApply.ok() && refusedApply.error().code == "chart.patch.not_reproduced");
        CK(head(s4).revision.id.str() == h4.revision.id.str());
        CK(f4.discard(fake.value()).ok());
        const PatchResult r = stagePatch(*s4.svc, f4, patchOf(s4, {"PAT", "lead"}, pitchBlock, {l4}, {"pitch"}), orch::CandidateSource::Tool);
        CK(r.verdict == "staged");
        auto applied = f4.apply(r.candidate, ws::Actor::user(), "panel");
        CK(applied.ok() && ws::chartproj::chartSourceOf(head(s4).envelope.score).value().find("C5 4") != std::string::npos);
    }
    // US3: Apply. An agent is refused; the person applies; unchanged notes keep their ids and locks
    {
        const PatchResult r = stagePatch(*s.svc, flow, patchOf(s, {"PAT", "lead"}, pitchBlock, {lead}, {"pitch"}), orch::CandidateSource::Tool);
        CK(r.verdict == "staged");
        CK(applyPatch(*s.svc, flow, r.candidate, ws::Actor::agent("composer")).error().code == "candidate.person_only");
        CK(head(s).revision.id.str() == h0.revision.id.str());
        auto done = applyPatch(*s.svc, flow, r.candidate, ws::Actor::user());
        if (!done.ok()) std::printf("chart_patch_check: apply %s %s\n", done.error().code.c_str(), done.error().message.c_str());
        CK(done.ok());
        const Composition after = head(s).envelope.score;
        CK(ws::chartproj::chartSourceOf(after).value().find("M A4 4 C5 4 r 8") != std::string::npos);
        CK(after.metadata.at(ws::chartproj::kSourceShaKey) == sha256Hex(ws::chartproj::chartSourceOf(after).value()));
        CK(track(after, keys)->notes.size() == track(base, keys)->notes.size());
        for (std::size_t i = 0; i < track(base, keys)->notes.size(); ++i) CK(track(after, keys)->notes[i].id == track(base, keys)->notes[i].id);
        int c5 = 0;
        for (const auto& n : track(after, lead)->notes) c5 += n.pitch == 72;
        CK(c5 == 2);
        // the head is again the build of its kept source: a second patch stages
        const PatchResult r2 = stagePatch(*s.svc, flow, patchOf(s, {"PAT", "lead"}, kLeadBlock, {lead}, {"pitch"}), orch::CandidateSource::Tool);
        CK(r2.verdict == "staged");
        // a lock on the patched lane added after staging: Apply names the lock and changes nothing
        CK(userEdit(s, [&](Composition& c) {
            for (auto& t : c.tracks)
                if (t.id == lead) t.locked = true;
        }));
        const std::string lockedAt = head(s).revision.id.str();
        CK(applyPatch(*s.svc, flow, r2.candidate, ws::Actor::user()).error().code == "chart.patch.locked");
        CK(head(s).revision.id.str() == lockedAt);
        CK(flow.discard(r2.candidate).ok());
        CK(userEdit(s, [&](Composition& c) {
            for (auto& t : c.tracks) t.locked = false;
        }));
        const PatchResult r3 = stagePatch(*s.svc, flow, patchOf(s, {"PAT", "lead"}, kLeadBlock, {lead}, {"pitch"}), orch::CandidateSource::Tool);
        CK(r3.verdict == "staged");
        // the song moves (a lock on another lane): Apply refuses the stale base
        CK(userEdit(s, [&](Composition& c) {
            for (auto& t : c.tracks)
                if (t.id == keys) t.locked = true;
        }));
        CK(applyPatch(*s.svc, flow, r3.candidate, ws::Actor::user()).error().code == "chart.patch.stale_base");
        CK(flow.discard(r3.candidate).ok());
        // a locked lane refuses staging
        CK(userEdit(s, [&](Composition& c) {
            for (auto& t : c.tracks)
                if (t.id == lead) t.locked = true;
        }));
        CK(refused(patchOf(s, {"PAT", "lead"}, kLeadBlock, {lead}, {"pitch"}), "chart.patch.locked"));
        // an edit the chart text does not carry: the head is no longer the build of its source
        CK(userEdit(s, [&](Composition& c) {
            for (auto& t : c.tracks) t.locked = false;
        }));
        CK(userEdit(s, [&](Composition& c) {
            for (auto& t : c.tracks)
                if (t.id == keys) t.notes[0].velocity = t.notes[0].velocity == 90 ? 91 : 90;
        }, ws::ChangeKind::ManualEdit));
        CK(refused(patchOf(s, {"PAT", "lead"}, kLeadBlock, {lead}, {"pitch"}), "chart.patch.source_stale"));
    }
    std::printf("chart_patch_check core: OK\n");
    return 0;
}

// ---------------- the repair loop ----------------

struct Captured {
    std::vector<Dispatch> replies;
    std::vector<std::string> requests;
    RepairTransport transport() {
        return [this](const std::string& request) {
            requests.push_back(request);
            if (requests.size() > replies.size()) return Dispatch{DispatchStatus::Failed, {}};
            return replies[requests.size() - 1];
        };
    }
};
Dispatch ok(const std::string& reply) { return {DispatchStatus::Ok, reply}; }
const std::string kBadLead = "M A4 4 Z4 4 r 8";
const std::string kBadKick = "kock X... x... x... ....";
const std::string kBadKeys = "N 1:0.4:Q3:56 5:1:A3:80";

Json repair(const std::string& text, Captured& cap, int* open = nullptr, std::function<bool()> cancelled = {}) {
    Song s;
    if (!::open(s, text)) return Json();
    auto flow = orch::CandidateFlow::open(*s.svc, "main").take();
    RepairOptions o;
    o.cancelled = std::move(cancelled);
    const std::string before = head(s).revision.id.str();
    Json rec = repairChart(*s.svc, flow, cap.transport(), o);
    if (head(s).revision.id.str() != before) return Json();  // never applies
    if (open) *open = openCandidates(flow);
    return rec;
}

int caseRepair() {
    // the head with errors builds (errors are problems of reading, not a stop)
    CK(chart::checkChart(song(kKeys, kBadLead, kKick), Dialect::Funk).errors >= 1);
    int open = -1;
    // 1. one error, the reply fixes it: repaired after one attempt, the candidate kept
    {
        Captured cap;
        cap.replies = {ok("```\nPAT lead TPT\n" + kLead + "\n```")};
        const Json r = repair(song(kKeys, kBadLead, kKick), cap, &open);
        CK(r["schema"].asString() == "mg.chart.repair/1" && r["outcome"].asString() == "repaired");
        CK(cap.requests.size() == 1 && cap.requests[0].find("chart.syntax.note") != std::string::npos);
        CK(cap.requests[0].find("--- PAT lead") != std::string::npos && cap.requests[0].find("--- PAT kit") == std::string::npos);
        CK(r["attempts"].size() == 1 && r["attempts"].asArray()[0]["request_sha256"].asString() == sha256Hex(cap.requests[0]));
        CK(!r["candidate"].asString().empty() && open == 1 && r["errors"]["end"].asInt() == 0);
    }
    // 2. two errors in two blocks, fixed one per attempt: repaired after 2, only the last candidate kept
    {
        Captured cap;
        cap.replies = {ok("PAT lead TPT\n" + kLead), ok("PAT kit KIT\n" + kKick)};
        const Json r = repair(song(kKeys, kBadLead, kBadKick), cap, &open);
        CK(r["outcome"].asString() == "repaired" && cap.requests.size() == 2 && open == 1);
        CK(cap.requests[0] != cap.requests[1] && cap.requests[1].find("--- PAT lead") == std::string::npos);
        CK(r["attempts"].asArray()[0]["progress"].asBool() && r["attempts"].asArray()[1]["candidate"].asString() == r["candidate"].asString());
    }
    // 3. three errors: two attempts each fix one; the loop stops at its limit with the last valid candidate
    {
        Captured cap;
        cap.replies = {ok("PAT lead TPT\n" + kLead), ok("PAT kit KIT\n" + kKick), ok("PAT keys CLAV\n" + kKeys)};
        const Json r = repair(song(kBadKeys, kBadLead, kBadKick), cap, &open);
        CK(r["outcome"].asString() == "attempts_used" && cap.requests.size() == 2 && open == 1 && r["errors"]["end"].asInt() >= 1);
    }
    // 4. no progress: the reply is the broken block again; nothing kept, no second attempt
    {
        Captured cap;
        cap.replies = {ok("PAT lead TPT\n" + kBadLead), ok("PAT lead TPT\n" + kLead)};
        const Json r = repair(song(kKeys, kBadLead, kKick), cap, &open);
        CK(r["outcome"].asString() == "no_progress" && cap.requests.size() == 1 && open == 0 && r["candidate"].asString().empty());
    }
    // 5. a reply that is not one sent block
    {
        Captured cap;
        cap.replies = {ok("PAT keys CLAV\n" + kKeys)};
        Json r = repair(song(kKeys, kBadLead, kKick), cap, &open);
        CK(r["outcome"].asString() == "no_progress" && open == 0);
        CK(r["attempts"].asArray()[0]["refusals"].asArray()[0]["code"].asString() == "chart.repair.reply");
        Captured two;
        two.replies = {ok("PAT lead TPT\n" + kLead + "\n\nPAT kit KIT\n" + kKick)};
        r = repair(song(kKeys, kBadLead, kKick), two, &open);
        CK(r["outcome"].asString() == "no_progress" && r["attempts"].asArray()[0]["refusals"].asArray()[0]["code"].asString() == "chart.repair.reply");
        Captured big;
        big.replies = {ok("PAT lead TPT\n" + kLead + "\n# " + std::string(70000, 'x'))};
        r = repair(song(kKeys, kBadLead, kKick), big, &open);
        CK(r["outcome"].asString() == "no_progress" && r["attempts"].asArray()[0]["refusals"].asArray()[0]["code"].asString() == "chart.repair.reply");
    }
    // 6. uncertain and failed dispatches stop at once and are never resent
    {
        Captured cap;
        cap.replies = {{DispatchStatus::Uncertain, {}}, ok("PAT lead TPT\n" + kLead)};
        Json r = repair(song(kKeys, kBadLead, kKick), cap, &open);
        CK(r["outcome"].asString() == "uncertain" && cap.requests.size() == 1 && open == 0);
        Captured fail;
        fail.replies = {{DispatchStatus::Failed, {}}};
        r = repair(song(kKeys, kBadLead, kKick), fail, &open);
        CK(r["outcome"].asString() == "failed" && fail.requests.size() == 1);
        // a failure on attempt 2 keeps attempt 1's candidate
        Captured late;
        late.replies = {ok("PAT lead TPT\n" + kLead), {DispatchStatus::Uncertain, {}}};
        r = repair(song(kKeys, kBadLead, kBadKick), late, &open);
        CK(r["outcome"].asString() == "uncertain" && late.requests.size() == 2 && open == 1 && !r["candidate"].asString().empty());
    }
    // 7. cancelled before the first send: nothing is sent
    {
        Captured cap;
        cap.replies = {ok("PAT lead TPT\n" + kLead)};
        const Json r = repair(song(kKeys, kBadLead, kKick), cap, &open, [] { return true; });
        CK(r["outcome"].asString() == "cancelled" && cap.requests.empty() && open == 0);
    }
    // 8. nothing to repair: nothing is sent
    {
        Captured cap;
        const Json r = repair(song(kKeys, kLead, kKick), cap, &open);
        CK(r["outcome"].asString() == "nothing_to_repair" && cap.requests.empty() && open == 0);
    }
    std::printf("chart_patch_check repair: OK\n");
    return 0;
}

// ---------------- MG-3597: run events, budget, revisions ----------------

std::vector<ws::EventRecord> repairEvents(Song& s) {
    auto rd = s.svc->store().read();
    if (!rd.ok()) return {};
    auto evs = rd.value()->eventsFor(head(s).branch.id.str());
    std::vector<ws::EventRecord> out;
    if (!evs.ok()) return out;
    for (const auto& e : evs.value())
        if (e.kind.rfind("chart.repair.", 0) == 0) out.push_back(e);
    return out;
}
Json runLoop(Song& s, Captured& cap, const RepairOptions& o, int* open) {
    auto flow = orch::CandidateFlow::open(*s.svc, "main").take();
    const std::string before = head(s).revision.id.str();
    Json rec = repairChart(*s.svc, flow, cap.transport(), o);
    if (head(s).revision.id.str() != before) return Json();
    if (open) *open = openCandidates(flow);
    return rec;
}
std::string firstRefusal(const Json& r) { return r["refusals"].size() ? r["refusals"].asArray()[0]["code"].asString() : std::string(); }

int caseLoop() {
    int kept = -1;
    // US1: events in order, hashes only
    {
        Song s;
        CK(open(s, song(kKeys, kBadLead, kBadKick)));
        Captured cap;
        cap.replies = {ok("PAT lead TPT\n" + kLead), ok("PAT kit KIT\n" + kKick)};
        const Json r = runLoop(s, cap, {}, &kept);
        CK(r["outcome"].asString() == "repaired" && r["kind"].asString() == "repair" && !r["run"].asString().empty());
        const auto evs = repairEvents(s);
        CK(evs.size() == 5);
        const char* kinds[] = {"chart.repair.sent", "chart.repair.outcome", "chart.repair.sent", "chart.repair.outcome", "chart.repair.ended"};
        for (std::size_t i = 0; i < evs.size(); ++i) {
            CK(evs[i].kind == kinds[i]);
            const Json p = Json::parse(evs[i].payload).value();
            CK(p["schema"].asString() == "mg.chart.repair.event/1" && p["run"].asString() == r["run"].asString());
            CK(evs[i].payload.find("PAT lead") == std::string::npos && evs[i].payload.find("repair request") == std::string::npos);
            CK(evs[i].payload.find(kLead) == std::string::npos);
        }
        const Json s1 = Json::parse(evs[0].payload).value();
        CK(s1["attempt"].asInt() == 1 && s1["request_sha256"].asString() == sha256Hex(cap.requests[0]));
        CK(s1["request_bytes"].asInt() == static_cast<std::int64_t>(cap.requests[0].size()));
        const Json o2 = Json::parse(evs[3].payload).value();
        CK(o2["attempt"].asInt() == 2 && o2["candidate"].asString() == r["candidate"].asString() && o2["progress"].asBool());
        CK(Json::parse(evs[4].payload).value()["outcome"].asString() == "repaired");
        CK(openRepairSends(*s.svc, "main").value().empty());
    }
    // US1: a crash between the send and its reply leaves an open send; nothing is sent until the person closes it
    {
        Song s;
        CK(open(s, song(kKeys, kBadLead, kKick)));
        auto flow = orch::CandidateFlow::open(*s.svc, "main").take();
        int sends = 0;
        bool crashed = false;
        try {
            (void)repairChart(*s.svc, flow, [&](const std::string&) -> Dispatch {
                ++sends;
                throw std::runtime_error("process ends here");
            });
        } catch (const std::runtime_error&) {
            crashed = true;
        }
        CK(crashed && sends == 1);
        const auto openNow = openRepairSends(*s.svc, "main").value();
        CK(openNow.size() == 1);
        const std::string run = openNow[0].substr(0, openNow[0].find('/'));
        Captured cap;
        cap.replies = {ok("PAT lead TPT\n" + kLead)};
        Json r = runLoop(s, cap, {}, &kept);
        CK(r["outcome"].asString() == "refused" && firstRefusal(r) == "chart.repair.open_send" && cap.requests.empty());
        RepairOptions rv;
        rv.revision = Revision{"make it calmer", {{"PAT", "lead"}}};
        r = runLoop(s, cap, rv, &kept);
        CK(firstRefusal(r) == "chart.repair.open_send" && cap.requests.empty());
        auto agent = closeOpenSend(*s.svc, "main", run, ws::Actor::agent("a1"));
        CK(!agent.ok() && agent.error().code == "candidate.person_only");
        auto closed = closeOpenSend(*s.svc, "main", run, ws::Actor::user());
        CK(closed.ok() && closed.value()["outcome"].asString() == "uncertain_closed" && cap.requests.empty());
        CK(openRepairSends(*s.svc, "main").value().empty());
        auto again = closeOpenSend(*s.svc, "main", run, ws::Actor::user());
        CK(!again.ok() && again.error().code == "chart.repair.not_open");
        const auto evs = repairEvents(s);
        CK(evs.size() == 3 && evs[1].kind == "chart.repair.outcome" && evs[2].kind == "chart.repair.ended");
        r = runLoop(s, cap, {}, &kept);
        CK(r["outcome"].asString() == "repaired" && cap.requests.size() == 1);
    }
    // M1 (research F2: uncertain requests are never resent): an uncertain outcome, or a cancel after the send, keeps the
    // send open; the next run sends nothing until the person closes it
    for (const DispatchStatus st : {DispatchStatus::Uncertain, DispatchStatus::Cancelled}) {
        Song s;
        CK(open(s, song(kKeys, kBadLead, kKick)));
        Captured first;
        first.replies = {{st, {}}};
        Json r = runLoop(s, first, {}, &kept);
        CK(r["outcome"].asString() == (st == DispatchStatus::Uncertain ? "uncertain" : "cancelled") && first.requests.size() == 1);
        const auto openNow = openRepairSends(*s.svc, "main").value();
        CK(openNow.size() == 1 && openNow[0] == r["run"].asString() + "/1");
        Captured next;
        next.replies = {ok("PAT lead TPT\n" + kLead)};
        r = runLoop(s, next, {}, &kept);
        CK(firstRefusal(r) == "chart.repair.open_send" && next.requests.empty());
        auto closed = closeOpenSend(*s.svc, "main", openNow[0].substr(0, openNow[0].find('/')), ws::Actor::user());
        CK(closed.ok() && closed.value()["outcome"].asString() == "uncertain_closed" && next.requests.empty());
        r = runLoop(s, next, {}, &kept);
        CK(r["outcome"].asString() == "repaired" && next.requests.size() == 1);
    }
    // US2: one budget per run
    {
        Song s;
        CK(open(s, song(kKeys, kBadLead, kKick)));
        Captured cap;
        cap.replies = {ok("PAT lead TPT\n" + kLead)};
        RepairOptions o;
        o.maxRequestBytes = 10;
        Json r = runLoop(s, cap, o, &kept);
        CK(r["outcome"].asString() == "budget" && cap.requests.empty() && kept == 0);
        CK(r["attempts"].asArray()[0]["status"].asString() == "not_sent" && r["budget"]["request_bytes"].asInt() == 0);
        auto evs = repairEvents(s);
        CK(evs.size() == 1 && evs[0].kind == "chart.repair.ended" && Json::parse(evs[0].payload).value()["outcome"].asString() == "budget");
        Song s2;
        CK(open(s2, song(kKeys, kBadLead, kBadKick)));
        Captured two;
        two.replies = {ok("PAT lead TPT\n" + kLead), ok("PAT kit KIT\n" + kKick)};
        RepairOptions one;
        one.maxReplyBytes = one.replyLimit;  // room for one reply only
        r = runLoop(s2, two, one, &kept);
        CK(r["outcome"].asString() == "budget" && two.requests.size() == 1 && kept == 1 && !r["candidate"].asString().empty());
        const Json& b = r["budget"];
        CK(b["reserved_request_bytes"].asInt() == static_cast<std::int64_t>(two.requests[0].size()));
        CK(b["reserved_reply_bytes"].asInt() == static_cast<std::int64_t>(one.replyLimit) && b["max_reply_bytes"].asInt() == b["reserved_reply_bytes"].asInt());
        CK(b["reply_bytes"].asInt() == static_cast<std::int64_t>(("PAT lead TPT\n" + kLead).size()));
        CK(b["request_bytes"].asInt() <= b["max_request_bytes"].asInt() && b["reply_bytes"].asInt() <= b["max_reply_bytes"].asInt());
        CK(r["attempts"].asArray()[0]["reserved"]["reply_bytes"].asInt() == static_cast<std::int64_t>(one.replyLimit));
        CK(r["attempts"].asArray()[0]["actual"]["reply_bytes"].asInt() == b["reply_bytes"].asInt());
        // L2: a reply over the per-attempt limit counts at most the limit, so the run's actual bytes stay within the maximum
        Song s3;
        CK(open(s3, song(kKeys, kBadLead, kKick)));
        Captured big;
        big.replies = {ok("PAT lead TPT\n" + kLead + "\n# " + std::string(200, 'x'))};
        RepairOptions small;
        small.replyLimit = 40;
        r = runLoop(s3, big, small, &kept);
        CK(r["outcome"].asString() == "no_progress" && r["attempts"].asArray()[0]["refusals"].asArray()[0]["code"].asString() == "chart.repair.reply");
        CK(r["budget"]["reply_bytes"].asInt() == 40 && r["budget"]["reply_bytes"].asInt() <= r["budget"]["max_reply_bytes"].asInt());
        CK(r["attempts"].asArray()[0]["actual"]["reply_over_limit"].asBool());
    }
    // US3: revisions on the same path
    const std::string revised = "PAT lead TPT\nM A4 4 C5 4 r 8";
    {
        Song s;
        CK(open(s, song(kKeys, kLead, kKick)));
        Captured cap;
        cap.replies = {ok("```\n" + revised + "\n```")};
        RepairOptions o;
        o.revision = Revision{"make the second lead note higher", {{"PAT", "lead"}}};
        const Json r = runLoop(s, cap, o, &kept);
        CK(r["outcome"].asString() == "revised" && r["kind"].asString() == "revision" && kept == 1 && cap.requests.size() == 1);
        CK(cap.requests[0].find("make the second lead note higher") != std::string::npos && cap.requests[0].find("--- PAT lead") != std::string::npos);
        CK(cap.requests[0].find("Errors found") == std::string::npos && cap.requests[0].find("--- PAT kit") == std::string::npos);
        CK(repairEvents(s).size() == 3);
    }
    {
        Song s;
        CK(open(s, song(kKeys, kLead, kKick)));
        Captured cap;
        cap.replies = {ok("PAT lead TPT\n" + kBadLead), ok(revised)};
        RepairOptions o;
        o.revision = Revision{"change the second lead note", {{"PAT", "lead"}}};
        const Json r = runLoop(s, cap, o, &kept);
        CK(r["outcome"].asString() == "revised" && cap.requests.size() == 2 && kept == 1);
        CK(r["attempts"].asArray()[0]["refusals"].asArray()[0]["code"].asString() == "chart.patch.new_errors");
        CK(cap.requests[1].find("chart.syntax.note") != std::string::npos && cap.requests[1].find("--- PAT lead") != std::string::npos);
        CK(cap.requests[1].find("change the second lead note") == std::string::npos);
        CK(r["attempts"].asArray()[1]["kind"].asString() == "repair");
    }
    {
        Song s;
        CK(open(s, song(kKeys, kLead, kKick)));
        for (const std::string& reply : {song(kKeys, "M A4 4 C5 4 r 8", kKick), revised + "\n\nPAT kit KIT\n" + kKick, "SONG \"x\"\n" + revised,
                                         revised + "\n\n" + revised, "TEMPO 120\n" + revised, revised + "\n\nSEED 3", revised + "\n\nTEMPO 90\n"}) {
            Captured cap;
            cap.replies = {ok(reply)};
            RepairOptions o;
            o.revision = Revision{"higher", {{"PAT", "lead"}}};
            const Json r = runLoop(s, cap, o, &kept);
            CK(r["outcome"].asString() == "refused" && kept == 0 && cap.requests.size() == 1);
            CK(r["attempts"].asArray()[0]["refusals"].asArray()[0]["code"].asString() == "chart.repair.rewrite");
        }
        // request refusals: nothing is sent
        Captured cap;
        RepairOptions o;
        o.revision = Revision{"", {{"PAT", "lead"}}};
        CK(firstRefusal(runLoop(s, cap, o, &kept)) == "chart.repair.request");
        o.revision = Revision{std::string(4001, 'x'), {{"PAT", "lead"}}};
        CK(firstRefusal(runLoop(s, cap, o, &kept)) == "chart.repair.request");
        o.revision = Revision{"x", {}};
        CK(firstRefusal(runLoop(s, cap, o, &kept)) == "chart.repair.request");
        o.revision = Revision{"x", {{"PAT", "lead"}, {"PAT", "lead"}}};
        CK(firstRefusal(runLoop(s, cap, o, &kept)) == "chart.repair.request");
        o.revision = Revision{"x", {{"PAT", "nope"}}};
        CK(firstRefusal(runLoop(s, cap, o, &kept)) == "chart.repair.request");
        o.revision = Revision{"x", {{"PAT", "lead"}, {"PAT", "kit"}, {"PAT", "keys"}, {"SECTION", "A"}, {"PAT", "lead2"}}};
        CK(firstRefusal(runLoop(s, cap, o, &kept)) == "chart.repair.request");
        CK(cap.requests.empty());
    }
    std::printf("chart_patch_check loop: OK\n");
    return 0;
}

// ---------------- the surfaces ----------------

Json patchJson(const ChartPatch& p) {
    Json j = Json::object();
    j["base_revision"] = Json(p.baseRevision);
    j["source_sha256"] = Json(p.sourceSha256);
    Json b = Json::object();
    b["kind"] = Json(p.block.kind);
    b["name"] = Json(p.block.name);
    j["block"] = b;
    j["old_block_sha256"] = Json(p.oldBlockSha256);
    j["new_block"] = Json(p.newBlock);
    Json sc = Json::object();
    Json lanes = Json::array();
    for (auto l : p.scope.lanes) lanes.push(Json(static_cast<std::int64_t>(l)));
    sc["lanes"] = lanes;
    sc["begin"] = Json(static_cast<std::int64_t>(p.scope.begin));
    sc["end"] = Json(static_cast<std::int64_t>(p.scope.end));
    j["scope"] = sc;
    Json f = Json::array();
    for (const auto& x : p.fields) f.push(Json(x));
    j["fields"] = f;
    return j;
}

Json callPatch(const Json& args, bool* isError, ws::WorkspaceService* svc) {
    static const mcp::ToolRegistry r = mcp::builtinRegistry();
    mcp::ToolContext ctx;
    ctx.songWorkspace = svc;
    const auto out = r.call("chart.patch", args, ctx);
    *isError = !out || out->isError;
    return out ? out->structured : Json();
}

// The same patch through the core on a twin song: the objects match byte for byte apart from the candidate id, which
// names the twin's own base (FR-012).
std::string coreObject(const std::string& text, const Json& request, orch::CandidateSource source) {
    Song t;
    if (!open(t, text)) return "open failed";
    auto f = orch::CandidateFlow::open(*t.svc, "main").take();
    auto p = patchFromJson(request);
    if (!p.ok()) return "bad request";
    ChartPatch q = p.value();
    q.baseRevision = head(t).revision.id.str();
    Json j = toJson(stagePatch(*t.svc, f, q, source));
    j["candidate"] = Json(std::string());
    return j.dump();
}

int caseMcp() {
    Song s;
    const std::string text = song(kKeys, kLead, kKick);
    CK(open(s, text));
    const StableId lead = laneOf(head(s).envelope.score, "lead");
    Json args = patchJson(patchOf(s, {"PAT", "lead"}, "PAT lead TPT\nM A4 4 C5 4 r 8", {lead}, {"pitch"}));
    args["project_id"] = Json(head(s).workspace.str());
    bool err = true;
    Json out = callPatch(args, &err, &*s.svc);
    CK(!err && out["verdict"].asString() == "staged" && !out["candidate"].asString().empty());
    auto flow = orch::CandidateFlow::open(*s.svc, "main").take();
    const auto* c = flow.find(out["candidate"].asString());
    CK(c && c->source == orch::CandidateSource::AiVerb && openCandidates(flow) == 1);
    CK(head(s).revision.id.str() == args["base_revision"].asString());  // never applies
    Json same = out;
    same["candidate"] = Json(std::string());
    Json req = args;
    req.mutObject().erase("project_id");
    CK(same.dump() == coreObject(text, req, orch::CandidateSource::AiVerb));
    // a refusal is a result, not a tool error
    Json stale = args;
    stale["base_revision"] = Json("rev_00000000000000000000000000");
    out = callPatch(stale, &err, &*s.svc);
    CK(!err && out["verdict"].asString() == "refused" && out["refusals"].asArray()[0]["code"].asString() == "chart.patch.stale_base");
    Json other = args;
    other["project_id"] = Json("w_not_this_one");
    callPatch(other, &err, &*s.svc);
    CK(err);
    callPatch(args, &err, nullptr);
    CK(err);
    Json bad = args;
    bad["fields"] = Json::array();
    callPatch(bad, &err, &*s.svc);
    CK(err);
    std::printf("chart_patch_check mcp: OK\n");
    return 0;
}

struct RunOut {
    int code = -1;
    Json env;
    std::string out;
};
RunOut runStudio(std::vector<std::string> args, std::shared_ptr<ws::WorkspaceStore> store) {
    std::ostringstream out, err;
    std::istringstream in;
    studio::Host host;
    host.program = "chart_patch_check";
    host.openProject = [store](const std::string&, bool, bool) -> Result<studio::ProjectAccess> {
        studio::ProjectAccess a;
        a.store = store;
        return a;
    };
    args.push_back("--project");
    args.push_back("song");
    args.push_back("--json");
    RunOut r;
    r.code = studio::run(args, host, out, err, in);
    r.out = out.str() + err.str();
    auto j = Json::parse(out.str());
    if (j.ok()) r.env = j.value();
    return r;
}

int caseCli() {
    const fs::path dir = fs::temp_directory_path() / ("mg_chart_patch_check_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    const auto write = [&](const std::string& name, const std::string& body) {
        std::ofstream o(dir / name, std::ios::binary);
        o << body;
        return (dir / name).generic_string();
    };
    const auto chartSong = [](const std::string& text) -> std::shared_ptr<ws::MemoryWorkspaceStore> {
        auto store = std::make_shared<ws::MemoryWorkspaceStore>();
        auto created = ws::WorkspaceService::create(*store, "Patch Check");
        if (!created.ok()) return nullptr;
        auto svc = std::move(created).take();
        if (!ws::chartproj::importChart(svc, "main", text, Dialect::Funk, "test-writer", ws::Actor::user()).ok()) return nullptr;
        return store;
    };
    const std::string text = song(kKeys, kLead, kKick);
    auto store = chartSong(text);
    CK(store);
    auto opened = ws::WorkspaceService::open(*store);
    CK(opened.ok());
    auto svc = std::move(opened).take();
    const auto h = svc.snapshot("main").value();
    const StableId lead = laneOf(h.envelope.score, "lead");
    ChartPatch p;
    p.baseRevision = h.revision.id.str();
    p.sourceSha256 = sha256Hex(text);
    p.block = {"PAT", "lead"};
    p.oldBlockSha256 = sha256Hex(kLeadBlock);
    p.newBlock = "PAT lead TPT\nM A4 4 C5 4 r 8";
    p.scope.lanes = {lead};
    p.scope.end = 1'000'000;
    p.fields = {"pitch"};
    const Json request = patchJson(p);
    RunOut r = runStudio({"studio", "chart", "patch", "--patch", write("patch.json", request.dump())}, store);
    if (r.code != 0) std::printf("chart_patch_check: cli %s\n", r.out.substr(0, 600).c_str());
    CK(r.code == 0 && r.env["ok"].asBool() && r.env["result"]["verdict"].asString() == "staged");
    Json same = r.env["result"];
    same["candidate"] = Json(std::string());
    CK(same.dump() == coreObject(text, request, orch::CandidateSource::Tool));
    CK(svc.snapshot("main").value().revision.id.str() == h.revision.id.str());  // never applies
    auto flow = orch::CandidateFlow::open(svc, "main").take();
    const auto* kept = flow.find(r.env["result"]["candidate"].asString());
    CK(openCandidates(flow) == 1 && kept && kept->source == orch::CandidateSource::Tool);
    // MG-4133: on the command line a patch that changes only a controller is staged too (it was candidate.unchanged)
    {
        ChartPatch cc = p;
        cc.newBlock = "PAT lead TPT\nCC 11 1 50 80 1\n" + kLead;
        cc.fields = {"controls"};
        RunOut c = runStudio({"studio", "chart", "patch", "--patch", write("controls.json", patchJson(cc).dump())}, store);
        if (c.code != 0 || c.env["result"]["verdict"].asString() != "staged") std::printf("chart_patch_check: cli controls %s\n", c.out.substr(0, 600).c_str());
        CK(c.code == 0 && c.env["result"]["verdict"].asString() == "staged");
        auto again = orch::CandidateFlow::open(svc, "main").take();
        const auto* ck = again.find(c.env["result"]["candidate"].asString());
        CK(ck && !ck->record.resultContent.empty() && ck->record.added.empty() && ck->record.removed.empty());
        CK(svc.snapshot("main").value().revision.id.str() == h.revision.id.str());  // never applies
    }
    // usage, io and parse
    CK(runStudio({"studio", "chart", "patch"}, store).code == 2);
    CK(runStudio({"studio", "chart", "patch", "--patch", (dir / "none.json").generic_string()}, store).code == 3);
    CK(runStudio({"studio", "chart", "patch", "--patch", write("bad.json", "{")}, store).code == 4);
    CK(runStudio({"studio", "chart", "patch", "--patch", write("bad2.json", "{}")}, store).code == 4);
    // repair over captured replies only
    const auto repliesFile = [&](const std::string& name, const std::string& status, const std::string& reply) {
        Json all = Json::object();
        Json list = Json::array();
        Json one = Json::object();
        one["status"] = Json(status);
        if (status == "ok") one["text"] = Json(reply);
        list.push(one);
        all["replies"] = list;
        return write(name, all.dump());
    };
    auto broken = chartSong(song(kKeys, kBadLead, kKick));
    CK(broken);
    r = runStudio({"studio", "chart", "repair", "--replies", repliesFile("ok.json", "ok", "PAT lead TPT\n" + kLead)}, broken);
    CK(r.code == 0 && r.env["result"]["schema"].asString() == "mg.chart.repair/1" && r.env["result"]["outcome"].asString() == "repaired");
    auto broken2 = chartSong(song(kKeys, kBadLead, kKick));
    CK(broken2);
    r = runStudio({"studio", "chart", "repair", "--replies", repliesFile("uncertain.json", "uncertain", "")}, broken2);
    CK(r.code == 0 && r.env["result"]["outcome"].asString() == "uncertain" && r.env["result"]["attempts"].size() == 1);
    CK(runStudio({"studio", "chart", "repair"}, broken2).code == 2);
    CK(runStudio({"studio", "chart", "repair", "--replies", repliesFile("maybe.json", "maybe", "")}, broken2).code == 4);
    // MG-3597: revision, budget and close options over captured replies
    auto clean = chartSong(song(kKeys, kLead, kKick));
    CK(clean);
    const std::string revisedLead = "PAT lead TPT\nM A4 4 C5 4 r 8";
    r = runStudio({"studio", "chart", "repair", "--replies", repliesFile("rev.json", "ok", revisedLead), "--revise", "make the second note higher",
                   "--block", "PAT lead"}, clean);
    if (r.code != 0) std::printf("chart_patch_check: cli %s\n", r.out.substr(0, 600).c_str());
    CK(r.code == 0 && r.env["result"]["outcome"].asString() == "revised" && r.env["result"]["kind"].asString() == "revision");
    CK(runStudio({"studio", "chart", "repair", "--replies", repliesFile("rev2.json", "ok", revisedLead), "--revise", "x"}, clean).code == 2);
    CK(runStudio({"studio", "chart", "repair", "--replies", repliesFile("rev3.json", "ok", revisedLead), "--revise", "x", "--block", "lead"}, clean).code == 2);
    auto broken3 = chartSong(song(kKeys, kBadLead, kKick));
    CK(broken3);
    r = runStudio({"studio", "chart", "repair", "--replies", repliesFile("b.json", "ok", "PAT lead TPT\n" + kLead), "--max-request-bytes", "10"}, broken3);
    CK(r.code == 0 && r.env["result"]["outcome"].asString() == "budget" && r.env["result"]["budget"]["max_request_bytes"].asInt() == 10);
    r = runStudio({"studio", "chart", "repair", "--close-uncertain", "rpr_0000000000000000"}, broken3);
    CK(r.code == 7);
    CK(runStudio({"studio", "chart", "repair", "--close-uncertain", "rpr_0", "--max-reply-bytes", "5"}, broken3).code == 2);
    {  // an open send left by a crash: refused until --close-uncertain, which sends nothing
        auto opened3 = ws::WorkspaceService::open(*broken3);
        CK(opened3.ok());
        auto svc3 = std::move(opened3).take();
        auto f3 = orch::CandidateFlow::open(svc3, "main").take();
        try {
            (void)repairChart(svc3, f3, [](const std::string&) -> Dispatch { throw std::runtime_error("crash"); });
        } catch (const std::runtime_error&) {
        }
        const auto openNow = openRepairSends(svc3, "main").value();
        CK(openNow.size() == 1);
        r = runStudio({"studio", "chart", "repair", "--replies", repliesFile("c.json", "ok", "PAT lead TPT\n" + kLead)}, broken3);
        CK(r.code == 0 && r.env["result"]["refusals"].asArray()[0]["code"].asString() == "chart.repair.open_send");
        r = runStudio({"studio", "chart", "repair", "--close-uncertain", openNow[0].substr(0, openNow[0].find('/'))}, broken3);
        CK(r.code == 0 && r.env["result"]["outcome"].asString() == "uncertain_closed");
        r = runStudio({"studio", "chart", "repair", "--replies", repliesFile("d.json", "ok", "PAT lead TPT\n" + kLead)}, broken3);
        CK(r.code == 0 && r.env["result"]["outcome"].asString() == "repaired");
    }
    std::error_code ec;
    fs::remove_all(dir, ec);
    std::printf("chart_patch_check cli: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(chart_patch_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("chart_patch_check: FAIL usage: chart_patch_check core|repair|loop|mcp|cli\n");
        return 1;
    }
    const std::string c = argv[1];
    if (c == "core") return caseCore();
    if (c == "repair") return caseRepair();
    if (c == "loop") return caseLoop();
    if (c == "mcp") return caseMcp();
    if (c == "cli") return caseCli();
    std::printf("chart_patch_check: FAIL unknown case %s\n", c.c_str());
    return 1;
}
