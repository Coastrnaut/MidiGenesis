// MG-3620 amendment 001 (F13 T009), synthetic dev fixtures only (no private chart is read):
// (a) the proposal selector: a linked pair of returns where one member loses an attack stays unselected even when both
//     deltas improve and the global note count is equal; the passing control is selected; every reason once; the same
//     input gives the same bytes.
// (b) the 001 shape: two parents that differ only by a comment compile to one MIDI digest with two source digests; each
//     chain of protected-write receipts links back to O, survives export and an unchanged extract and write of every
//     section and lane (FR-20: byte for byte or one TAKE line rewritten, comments kept, same MIDI), and a write
//     naming one parent's digest with the other parent's bytes is refused chart.write.stale.
#include "mg_test_main.h"

#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_identity.h"
#include "midigenesis/mgl/chart_select.h"
#include "midigenesis/mgl/chart_writer.h"
#include "midigenesis/midi/smf.h"

#define CK(x) do { if (!(x)) { std::printf("chart_proposal_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (false)

namespace {
using namespace mg;
using namespace mg::chart;

Json note(int start, int pitch) { return JsonObject{{"start", start}, {"duration", 240}, {"pitch", pitch}, {"velocity", 90}}; }
Json notes(std::initializer_list<std::pair<int, int>> list) {
    Json a = Json::array();
    for (const auto& [s, p] : list) a.push(note(s, p));
    return a;
}

// A two-bar funk chart with the given BASS and KICK notes (section 1).
std::string chartOf(const Json& bass, const Json& kick) {
    auto first = writeChart(JsonObject{{"dialect", "funk"}, {"lane", "BASS"}, {"bars", 2}, {"notes", bass}});
    if (!first) return {};
    const std::string s = first.value()["source"].asString();
    auto second = writeChart(JsonObject{{"dialect", "funk"}, {"lane", "KICK"}, {"source", s}, {"source_sha256", sha256Hex(s)},
                                        {"section", 1}, {"notes", kick}});
    return second ? second.value()["source"].asString() : std::string();
}

Json anchors(bool linked) {
    auto phrase = [&](const char* id, int start) {
        Json p = JsonObject{{"id", id}, {"lane", "BASS"}, {"start", start}, {"end", start + 1920}};
        if (linked) p["link"] = "return";
        return p;
    };
    return JsonObject{{"schema", kIdentityAnchorsSchema}, {"dialect", "funk"},
                      {"phrases", JsonArray{phrase("return-1", 0), phrase("return-2", 1920)}}};
}

Json identity(const std::string& parent, const std::string& candidate, bool linked) {
    const auto a = identityAnchorsFromJson(anchors(linked));
    const auto p = identityMidiOfChart(parent, Dialect::Funk), c = identityMidiOfChart(candidate, Dialect::Funk);
    if (!a || !p || !c) {
        std::printf("chart_proposal_check: fixture refused: %s\n", !a ? a.error().message.c_str() : !p ? p.error().message.c_str() : c.error().message.c_str());
        return Json();
    }
    return checkIdentity({"midi", sha256Hex(parent), p.value()}, {"midi", sha256Hex(candidate), c.value()}, a.value());
}

const Json& decision(const Json& sel, const std::string& id) {
    static const Json none;
    for (const auto& d : sel["decisions"].asArray())
        if (d["id"].asString() == id) return d;
    return none;
}

Json sealed(Json p) {
    p.mutObject().erase("sha256");
    p["sha256"] = sha256Hex(p.dump());
    return p;
}

// A protected write of `lane` notes over `parent` (section 1, the whole two bars authorised).
Result<Json> protectedWrite(const std::string& parent, const std::string& bytes, const char* lane, const Json& laneNotes, const char* branch) {
    const Json protection = sealed(JsonObject{{"parent_sha256", sha256Hex(parent)}, {"section", 1}, {"lane", lane},
                                              {"spans", JsonArray{Json(JsonObject{{"start", 0}, {"end", 3840}})}},
                                              {"branch", branch}, {"sha256", ""}});
    return writeChart(JsonObject{{"dialect", "funk"}, {"lane", lane}, {"source", bytes}, {"source_sha256", sha256Hex(bytes)},
                                 {"section", 1}, {"notes", laneNotes}, {"protection", protection}});
}

std::vector<std::string> linesOf(const std::string& t) {
    std::vector<std::string> out;
    std::size_t pos = 0;
    while (pos < t.size()) {
        const auto nl = t.find('\n', pos);
        const auto end = nl == std::string::npos ? t.size() : nl + 1;
        out.push_back(t.substr(pos, end - pos));
        pos = end;
    }
    return out;
}

// Unchanged extract (preserve) and write of every section and lane with notes (FR-20): each comes back byte for byte or
// with its own TAKE line rewritten, every other line (the comments too) kept, and the same MIDI bytes. "" when all hold.
std::string restore(const std::string& source, const std::string& midiSha) {
    const auto compiled = compileChart(source, Dialect::Funk);
    if (!compiled) return "does not compile";
    for (std::size_t s = 1; s <= compiled.value().doc.sections.size(); ++s)
        for (const auto& lane : dialectInfo(Dialect::Funk).lanes) {
            const auto ex = extractChart(JsonObject{{"dialect", "funk"}, {"lane", lane.code}, {"source", source},
                                                    {"section", static_cast<std::int64_t>(s)}, {"boundary_policy", "preserve"}});
            if (!ex && ex.error().code == "chart.extract.notes") continue;
            if (!ex) return lane.code + " extract " + ex.error().code;
            Json req = ex.value()["request"];
            req["source"] = source;
            const auto w = writeChart(req);
            if (!w) return lane.code + " write " + w.error().code;
            const std::string back = w.value()["source"].asString();
            const auto x = linesOf(source), y = linesOf(back);
            if (x.size() != y.size()) return lane.code + " changed the line count";
            int changed = 0;
            for (std::size_t i = 0; i < x.size(); ++i)
                if (x[i] != y[i] && (++changed > 1 || x[i].rfind("TAKE " + lane.code + " ", 0) != 0)) return lane.code + " changed line " + std::to_string(i + 1);
            const auto again = compileChart(back, Dialect::Funk);
            if (!again || sha256Hex(again.value().smf) != midiSha) return lane.code + " changed the MIDI";
        }
    return {};
}

int caseSelector() {
    const Json kick = notes({{0, 36}, {1920, 36}});
    const std::string parent = chartOf(notes({{0, 40}, {480, 43}, {960, 45}, {1920, 40}, {2400, 43}, {2880, 45}}), kick);
    CK(!parent.empty());
    // One local identity failure: return-2 loses its 2400 attack, which moves to KICK; the global count is unchanged.
    const std::string broken = chartOf(notes({{0, 40}, {480, 43}, {960, 45}, {1920, 40}, {2880, 45}}), notes({{0, 36}, {1920, 36}, {2400, 36}}));
    // The control: return-2 re-pitched only (decision 128: report only).
    const std::string repitched = chartOf(notes({{0, 40}, {480, 43}, {960, 45}, {1920, 40}, {2400, 44}, {2880, 45}}), kick);
    CK(!broken.empty() && !repitched.empty());
    auto total = [](const std::string& chart) {  // the global note count, every lane
        const auto smf = compileChart(chart, Dialect::Funk);
        std::size_t n = 0;
        if (!smf) return n;
        const auto file = midi::readSmf(smf.value().smf);
        if (file.ok())
            for (const auto& track : file.value().tracks)
                for (const auto& e : track.events)
                    if ((e.status & 0xF0) == 0x90 && e.data.size() > 1 && e.data[1] > 0) ++n;
        return n;
    };
    CK(total(parent) > 0 && total(parent) == total(broken));

    const Json linkedBroken = identity(parent, broken, true), linkedOk = identity(parent, repitched, true);
    const Json plainBroken = identity(parent, broken, false);
    CK(linkedBroken["links"].size() == 1 && linkedOk["links"].size() == 1);
    std::printf("chart_proposal_check: linked pair, one member broken -> identity %s, link %s; control -> identity %s, link %s\n",
                linkedBroken["status"].asString().c_str(), linkedBroken["links"].asArray()[0]["status"].asString().c_str(),
                linkedOk["status"].asString().c_str(), linkedOk["links"].asArray()[0]["status"].asString().c_str());
    CK(linkedOk["status"].asString() == "pass");

    const std::vector<ProposalInput> in = {
        {"linked-broken", linkedBroken, 0.05, 0.04},  // the largest joint gain, still refused
        {"control", linkedOk, 0.01, 0.02},
        {"control-smaller", linkedOk, 0.005, 0.03},
        {"plain-broken", plainBroken, 0.02, 0.02},
        {"unknown", Json(), 0.02, 0.02},
        {"flat", linkedOk, 0.02, 0.0},
        {"no-midi-delta", linkedOk, 0.02, std::nullopt},
    };
    const Json sel = selectProposals(in);
    std::printf("chart_proposal_check: %s\n", sel.dump().c_str());
    CK(sel["schema"].asString() == kSelectionSchema);
    CK(sel["selected"].isString() && sel["selected"].asString() == "control");
    const Json& lb = decision(sel, "linked-broken");
    CK(lb["status"].asString() == "unselected" && lb["reason"].asString() == "linked_member" && lb["link"].asString() == "return" &&
       lb["member"].asString() == "return-2" && lb["check"].asString() == "attacks");
    CK(decision(sel, "control-smaller")["status"].asString() == "eligible");
    CK(decision(sel, "plain-broken")["reason"].asString() == "identity");
    CK(decision(sel, "unknown")["reason"].asString() == "identity_unknown");
    CK(decision(sel, "flat")["reason"].asString() == "no_dual_gain");
    CK(decision(sel, "no-midi-delta")["reason"].asString() == "no_dual_gain");
    CK(selectProposals(in).dump() == sel.dump());  // SC-10
    // With only the broken linked proposal, nothing is selected.
    CK(selectProposals({in[0]})["selected"].isNull());
    return 0;
}

int caseChains() {
    // O (BASS only) -> step (KICK added under protection) -> parent A (BASS re-pitched under protection).
    auto o = writeChart(JsonObject{{"dialect", "funk"}, {"lane", "BASS"}, {"bars", 2}, {"notes", notes({{0, 40}, {960, 45}, {1920, 40}})}});
    CK(o);
    const std::string O = o.value()["source"].asString();
    const auto step = protectedWrite(O, O, "KICK", notes({{0, 36}, {1920, 36}}), "installed");
    CK(step);
    const std::string S = step.value()["source"].asString();
    const Json edit = notes({{0, 40}, {960, 47}, {1920, 40}});
    const auto a = protectedWrite(S, S, "BASS", edit, "installed");
    CK(a);
    // Chain B: the same step with one comment line (a comment-only revision), then the same edit (private choice 4).
    const auto cut = S.find('\n') + 1;
    const std::string Sb = S.substr(0, cut) + "# private choice 4\n" + S.substr(cut);
    const auto b = protectedWrite(Sb, Sb, "BASS", edit, "choice-4");
    CK(b);
    const std::string A = a.value()["source"].asString(), B = b.value()["source"].asString();

    // One credited MIDI, two sources, each chain linked by source digest back to O.
    CK(A != B && sha256Hex(A) != sha256Hex(B));
    CK(a.value()["receipt"]["midi_sha256"] == b.value()["receipt"]["midi_sha256"]);
    CK(step.value()["receipt"]["parent_sha256"].asString() == sha256Hex(O));
    CK(a.value()["receipt"]["parent_sha256"].asString() == step.value()["receipt"]["source_sha256"].asString());
    CK(b.value()["receipt"]["parent_sha256"].asString() == sha256Hex(Sb) && sha256Hex(Sb) != sha256Hex(S));
    CK(a.value()["receipt"]["source_sha256"].asString() == sha256Hex(A) && b.value()["receipt"]["source_sha256"].asString() == sha256Hex(B));

    // Export and restore: the exported MIDI is the credited one, and every lane comes back byte for byte.
    for (const auto* p : {&A, &B}) {
        const auto smf = compileChart(*p, Dialect::Funk);
        CK(smf && sha256Hex(smf.value().smf) == a.value()["receipt"]["midi_sha256"].asString());
        const std::string why = restore(*p, a.value()["receipt"]["midi_sha256"].asString());
        if (!why.empty()) std::printf("chart_proposal_check: restore: %s\n", why.c_str());
        CK(why.empty());
    }

    // The wrong source: B's bytes under A's digest, with the correct MIDI and edit, is refused and writes nothing.
    const Json wrongProtection = sealed(JsonObject{{"parent_sha256", sha256Hex(A)}, {"section", 1}, {"lane", "BASS"},
                                                   {"spans", JsonArray{Json(JsonObject{{"start", 0}, {"end", 3840}})}},
                                                   {"branch", "installed"}, {"sha256", ""}});
    const auto wrong = writeChart(JsonObject{{"dialect", "funk"}, {"lane", "BASS"}, {"source", B}, {"source_sha256", sha256Hex(B)},
                                             {"section", 1}, {"notes", edit}, {"protection", wrongProtection}});
    std::printf("chart_proposal_check: wrong source -> %s\n", wrong ? "written" : wrong.error().code.c_str());
    CK(!wrong && wrong.error().code == "chart.write.stale");
    std::printf("chart_proposal_check: chains A and B: midi %s, sources %s / %s\n",
                a.value()["receipt"]["midi_sha256"].asString().substr(0, 12).c_str(), sha256Hex(A).substr(0, 12).c_str(),
                sha256Hex(B).substr(0, 12).c_str());
    return 0;
}

}  // namespace

MG_TEST_MAIN(chart_proposal_check) {
    if (caseSelector() || caseChains()) return 1;
    std::printf("chart_proposal_check: OK\n");
    return 0;
}
