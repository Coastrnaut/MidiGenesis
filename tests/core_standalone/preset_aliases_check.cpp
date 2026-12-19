// MG-634 Qt-free check: prompt words map to presets through a deterministic alias table with an announced fallback,
// and every catalogued preset has analysis weights with a recorded basis (research EP-13). Written before the
// implementation (test-first).
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/analysis/analysis.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/generators/preset_alias.h"
#include "midigenesis/orchestration/lead_composer.h"
#include "midigenesis/shell/simple.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
using namespace mg;

void expectPreset(const std::string& prompt, const std::string& preset) {
    auto r = gen::resolvePromptPreset(prompt);
    check(!r.fallback && r.preset == preset, "'" + prompt + "' -> " + preset + " (got " + r.preset + (r.fallback ? ", fallback" : "") + ")");
    check(!r.matchedPhrase.empty() && r.announcement.find(r.preset) != std::string::npos, "'" + prompt + "' announcement names the preset");
}

void expectFallback(const std::string& prompt) {
    auto r = gen::resolvePromptPreset(prompt);
    check(r.fallback, "'" + prompt + "' falls back (got " + r.preset + " via '" + r.matchedPhrase + "')");
    check(r.preset == gen::kPromptFallbackPreset, "'" + prompt + "' fallback preset is the documented default");
    check(r.matchedPhrase.empty() && r.alsoMatched.empty(), "'" + prompt + "' fallback has no matched phrase");
    check(r.announcement.find("no genre word") != std::string::npos && r.announcement.find(gen::kPromptFallbackPreset) != std::string::npos,
          "'" + prompt + "' fallback is announced and names the preset: " + r.announcement);
}
}  // namespace

