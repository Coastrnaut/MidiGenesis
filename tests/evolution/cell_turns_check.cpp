// MG-1255: core.bench_cell_turn_diagnostics. A model-arm cell of the comparative benchmark records every checked plan
// answer as a turn (turn number, first or repair, accepted, its error diagnostics and their count), the report writes and
// reads the turns back, an offline cell has no turns key, and a report without turns still reads.
// Planted failure: a record that keeps only the final turn (the repaired errors lost). Scripted mock provider only
// (allowed by the protocol-test budget; a mock cell is never a result); Qt-free, offline, 0 USD.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/ai/provider.h"
#include "midigenesis/evolution/comparative_benchmark.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::bench;

#define CT_CHECK(x) do { if (!(x)) { std::printf("bench_cell_turn_diagnostics_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

std::string plan(const std::string& bassEngine) {
    return "MGL 1\nCOMPOSITION \"Mock plan\"\nKEY A_MINOR\nTEMPO 96\nMETER 4/4\nSECTION A 8 BARS { TYPE VERSE; ENERGY 0.4 }\n"
           "SECTION B 8 BARS { TYPE CHORUS; ENERGY 0.7 }\nHARMONY main { Am | F | C | G }\n"
           "TRACK BASS { ENGINE " + bassEngine + "; ROLE BASS; REGISTER A1..A2 }\nTRACK KEYS { ENGINE comp_block; ROLE PIANO }\n";
}

StructuredResponse endTurn(const std::string& text) {
    StructuredResponse r;
    r.ok = true;
    r.text = text;
    r.stopReason = StopReason::EndTurn;
    r.stopReasonRaw = "end_turn";
    r.usage = {100, 40, 0, 0, true};
    r.model = "mock-model";
    return r;
}

Prompt prompt() {
    Prompt p;
    p.id = "Q001";
    p.text = "A calm test piece in A minor for bass and keys";
    p.tempoHint = 96;
    return p;
}

RealArmBudget budget(int repairs) {
    RealArmBudget b;
    b.allowMock = true;
    b.maxRepairs = repairs;
    return b;
}

BenchConfig config() {
    BenchConfig c;
    c.seeds = {7};
    c.critiqueBudget = 4;
    c.resamples = 200;
    return c;
}

bool mentions(const TurnRecord& t, const std::string& what) {
    for (const auto& d : t.diagnostics)
        if (d.find(what) != std::string::npos) return true;
    return false;
}

}  // namespace

MG_TEST_MAIN(bench_cell_turn_diagnostics_check) {
    // US1-1: an unknown engine first, then a valid plan: two turns, the first with its error.
    ScriptedModelProvider p("local-mock", claudeCapabilities(), {endTurn(plan("no_such_engine")), endTurn(plan("bass_octave"))});
    Cell c;
    CT_CHECK(generateRealArm("local-llm", prompt(), 7, config(), budget(1), p, &c).ok());
    CT_CHECK(c.status == "ok" && c.repairs == 1 && c.requests == 2);
    CT_CHECK(c.turns.size() == 2);
    CT_CHECK(c.turns[0].turn == 1 && c.turns[0].kind == "first" && !c.turns[0].accepted);
    CT_CHECK(c.turns[0].diagnosticCount >= 1 && !c.turns[0].diagnostics.empty() && mentions(c.turns[0], "no_such_engine"));
    CT_CHECK(c.turns[1].turn == 2 && c.turns[1].kind == "repair" && c.turns[1].accepted);
    CT_CHECK(c.turns[1].diagnostics.empty() && c.turns[1].diagnosticCount == 0);
    std::printf("repaired cell, turn 1: %s\n", c.turns[0].diagnostics.front().c_str());

    // US1-2: two invalid answers with different errors: both turns kept, the cell fails as before.
    ScriptedModelProvider q("local-mock", claudeCapabilities(), {endTurn(plan("no_such_engine")), endTurn("not a plan")});
    Cell f;
    CT_CHECK(!generateRealArm("local-llm", prompt(), 7, config(), budget(1), q, &f).ok());
    CT_CHECK(f.status == "failed" && f.error.rfind("bench.real.invalid_plan", 0) == 0);
    CT_CHECK(f.turns.size() == 2 && !f.turns[0].accepted && !f.turns[1].accepted);
    CT_CHECK(mentions(f.turns[0], "no_such_engine") && mentions(f.turns[1], "no MGL document found"));

    // US1-3: a valid first answer: one accepted turn without diagnostics.
    ScriptedModelProvider v("local-mock", claudeCapabilities(), {endTurn(plan("bass_octave"))});
    Cell one;
    CT_CHECK(generateRealArm("local-llm", prompt(), 7, config(), budget(1), v, &one).ok());
    CT_CHECK(one.turns.size() == 1 && one.turns[0].accepted && one.turns[0].kind == "first" && one.turns[0].diagnostics.empty());

    // US2: the report writes the turns and reads them back unchanged; an offline cell has no turns key.
    BenchReport r;
    r.config = config();
    r.promptSet = "tuning";
    r.prompts = 1;
    Cell offline;
    offline.arm = "A0";
    offline.promptId = "Q001";
    offline.seed = 7;
    offline.status = "ok";
    r.cells = {c, f, offline};
    const Json j = reportToJson(r);
    CT_CHECK(j["cells"].asArray().size() == 3);
    CT_CHECK(j["cells"].asArray()[0]["turns"].asArray().size() == 2);
    CT_CHECK(j["cells"].asArray()[0]["turns"].asArray()[0]["diagnostic_count"].asInt() == c.turns[0].diagnosticCount);
    CT_CHECK(!j["cells"].asArray()[2].contains("turns"));
    auto back = reportFromJson(j);
    CT_CHECK(back.ok() && back.value().cells.size() == 3);
    CT_CHECK(back.value().cells[0].turns == c.turns);
    CT_CHECK(back.value().cells[1].turns == f.turns);
    CT_CHECK(back.value().cells[2].turns.empty());
    // A report written before turns existed (no key) reads with an empty turn list.
    Json old = j;
    Json cells = Json::array();
    for (const auto& x : j["cells"].asArray()) {
        Json y = Json::object();
        for (const auto& [k, val] : x.asObject())
            if (k != "turns") y[k] = val;
        cells.push(y);
    }
    old["cells"] = cells;
    auto oldBack = reportFromJson(old);
    CT_CHECK(oldBack.ok() && oldBack.value().cells[0].turns.empty() && oldBack.value().cells[0].repairs == 1);

    std::printf("bench_cell_turn_diagnostics_check: OK\n");
    return 0;
}
