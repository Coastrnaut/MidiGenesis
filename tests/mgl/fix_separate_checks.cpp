// MG-2708: four properties of the offered fixes, each proven by its own test with its own planted fault, so a failure names
// the property that broke.
//   safety     every offered fix changes only what it says: applied alone it removes its problem and brings no new error
//   unchanged  attaching fixes changes no code, message, hint or place of any problem
//   corpus     no plan of the MGL corpus is offered a fix, as text, as JSON and in the older JSON form
//   shrink     a corrected plan that the formatter would damage is shrunk to a smaller one that still shows the damage
//   mg_core_tests fix_separate_checks PART CORPUS_DIR
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

#include "../r6/mgl/fixits/fixit_seeds.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/fixits.h"
#include "midigenesis/mgl/roundtrip_check.h"
#include "midigenesis/theory/theory.h"

using namespace mg;
namespace fs = std::filesystem;

namespace {
using Faults = std::vector<std::string>;

// The first plan of every fixable code, with its fix; the rest of the seeds are covered by core.r6_mgl_fixits.
struct Offered {
    std::string code, plan;
    mgl::Diagnostic problem;
};
std::vector<Offered> offeredFixes() {
    std::vector<Offered> out;
    for (const auto& seed : fixtest::seededPlans()) {
        if (std::any_of(out.begin(), out.end(), [&](const Offered& o) { return o.code == seed.code; })) continue;
        auto problems = mgl::checkPlan(seed.text).diagnostics;
        for (const auto& d : problems)
            if (d.code == seed.code && !d.fixes.empty()) {
                out.push_back({seed.code, seed.text, d});
                break;
            }
    }
    return out;
}

std::string corrected(const Offered& o, const mgl::Fix& fix) {
    const auto first = o.plan.find_first_not_of(" \t\r\n");
    if (first != std::string::npos && o.plan[first] == '{') {
        const auto json = Json::parse(o.plan);
        const auto fixed = json.ok() ? mgl::applyFixJson(json.value(), fix) : Result<Json>(json.error());
        return fixed.ok() ? fixed.value().dump() : std::string();
    }
    const auto fixed = mgl::applyFix(o.plan, fix);
    return fixed.ok() ? fixed.value() : std::string();
}

Faults safety(const std::vector<Offered>& all, const std::function<void(mgl::Fix&, const std::string&)>& change) {
    Faults faults;
    for (const Offered& o : all) {
        mgl::Fix fix = o.problem.fixes.front();
        if (change) change(fix, o.plan);
        const auto before = mgl::checkPlan(o.plan).diagnostics, after = mgl::checkPlan(corrected(o, fix)).diagnostics;
        const auto known = fixtest::errorCodes(before);
        for (const auto& code : fixtest::errorCodes(after))
            if (!known.count(code)) faults.push_back(o.code + ": the fix brings " + code);
        if (mgl::countCode(after, o.code) >= mgl::countCode(before, o.code)) faults.push_back(o.code + ": the fix does not remove it");
    }
    return faults;
}

Faults unchanged(const std::vector<Offered>& all, const std::function<void(std::vector<mgl::Diagnostic>&, const std::string&)>& attach) {
    Faults faults;
    for (const Offered& o : all) {
        auto without = mgl::checkPlan(o.plan).diagnostics;
        for (auto& d : without) d.fixes.clear();
        auto with = without;
        attach(with, o.plan);
        bool same = with.size() == without.size();
        for (std::size_t i = 0; same && i < with.size(); ++i)
            same = with[i].severity == without[i].severity && with[i].code == without[i].code && with[i].message == without[i].message &&
                   with[i].hint == without[i].hint && with[i].path == without[i].path && with[i].location == without[i].location;
        if (!same) faults.push_back(o.code + ": a problem reads differently with its fix");
    }
    return faults;
}

Faults unharmed(const std::string& name, const std::string& plan) {
    auto checked = mgl::checkPlan(plan);
    Faults faults;
    if (!checked.ok()) faults.push_back(name + ": has an error: " + (checked.diagnostics.empty() ? "" : mgl::formatDiagnostic(checked.diagnostics.front())));
    for (const auto& d : checked.diagnostics)
        if (!d.fixes.empty()) faults.push_back(name + ": a fix is offered for " + d.code);
    return faults;
}

struct CorpusPlan {
    std::string name, text;
};
std::vector<CorpusPlan> corpus(const fs::path& dir) {
    std::vector<CorpusPlan> out;
    for (const char* part : {"songs", "exercises"})
        for (const auto& entry : fs::directory_iterator(dir / part)) {
            if (entry.path().extension() != ".mgl") continue;
            std::ifstream in(entry.path(), std::ios::binary);
            std::ostringstream text;
            text << in.rdbuf();
            out.push_back({entry.path().filename().string(), text.str()});
        }
    std::sort(out.begin(), out.end(), [](const CorpusPlan& a, const CorpusPlan& b) { return a.name < b.name; });
    return out;
}

// The round-1 song plan with what it can hold of a document: sections, one chord a bar, tracks with their engine.
Json olderPlan(const Json& doc) {
    Json out = Json::object();
    out["genre"] = "pop";
    out["tempo"] = doc["tempos"].isArray() ? doc["tempos"].asArray().front()["bpm"].asDouble() : 120.0;
    Json key = Json::object();
    key["tonic"] = doc["key"].isObject() ? theory::pitchClassFromName(doc["key"]["tonic"].asString()).value() : 0;
    key["scale"] = doc["key"].isObject() ? doc["key"]["mode"].asString() : std::string("major");
    out["key"] = std::move(key);
    const Json& meters = doc["meters"];
    out["meter"] = Json::array();
    out["meter"].push(meters.isArray() ? meters.asArray().front()["numerator"].asInt() : 4);
    out["meter"].push(meters.isArray() ? meters.asArray().front()["denominator"].asInt() : 4);
    out["sections"] = Json::array();
    for (const Json& s : doc["sections"].asArray()) {
        Json section = Json::object();
        section["label"] = s["name"].asString();
        section["bars"] = s["bars"].asInt();
        if (doc["harmonies"].isArray())
            for (const Json& h : doc["harmonies"].asArray()) {
                if (h["name"].asString() != s["harmony"].asString()) continue;
                std::string words;
                for (const Json& bar : h["bars"].asArray()) words += (words.empty() ? "" : " ") + bar.asArray().front().asString();
                section["harmony"] = words;
            }
        out["sections"].push(std::move(section));
    }
    out["tracks"] = Json::array();
    for (const Json& t : doc["tracks"].asArray()) {
        Json track = Json::object();
        track["role"] = t["role"].isString() ? t["role"].asString() : std::string("lead");
        if (t["engine"].isString()) track["engine"] = t["engine"].asString();
        out["tracks"].push(std::move(track));
    }
    return out;
}

mgl::FormatResult dropsRegister(const mgl::Document& doc) {
    mgl::Document copy = doc;
    for (auto& t : copy.tracks) {
        t.registerLow.reset();
        t.registerHigh.reset();
    }
    return mgl::formatText(copy);
}

int failures = 0;
void none(const Faults& faults, const std::string& what) {
    std::printf("%s %s\n", faults.empty() ? "ok  " : "FAIL", what.c_str());
    for (std::size_t i = 0; i < faults.size() && i < 20; ++i) std::printf("  %s\n", faults[i].c_str());
    failures += faults.empty() ? 0 : 1;
}
void some(const Faults& faults, const std::string& what) {
    std::printf("%s %s\n", faults.empty() ? "FAIL" : "ok  ", what.c_str());
    failures += faults.empty() ? 1 : 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(fix_separate_checks, int argc, char** argv) {
    const std::string part = argc > 1 ? argv[1] : "";
    if (argc < 3 || (part != "safety" && part != "unchanged" && part != "corpus" && part != "shrink")) {
        std::printf("usage: fix_separate_checks safety|unchanged|corpus|shrink CORPUS_DIR\n");
        return 2;
    }
    if (part == "safety" || part == "unchanged") {
        const auto all = offeredFixes();
        none(all.size() == mgl::fixedCodes().size() ? Faults{} : Faults{std::to_string(all.size()) + " codes have an offered fix"},
             "every fixable code has a plan with an offered fix");
        if (part == "safety") {
            none(safety(all, {}), "every offered fix removes its problem and brings no new error");
            some(safety(all, [](mgl::Fix& fix, const std::string&) { fix.edits.front().replacement += " TEMPO 9000"; fix.edits.front().value += "_"; }),
                 "planted: a fix that writes more than it says is reported");
        } else {
            none(unchanged(all, [](auto& ds, const std::string& plan) { mgl::attachFixes(ds, plan); }), "problems read the same with their fixes");
            some(unchanged(all, [](auto& ds, const std::string& plan) {
                     mgl::attachFixes(ds, plan);
                     if (!ds.empty()) ds.front().message += " (fix available)";
                 }),
                 "planted: a changed message is reported");
        }
    } else if (part == "corpus") {
        const auto plans = corpus(argv[2]);
        none(plans.size() >= 20 ? Faults{} : Faults{std::to_string(plans.size()) + " plans"}, "the corpus is there");
        Faults text, json, older;
        const auto add = [](Faults& all, const Faults& more) { all.insert(all.end(), more.begin(), more.end()); };
        for (const CorpusPlan& p : plans) {
            add(text, unharmed(p.name, p.text));
            const auto loaded = mgl::loadPlanSource(p.text);
            if (!loaded.document) continue;  // reported above
            add(json, unharmed(p.name, mgl::toJson(*loaded.document).dump(2)));
            add(older, unharmed(p.name, olderPlan(mgl::toJson(*loaded.document)).dump(2)));
        }
        none(text, "no corpus plan is offered a fix, as text (" + std::to_string(plans.size()) + " plans)");
        none(json, "no corpus plan is offered a fix, as JSON");
        none(older, "no corpus plan is offered a fix, in the older JSON form");
        std::string broken = plans.empty() ? std::string() : plans.front().text;
        const auto engine = broken.find("ENGINE ");
        if (engine != std::string::npos) broken.erase(engine + 9, 1);
        some(unharmed("planted", broken), "planted: a corpus plan with a misspelled engine is reported");
    } else {
        mgl::RoundtripOptions product, planted;
        planted.formatter = dropsRegister;
        Faults damaged;
        std::size_t shrunk = 0;
        for (const Offered& o : offeredFixes()) {
            const std::string plan = corrected(o, o.problem.fixes.front());
            for (int property = 1; property <= 2; ++property)
                if (mgl::checkDocument(plan, product, property).outcome[static_cast<std::size_t>(property) - 1] == "failed")
                    damaged.push_back(o.code + ": the corrected plan changes when it is formatted");
        }
        none(damaged, "the formatter keeps the meaning of every corrected plan");
        // A plan whose fix is offered and whose track has a register, which the planted formatter drops.
        const std::string wrong =
            "MGL 1\nTEMPO 100\nMETER 4/4\nSECTION A 4 BARS\nHARMONY main { C | F | G | C }\n"
            "TRACK BASS { ENGINE bass_octav; ROLE BASS; REGISTER E1..E3 }\nTRACK PAD { ENGINE pad_voice_led; ROLE PAD }\n";
        const auto problems = mgl::checkPlan(wrong).diagnostics;
        const auto fixable = std::find_if(problems.begin(), problems.end(), [](const auto& d) { return !d.fixes.empty(); });
        if (fixable != problems.end()) {
            const std::string plan = corrected({fixable->code, wrong, *fixable}, fixable->fixes.front());
            const auto small = mgl::shrinkCounterexample(plan, 2, "corrected", planted);
            if (small && small->statementsAfter < small->statementsBefore &&
                mgl::checkDocument(small->text, planted, 2).outcome[1] == "failed" && mgl::checkDocument(small->text, product, 2).outcome[1] == "held")
                ++shrunk;
        }
        some(Faults(shrunk, "found"), "planted: a formatter that drops REGISTER is found and the plan is shrunk");
    }
    std::printf("fix_separate_checks %s: %s\n", part.c_str(), failures ? "FAILED" : "OK");
    return failures ? 1 : 0;
}