MG_TEST_MAIN(preset_aliases_check) {
    // ---- acceptance (SC-001): three words, three different presets ----
    expectPreset("lofi", "lofi_hiphop");
    expectPreset("boom bap", "boom_bap");
    expectPreset("pop", "pop");
    expectPreset("lofi hip hop", "lofi_hiphop");
    expectPreset("boom bap beat", "boom_bap");
    expectPreset("upbeat pop song with a catchy chorus", "pop");
    {
        std::set<std::string> s{gen::resolvePromptPreset("lofi").preset, gen::resolvePromptPreset("boom bap").preset,
                                gen::resolvePromptPreset("pop").preset};
        check(s.size() == 3, "lofi, boom bap and pop select three different presets");
    }

    // ---- FR-004 / SC-002: announced fallback ----
    for (const char* p : {"a song about the sea", "", "   ", "!!!", "reggaeton anthem", "popular music", "rocket launch", "trapped in a lift", "popcorn"})
        expectFallback(p);

    // ---- FR-002: normalisation ----
    for (const char* p : {"Lo-Fi", "LOFI", "lo fi", "lofi   hip-hop", "Lo-fi Hip-Hop study beats"}) expectPreset(p, "lofi_hiphop");
    expectPreset("R&B slow jam", "rnb");
    expectPreset("rnb", "rnb");
    expectPreset("drum & bass", "drum_and_bass");
    expectPreset("Boom-Bap", "boom_bap");
    expectPreset("TRAP banger", "trap");
    check(gen::normalizePromptWords("  Lo-Fi,  R&B!! ") == "lo fi rnb", "normalisation: '" + gen::normalizePromptWords("  Lo-Fi,  R&B!! ") + "'");

    // ---- FR-003: precedence and also-matched ----
    {
        auto r = gen::resolvePromptPreset("jazz and rock fusion");
        check(r.preset == "jazz" && !r.fallback, "mixed: earliest phrase (jazz) wins");
        check(r.alsoMatched == std::vector<std::string>{"rock"}, "mixed: rock reported as also matched");
        check(r.announcement.find("also matched") != std::string::npos, "mixed: announcement lists also matched");
    }
    expectPreset("progressive rock epic", "progressive_rock");
    expectPreset("prog rock", "progressive_rock");
    expectPreset("rock anthem", "rock");
    expectPreset("deep house groove", "deep_house");
    expectPreset("progressive trance", "progressive_trance");
    expectPreset("calm ambient piece at 70 bpm in C major", "ambient");
    expectPreset("trip hop", "trip_hop");
    expectPreset("hip hop", "boom_bap");
    {
        auto r = gen::resolvePromptPreset("deep house groove");
        check(r.alsoMatched.empty(), "phrase inside the winning span (house in deep house) is not also matched");
    }

    // ---- table invariants ----
    const auto& table = gen::presetAliases();
    std::set<std::string> phrases;
    std::set<std::string> catalogue;
    for (const auto& g : gen::genreProfiles()) catalogue.insert(g.preset.id);
    check(catalogue.size() == 59, "catalogue has 59 presets (MG-3743 adds industrial_metal and metal) (got " + std::to_string(catalogue.size()) + ")");
    for (std::size_t i = 0; i < table.size(); ++i) {
        const auto& a = table[i];
        check(!a.phrase.empty(), "alias phrase non-empty");
        check(gen::normalizePromptWords(a.phrase) == a.phrase, "alias '" + a.phrase + "' is normalised");
        check(phrases.insert(a.phrase).second, "alias '" + a.phrase + "' is unique");
        check(catalogue.count(a.preset) == 1, "alias '" + a.phrase + "' names a catalogued preset (" + a.preset + ")");
        check(a.origin == "id" || a.origin == "name" || a.origin == "synonym", "alias '" + a.phrase + "' origin");
        if (i) check(table[i - 1].phrase < a.phrase, "table sorted by phrase");
    }

    // ---- SC-004: every preset reachable by its own id and name ----
    for (const auto& g : gen::genreProfiles()) {
        std::string idWords = g.preset.id;
        std::replace(idWords.begin(), idWords.end(), '_', ' ');
        auto byId = gen::resolvePromptPreset(idWords);
        check(!byId.fallback && byId.preset == g.preset.id, g.preset.id + ": reachable by id (got " + byId.preset + ")");
        auto byName = gen::resolvePromptPreset(g.preset.name);
        check(!byName.fallback && byName.preset == g.preset.id, g.preset.id + ": reachable by name '" + g.preset.name + "' (got " + byName.preset + ")");
    }

    // ---- integration: compilePrompt carries the resolution, genre unset on fallback ----
    {
        auto c = ai::compilePrompt("lofi hip hop at 80 bpm");
        check(c.genre && *c.genre == "lofi_hiphop", "compilePrompt: genre lofi_hiphop");
        check(c.presetResolution.preset == "lofi_hiphop" && !c.presetResolution.fallback, "compilePrompt: resolution carried");
        auto f = ai::compilePrompt("a song about the sea");
        check(!f.genre, "compilePrompt: genre unset on fallback");
        check(f.presetResolution.fallback && !f.presetResolution.announcement.empty(), "compilePrompt: fallback announcement carried");
        ai::FallbackReport rep;
        auto plan = ai::planWithFallback(nullptr, "a song about the sea", 1, 1, &rep);
        check(plan.ok() && plan.value().genre == gen::kPromptFallbackPreset, "planner uses the fallback preset");
        check(rep.presetNote.find("no genre word") != std::string::npos, "planner report announces the fallback");
        ai::FallbackReport rep2;
        auto plan2 = ai::planWithFallback(nullptr, "boom bap beat", 1, 1, &rep2);
        check(plan2.ok() && plan2.value().genre == "boom_bap", "planner follows boom bap");
        check(rep2.presetNote.find("boom_bap") != std::string::npos, "planner report names the matched preset");
    }

    // ---- FR-005: the studio simple flow and the lead composer follow the resolution ----
    {
        gen::PresetResolution res;
        shell::SimpleSettings none;
        auto req = shell::simpleRequest("lofi hip hop for studying", none, &res);
        check(req.ok() && req.value().preset == "lofi_hiphop" && res.preset == "lofi_hiphop" && !res.fallback, "simple flow: lofi -> lofi_hiphop");
        auto sea = shell::simpleRequest("a song about the sea", none, &res);
        check(sea.ok() && res.fallback && res.announcement.find("no genre word") != std::string::npos, "simple flow: fallback announced");
        shell::SimpleSettings jazz;
        jazz.genre = "jazz";
        auto chosen = shell::simpleRequest("lofi hip hop", jazz, &res);
        check(chosen.ok() && chosen.value().preset == "jazz" && res.preset == "jazz" && !res.fallback, "simple flow: a chosen style wins, no fallback notice");
        orch::CompositionBrief b;
        b.text = "boom bap beat";
        auto lead = orch::planComposition(b);
        check(lead.ok() && lead.plan && lead.plan->genre == "boom_bap", "lead composer: brief text 'boom bap beat' plans boom_bap");
    }

    // ---- NFR-001 / NFR-002: deterministic and fast ----
    {
        std::string big;
        while (big.size() < 4000) big += "a long description of waves and wind with no style word ";
        big.resize(4000);
        auto t0 = std::chrono::steady_clock::now();
        auto a = gen::resolvePromptPreset(big);
        auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        auto b = gen::resolvePromptPreset(big);
        check(a.preset == b.preset && a.announcement == b.announcement && a.fallback == b.fallback, "deterministic");
        check(ms < 50.0, "4000-char prompt resolves under 50 ms (took " + std::to_string(ms) + " ms)");
        std::printf("resolve 4000 chars: %.3f ms\n", ms);
    }

    // ---- FR-007 / FR-008 / SC-003: weights for every preset ----
    std::set<std::string> metricIds;
    for (const auto& m : analysis::metricCatalog()) metricIds.insert(m.id);
    std::set<std::string> authored;
    for (const auto& p : analysis::genreWeightProfiles()) {
        authored.insert(p.name);
        check(p.basis == "authored", p.name + ": authored profile basis");
    }
    check(authored.size() == 15, "15 authored profiles unchanged (got " + std::to_string(authored.size()) + ")");
    const auto& all = analysis::presetWeightProfiles();
    check(all.size() == gen::genreProfiles().size(), "one weight profile per preset");
    std::size_t nAuthored = 0, nDerived = 0, nNeutral = 0;
    for (std::size_t i = 0; i < all.size() && i < gen::genreProfiles().size(); ++i) {
        const auto& p = all[i];
        const auto& id = gen::genreProfiles()[i].preset.id;
        check(p.name == id, "weight profile order follows the catalogue (" + p.name + " vs " + id + ")");
        double sum = 0;
        for (const auto& [k, w] : p.weights) {
            check(w >= 0, id + ": weight non-negative");
            check(metricIds.count(k) == 1, id + ": weight metric " + k + " catalogued");
            sum += w;
        }
        check(std::abs(sum - 1.0) < 1e-9, id + ": weights sum to 1");
        if (p.basis == "authored") { ++nAuthored; check(authored.count(id) == 1, id + ": authored basis only for authored profiles"); }
        else if (p.basis.rfind("derived:", 0) == 0) { ++nDerived; check(authored.count(p.basis.substr(8)) == 1, id + ": derived from an authored profile"); }
        else if (p.basis == "neutral") ++nNeutral;
        else check(false, id + ": unknown basis " + p.basis);
        auto w = analysis::weightProfileFor(id);
        check(w.ok() && w.value().basis == p.basis, id + ": weightProfileFor resolves the preset");
    }
    std::printf("weights: %zu presets, %zu authored, %zu derived, %zu neutral\n", all.size(), nAuthored, nDerived, nNeutral);
    check(nAuthored + nDerived + nNeutral == 59, "59 of 59 presets weighted");
    {
        auto bad = analysis::weightProfileFor("no_such_profile");
        check(!bad.ok() && bad.error().code == "score.unknown_profile", "unknown profile still fails with score.unknown_profile");
    }

    std::printf("aliases: %zu phrases\n", table.size());
    if (failures) {
        std::printf("preset_aliases_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("preset_aliases_check: OK\n");
    return 0;
}
