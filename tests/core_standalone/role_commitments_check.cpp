// MG-3055: each role checks its declared cross-track dependencies (role commitment record, mg.role_commitments/1).
// One oracle table judges a (parse, check) pair: the product pair must match it on every fixture, and three planted
// pairs (every dependency met; any writer counts whatever its merge position; a record without depends_on refused)
// must each fail it. Contract: specs/3055-mg-3055-cap-arrangement-structure-role-commitment-record-eng/contracts/
// role-commitments.md. Offline and deterministic; no provider, no song change.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/role_commitments.h"

using namespace mg;
using namespace mg::orch;

namespace {
int g_fail = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++g_fail;
}

using ParseFn = std::function<Result<RoleCommitmentRecord>(const Json&)>;
using CheckFn = std::function<Json(const RoleCommitmentRecord&)>;

struct Expect {
    std::string role, track;
    bool met;
    std::string sourceOrReason;  // satisfied_by when met, reason when unmet
};
struct Fixture {
    std::string name;
    std::string text;
    std::vector<Expect> deps;                 // every dependency result expected, in report order
    std::vector<std::string> notDeclared;     // roles expected "declared": false
    bool roundTrip = false;                   // written form must equal the input byte for byte
};

const std::vector<Fixture>& fixtures() {
    static const std::vector<Fixture> f = {
        {"chords before bass (US1-1), base drums (US1-2)",
         R"({"base_tracks":["drums"],"roles":[)"
         R"({"depends_on":[],"merge_position":1,"role":"harmony","writes":["chords"]},)"
         R"({"depends_on":["chords","drums"],"merge_position":2,"role":"bass","writes":["bass"]},)"
         R"({"depends_on":["drums","chords","chords"],"merge_position":3,"role":"melody","writes":["lead"]}],)"
         R"("schema":"mg.role_commitments/1"})",
         {{"bass", "chords", true, "harmony"}, {"bass", "drums", true, "base_song"},
          {"melody", "drums", true, "base_song"}, {"melody", "chords", true, "harmony"}},
         {},
         true},
        {"later writer (US1-3), missing (US1-4), self (US1-5), same position (US1-6)",
         R"({"base_tracks":[],"roles":[)"
         R"({"depends_on":["chords"],"merge_position":1,"role":"bass","writes":["bass"]},)"
         R"({"depends_on":["strings"],"merge_position":2,"role":"harmony","writes":["chords"]},)"
         R"({"depends_on":["lead"],"merge_position":3,"role":"melody","writes":["lead"]},)"
         R"({"depends_on":["perc"],"merge_position":4,"role":"drums","writes":["kit"]},)"
         R"({"depends_on":[],"merge_position":4,"role":"percussion","writes":["perc"]}],)"
         R"("schema":"mg.role_commitments/1"})",
         {{"bass", "chords", false, "later_writer"}, {"harmony", "strings", false, "missing_track"},
          {"melody", "lead", false, "self_dependency"}, {"drums", "perc", false, "later_writer"}},
         {}},
        {"last earlier writer named, case-sensitive name, base then later rewrite",
         R"({"base_tracks":["Pad","pad"],"roles":[)"
         R"({"merge_position":4,"role":"arranger","writes":[]},)"
         R"({"depends_on":[],"merge_position":2,"role":"harmony","writes":["chords"]},)"
         R"({"depends_on":["chords","keys","PAD","pad"],"merge_position":3,"role":"bass","writes":["bass"]},)"
         R"({"depends_on":[],"merge_position":5,"role":"texture","writes":["pad"]}],)"
         R"("schema":"mg.role_commitments/1"})",
         {{"bass", "chords", true, "harmony"}, {"bass", "keys", false, "later_writer"},
          {"bass", "PAD", false, "later_writer"}, {"bass", "pad", true, "base_song"}},
         {"arranger"}},
        {"an every-track writer earlier meets any dependency",
         R"({"base_tracks":[],"roles":[)"
         R"({"merge_position":1,"role":"arranger","writes":[]},)"
         R"({"depends_on":["anything","chords"],"merge_position":2,"role":"bass","writes":["bass"]}],)"
         R"("schema":"mg.role_commitments/1"})",
         {{"bass", "anything", true, "arranger"}, {"bass", "chords", true, "arranger"}},
         {"arranger"}},
        {"stored record without depends_on (US2-1, US2-2)",
         R"({"base_tracks":["drums"],"roles":[)"
         R"({"merge_position":1,"role":"harmony","writes":["chords"]},)"
         R"({"merge_position":2,"role":"bass","writes":["bass"]}],)"
         R"("schema":"mg.role_commitments/1"})",
         {},
         {"harmony", "bass"},
         true},
        {"later writer with base copy is met by the base song",
         R"({"base_tracks":["chords"],"roles":[)"
         R"({"depends_on":["chords"],"merge_position":1,"role":"bass","writes":["bass"]},)"
         R"({"merge_position":2,"role":"harmony","writes":["chords"]}],)"
         R"("schema":"mg.role_commitments/1"})",
         {{"bass", "chords", true, "base_song"}},
         {"harmony"}},
    };
    return f;
}

