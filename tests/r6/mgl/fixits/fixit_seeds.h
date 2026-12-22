#pragma once
// MG-750 seeded set for the fix-it tests (research R4): per covered code at least 20 plans.
//  - structural codes: the MG-735 seed variants 0..24 of the code (diagnostic_census.cpp);
//  - nearest-name codes: deterministic misspellings (drop, swap, double, replace one character) of real names (engines,
//    roles, instruments, scales, declared names, engine parameters, voicings), so each seeded word has a near candidate.
// Deterministic: the same build gives the same list in the same order. Header-only, test code.
#include <algorithm>
#include <cctype>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/diagnostic_registry.h"
#include "midigenesis/mgl/fixits.h"
#include "midigenesis/theory/theory.h"

namespace mg::fixtest {

struct SeededPlan {
    std::string code;    // the covered code the plan is seeded for
    std::string origin;  // "seed #N" or "misspell <name> -> <word>"
    std::string text;    // the plan text (MGL text or MGL JSON)
};

inline std::string lowerCopy(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// Misspelling k of `name` (k cycles through drop, swap, double, replace at position k / 4 within the word).
inline std::string misspell(const std::string& name, int k) {
    if (name.size() < 4) return name + "x";
    const std::size_t n = name.size();
    const std::size_t i = 1 + static_cast<std::size_t>(k / 4) % (n - 2);  // never the first character
    std::string w = name;
    switch (k % 4) {
        case 0: w.erase(i, 1); break;
        case 1: std::swap(w[i], w[i + 1 < n ? i + 1 : i - 1]); break;
        case 2: w.insert(i, 1, w[i]); break;
        default: w[i] = w[i] == 'q' ? 'z' : (std::isupper(static_cast<unsigned char>(w[i])) ? 'Q' : 'q'); break;
    }
    return w;
}

// `count` misspellings spread over `names`, skipping words equal (case-insensitively) to any name.
inline std::vector<std::pair<std::string, std::string>> misspellings(const std::vector<std::string>& names, std::size_t count) {
    std::set<std::string> all;
    for (const auto& n : names) all.insert(lowerCopy(n));
    std::vector<std::pair<std::string, std::string>> out;
    if (names.empty()) return out;  // the code's tally then shows 0 seeded, never a division by zero
    for (int k = 0; out.size() < count && k < 400; ++k) {
        const std::string& name = names[static_cast<std::size_t>(k) % names.size()];
        const std::string w = misspell(name, k / static_cast<int>(names.size()) + k);
        if (all.count(lowerCopy(w)) || w == name) continue;
        out.emplace_back(name, w);
    }
    return out;
}

inline std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    for (std::size_t p = s.find(from); p != std::string::npos; p = s.find(from, p + to.size())) s.replace(p, from.size(), to);
    return s;
}

inline constexpr std::size_t kPerCode = 24;

inline std::vector<SeededPlan> seededPlans() {
    std::vector<SeededPlan> out;
    // structural codes: MG-735 seed variants
    const std::vector<std::string> structural = {"mgl.sem.duplicate_name", "mgl.parse.unclosed_block", "mgl.sem.param_range",
                                                 "mgl.sem.range",          "mgl.arr.channel_conflict", "mgl.parse.missing_header",
                                                 "mgl.parse.duplicate_statement", "mgl.arr.too_many_tracks",
                                                 "mgl.parse.duplicate_item", "mgl.arr.duplicate_override",
                                                 "mgl.motif.duplicate_name", "mgl.harm.duplicate_modulation"};  // MG-1412
    for (const auto& seed : mgl::diagnosticSeeds()) {
        if (std::find(structural.begin(), structural.end(), seed.code) == structural.end()) continue;
        for (int v = 0; v < static_cast<int>(kPerCode); ++v)
            out.push_back({seed.code, "seed #" + std::to_string(v), mgl::seedInstance(seed, v).text});
    }
    const auto add = [&](const std::string& code, const std::vector<std::string>& names, const std::string& templ) {
        for (const auto& [name, w] : misspellings(names, kPerCode))
            out.push_back({code, "misspell " + name + " -> " + w, replaceAll(replaceAll(templ, "{v}", w), "{name}", name)});
    };
    // engines
    std::vector<std::string> engines;
    for (const auto& s : gen::GeneratorRegistry::builtin().list(false))
        if (s.id.size() >= 6) engines.push_back(s.id);
    std::vector<std::string> pick;
    for (std::size_t i = 0; i < engines.size() && pick.size() < 12; i += std::max<std::size_t>(1, engines.size() / 12)) pick.push_back(engines[i]);
    add("mgl.sem.unknown_engine", pick, "MGL 1\nTRACK T { ENGINE {v} }\n");
    // declared names (themes)
    add("mgl.sem.unknown_reference", {"MAIN_HOOK", "CHORUS_RIFF", "SIGNAL", "LANTERN", "HARBOR"},
        "MGL 1\nTHEME {name} { MOTIF D4 E4 }\nTRACK LEAD { THEME {v} }\n");
    // roles
    std::vector<std::string> roles;
    for (int r = 0; r <= static_cast<int>(TrackRole::Other); ++r)
        if (roleName(static_cast<TrackRole>(r)).size() >= 4) roles.push_back(roleName(static_cast<TrackRole>(r)));
    add("mgl.sem.unknown_role", roles, "MGL 1\nTRACK T { ROLE {v} }\n");
    // instruments (each with its own role)
    std::vector<std::string> instr;
    for (const auto& p : theory::instruments())
        if (p.name.size() >= 6 && p.name.find(' ') == std::string::npos && instr.size() < 10) instr.push_back(p.name);
    for (const auto& [name, w] : misspellings(instr, kPerCode)) {
        std::string role = "lead";
        for (const auto& p : theory::instruments())
            if (p.name == name) role = roleName(p.role);
        out.push_back({"mgl.arr.unknown_instrument", "misspell " + name + " -> " + w,
                       "MGL 1\nTRACK B { ROLE " + role + "; INSTRUMENT " + w + " }\n"});
    }
    // scales (modes written upper case after the tonic)
    std::vector<std::string> scales;
    for (const auto& s : theory::builtinScales())
        if (s.name.size() >= 5 && s.name.find(' ') == std::string::npos && s.name.find('-') == std::string::npos && scales.size() < 10)
            scales.push_back(lowerCopy(s.name));
    std::vector<std::string> upperScales;
    for (auto s : scales) {
        for (auto& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        upperScales.push_back(s);
    }
    add("mgl.sem.unknown_scale", upperScales, "MGL 1\nKEY D_{v}\n");
    // engine parameters: the misspelled name keeps the parameter's default value, so only the name is wrong; engines
    // with at least two parameters, at most 4 parameters from each, until 12 names are collected
    std::vector<std::pair<std::string, std::pair<std::string, std::string>>> params;  // name -> (engine, value)
    for (const auto& e : engines) {
        const auto info = gen::GeneratorRegistry::builtin().info(e);
        if (!info.ok() || info->params.size() < 2) continue;
        int taken = 0;
        for (const auto& p : info->params) {
            if (p.name.size() < 4 || taken >= 4 || params.size() >= 12) continue;
            bool dup = false;
            for (const auto& q : params) dup = dup || q.first == p.name;
            if (dup) continue;
            std::ostringstream v;
            v << (p.integer ? static_cast<double>(static_cast<long long>(p.def)) : p.def);
            params.push_back({p.name, {e, v.str()}});
            ++taken;
        }
    }
    std::vector<std::string> paramNames;
    for (const auto& q : params) paramNames.push_back(q.first);
    for (const auto& [name, w] : misspellings(paramNames, kPerCode)) {
        for (const auto& q : params)
            if (q.first == name)
                out.push_back({"mgl.sem.unknown_param", "misspell " + name + " -> " + w,
                               "MGL 1\nTRACK T { ENGINE " + q.second.first + "; PARAM " + w + " = " + q.second.second + " }\n"});
    }
    // voicings
    add("mgl.parse.bad_enum", {"CLOSE", "OPEN", "DROP2", "SPREAD"}, "MGL 1\nHARMONY { C ; VOICING {v} }\n");
    return out;
}

}  // namespace mg::fixtest

#include <map>

#include "midigenesis/mgl/editor.h"

namespace mg::fixtest {

struct CodeTally {
    std::size_t planned = 0, seeded = 0, offered = 0, appliedClean = 0, newErrors = 0;
    std::vector<std::string> problems;  // "origin: what" (first few)
};

inline std::multiset<std::string> errorCodes(const std::vector<mgl::Diagnostic>& ds) {
    std::multiset<std::string> s;
    for (const auto& d : ds)
        if (d.severity == mgl::Severity::Error) s.insert(d.code);
    return s;
}

// Runs every seeded plan: checkPlan, the first diagnostic of the seeded code, its fix, the fix applied alone and the plan
// checked again. appliedClean: the seeded code's count drops and every error code after was an error code before.
inline std::map<std::string, CodeTally> evaluate(const std::vector<SeededPlan>& plans) {
    std::map<std::string, CodeTally> t;
    for (const auto& c : mgl::fixedCodes()) t[c];
    for (const auto& p : plans) {
        auto& row = t[p.code];
        ++row.planned;
        const auto note = [&](const std::string& what) {
            if (row.problems.size() < 6) row.problems.push_back(p.origin + ": " + what);
        };
        const auto before = mgl::checkPlan(p.text);
        const mgl::Diagnostic* d = nullptr;
        for (const auto& x : before.diagnostics)
            if (x.code == p.code) {
                d = &x;
                break;
            }
        if (!d) {
            note("seeded code not reached");
            continue;
        }
        ++row.seeded;
        if (d->fixes.empty()) {
            note("no fix (" + d->message + " | " + d->hint + ")");
            continue;
        }
        ++row.offered;
        std::string fixed;
        const bool json = !p.text.empty() && p.text[0] == '{';
        if (json) {
            auto doc = Json::parse(p.text);
            auto r = doc.ok() ? mgl::applyFixJson(doc.value(), d->fixes.front()) : Result<Json>(doc.error());
            if (!r.ok()) {
                note("apply refused: " + r.error().code);
                continue;
            }
            fixed = r->dump(2);
        } else {
            auto r = mgl::applyFix(p.text, d->fixes.front());
            if (!r.ok()) {
                note("apply refused: " + r.error().code);
                continue;
            }
            fixed = r.value();
        }
        const auto after = mgl::checkPlan(fixed);
        const auto eb = errorCodes(before.diagnostics), ea = errorCodes(after.diagnostics);
        const std::size_t nb = mgl::countCode(before.diagnostics, p.code), na = mgl::countCode(after.diagnostics, p.code);
        bool fresh = false;
        for (const auto& c : ea)
            if (!eb.count(c)) fresh = true;
        if (fresh) {
            ++row.newErrors;
            std::string list;
            for (const auto& c : ea) list += c + " ";
            note("new error after the fix: " + list);
        } else if (na >= nb) {
            note("the diagnostic remains after the fix");
        } else {
            ++row.appliedClean;
        }
    }
    return t;
}

inline Json tallyJson(const std::map<std::string, CodeTally>& t) {
    Json codes = Json::object();
    for (const auto& [code, r] : t) {
        Json j = Json::object();
        j["seeded"] = Json(static_cast<std::uint64_t>(r.seeded));
        j["offered"] = Json(static_cast<std::uint64_t>(r.offered));
        j["applied_clean"] = Json(static_cast<std::uint64_t>(r.appliedClean));
        j["new_errors"] = Json(static_cast<std::uint64_t>(r.newErrors));
        codes[code] = j;
    }
    Json out = Json::object();
    out["schema"] = "mg.mgl.fixits.results/1";
    out["note"] = "MG-750 seeded fix-it coverage (core.r6_mgl_fixits regenerates it with --write)";
    out["codes"] = codes;
    return out;
}

}  // namespace mg::fixtest
