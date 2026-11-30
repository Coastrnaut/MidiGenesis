// Role contract (MG-203). See include/midigenesis/orchestration/role.h.
#include "midigenesis/orchestration/role.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <regex>
#include <utility>

namespace mg::orch {

namespace {

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

}  // namespace

const std::vector<RoleProfile>& builtinRoleProfiles() {
    static const std::vector<RoleProfile> profiles = {
        {"lead_composer", "Lead composer",
         {"plan genre, mood, tempo, key and meter from the brief", "plan a long-form section structure and energy curve",
          "assign narrative roles and section harmony with cadence goals", "record explicit and default intent constraints"},
         {"plan_revision proposal", "intent constraints", "narrative"}, true, true},
        {"music_theorist", "Music theorist",
         {"review harmonic grammar against the key and the plan", "check tonal targets and cadence goals",
          "explain intentional exceptions", "propose lock-respecting chord revisions"},
         {"bar- and chord-linked review", "transaction proposal"}, true, true},
        {"melody_specialist", "Melody specialist",
         {"generate hooks and phrase arcs", "derive contrasting themes", "propose exact-note theme candidates",
          "revise themes under locks while preserving the motif"},
         {"theme candidates", "transaction proposal"}, true, true},
        {"harmony_specialist", "Harmony specialist",
         {"plan progressions from catalog harmonic maps", "set harmonic rhythm (one or two chords per bar)",
          "check voicings of harmony tracks at every chord", "plan modulations and voicing styles", "keep every locked bar exactly"},
         {"bar- and track-linked harmony review", "progression candidates", "transaction proposal", "plan_revision proposal"}, true, true},
        {"rhythm_specialist", "Rhythm specialist",
         {"weigh every bar on its own meter's grid", "profile density, syncopation and accents per track and bar",
          "relate tracks rhythmically (coincidence, unison, interlock)", "propose distinct candidate rhythms per section"},
         {"bar- and track-linked rhythm review", "candidate rhythms", "transaction proposal"}, true, true},
        {"bass_specialist", "Bass specialist",
         {"keep the bass inside its register", "sound chord tones at chord changes", "align bass onsets with the kick and avoid flams",
          "avoid low-register collisions with other tracks", "keep locked bass patterns"},
         {"bar- and track-linked bass review", "bass line candidates", "transaction proposal"}, true, true},
        {"percussion_specialist", "Percussion specialist",
         {"keep drum parts playable: GM channel 10, GM keys, grid timing, two hands and two feet", "create genre-sensitive grooves from the genre profiles",
          "control density in hits per bar", "place fills at section ends"},
         {"bar- and track-linked playability review", "groove candidates", "transaction proposal"}, true, true},
        {"counterpoint_specialist", "Counterpoint specialist",
         {"review voice pairs for crossings, parallel perfects and spacing", "control dissonance on strong and weak beats",
          "apply a named, configurable counterpoint style", "compose independent two-voice passages from catalog strategies"},
         {"bar- and voice-linked counterpoint review", "two-voice candidates", "transaction proposal"}, true, true},
        {"orchestrator", "Orchestrator",
         {"keep every part inside its instrument's range, polyphony and articulations", "balance foreground, harmony, bass and rhythm layers",
          "avoid register masking of the foreground and report doublings", "recolour and re-texture parts within instrument constraints"},
         {"bar-, section- and track-linked orchestration review", "orchestration candidates", "transaction proposal"}, true, true},
        {"expression_specialist", "Expression specialist",
         {"profile dynamics, timing and articulation per track and section", "detect arbitrary velocity and timing jitter",
          "shape phrases with deterministic, bounded curves", "keep pitches, note order and locked bars exactly"},
         {"bar- and track-linked expression review", "shape candidates", "plan_revision proposal"}, true, true},
        {"transition_specialist", "Transition specialist",
         {"analyse every section boundary (energy, pickups, fills, pauses, harmonic connection)", "report abrupt changes, hanging notes and out-of-range events",
          "bridge boundaries with catalog transition devices in the window only", "keep the planned engine and every other note unchanged"},
         {"boundary-linked transition review", "window bridge candidates", "transaction proposal"}, true, true},
        {"form_specialist", "Form specialist",
         {"classify sections as theme, return, development, contrast or empty by measured similarity", "check recurrence constraints and the climax",
          "plan theme returns, contrasting sections, developments and the climax", "change only the allowed region and keep every locked note"},
         {"section-linked form review", "form candidates", "transaction proposal", "plan_revision proposal"}, true, true},
        {"genre_specialist", "Genre specialist",
         {"select a catalog genre profile (no artist or work imitation)", "state explicit style targets and check each one",
          "record transparent exceptions with target, reason, owner and origin", "adapt tempo and track strategies under locks"},
         {"target-linked genre review", "profile ranking", "transaction proposal", "plan_revision proposal"}, true, true},
        {"independent_critic", "Independent critic",
         {"measure the actual score with registered symbolic metrics only", "localize deviating bars, tracks and phrases with evidence",
          "report unknown metrics and never claim to have heard audio", "read only the score and intent constraints, not other roles' rationales"},
         {"bar- and track-linked structured critique", "MG-281 critique"}, false, true},
        {"revision_specialist", "Revision specialist",
         {"turn critic findings into minimal one-track, one-window patches", "keep a patch only when its finding improves and nothing else changes",
          "reject patches that regress guarded objectives beyond the tolerance", "never touch locked or user-protected material; compare variants by Pareto fronts"},
         {"revision candidates", "transaction proposal"}, true, false},
    };
    return profiles;
}

const RoleProfile* findRoleProfile(std::string_view id) {
    for (const auto& p : builtinRoleProfiles())
        if (p.id == id) return &p;
    return nullptr;
}

std::string provenanceSourceName(ProvenanceSource s) {
    switch (s) {
        case ProvenanceSource::Offline: return "offline";
        case ProvenanceSource::Mock: return "mock";
        case ProvenanceSource::Model: return "model";
    }
    return "offline";
}

std::string Provenance::label() const {
    std::string s;
    switch (source) {
        case ProvenanceSource::Offline: s = "offline algorithmic (no model)"; break;
        case ProvenanceSource::Mock: s = "mock provider '" + provider + "' (protocol test, not a real model)"; break;
        case ProvenanceSource::Model: s = "model '" + (model.empty() ? std::string("default") : model) + "' via provider '" + provider + "'"; break;
    }
    if (!fallbackReason.empty()) s += "; fallback: " + fallbackReason;
    return s;
}

Json provenanceToJson(const Provenance& p) {
    Json j = Json::object();
    j["role"] = p.role;
    j["source"] = provenanceSourceName(p.source);
    j["label"] = p.label();
    j["provider"] = p.provider;
    j["model"] = p.model;
    j["calls"] = p.calls;
    j["is_real_model"] = p.source == ProvenanceSource::Model;
    j["fallback_reason"] = p.fallbackReason;
    Json u = Json::object();
    u["reported"] = p.usage.reported;
    u["input_tokens"] = p.usage.inputTokens;
    u["output_tokens"] = p.usage.outputTokens;
    j["usage"] = u;
    return j;
}

std::optional<std::string> promptMinimizationViolation(const ai::StructuredRequest& req, const ProviderBudget& budget) {
    std::string all = req.system;
    for (const auto& t : req.turns) all += "\n" + t.text;
    if (all.size() > budget.maxPromptBytes)
        return "payload of " + std::to_string(all.size()) + " bytes exceeds the " + std::to_string(budget.maxPromptBytes) + "-byte budget";
    static const std::regex drive(R"([A-Za-z]:[\\/])");
    static const std::regex secretKey(R"(\bsk-[A-Za-z0-9_\-]{8,})");
    if (std::regex_search(all, drive)) return "path-like text (drive letter)";
    if (all.find("\\\\") != std::string::npos) return "path-like text (UNC path)";
    const std::string l = lower(all);
    for (const char* p : {"/home/", "/users/", "file://"})
        if (l.find(p) != std::string::npos) return std::string("path-like text (") + p + ")";
    if (std::regex_search(all, secretKey)) return "secret-like text (API key)";
    // credential markers (pattern form so this source holds no literal key names)
    static const std::regex secretWord(R"((api[_-]?key|secret[_-]key|bearer\s|passw(or)?d|private\skey))", std::regex::icase);
    if (std::smatch m; std::regex_search(all, m, secretWord)) return "secret-like text (" + lower(m.str()) + ")";
    return std::nullopt;
}

ProviderAnswer askProvider(ai::ModelProvider& provider, ai::StructuredRequest req, const ProviderBudget& budget, Provenance& prov) {
    ProviderAnswer out;
    auto failWith = [&](std::string reason) {
        out.ok = false;
        out.failure = std::move(reason);
        return out;
    };
    if (prov.calls >= budget.maxCalls) return failWith("call budget exhausted (" + std::to_string(budget.maxCalls) + " calls)");
    if (budget.maxOutputTokens <= 0) return failWith("token budget is zero");
    req.maxTokens = req.maxTokens > 0 ? std::min(req.maxTokens, budget.maxOutputTokens) : budget.maxOutputTokens;
    const auto caps = provider.capabilities();
    if (!caps.structuredOutput) req.outputSchema.reset();  // the system prompt still asks for one JSON object
    if (caps.maxOutputTokens > 0) req.maxTokens = std::min(req.maxTokens, caps.maxOutputTokens);
    if (auto v = promptMinimizationViolation(req, budget)) return failWith("payload not minimized: " + *v);

    prov.provider = provider.name();
    prov.model = req.model;
    const auto t0 = std::chrono::steady_clock::now();
    const ai::StructuredResponse resp = provider.send(req);
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    ++prov.calls;
    if (resp.usage.reported) {
        prov.usage.reported = true;
        prov.usage.inputTokens += resp.usage.inputTokens;
        prov.usage.outputTokens += resp.usage.outputTokens;
        prov.usage.cacheCreationInputTokens += resp.usage.cacheCreationInputTokens;
        prov.usage.cacheReadInputTokens += resp.usage.cacheReadInputTokens;
    }
    if (!resp.ok)
        return failWith("provider failed: " + ai::failureKindName(resp.failure.kind) + (resp.failure.code.empty() ? "" : " (" + resp.failure.code + ")"));
    if (elapsed > budget.maxMillis) return failWith("time budget exceeded (" + std::to_string(elapsed) + " ms)");
    if (resp.stopReason == ai::StopReason::Refusal) return failWith("the model refused");
    if (resp.stopReason == ai::StopReason::MaxTokens) return failWith("answer truncated at the token budget");
    if (!resp.toolCalls.empty()) {
        out.data = resp.toolCalls.front().input;
    } else {
        Json::Limits lim;
        lim.maxBytes = 64 * 1024;
        lim.maxDepth = 16;
        lim.maxElements = 10000;
        auto parsed = Json::parse(resp.text, lim);
        if (!parsed.ok()) return failWith("answer is not JSON");
        out.data = parsed.value();
    }
    if (!out.data.isObject()) return failWith("answer is not a JSON object");
    if (!resp.model.empty()) prov.model = resp.model;
    prov.source = (provider.isMock() || resp.isMock) ? ProvenanceSource::Mock : ProvenanceSource::Model;
    out.ok = true;
    return out;
}

}  // namespace mg::orch