// The oracle. Returns the first disagreement, or "" when the pair behaves as the contract says.
std::string judge(const ParseFn& parse, const CheckFn& run) {
    for (const auto& fx : fixtures()) {
        auto in = Json::parse(fx.text);
        if (!in) return fx.name + ": fixture does not parse";
        auto rec = parse(in.value());
        if (!rec) return fx.name + ": refused (" + rec.error().code + ")";
        const Json rep = run(rec.value());
        if (rep["schema"].asString() != kRoleCommitmentsSchema) return fx.name + ": report schema";
        std::vector<Expect> got;
        std::vector<std::string> notDeclared;
        for (const Json& r : rep["roles"].asArray()) {
            if (!r["declared"].asBool()) notDeclared.push_back(r["role"].asString());
            for (const Json& d : r["dependencies"].asArray())
                got.push_back({r["role"].asString(), d["track"].asString(), d["met"].asBool(),
                               d["met"].asBool() ? d["satisfied_by"].asString() : d["reason"].asString()});
        }
        if (got.size() != fx.deps.size()) return fx.name + ": dependency count " + std::to_string(got.size());
        std::size_t unmet = 0;
        for (std::size_t i = 0; i < got.size(); ++i) {
            const auto& e = fx.deps[i];
            const auto& g = got[i];
            if (g.role != e.role || g.track != e.track || g.met != e.met || g.sourceOrReason != e.sourceOrReason)
                return fx.name + ": " + e.role + " -> " + e.track + " expected " + (e.met ? "met by " : "unmet ") +
                       e.sourceOrReason + ", got " + (g.met ? "met by " : "unmet ") + g.sourceOrReason;
            if (!e.met) ++unmet;
        }
        if (notDeclared != fx.notDeclared) return fx.name + ": not-declared roles differ";
        if (rep["findings"].size() != unmet) return fx.name + ": findings count";
        for (const Json& f : rep["findings"].asArray())
            if (f["role"].asString().empty() || f["track"].asString().empty()) return fx.name + ": finding unnamed";
        if (rep["ok"].asBool() != (unmet == 0)) return fx.name + ": verdict";
        if (fx.roundTrip && roleCommitmentsToJson(rec.value()).dump() != fx.text) return fx.name + ": written form differs";
    }
    return "";
}

Json plantedAllMet(const RoleCommitmentRecord& r) {
    Json rep = checkRoleCommitments(r);
    for (Json& role : rep["roles"].mutArray())
        for (Json& d : role["dependencies"].mutArray()) {
            if (!d["met"].asBool()) d["satisfied_by"] = Json("base_song");
            d["met"] = Json(true);
        }
    rep["findings"] = Json::array();
    rep["ok"] = Json(true);
    return rep;
}

