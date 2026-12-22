// MG-1878 backlog.cap_0352.ac01: brief adherence by constraint load. Qt-free (mg_core only). Reports come from the
// adherence instrument on a compiled MGL plan (D minor, 120 BPM, 4/4) against authored brief targets with 1, 2 and 3
// given fields; the rows hold hand-counted given and passed fields, a load-0 brief gets a null rate, a report without a
// brief is read from score_vs_plan, inputs that are not instrument reports are skipped, and the output is byte-identical
// on a second run. Planted fault: a report that pools every song into one row fails the row check.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/analysis/brief_adherence.h"

#define CHECK(x)                                                                         \
    do {                                                                                 \
        if (!(x)) {                                                                      \
            std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); \
            return 1;                                                                    \
        }                                                                                \
    } while (0)

namespace {
using namespace mg;
using namespace mg::analysis;

const char* kPlan = "MGL 1\nCOMPOSITION \"Load plan\"\nKEY D_MINOR\nTEMPO 120\nMETER 4/4\nSECTION A 2 BARS { TYPE VERSE; HARMONY h }\n"
                    "HARMONY h { Dm | A }\nTRACK BASS { ROLE bass; ENGINE bass_octave; FOLLOW HARMONY h; REGISTER C2..C3 }\n";

AdherenceTargets brief(std::optional<double> tempo, std::optional<std::pair<int, int>> metre, std::optional<KeySignature> key) {
    AdherenceTargets t;
    t.source = "brief";
    t.tempo = tempo;
    t.metre = metre;
    t.key = key;
    return t;
}

struct Row {
    int load, songs, given, passed, all;
};

// The row check: exactly the expected rows, in order, with the expected counts and rate.
bool rowsMatch(const Json& out, const std::vector<Row>& want) {
    const Json& rows = out["rows"];
    if (!rows.isArray() || rows.size() != want.size()) return false;
    for (std::size_t i = 0; i < want.size(); ++i) {
        const Json& r = rows.asArray()[i];
        const Row& w = want[i];
        if (r["load"].asInt(-1) != w.load || r["songs"].asInt(-1) != w.songs || r["given"].asInt(-1) != w.given ||
            r["passed"].asInt(-1) != w.passed || r["songs_all_passed"].asInt(-1) != w.all)
            return false;
        if (w.given == 0) {
            if (!r["rate"].isNull()) return false;
        } else if (!r["rate"].isNumber() || std::abs(r["rate"].asDouble() - static_cast<double>(w.passed) / w.given) > 1e-6) {
            return false;
        }
    }
    return true;
}

}  // namespace

MG_TEST_MAIN(adherence_load_check) {
    auto plan = instrumentPlanFromMgl(kPlan);
    if (!plan.ok()) std::fprintf(stderr, "plan: %s\n", plan.error().message.c_str());
    CHECK(plan.ok());
    const Composition& score = plan.value().realised;
    const KeySignature dMinor{2, "minor"};
    const std::vector<AdherenceTargets> briefs = {
        brief(120.0, std::nullopt, std::nullopt),                        // load 1: 1 of 1
        brief(120.0, std::pair<int, int>{3, 4}, std::nullopt),           // load 2: 1 of 2 (metre)
        brief(100.0, std::pair<int, int>{4, 4}, std::nullopt),           // load 2: 1 of 2 (tempo)
        brief(120.0, std::pair<int, int>{4, 4}, dMinor),                 // load 3: 3 of 3
    };
    std::vector<Json> reports;
    for (const AdherenceTargets& b : briefs) {
        auto r = adherenceInstrumentJson(&b, plan.value(), score);
        CHECK(r.ok());
        reports.push_back(r.value());
    }
    Json notReport = Json::object();
    notReport["schema"] = Json("midigenesis.adherence/1");
    reports.push_back(notReport);  // index 4: skipped

    const Json out = adherenceByConstraintLoadJson(reports);
    std::fprintf(stderr, "%s\n", out.dump().c_str());
    CHECK(out["schema"].asString() == kAdherenceLoadSchema);
    CHECK(rowsMatch(out, {{1, 1, 1, 1, 1}, {2, 2, 4, 2, 0}, {3, 1, 3, 3, 1}}));
    CHECK(out["totals"]["songs"].asInt() == 4 && out["totals"]["given"].asInt() == 8 && out["totals"]["passed"].asInt() == 6);
    CHECK(out["totals"]["songs_all_passed"].asInt() == 2 && std::abs(out["totals"]["rate"].asDouble() - 0.75) < 1e-9);
    CHECK(out["songs"].size() == 4 && out["songs"].asArray()[2]["load"].asInt() == 2);
    for (const Json& s : out["songs"].asArray()) CHECK(s["part"].asString() == "plan_vs_brief");
    CHECK(out["skipped"].size() == 1 && out["skipped"].asArray()[0].asInt() == 4);
    CHECK(out["note"].asString().find("descriptive") != std::string::npos &&
          out["note"].asString().find("no verdict changes") != std::string::npos);
    CHECK(adherenceByConstraintLoadJson(reports).dump() == out.dump());  // SC-003

    // Load 0: a brief with no field; the rate is null and the song never counts as all passed.
    const AdherenceTargets empty = brief(std::nullopt, std::nullopt, std::nullopt);
    auto r0 = adherenceInstrumentJson(&empty, plan.value(), score);
    CHECK(r0.ok());
    const Json zero = adherenceByConstraintLoadJson({r0.value()});
    CHECK(rowsMatch(zero, {{0, 1, 0, 0, 0}}));
    CHECK(zero["totals"]["rate"].isNull());

    // No brief: read from score_vs_plan.
    auto rp = adherenceInstrumentJson(nullptr, plan.value(), score);
    CHECK(rp.ok());
    const Json noBrief = adherenceByConstraintLoadJson({rp.value()});
    CHECK(noBrief["songs"].size() == 1 && noBrief["songs"].asArray()[0]["part"].asString() == "score_vs_plan");
    CHECK(noBrief["songs"].asArray()[0]["load"].asInt() > 0);

    // A given field whose verdict is not stated is given, not passed; the rate is rounded to 6 decimals (1 of 3).
    Json unknown = reports[3];
    unknown["plan_vs_brief"]["metre"]["pass"] = Json(nullptr);
    unknown["plan_vs_brief"]["key"]["pass"] = Json(false);
    const Json third = adherenceByConstraintLoadJson({unknown});
    CHECK(rowsMatch(third, {{3, 1, 3, 1, 0}}));
    CHECK(third["rows"].asArray()[0]["rate"].asDouble() == 0.333333);

    // No inputs: no rows, zero totals, null rate.
    const Json none = adherenceByConstraintLoadJson({});
    CHECK(none["rows"].size() == 0 && none["totals"]["songs"].asInt() == 0 && none["totals"]["rate"].isNull());

    // Planted fault: every song pooled into one row (load ignored) must fail the row check.
    Json planted = out;
    Json one = Json::array();
    Json row = out["totals"];
    row["load"] = Json(2);
    one.push(row);
    planted["rows"] = one;
    CHECK(!rowsMatch(planted, {{1, 1, 1, 1, 1}, {2, 2, 4, 2, 0}, {3, 1, 3, 3, 1}}));
    std::printf("planted single-row report caught\n");

    std::printf("adherence_load_check: OK\n");
    return 0;
}
