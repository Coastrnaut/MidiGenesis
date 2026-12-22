// MG-3103: core.bench_turns_full_diagnostics. Every turn of a model-arm cell keeps its full error list (MG-1255 cut it at
// 100): a first answer with more than 100 errors is recorded in full (list length equals count) while the repair message
// still shows the first 20; the report reader refuses a record whose turns are not full (bench.turns_incomplete).
// Planted faults: cut first-turn list, cut repair-turn list, missing middle turn, out-of-order numbering, wrong kind.
// Scripted mock provider only (a mock cell is never a result); Qt-free, offline, 0 USD.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/ai/provider.h"
#include "midigenesis/evolution/comparative_benchmark.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::bench;

#define TF_CHECK(x) do { if (!(x)) { std::printf("bench_turns_full_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

std::string plan(const std::string& bassEngine) {
    return "MGL 1\nCOMPOSITION \"Mock plan\"\nKEY A_MINOR\nTEMPO 96\nMETER 4/4\nSECTION A 8 BARS { TYPE VERSE; ENERGY 0.4 }\n"
           "SECTION B 8 BARS { TYPE CHORUS; ENERGY 0.7 }\nHARMONY main { Am | F | C | G }\n"
           "TRACK BASS { ENGINE " + bassEngine + "; ROLE BASS; REGISTER A1..A2 }\nTRACK KEYS { ENGINE comp_block; ROLE PIANO }\n";
}

// A plan answer with far more than 100 errors: 150 statements the reader does not know.
std::string manyErrors() {
    std::string s = "MGL 1\nCOMPOSITION \"Broken\"\n";
    for (int i = 0; i < 150; ++i) s += "NOT_A_STATEMENT " + std::to_string(i) + "\n";
    return s;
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

int repairLines(const ScriptedModelProvider& p) {
    // after two calls the last request ends with the repair message; count its "- " lines
    if (p.calls() < 2 || p.lastRequest().turns.empty()) return -1;
    const std::string& msg = p.lastRequest().turns.back().text;
    int n = 0;
    for (std::size_t at = 0; (at = msg.find("\n- ", at)) != std::string::npos; ++at) ++n;
    return n;
}

}  // namespace

MG_TEST_MAIN(bench_turns_full_check) {
    // US1-1: more than 100 errors first, then a valid plan: turn 1 keeps every one of them.
    ScriptedModelProvider p("local-mock", claudeCapabilities(), {endTurn(manyErrors()), endTurn(plan("bass_octave"))});
    Cell c;
    TF_CHECK(generateRealArm("local-llm", prompt(), 7, config(), budget(1), p, &c).ok());
    TF_CHECK(c.turns.size() == 2);
    std::printf("long turn: %d counted, %zu listed\n", c.turns[0].diagnosticCount, c.turns[0].diagnostics.size());
    TF_CHECK(c.turns[0].diagnosticCount > 100);
    TF_CHECK(c.turns[0].diagnostics.size() == static_cast<std::size_t>(c.turns[0].diagnosticCount));
    TF_CHECK(c.turns[1].accepted && c.turns[1].diagnostics.empty() && c.turns[1].diagnosticCount == 0);
    // US1-3: the repair message still lists the first 20 errors only.
    const int shown = repairLines(p);
    std::printf("repair message lines: %d\n", shown);
    TF_CHECK(shown == 20);
    TF_CHECK(turnRecordDefects(c).empty());

    // US1-2: two invalid answers: each list is full.
    ScriptedModelProvider q("local-mock", claudeCapabilities(), {endTurn(plan("no_such_engine")), endTurn(manyErrors())});
    Cell f;
    TF_CHECK(!generateRealArm("local-llm", prompt(), 7, config(), budget(1), q, &f).ok());
    TF_CHECK(f.turns.size() == 2);
    for (const auto& t : f.turns) TF_CHECK(t.diagnostics.size() == static_cast<std::size_t>(t.diagnosticCount) && t.diagnosticCount >= 1);
    TF_CHECK(turnRecordDefects(f).empty());

    // US2: the report reads back unchanged; each planted fault is refused.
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
    auto back = reportFromJson(j);
    TF_CHECK(back.ok() && back.value().cells.size() == 3 && back.value().cells[0].turns == c.turns && back.value().cells[1].turns == f.turns);
    TF_CHECK(!j["cells"].asArray()[2].contains("turns"));

    // edit the turns of cell `ci` and read the report again
    const auto planted = [&](int ci, const auto& edit) {
        Json k = j;
        Json cells = Json::array();
        int at = 0;
        for (const auto& x : k["cells"].asArray()) {
            Json y = x;
            if (at++ == ci) {
                Json ts = y["turns"];
                edit(ts);
                y["turns"] = ts;
            }
            cells.push(y);
        }
        k["cells"] = cells;
        return reportFromJson(k);
    };
    const auto cutList = [](int ti) {
        return [ti](Json& ts) {
            Json out = Json::array();
            int at = 0;
            for (const auto& t : ts.asArray()) {
                Json u = t;
                if (at++ == ti) {
                    Json ds = Json::array();
                    ds.push(t["diagnostics"].asArray().front());
                    u["diagnostics"] = ds;
                }
                out.push(u);
            }
            ts = out;
        };
    };
    int refused = 0;
    const auto expectRefused = [&](const Result<BenchReport>& res, const char* what, const char* turnText) {
        const bool ok = !res.ok() && res.error().code == "bench.turns_incomplete" && res.error().message.find(turnText) != std::string::npos;
        std::printf("planted %s: %s\n", what, res.ok() ? "accepted" : res.error().message.c_str());
        if (ok) ++refused;
        return ok;
    };
    TF_CHECK(expectRefused(planted(0, cutList(0)), "cut first-turn list", "turn 1:"));
    TF_CHECK(expectRefused(planted(1, cutList(1)), "cut repair-turn list", "turn 2:"));
    // a three-turn cell with its middle turn removed: the turns read 1, 3
    {
        Cell three = f;
        three.turns.push_back(f.turns[1]);
        three.turns[2].turn = 3;
        three.repairs = 2;
        BenchReport r3 = r;
        r3.cells = {three};
        TF_CHECK(reportFromJson(reportToJson(r3)).ok());
        three.turns.erase(three.turns.begin() + 1);
        r3.cells = {three};
        TF_CHECK(expectRefused(reportFromJson(reportToJson(r3)), "missing middle turn", "numbered 3"));
    }
    TF_CHECK(expectRefused(planted(1, [](Json& ts) {
                               Json out = Json::array();
                               int n = 2;
                               for (const auto& t : ts.asArray()) { Json u = t; u["turn"] = n--; out.push(u); }
                               ts = out;
                           }), "out-of-order turns", "numbered 2"));
    TF_CHECK(expectRefused(planted(0, [](Json& ts) {
                               Json out = Json::array();
                               for (const auto& t : ts.asArray()) { Json u = t; u["kind"] = "repair"; out.push(u); }
                               ts = out;
                           }), "wrong kind", "kind 'repair'"));
    TF_CHECK(refused == 5);

    // a report written before turns existed still reads
    Json old = j;
    Json cells = Json::array();
    for (const auto& x : j["cells"].asArray()) {
        Json y = Json::object();
        for (const auto& [key, val] : x.asObject())
            if (key != "turns") y[key] = val;
        cells.push(y);
    }
    old["cells"] = cells;
    auto oldBack = reportFromJson(old);
    TF_CHECK(oldBack.ok() && oldBack.value().cells[0].turns.empty());

    std::printf("bench_turns_full_check: OK\n");
    return 0;
}
