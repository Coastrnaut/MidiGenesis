// MG-3679 Qt-free check: the arm evidence envelope. A valid draft completes and passes; every planted fault of SC-003
// (edited byte, override key, unknown field, unknown-cell outcome, double outcome, alias to a cell not delivered, mixed
// treatment, mixed label, control disagreement, missing controls) is refused or flagged with its code; controls are
// never attempts; the study check needs both hashes and a known dialect. Planted data only.
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/ai/arm_envelope.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

using namespace mg;
namespace env = mg::envelope;

const std::string kA(64, 'a'), kB(64, 'b'), kC(64, 'c'), kP(64, 'd'), kL(64, 'e');

Json outcome(const std::string& cell, const std::string& state, const std::string& code = "", const std::string& alias = "",
             const std::string& reason = "") {
    JsonArray out;
    if (state == "delivered") out.push_back(Json(kA));
    return Json(JsonObject{{"cell", Json(cell)}, {"state", Json(state)}, {"code", Json(code)}, {"reason", Json(reason)},
                           {"attempt", Json(std::int64_t{1})}, {"output_sha256", Json(out)}, {"alias_of", Json(alias)}});
}

Json draft(const std::string& treatment = "gen", const std::string& purpose = "dev") {
    Json label = Json::object();
    for (const auto& f : env::labelFields()) label[f] = Json(f == "dialect" ? "funk" : f == "brief_pool_sha256" ? kB : "x");
    JsonArray cells, outcomes;
    for (int i = 1; i <= 4; ++i) {
        cells.push_back(Json(JsonObject{{"cell", Json(std::to_string(i))}, {"title", Json("t" + std::to_string(i))},
                                        {"parent_sha256", Json(treatment == "gen" ? "" : kP)}}));
    }
    outcomes.push_back(outcome("1", "delivered"));
    outcomes.push_back(outcome("2", "refused", "factory.spend_refusal"));
    outcomes.push_back(outcome("3", "alias", "", "1"));
    outcomes.push_back(outcome("4", "omitted", "", "", "brief out of range"));
    Json build(JsonObject{{"id", Json("midigenesis 0.1@abc")}, {"program_sha256", Json(kC)}});
    return Json(JsonObject{{"driver", Json("factory")}, {"treatment", Json(treatment)}, {"purpose", Json(purpose)},
                           {"label", label}, {"cells", Json(cells)}, {"outcomes", Json(outcomes)},
                           {"builds", Json(JsonObject{{"made", build}, {"scored", build}})},
                           {"verdict", Json(JsonObject{{"value", Json("completion below target")}, {"reasons", Json::array()}})}});
}

// Unchanged controls name the bytes they reproduce (amendment 001); `input` "-" leaves input_sha256 out.
Json control(const std::string& kind, int repeat, const std::string& out, const std::string& input = "") {
    Json c(JsonObject{{"kind", Json(kind)}, {"fixture", Json(kP)}, {"build", Json("midigenesis 0.1@abc")},
                      {"repeat", Json(std::int64_t{repeat})}, {"output_sha256", Json(out)}});
    if (kind == "unchanged" && input != "-") c["input_sha256"] = Json(input.empty() ? out : input);
    return c;
}

Json guard(const std::string& cell, const std::string& scope, const std::string& applicability, const std::string& result,
           const std::string& reason = "") {
    return Json(JsonObject{{"name", Json("parent_distance")}, {"cell", Json(cell)}, {"scope", Json(scope)},
                           {"applicability", Json(applicability)}, {"reason", Json(reason)}, {"result", Json(result)}});
}

std::string firstCode(const std::vector<env::Problem>& p) { return p.empty() ? std::string() : p.front().code; }
bool hasCode(const std::vector<env::Problem>& p, const std::string& code) {
    for (const auto& x : p)
        if (x.code == code) return true;
    return false;
}
bool hasReason(const Json& e, const std::string& r) {
    for (const auto& x : e["verdict"]["reasons"].asArray())
        if (x.asString() == r) return true;
    return false;
}

}  // namespace