// Any other writer counts, whatever its merge position; else the base song; else missing.
Json plantedAnyWriter(const RoleCommitmentRecord& r) {
    // Any dependency with reason later_writer becomes met by its (later) writer.
    Json rep = checkRoleCommitments(r);
    Json findings = Json::array();
    for (Json& role : rep["roles"].mutArray())
        for (Json& d : role["dependencies"].mutArray()) {
            if (!d["met"].asBool() && d["reason"].asString() == "later_writer") {
                for (const auto& c : r.roles)
                    if (c.role != role["role"].asString() &&
                        (c.writes.empty() ||
                         std::find(c.writes.begin(), c.writes.end(), d["track"].asString()) != c.writes.end())) {
                        d["met"] = Json(true);
                        d["source"] = Json("role");
                        d["satisfied_by"] = Json(c.role);
                        break;
                    }
            }
            if (!d["met"].asBool()) {
                Json f = Json::object();
                f["role"] = role["role"];
                f["track"] = d["track"];
                f["reason"] = d["reason"];
                findings.push(std::move(f));
            }
        }
    rep["ok"] = Json(findings.size() == 0);
    rep["findings"] = std::move(findings);
    return rep;
}

Result<RoleCommitmentRecord> plantedMissingFieldRefused(const Json& j) {
    for (const Json& r : j["roles"].asArray())
        if (!r.contains("depends_on"))
            return Result<RoleCommitmentRecord>::fail("orch.commitments.malformed", "depends_on missing");
    return parseRoleCommitments(j);
}
}  // namespace

MG_TEST_MAIN(role_commitments_check) {
    const ParseFn parse = parseRoleCommitments;
    const CheckFn run = checkRoleCommitments;

    // US1, US2: the product pair matches the oracle.
    const std::string real = judge(parse, run);
    check(real.empty(), "product check matches the oracle: " + real);

    // US2-3: an empty list is declared with no dependencies (not the same as a missing field).
    {
        auto rec = parseRoleCommitments(Json::parse(R"({"schema":"mg.role_commitments/1","roles":[{"role":"a","merge_position":1,"depends_on":[]}]})").value());
        check(rec.ok() && rec.value().roles[0].dependsOn.has_value(), "empty depends_on is declared");
        if (rec.ok()) {
            const Json rep = checkRoleCommitments(rec.value());
            check(rep["roles"].asArray()[0]["declared"].asBool() && rep["ok"].asBool(), "empty depends_on checks ok and declared");
        }
    }

    // FR-005: malformed records are refused with a named error.
    const std::vector<std::pair<const char*, const char*>> bad = {
        {R"([])", "orch.commitments.malformed"},
        {R"({"schema":"mg.other/1","roles":[]})", "orch.commitments.schema"},
        {R"({"schema":"mg.role_commitments/1","roles":{}})", "orch.commitments.malformed"},
        {R"({"schema":"mg.role_commitments/1","roles":[{"merge_position":1}]})", "orch.commitments.malformed"},
        {R"({"schema":"mg.role_commitments/1","roles":[{"role":"a","merge_position":0}]})", "orch.commitments.position"},
        {R"({"schema":"mg.role_commitments/1","roles":[{"role":"a","merge_position":1,"depends_on":[3]}]})",
         "orch.commitments.malformed"},
    };
    for (const auto& [text, code] : bad) {
        auto rec = parseRoleCommitments(Json::parse(text).value());
        check(!rec.ok() && rec.error().code == code, std::string("refused with ") + code + ": " + text);
    }

    // US3: every planted pair fails the same oracle.
    const struct {
        const char* name;
        ParseFn parse;
        CheckFn run;
    } planted[] = {
        {"all_met", parse, plantedAllMet},
        {"any_writer", parse, plantedAnyWriter},
        {"missing_field_refused", plantedMissingFieldRefused, run},
    };
    for (const auto& p : planted) {
        const std::string why = judge(p.parse, p.run);
        check(!why.empty(), std::string("planted ") + p.name + " is rejected");
        if (!why.empty()) std::printf("caught planted: %s (%s)\n", p.name, why.c_str());
    }

    if (g_fail) return 1;
    std::printf("role_commitments_check: OK\n");
    return 0;
}
