// Role contract (MG-203). See include/midigenesis/orchestration/role.h.
#include "midigenesis/orchestration/role.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <utility>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/response_isolation.h"
#include "midigenesis/orchestration/role_tool_session.h"

namespace mg::orch {

namespace {

// MG-832: the budget's clock (tests inject one), else the steady clock.
std::int64_t clockMs(const ProviderBudget& b) {
    if (b.nowMs) return b.nowMs();
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// MG-4649: the time a whole tool loop may take: maxLoopMillis, else maxMillis x turns (saturating); none when neither is set.
std::optional<std::int64_t> loopMillis(const ProviderBudget& b, int turns) {
    if (b.maxLoopMillis > 0) return b.maxLoopMillis;
    if (b.maxMillis <= 0) return std::nullopt;
    const std::int64_t t = std::max(1, turns);
    if (b.maxMillis > std::numeric_limits<std::int64_t>::max() / t) return std::numeric_limits<std::int64_t>::max();
    return b.maxMillis * t;
}
// Milliseconds from `from` to `to`, 0 when the clock went back, without overflow.
std::int64_t elapsedMs(std::int64_t from, std::int64_t to) {
    if (to <= from) return 0;
    const std::uint64_t d = static_cast<std::uint64_t>(to) - static_cast<std::uint64_t>(from);
    return d > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ? std::numeric_limits<std::int64_t>::max() : static_cast<std::int64_t>(d);
}
// "2 min 40 s", or "40 s" below a minute.
std::string duration(std::int64_t ms) {
    const std::int64_t s = ms / 1000;
    return s < 60 ? std::to_string(s) + " s" : std::to_string(s / 60) + " min " + std::to_string(s % 60) + " s";
}

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

// MG-1141: the provider's own stop reason text, else the normalized name ("" when none was reported).
std::string stopRawOf(const ai::StructuredResponse& r) {
    if (!r.stopReasonRaw.empty()) return r.stopReasonRaw;
    return r.stopReason == ai::StopReason::None ? std::string() : ai::stopReasonName(r.stopReason);
}

// MG-1141: one fallback code for a provider failure (the stop reason decides truncation and context exhaustion).
std::string failureCode(const ai::ProviderFailure& f, ai::StopReason stop) {
    if (stop == ai::StopReason::MaxTokens || f.code == "response.truncated" || f.code == "tool.arguments_truncated") return kFallbackTruncated;  // MG-1954
    if (stop == ai::StopReason::ContextWindowExceeded || f.code == "context.exhausted") return kFallbackContextExhausted;
    if (stop == ai::StopReason::Refusal) return kFallbackRefusal;
    if (f.kind == ai::FailureKind::Cancelled) return kFallbackCancelled;
    if ((f.code.rfind("budget.", 0) == 0 && f.code != ai::kRateLimitWaitCode) || f.code == ai::kInputGrowthCode) return kFallbackBudget;
    if (f.code == "response.malformed_json") return kFallbackInvalidAnswer;  // the check of the reply found it before the role did
    return kFallbackProviderFailure;
}

// MG-611: bounds a tool loop. Every turn goes to the inner provider (the session's chain) unless the call budget, the
// loop's output tokens or the cancellation flag are spent: then the turn is refused unsent (LimitExceeded/Cancelled with
// no HTTP status, so durable records keep it sendable). MG-832: a turn answered ok later than maxMillis is kept (it was
// received in full and paid); the latest such answer time is reported as the loop's late time.
class LoopBudgetGuard : public ai::ModelProvider {
public:
    LoopBudgetGuard(ai::ModelProvider& inner, int maxCalls, std::int64_t maxOutputTokens, const ProviderBudget& budget, const RoleToolSession& tools)
        : inner_(inner), maxCalls_(maxCalls), maxTokens_(maxOutputTokens), maxMillis_(budget.maxMillis), maxLoopMs_(loopMillis(budget, maxCalls)),
          budget_(budget), tools_(tools) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    void cancel() override { inner_.cancel(); }
    void resetCancel() override { inner_.resetCancel(); }  // MG-832
    bool sharesTrackNames() const override { return inner_.sharesTrackNames(); }
    std::optional<ai::ProviderFailure> refusalBeforeSend(const ai::StructuredRequest& req) const override {  // MG-4314
        return inner_.refusalBeforeSend(req);
    }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        ai::StructuredResponse refused;
        refused.ok = false;
        if (tools_.cancelled()) {
            refused.failure = ai::makeFailure(ai::FailureKind::Cancelled, "budget.cancelled", "the session was cancelled before request");
            return refused;
        }
        if (!tools_.offersFixedTools(req)) {  // MG-2588
            refused.failure = ai::makeFailure(ai::FailureKind::Unsupported, "orch.role.tools_changed",
                                              "the role's tools changed after the task started; nothing sent");
            return refused;
        }
        if (sent_ >= maxCalls_) {
            refused.failure = ai::makeFailure(ai::FailureKind::LimitExceeded, "budget.calls", "the role's provider call budget is spent");
            return refused;
        }
        if (outputTokens_ >= maxTokens_) {
            refused.failure = ai::makeFailure(ai::FailureKind::LimitExceeded, "budget.tokens", "the role's output token budget is spent");
            return refused;
        }
        if (maxLoopMs_ && firstSendMs_) {  // MG-4649: the whole loop's time, from its first request sent in this run
            const std::int64_t used = elapsedMs(*firstSendMs_, clockMs(budget_));
            if (used >= *maxLoopMs_) {
                refused.failure = ai::makeFailure(ai::FailureKind::LimitExceeded, "budget.time",
                                                  "the role's time for this run is used up (" + duration(used) + " since its first request, limit " +
                                                      duration(*maxLoopMs_) + "); nothing more was sent");
                return refused;
            }
        }
        ai::StructuredRequest r = req;
        r.maxTokens = static_cast<int>(std::min<std::int64_t>(r.maxTokens > 0 ? r.maxTokens : maxTokens_, maxTokens_ - outputTokens_));
        const std::int64_t t0 = clockMs(budget_);
        ai::StructuredResponse resp = inner_.send(r);
        const std::int64_t ms = clockMs(budget_) - t0;
        if (!(resp.failure.kind != ai::FailureKind::None && ai::failedBeforeSending(resp.failure))) {
            ++sent_;
            if (!firstSendMs_) firstSendMs_ = t0;  // MG-4649: a request that was sent starts the loop's time; replayed turns never pass here
        }
        if (resp.usage.reported) {
            usage_.reported = true;
            usage_.inputTokens += resp.usage.inputTokens;
            usage_.outputTokens += resp.usage.outputTokens;
            usage_.cacheCreationInputTokens += resp.usage.cacheCreationInputTokens;
            usage_.cacheReadInputTokens += resp.usage.cacheReadInputTokens;
            outputTokens_ += resp.usage.outputTokens;
        } else if (resp.ok) {
            outputTokens_ += r.maxTokens;  // unreported usage counts as the whole allowance
        }
        if (resp.isMock) mockSeen_ = true;
        if (!(resp.failure.kind != ai::FailureKind::None && ai::failedBeforeSending(resp.failure))) {  // MG-1141
            if (resp.stopReason == ai::StopReason::MaxTokens) ++truncated_;
            lastStop_ = resp.stopReason;
            lastStopRaw_ = stopRawOf(resp);
        }
        if (resp.ok && ms > maxMillis_) lateMillis_ = std::max(lateMillis_, ms);  // MG-832: kept, marked late
        lastExchange_ = resp.recordedExchange;  // MG-4207: the loop's answer is its last call's
        return resp;
    }
    int sent() const { return sent_; }
    const ai::TokenUsage& usage() const { return usage_; }
    bool mockSeen() const { return mockSeen_; }
    std::int64_t lateMillis() const { return lateMillis_; }
    int truncated() const { return truncated_; }
    ai::StopReason lastStop() const { return lastStop_; }
    const std::string& lastStopRaw() const { return lastStopRaw_; }
    std::optional<std::int64_t> lastExchange() const { return lastExchange_; }

private:
    std::optional<std::int64_t> lastExchange_;
    ai::ModelProvider& inner_;
    int maxCalls_;
    std::int64_t maxTokens_, maxMillis_;
    std::optional<std::int64_t> maxLoopMs_;   // MG-4649: none = no time check
    std::optional<std::int64_t> firstSendMs_;  // MG-4649: the clock at the start of the loop's first request sent in this run
    const ProviderBudget& budget_;
    const RoleToolSession& tools_;
    int sent_ = 0;
    std::int64_t outputTokens_ = 0;
    ai::TokenUsage usage_;
    bool mockSeen_ = false;
    std::int64_t lateMillis_ = 0;
    int truncated_ = 0;
    ai::StopReason lastStop_ = ai::StopReason::None;
    std::string lastStopRaw_;
};

// MG-4379, MG-4735: a limit that stopped the request is named in the run log with its value and place, not only by its code.
// MG-4650 (finding 8): the run log is kept with the song, so the count file's path (with the person's user name) is left out.
std::string limitText(const ai::ProviderFailure& f) {
    return f.kind == ai::FailureKind::LimitExceeded && (f.code.rfind("budget.", 0) == 0 || f.code == "consent.max_requests" || f.code == ai::kInputGrowthCode) &&
                   ai::failedBeforeSending(f)
               ? ai::withoutCountFilePath(f.message)
               : std::string();
}
std::string limitReason(const ai::ProviderFailure& f) {
    const std::string text = limitText(f);
    return text.empty() ? text : ": " + text;
}

// MG-832: a request stopped after it was sent has an unknown outcome; it may be charged and is never resent.
std::string providerFailureReason(const ai::ProviderFailure& f) {
    if (f.kind == ai::FailureKind::Cancelled && !ai::failedBeforeSending(f))
        return "cancelled in flight: outcome unknown (may be charged); not resent";
    return "provider failed: " + ai::failureKindName(f.kind) + (f.code.empty() ? "" : " (" + f.code + ")") +
           (f.code == "net.uncertain_delivery" ? "; outcome unknown (may be charged); not resent" : "") +  // MG-4227
           limitReason(f);
}

}  // namespace

const std::vector<RoleProfile>& builtinRoleProfiles() {
    static const std::vector<RoleProfile> profiles = {
        {"lead_composer", "Lead composer",
         {"plan genre, mood, tempo, key and meter from the brief", "plan a long-form section structure and energy curve",
          "assign narrative roles and section harmony with cadence goals", "record explicit and default intent constraints"},
         {"plan_revision proposal", "intent constraints", "narrative"}, true, true,
         "plan",
         {"the composition brief (explicit fields and local free text)", "the current snapshot as the plan revision base"},
         {"proposes only a plan revision and soft lead-owned constraints; never approves", "refuses briefs naming artists or songs", "at most one bounded provider call; offline fallback"}},
        {"music_theorist", "Music theorist",
         {"review harmonic grammar against the key and the plan", "check tonal targets and cadence goals",
          "explain intentional exceptions", "propose lock-respecting chord revisions"},
         {"bar- and chord-linked review", "transaction proposal"}, true, true,
         "proposal",
         {"score chords, key changes and sections of the snapshot", "plan harmonies and cadence goals"},
         {"revises only unlocked chords that come from plan harmonies", "never claims taste; findings name bar and chord", "optional provider commentary only"}},
        {"melody_specialist", "Melody specialist",
         {"generate hooks and phrase arcs", "derive contrasting themes", "propose exact-note theme candidates",
          "revise themes under locks while preserving the motif"},
         {"theme candidates", "transaction proposal"}, true, true,
         "proposal",
         {"theme motifs of the snapshot", "melody requests (key, range, length, seed)"},
         {"keeps locked notes and the motif identity on revision", "proposes theme changes only through MG-202 transactions"}},
        {"harmony_specialist", "Harmony specialist",
         {"plan progressions from catalog harmonic maps", "set harmonic rhythm (one or two chords per bar)",
          "check voicings of harmony tracks at every chord", "plan modulations and voicing styles", "keep every locked bar exactly"},
         {"bar- and track-linked harmony review", "progression candidates", "transaction proposal", "plan_revision proposal"}, true, true,
         "proposal",
         {"score chords and harmony tracks", "plan harmonies, catalog harmonic maps"},
         {"keeps every locked bar exactly", "harmonic rhythm limited to one or two chords per bar"}},
        {"rhythm_specialist", "Rhythm specialist",
         {"weigh every bar on its own meter's grid", "profile density, syncopation and accents per track and bar",
          "relate tracks rhythmically (coincidence, unison, interlock)", "propose distinct candidate rhythms per section"},
         {"bar- and track-linked rhythm review", "candidate rhythms", "transaction proposal"}, true, true,
         "proposal",
         {"note onsets per track on each meter grid", "section boundaries"},
         {"candidate rhythms change only the requested track and section", "no quality claim beyond the measured profiles"}},
        {"bass_specialist", "Bass specialist",
         {"keep the bass inside its register", "sound chord tones at chord changes", "align bass onsets with the kick and avoid flams",
          "avoid low-register collisions with other tracks", "keep locked bass patterns"},
         {"bar- and track-linked bass review", "bass line candidates", "transaction proposal"}, true, true,
         "proposal",
         {"bass and kick tracks, chord events", "plan register of the bass track"},
         {"keeps locked bass patterns", "stays inside the bass register"}},
        {"percussion_specialist", "Percussion specialist",
         {"keep drum parts playable: GM channel 10, GM keys, grid timing, two hands and two feet", "create genre-sensitive grooves from the genre profiles",
          "control density in hits per bar", "place fills at section ends"},
         {"bar- and track-linked playability review", "groove candidates", "transaction proposal"}, true, true,
         "proposal",
         {"drum tracks (channel 10) and their GM keys", "genre profiles"},
         {"GM keys, grid timing, two hands and two feet only", "fills only at section ends"}},
        {"counterpoint_specialist", "Counterpoint specialist",
         {"review voice pairs for crossings, parallel perfects and spacing", "control dissonance on strong and weak beats",
          "apply a named, configurable counterpoint style", "compose independent two-voice passages from catalog strategies"},
         {"bar- and voice-linked counterpoint review", "two-voice candidates", "transaction proposal"}, true, true,
         "proposal",
         {"pairs of pitched tracks", "the configured counterpoint style"},
         {"named, configurable style rules, not universal laws", "changes only the requested voice"}},
        {"orchestrator", "Orchestrator",
         {"keep every part inside its instrument's range, polyphony and articulations", "balance foreground, harmony, bass and rhythm layers",
          "avoid register masking of the foreground and report doublings", "recolour and re-texture parts within instrument constraints"},
         {"bar-, section- and track-linked orchestration review", "orchestration candidates", "transaction proposal"}, true, true,
         "proposal",
         {"tracks with programs, ranges and roles", "sections and layers"},
         {"stays within instrument range, polyphony and articulations", "re-textures only unlocked parts"}},
        {"expression_specialist", "Expression specialist",
         {"profile dynamics, timing and articulation per track and section", "detect arbitrary velocity and timing jitter",
          "shape phrases with deterministic, bounded curves", "keep pitches, note order and locked bars exactly"},
         {"bar- and track-linked expression review", "shape candidates", "plan_revision proposal"}, true, true,
         "proposal",
         {"velocities, timing and articulations per track and section"},
         {"bounded deterministic curves only, no arbitrary jitter", "keeps pitches, note order and locked bars"}},
        {"transition_specialist", "Transition specialist",
         {"analyse every section boundary (energy, pickups, fills, pauses, harmonic connection)", "report abrupt changes, hanging notes and out-of-range events",
          "bridge boundaries with catalog transition devices in the window only", "keep the planned engine and every other note unchanged"},
         {"boundary-linked transition review", "window bridge candidates", "transaction proposal"}, true, true,
         "proposal",
         {"section boundaries, energies, chords and the last bar before each boundary"},
         {"changes only the transition window of one track", "zero out-of-range events in every kept candidate"}},
        {"form_specialist", "Form specialist",
         {"classify sections as theme, return, development, contrast or empty by measured similarity", "check recurrence constraints and the climax",
          "plan theme returns, contrasting sections, developments and the climax", "change only the allowed region and keep every locked note"},
         {"section-linked form review", "form candidates", "transaction proposal", "plan_revision proposal"}, true, true,
         "proposal",
         {"sections, their material similarity, energies and intent constraints"},
         {"changes only the allowed region", "keeps every locked note"}},
        {"genre_specialist", "Genre specialist",
         {"select a catalog genre profile (no artist or work imitation)", "state explicit style targets and check each one",
          "record transparent exceptions with target, reason, owner and origin", "adapt tempo and track strategies under locks"},
         {"target-linked genre review", "profile ranking", "transaction proposal", "plan_revision proposal"}, true, true,
         "proposal",
         {"catalog genre profiles, tempo, meter, key and track strategies", "genre intent constraints"},
         {"no artist or work imitation", "exceptions recorded transparently, never silently adapted"}},
        {"independent_critic", "Independent critic",
         {"measure the actual score with registered symbolic metrics only", "localize deviating bars, tracks and phrases with evidence",
          "report unknown metrics and never claim to have heard audio", "read only the score and intent constraints, not other roles' rationales"},
         {"bar- and track-linked structured critique", "MG-281 critique"}, false, true,
         "critique",
         {"the score of record and the intent constraints only", "explicit context passed by the caller (recorded, never used for findings)"},
         {"proposes no change", "never claims to have heard audio; unknown metrics are reported, not scored", "independent of other roles' rationales"}},
        {"revision_specialist", "Revision specialist",
         {"turn critic findings into minimal one-track, one-window patches", "keep a patch only when its finding improves and nothing else changes",
          "reject patches that regress guarded objectives beyond the tolerance", "never touch locked or user-protected material; compare variants by Pareto fronts"},
         {"revision candidates", "transaction proposal"}, true, false,
         "revision",
         {"the snapshot", "independent critic findings", "guarded objectives and protected tracks"},
         {"minimal one-track, one-window patches only", "rejects regressions beyond the stated tolerance", "never touches locked or protected material"}},
        {"harmonic_analyst", "Harmonic analyst",
         {"analyse chords, functions and cadences against the key (MG-204 review)", "check harmonic rhythm and voicings of harmony tracks (MG-206 review)",
          "localize harmonic findings by bar, chord and track for the other roles"},
         {"bar-, chord- and track-linked harmonic findings"}, false, true,
         "analysis",
         {"score chords, key changes and sections", "harmony tracks and plan harmonies"},
         {"proposes no change", "reports measurements and rule findings only, no taste claims", "optional provider commentary within the role budget"}},
        {"rhythmic_analyst", "Rhythmic analyst",
         {"profile density, syncopation and accents per track and bar (MG-207 review)", "check drum playability on GM channel 10 (MG-209 review)",
          "localize rhythmic findings by bar and track for the other roles"},
         {"bar- and track-linked rhythmic findings"}, false, true,
         "analysis",
         {"note onsets and velocities of every track on its meter grid", "drum tracks and their GM keys"},
         {"proposes no change", "reports measured profiles only, no quality claims", "optional provider commentary within the role budget"}},
        {"mix_texture_reviewer", "Mix/texture reviewer",
         {"check ranges, layer balance and register masking of the foreground (MG-211 review)", "check low-register collisions and bass/kick alignment (MG-208 review)",
          "report symbolic texture density and doublings by bar, section and track"},
         {"bar-, section- and track-linked texture findings"}, false, true,
         "analysis",
         {"tracks with programs, ranges and roles", "bass and kick tracks, chord events"},
         {"proposes no change", "symbolic texture only: no audio rendering, no mix or loudness claims", "optional provider commentary within the role budget"}},
        {"reviewer", "Reviewer",
         {"merge all session proposals with deterministic rules (stage order, then submission order)", "reject invalid proposals (failing dry run or lock invariant)",
          "defer proposals overlapping an earlier kept footprint as conflicts (first wins)", "stage kept proposals for user approval"},
         {"merge decisions with reasons", "staged MG-202 pending changes"}, false, false,
         "review",
         {"session proposals with their change requests", "the snapshot the session ran on"},
         {"never approves and never edits a proposal", "no provider use", "decisions depend only on footprints and order"}},
        {"coordinator", "Coordinator",
         {"sequence roles in the documented stage order over the shared state", "apply step, provider-call, token, proposal and finding budgets",
          "honour cancellation before every role step", "keep a bounded, redacted run log", "re-stage stale proposals untouched by approved changes"},
         {"run log", "session report", "budget usage"}, false, false,
         "coordination",
         {"session configuration (roles, optional brief, budgets, workers, seed)", "the composition state (snapshots and pending changes)"},
         {"never approves; the score changes only by user approval", "at most 32 role steps and 512 log entries per session",
          "parallel analysis runs offline; provider calls stay sequential and budgeted"}},
    };
    return profiles;
}

const RoleProfile* findRoleProfile(std::string_view id) {
    for (const auto& p : builtinRoleProfiles())
        if (p.id == id) return &p;
    return nullptr;
}

bool roleMayPropose(std::string_view id) {
    const RoleProfile* p = findRoleProfile(id);
    return !p || p->proposesChanges;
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
    if (toolLoop) s += "; tool loop: " + std::to_string(toolCalls) + " tool call(s)";
    if (lateMillis > 0) s += "; late answer kept (" + std::to_string(lateMillis) + " ms)";  // MG-832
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
    if (p.lateMillis > 0) j["late_ms"] = p.lateMillis;  // MG-832 (absent when on time, so earlier records are unchanged)
    if (p.truncatedResponses > 0) j["truncated_responses"] = p.truncatedResponses;  // MG-1141 (absent when none)
    if (p.truncatedResponses > 0 || !p.fallbackCode.empty()) j["stop_reason_raw"] = p.stopReasonRaw;
    if (!p.fallbackCode.empty()) j["fallback_code"] = p.fallbackCode;
    if (p.toolLoop) {  // MG-611 (absent for single requests, so earlier records are unchanged)
        j["tool_loop"] = true;
        j["tool_calls"] = p.toolCalls;
        if (p.callsPerTurn != 8) j["calls_per_turn"] = p.callsPerTurn;  // MG-1953 (absent at the default 8)
        if (p.toolsWithheld) j["tools_withheld"] = true;  // MG-4554 (absent when every request offered the tools)
    }
    Json u = Json::object();
    u["reported"] = p.usage.reported;
    u["input_tokens"] = p.usage.inputTokens;
    u["output_tokens"] = p.usage.outputTokens;
    j["usage"] = u;
    return j;
}

namespace {

// MG-1032: the three checks of promptMinimizationViolation as explicit ASCII scans with the results of the retired
// regular expressions ([A-Za-z]:[\\/], \bsk-[A-Za-z0-9_-]{8,} and the case-insensitive credential words).
bool asciiAlpha(char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }
bool wordByte(char c) { return asciiAlpha(c) || (c >= '0' && c <= '9') || c == '_'; }
bool asciiWhite(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' || c == '\r'; }
char lowerByte(char c) { return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c; }
bool wordAt(const std::string& t, std::size_t i, std::string_view w) {  // w lower case
    if (i + w.size() > t.size()) return false;
    for (std::size_t k = 0; k < w.size(); ++k)
        if (lowerByte(t[i + k]) != w[k]) return false;
    return true;
}

bool hasDriveLetter(const std::string& t) {
    for (std::size_t i = 0; i + 2 < t.size(); ++i)
        if (asciiAlpha(t[i]) && t[i + 1] == ':' && (t[i + 2] == '\\' || t[i + 2] == '/')) return true;
    return false;
}

bool hasKeyToken(const std::string& t) {
    for (std::size_t i = t.find("sk-"); i != std::string::npos; i = t.find("sk-", i + 1)) {
        if (i > 0 && wordByte(t[i - 1])) continue;  // \b before the s
        std::size_t n = 0;
        for (std::size_t k = i + 3; k < t.size() && (wordByte(t[k]) || t[k] == '-'); ++k) ++n;
        if (n >= 8) return true;
    }
    return false;
}

// The leftmost credential marker, lower-cased as the retired regex reported it; empty when none.
std::string credentialMarker(const std::string& t) {
    for (std::size_t i = 0; i < t.size(); ++i) {
        std::size_t e = 0;
        if (wordAt(t, i, "api")) {
            std::size_t j = i + 3;
            if (j < t.size() && (t[j] == '_' || t[j] == '-')) ++j;
            if (wordAt(t, j, "key")) e = j + 3;
        } else if (wordAt(t, i, "secret")) {
            if (i + 6 < t.size() && (t[i + 6] == '_' || t[i + 6] == '-') && wordAt(t, i + 7, "key")) e = i + 10;
        } else if (wordAt(t, i, "bearer")) {
            if (i + 6 < t.size() && asciiWhite(t[i + 6])) e = i + 7;
        } else if (wordAt(t, i, "passw")) {
            if (wordAt(t, i + 5, "ord")) e = i + 8;
            else if (wordAt(t, i + 5, "d")) e = i + 6;
        } else if (wordAt(t, i, "private")) {
            if (i + 7 < t.size() && asciiWhite(t[i + 7]) && wordAt(t, i + 8, "key")) e = i + 11;
        }
        if (e) {
            std::string m = t.substr(i, e - i);
            for (auto& c : m) c = lowerByte(c);
            return m;
        }
    }
    return {};
}

}  // namespace

std::optional<std::string> promptMinimizationViolation(const ai::StructuredRequest& req, const ProviderBudget& budget) {
    std::string all = req.system;
    for (const auto& t : req.turns) all += "\n" + t.text;
    if (all.size() > budget.maxPromptBytes)
        return "payload of " + std::to_string(all.size()) + " bytes exceeds the " + std::to_string(budget.maxPromptBytes) + "-byte budget";
    if (hasDriveLetter(all)) return "path-like text (drive letter)";
    if (all.find("\\\\") != std::string::npos) return "path-like text (UNC path)";
    const std::string l = lower(all);
    for (const char* p : {"/home/", "/users/", "file://"})
        if (l.find(p) != std::string::npos) return std::string("path-like text (") + p + ")";
    if (hasKeyToken(all)) return "secret-like text (API key)";
    // credential markers (built from parts so this source holds no literal key names)
    if (const std::string m = credentialMarker(all); !m.empty()) return "secret-like text (" + m + ")";
    return std::nullopt;
}

namespace {
Result<Json> parseAnswerText(const std::string& text) {
    Json::Limits lim;
    lim.maxBytes = 64 * 1024;
    lim.maxDepth = 16;
    lim.maxElements = 10000;
    auto parsed = Json::parse(text, lim);
    if (!parsed.ok()) return Result<Json>::fail("orch.role.answer", "answer is not JSON");
    return parsed.value();
}

// MG-4765: an answer that an earlier part of the run stored keeps the name of the model that gave it.
void answeredEarlier(Provenance& prov, const std::optional<ai::AnsweredBy>& by) {
    if (!by) return;
    prov.model = by->model;
    prov.provider = prov.providerProfile = by->provider;
}
}  // namespace

ProviderAnswer askProvider(ai::ModelProvider& provider, ai::StructuredRequest req, const ProviderBudget& budget, Provenance& prov,
                           RoleToolSession* tools) {
    ProviderAnswer out;
    // MG-1141: every failure carries one fallback reason code on the provenance; a used answer clears it.
    prov.failure.reset();
    prov.lastAnswer = {};
    auto failWith = [&](std::string reason, const char* code = kFallbackInvalidAnswer) {
        out.ok = false;
        out.failure = std::move(reason);
        prov.fallbackCode = code;
        return out;
    };
    // MG-833 (RP-178 F5-06): the calling role travels with the request (single request and every tool-loop turn), so the
    // workspace provider ledger records which role made it; a label only, never sent or hashed.
    if (req.role.empty()) req.role = prov.role;
    if (prov.calls >= budget.maxCalls) return failWith("call budget exhausted (" + std::to_string(budget.maxCalls) + " calls)", kFallbackBudget);
    if (budget.maxOutputTokens <= 0) return failWith("token budget is zero", kFallbackBudget);
    req.maxTokens = req.maxTokens > 0 ? std::min(req.maxTokens, budget.maxOutputTokens) : budget.maxOutputTokens;
    const auto caps = provider.capabilities();
    const std::optional<Json> answerSchema = req.outputSchema;
    if (!caps.structuredOutput) req.outputSchema.reset();  // the system prompt still asks for one JSON object
    if (caps.maxOutputTokens > 0) req.maxTokens = std::min(req.maxTokens, caps.maxOutputTokens);

    // MG-611: the tool path.
    const int callsLeft = budget.maxCalls - prov.calls;
    if (tools && tools->cancelled()) return failWith("the session was cancelled; nothing sent", kFallbackCancelled);
    if (tools && caps.toolUse && callsLeft >= kMinRoleToolTurns) {
        tools->setTrackNamesShared(provider.sharesTrackNames());  // MG-4315: the setting of the filter that this request passes
        std::vector<ai::ClientTool> offered = tools->clientTools(answerSchema);
        if (!offered.empty()) {
            std::vector<std::string> names;
            for (const auto& t : offered) names.push_back(t.definition.name);
            req.system += roleToolGuidance(tools->role(), names, tools->policy().contentScope);
            if (auto v = promptMinimizationViolation(req, budget)) return failWith("payload not minimized: " + *v, kFallbackPolicy);
            prov.provider = provider.name();
            prov.model = req.model;
            prov.toolLoop = true;
            const int turns = std::min(tools->policy().turns(), callsLeft);
            const std::int64_t tokens = budget.maxLoopOutputTokens > 0 ? budget.maxLoopOutputTokens
                                                                       : static_cast<std::int64_t>(budget.maxOutputTokens) * turns;
            LoopBudgetGuard guard(provider, turns, tokens, budget, *tools);
            ai::ToolLoopOptions opts;
            opts.maxIterations = turns;
            opts.runCallLimit = budget.runCallLimit;  // MG-4765
            opts.newCallLimit = budget.newCallLimit;
            opts.storedOnly = budget.storedOnly;  // MG-1313
            opts.maxToolCallsPerTurn = tools->policy().callsPerTurn();  // MG-1953
            // MG-4554: the loop knows the tokens it may still use and leaves the tools out below the minimum (MG-1954). A
            // reply without usage counts as its whole allowance, here as in the guard. MG-4950: the minimum is two turn allowances,
            // one for the tool round and one for the answer, so the last request that can be paid for asks for the answer.
            opts.outputBudgetTokens = tokens;
            opts.minToolCallTokens = 2LL * req.maxTokens;
            opts.withholdOnUnreportedUsage = false;
            opts.maxInputMultiple = budget.maxLoopInputMultiple;  // MG-1375
            prov.callsPerTurn = opts.maxToolCallsPerTurn;
            ai::ToolLoopResult r = tools->run(guard, req, offered, opts);
            if (r.failure.code == ai::kInputGrowthCode) {  // MG-1375: the person's limit, with its role and place
                const auto* who = findRoleProfile(tools->role());
                r.failure.message = "role " + (who ? who->title : tools->role()) + ": " + r.failure.message + ". The limit is saved with the role in this song";
            }
            prov.lastAnswer = r.lastAnswer;
            // MG-611 follow-up: turns replayed from a durable loop's records were sent (and paid) by an earlier run of
            // this session; they count against the session's call and token budgets exactly as when they were sent.
            prov.calls += guard.sent() + r.replayedTurns + r.earlierCalls;
            if (guard.usage().reported || (r.replayedTurns > 0 && r.usage.reported)) {
                const bool replayUsage = r.replayedTurns > 0 && r.usage.reported;
                const ai::TokenUsage& u = replayUsage ? r.usage : guard.usage();  // the loop's sum covers sent + replayed turns
                prov.usage.reported = true;
                prov.usage.inputTokens += u.inputTokens;
                prov.usage.outputTokens += u.outputTokens;
                prov.usage.cacheCreationInputTokens += u.cacheCreationInputTokens;
                prov.usage.cacheReadInputTokens += u.cacheReadInputTokens;
            }
            prov.toolCalls += r.toolCallsExecuted;
            prov.exchange = guard.lastExchange();  // MG-4207
            tools->addToolCalls(r.toolCallsExecuted);
            if (guard.lateMillis() > 0) prov.lateMillis = guard.lateMillis();  // MG-832
            prov.truncatedResponses += guard.truncated();  // MG-1141
            if (r.toolsWithheld) prov.toolsWithheld = true;  // MG-4554
            if (!r.ok) prov.failure = r.failure;
            if (guard.sent() > 0) prov.stopReasonRaw = guard.lastStopRaw();
            if (!r.ok && r.failure.kind == ai::FailureKind::Cancelled && !ai::failedBeforeSending(r.failure))
                return failWith(providerFailureReason(r.failure), kFallbackCancelled);
            if (!r.ok && r.failure.code == "tool.budget_exhausted")  // MG-4554: the loop's own refusal reads as the guard's
                return failWith("tool loop failed: budget.tokens after " + std::to_string(guard.sent()) + " call(s)", kFallbackBudget);
            if (!r.ok) {
                // MG-1141: a tool.truncated loop failure is classified by the last turn's stop reason.
                const std::string code = failureCode(r.failure, guard.sent() > 0 ? guard.lastStop() : ai::StopReason::None);
                const std::string reason = "tool loop failed: " + (r.failure.code.empty() ? ai::failureKindName(r.failure.kind) : r.failure.code) + " after " +
                                std::to_string(guard.sent()) + " call(s)" + limitReason(r.failure);
                failWith(reason);
                prov.limitText = limitText(r.failure);
                prov.fallbackCode = code;
                return out;
            }
            if (r.stopReason == ai::StopReason::Refusal) return failWith("the model refused", kFallbackRefusal);
            auto data = parseAnswerText(r.text);
            if (!data.ok()) return failWith("answer is not JSON");
            out.data = data.value();
            if (!out.data.isObject()) return failWith("answer is not a JSON object");
            prov.source = (provider.isMock() || guard.mockSeen()) ? ProvenanceSource::Mock : ProvenanceSource::Model;
            answeredEarlier(prov, r.answeredBy);
            prov.fallbackCode.clear();
            out.ok = true;
            return out;
        }
    }

    if (auto v = promptMinimizationViolation(req, budget)) return failWith("payload not minimized: " + *v, kFallbackPolicy);

    prov.provider = provider.name();
    prov.model = req.model;
    const std::int64_t t0 = clockMs(budget);
    const ai::StructuredResponse resp = budget.sendSingle ? budget.sendSingle(provider, req, budget) : provider.send(req);
    const std::int64_t elapsed = clockMs(budget) - t0;
    prov.lastAnswer = ai::unusedAnswerOf(resp);
    if (resp.ok || resp.failure.code != ai::kPrivacyTextTooLong) ++prov.calls;  // MG-4314: a refused text is no call
    prov.calls += resp.earlierCalls;  // MG-4765
    prov.exchange = resp.recordedExchange;  // MG-4207
    // MG-1141: count an answer stopped at the output limit (with or without text) and keep the last raw stop reason.
    if (!(resp.failure.kind != ai::FailureKind::None && ai::failedBeforeSending(resp.failure))) {
        if (resp.stopReason == ai::StopReason::MaxTokens) ++prov.truncatedResponses;
        prov.stopReasonRaw = stopRawOf(resp);
    }
    if (resp.usage.reported) {
        prov.usage.reported = true;
        prov.usage.inputTokens += resp.usage.inputTokens;
        prov.usage.outputTokens += resp.usage.outputTokens;
        prov.usage.cacheCreationInputTokens += resp.usage.cacheCreationInputTokens;
        prov.usage.cacheReadInputTokens += resp.usage.cacheReadInputTokens;
    }
    if (!resp.ok) {
        prov.failure = resp.failure;
        const std::string code = resp.failure.kind == ai::FailureKind::Cancelled ? std::string(kFallbackCancelled)
                                                                                : failureCode(resp.failure, resp.stopReason);
        failWith(providerFailureReason(resp.failure));
        prov.limitText = limitText(resp.failure);
        prov.fallbackCode = code;
        return out;
    }
    // MG-832 (RP-178 F5-03): an ok answer after the deadline was received in full and its tokens are spent or paid: keep
    // it as a late result (tokens in prov.usage, cost in the budget ledger of the same send), never discard it.
    if (elapsed > budget.maxMillis) prov.lateMillis = elapsed;
    if (resp.stopReason == ai::StopReason::Refusal) return failWith("the model refused", kFallbackRefusal);
    if (resp.stopReason == ai::StopReason::MaxTokens) return failWith("answer truncated at the token budget", kFallbackTruncated);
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
    answeredEarlier(prov, resp.answeredBy);
    prov.source = (provider.isMock() || resp.isMock) ? ProvenanceSource::Mock : ProvenanceSource::Model;
    prov.fallbackCode.clear();
    out.ok = true;
    return out;
}

}  // namespace mg::orch