MG_TEST_MAIN(arm_envelope_check) {
    // --- a valid draft completes and passes; generation needs no controls
    auto done = env::completeDraft(draft(), 1000);
    check(done.ok(), "a valid draft completes: " + (done.ok() ? std::string() : done.error().message));
    if (!done.ok()) return 1;
    const Json e = done.value();
    check(env::checkEnvelope(e).empty(), "the completed envelope passes");
    check(e["state"].asString() == "complete" && !e["study_eligible"].asBool() && env::flags(e).empty(),
          "complete, not study eligible (dev), no flags");
    check(e["label"].size() == 9, "nine label fields");

    // --- pending -> open
    {
        Json d = draft();
        d["outcomes"].mutArray()[1] = outcome("2", "pending");
        auto o = env::completeDraft(d, 1000);
        check(o.ok() && o.value()["state"].asString() == "open", "a pending cell leaves the envelope open");
    }

    // --- hand edits and overrides
    {
        Json edited = e;
        edited["verdict"]["value"] = Json("all good");
        check(firstCode(env::checkEnvelope(edited)) == "envelope.edited", "an edited value is refused (envelope.edited)");
        Json ov = e;
        ov["parameters"]["override"] = Json(true);
        check(hasCode(env::checkEnvelope(ov), "envelope.override"), "an override key in parameters is refused");
        Json unknown = e;
        unknown["note"] = Json("free text");
        check(hasCode(env::checkEnvelope(unknown), "envelope.override"), "an unknown field is refused (no free text, C2)");
        Json d = draft();
        d["envelope_sha256"] = Json(kA);
        check(!env::completeDraft(d, 1).ok() && env::completeDraft(d, 1).error().code == "envelope.override",
              "a draft that sets a writer field is refused");
        Json lab = draft();
        lab["label"].mutObject().erase("judge_version");
        check(!env::completeDraft(lab, 1).ok() && env::completeDraft(lab, 1).error().code == "envelope.schema",
              "a missing label field is refused");
    }

    // --- reconciliation
    {
        Json d = draft();
        d["outcomes"].push(outcome("9", "delivered"));
        check(!env::completeDraft(d, 1).ok() && env::completeDraft(d, 1).error().code == "envelope.reconcile", "an outcome for an unknown cell");
        Json twice = draft();
        twice["outcomes"].push(outcome("1", "failed", "x"));
        check(!env::completeDraft(twice, 1).ok() && env::completeDraft(twice, 1).error().code == "envelope.reconcile", "two outcomes for one cell");
        Json alias = draft();
        alias["outcomes"].mutArray()[2] = outcome("3", "alias", "", "2");
        check(!env::completeDraft(alias, 1).ok() && env::completeDraft(alias, 1).error().code == "envelope.reconcile",
              "an alias of a cell that was not delivered");
        Json missing = draft();
        missing["outcomes"].mutArray().pop_back();
        check(!env::completeDraft(missing, 1).ok() && env::completeDraft(missing, 1).error().code == "envelope.reconcile", "a cell without an outcome");
        Json nocode = draft();
        nocode["outcomes"].mutArray()[1] = outcome("2", "refused");
        check(!env::completeDraft(nocode, 1).ok(), "a refusal without a code");
    }

    // --- controls: 3 + 3 agree, disagree, incomplete; never attempts
    {
        Json d = draft("morph");
        JsonArray cs;
        for (int i = 1; i <= 3; ++i) {
            cs.push_back(control("unchanged", i, kP));
            cs.push_back(control("same_seed", i, kA));
        }
        d["controls"] = Json(cs);
        auto ok = env::completeDraft(d, 1);
        check(ok.ok() && env::flags(ok.value()).empty() && ok.value()["controls"].size() == 6, "3 + 3 agreeing controls: no flag");
        check(ok.ok() && ok.value()["outcomes"].asArray()[0]["attempt"].asInt() == 1, "controls leave the cells' attempts unchanged");
        Json dis = d;
        dis["controls"].mutArray()[5] = control("same_seed", 3, kB);
        auto f = env::completeDraft(dis, 1);
        check(f.ok() && hasReason(f.value(), "controls.disagreement"), "a differing same-seed repeat is flagged");
        Json few = draft("morph");
        few["controls"] = Json(JsonArray{control("unchanged", 1, kP), control("unchanged", 2, kP)});
        auto g = env::completeDraft(few, 1);
        check(g.ok() && hasReason(g.value(), "controls.incomplete"), "2 unchanged and no same-seed: incomplete");
        Json stripped = f.value();
        stripped["verdict"]["reasons"] = Json::array();
        stripped["envelope_sha256"] = Json(env::envelopeHash(stripped));
        check(hasCode(env::checkEnvelope(stripped), "envelope.edited"), "a disagreement removed from the reasons (hash recomputed) is still caught");
        Json gen = draft("gen");
        gen["controls"] = Json(JsonArray{control("repeat", 1, kA), control("repeat", 2, kB)});
        auto r = env::completeDraft(gen, 1);
        check(r.ok() && env::flags(r.value()).empty(), "generation repeats are descriptive: never flagged");
    }

    // --- amendment 001: guard applicability, success flag, repeated changed-output checks
    {
        Json d = draft("gen");
        d["guards"] = Json(JsonArray{guard("1", "root_relative", "inapplicable", "", "a factory root cannot pass against itself"),
                                     guard("1", "absolute", "applied", "pass")});
        auto ok = env::completeDraft(d, 1);
        check(ok.ok(), "an inapplicable root-relative guard on a root and an applied absolute guard pass");
        Json self = d;
        self["guards"] = Json(JsonArray{guard("1", "root_relative", "applied", "pass")});
        auto sr = env::completeDraft(self, 1);
        check(!sr.ok() && sr.error().code == "envelope.guard_self_root", "an applied root-relative guard on a factory root is refused");
        Json unk = d;
        unk["guards"] = Json(JsonArray{guard("1", "absolute", "skipped", "")});
        auto u = env::completeDraft(unk, 1);
        check(!u.ok() && u.error().code == "envelope.guard_applicability", "an unknown applicability is refused");
        Json noreason = d;
        noreason["guards"] = Json(JsonArray{guard("1", "root_relative", "inapplicable", "")});
        auto nr = env::completeDraft(noreason, 1);
        check(!nr.ok() && nr.error().code == "envelope.guard_applicability", "an inapplicable guard without a reason is refused");
        Json other = d;
        other["guards"] = Json(JsonArray{guard("9", "absolute", "applied", "pass")});
        check(!env::completeDraft(other, 1).ok(), "a guard on a cell that is not intended is refused");

        // Success flag.
        Json s = d;
        s["verdict"]["success"] = Json(true);
        check(env::completeDraft(s, 1).ok(), "success with complete evidence passes");
        Json pend = s;
        pend["outcomes"].mutArray()[3] = outcome("4", "pending");
        auto p = env::completeDraft(pend, 1);
        check(!p.ok() && p.error().code == "envelope.success_unsupported", "success over a pending outcome is refused");
        Json pg = s;
        pg["guards"] = Json(JsonArray{guard("1", "absolute", "applied", "pending")});
        auto g = env::completeDraft(pg, 1);
        check(!g.ok() && g.error().code == "envelope.success_unsupported", "success over a pending guard is refused");
        Json held = s;
        held["outcomes"].mutArray()[0]["attempt"] = Json(std::int64_t{2});
        held["outcomes"].mutArray()[0]["first_attempt"] = Json("held");
        auto h = env::completeDraft(held, 1);
        check(!h.ok() && h.error().code == "envelope.success_unsupported", "success over a held first attempt is refused");
        Json unknown = s;
        unknown["outcomes"].mutArray()[0]["attempt"] = Json(std::int64_t{2});
        auto k = env::completeDraft(unknown, 1);
        check(!k.ok() && k.error().code == "envelope.success_unsupported", "success when the first attempt is not named is refused");
        Json repaired = unknown;
        repaired["outcomes"].mutArray()[0]["first_attempt"] = Json("failed");
        check(env::completeDraft(repaired, 1).ok(), "success with a named, unheld first attempt passes");
        Json badfirst = repaired;
        badfirst["outcomes"].mutArray()[0]["first_attempt"] = Json("maybe");
        check(!env::completeDraft(badfirst, 1).ok(), "an unknown first_attempt state is refused");
        Json ms = draft("morph");
        ms["verdict"]["success"] = Json(true);
        auto m = env::completeDraft(ms, 1);
        check(!m.ok() && m.error().code == "envelope.success_unsupported", "success with missing controls is refused");

        // Changed-output checks for unchanged controls.
        auto withControls = [&](int changedAt, bool unchecked, int repeats) {
            Json x = draft("morph");
            JsonArray cs;
            for (int i = 1; i <= 3; ++i) {
                const int r = repeats == 1 ? 1 : i;
                cs.push_back(control("unchanged", r, i == changedAt ? kB : kP, unchecked ? "-" : kP));
                cs.push_back(control("same_seed", i, kA));
            }
            x["controls"] = Json(cs);
            return env::completeDraft(x, 1);
        };
        auto clean = withControls(0, false, 3);
        check(clean.ok() && env::flags(clean.value()).empty(), "3 repeated unchanged controls that reproduce their input: no flag");
        auto changed = withControls(2, false, 3);
        check(changed.ok() && hasReason(changed.value(), "controls.changed_output"), "an unchanged control whose output changed is flagged");
        auto unchecked = withControls(0, true, 3);
        check(unchecked.ok() && hasReason(unchecked.value(), "controls.unchecked"), "an unchanged control without input_sha256 is flagged");
        auto once = withControls(0, false, 1);
        check(once.ok() && hasReason(once.value(), "controls.unrepeated"), "unchanged controls of one repeat are flagged");
        Json cs = draft("morph");
        cs["controls"] = clean.value()["controls"];
        cs["verdict"]["success"] = Json(true);
        check(env::completeDraft(cs, 1).ok(), "success with repeated, reproduced controls passes");
        Json cc = draft("morph");
        cc["controls"] = changed.value()["controls"];
        cc["verdict"]["success"] = Json(true);
        auto ccr = env::completeDraft(cc, 1);
        check(!ccr.ok() && ccr.error().code == "envelope.success_unsupported", "success over a changed unchanged control is refused");
    }

    // --- study
    {
        auto plain = env::completeDraft(draft("gen", "study"), 1);
        check(plain.ok() && !plain.value()["study_eligible"].asBool() && hasCode(env::checkStudy(plain.value()), "study.unpinned"),
              "a study without hashes is refused by the study check");
        Json d = draft("gen", "study");
        d["study"] = Json(JsonObject{{"protocol_sha256", Json(kP)}, {"pin_lock_sha256", Json(kL)}});
        auto pinned = env::completeDraft(d, 1);
        check(pinned.ok() && pinned.value()["study_eligible"].asBool() && env::checkStudy(pinned.value()).empty(), "a pinned study passes");
        Json unk = d;
        unk["label"]["dialect"] = Json("unknown");
        auto u = env::completeDraft(unk, 1);
        check(u.ok() && hasCode(env::checkStudy(u.value()), "study.label"), "a study with an unknown dialect is refused");
        check(hasCode(env::checkStudy(e), "study.purpose"), "a dev envelope is not a study");
        Json m = draft("morph", "study");
        m["study"] = d["study"];
        auto mm = env::completeDraft(m, 1);
        check(mm.ok() && hasCode(env::checkStudy(mm.value()), "study.controls"), "a deterministic study without controls is refused");
    }

    // --- pooling
    {
        auto morph = env::completeDraft(draft("morph"), 1);
        check(!env::pool({e, morph.value()}).ok() && env::pool({e, morph.value()}).error().code == "envelope.treatment_mixed", "gen + morph never pool");
        Json other = draft();
        other["label"]["model"] = Json("other");
        auto o = env::completeDraft(other, 1);
        check(!env::pool({e, o.value()}).ok() && env::pool({e, o.value()}).error().code == "envelope.label_mixed", "two labels never pool");
        auto same = env::pool({e, e});
        check(same.ok() && same.value()["cells"].asInt() == 8 && same.value()["delivered"].asInt() == 2, "same label and treatment pool");
    }

    // --- write and read back
    {
        const auto dir = std::filesystem::temp_directory_path() /
                         ("mg_envelope_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        std::filesystem::create_directories(dir);
        check(env::writeEnvelope(dir, e).ok(), "write");
        auto back = env::readEnvelope(dir / env::kFileName);
        check(back.ok() && back.value() == e && env::checkEnvelope(back.value()).empty(), "read back the same envelope");
        std::error_code ec;
        std::filesystem::remove_all(dir, ec);
    }

    if (failures == 0) std::printf("arm_envelope_check: OK\n");
    return failures == 0 ? 0 : 1;
}
