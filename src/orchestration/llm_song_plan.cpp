// LLM planning in song sessions (MG-593). See the header and
// specs/593-mg-593-llm-planning-in-song-sessions/contracts/llm-song-plan.md.
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/plan_artist_scan.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <charconv>
#include <chrono>
#include <map>
#include <set>
#include <system_error>
#include <utility>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/grammar_decoding.h"
#include "midigenesis/ai/response_isolation.h"
#include "midigenesis/core/key_text.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/counterexamples.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/fixits.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/grammar_export.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/lead_composer.h"
#include "midigenesis/orchestration/prompt_kit.h"
#include "midigenesis/orchestration/song_layers.h"
#include "midigenesis/theory/low_tuning.h"
#include "midigenesis/workspace/content_hash.h"

namespace mg::orch {

namespace {

constexpr const char* kLlmPlanPrefix = "plan.llm.";

Error fail(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

Error mapTxError(const Error& e) {
    if (e.code == "ws.store.read_only") return fail("ws.service.read_only", e.message);
    return e;
}

// Clips at a UTF-8 boundary.
std::string clip(std::string_view s, std::size_t max) {
    if (s.size() <= max) return std::string(s);
    std::size_t n = max;
    while (n > 0 && (static_cast<unsigned char>(s[n]) & 0xC0) == 0x80) --n;
    return std::string(s.substr(0, n));
}

bool addReason(std::vector<PlanReason>& out, std::string code, std::string where, std::string_view message, std::string_view hint = {}) {
    if (out.size() >= kMaxLlmPlanReasons) return false;
    out.push_back(PlanReason{clip(code, 64), clip(where, 64), mgl::sanitizeText(message, kMaxLlmPlanReasonBytes - 8),
                             hint.empty() ? std::string() : mgl::sanitizeText(hint, kMaxLlmPlanReasonBytes - 8)});
    return true;
}

// MG-1980: a refusal reason of a reply check; one beyond the limit is counted as left out.
void addCheckReason(LlmPlanCheck& out, std::string code, std::string where, std::string_view message, std::string_view hint = {}) {
    if (!addReason(out.reasons, std::move(code), std::move(where), message, hint)) ++out.droppedReasons;
}

std::string trimmed(std::string_view s) {
    std::size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) ++a;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) --b;
    return std::string(s.substr(a, b - a));
}

Json reasonsToJson(const std::vector<PlanReason>& rs) {
    Json a = Json::array();
    for (const auto& r : rs) {
        Json o = Json::object();
        o["code"] = Json(r.code);
        o["where"] = Json(r.where);
        o["message"] = Json(r.message);
        if (!r.hint.empty()) o["hint"] = Json(r.hint);  // MG-625: only when set, so earlier records hash the same
        a.push(o);
    }
    return a;
}

// Item 11b: divergences as event JSON (written only when present, so earlier records hash the same).
Json divergencesToJson(const std::vector<PlanDivergence>& ds) {
    Json a = Json::array();
    for (const auto& d : ds) {
        Json o = Json::object();
        o["field"] = Json(d.field);
        o["brief"] = Json(d.brief);
        o["plan"] = Json(d.plan);
        a.push(o);
    }
    return a;
}

// MG-1982: each field is written only when it holds something, so records without them keep their bytes.
void putPlanReports(Json& p, const LlmPlanOutcome& out) {
    if (!out.flags.empty()) p["flags"] = mgl::songFlagsJson(out.flags);
    if (!out.translation.empty()) p["translation"] = planTranslationJson(out.translation);
    if (!out.repair.empty()) p["repair"] = planRepairJson(out.repair);
    if (out.lengthFit) {  // MG-1978
        Json f = Json::object();
        f["plan_seconds"] = out.lengthFit->planSeconds;
        f["brief_seconds"] = out.lengthFit->briefSeconds;
        f["tolerance_seconds"] = out.lengthFit->toleranceSeconds;
        p["length_fit"] = std::move(f);
    }
}

void readPlanReports(const Json& p, PlanAttemptView& v) {
    v.flags = mgl::songFlagsFromJson(p["flags"]);
    v.translation = planTranslationFromJson(p["translation"]);
    v.repair = planRepairFromJson(p["repair"]);
    v.lengthFit.reset();  // MG-1978: an absent key is no mismatch
    if (const Json& f = p["length_fit"]; f.isObject() && f["plan_seconds"].isNumber() && f["brief_seconds"].isNumber())
        v.lengthFit = mgl::PlanLengthFit{f["plan_seconds"].asDouble(), f["brief_seconds"].asDouble(), f["tolerance_seconds"].asDouble(), false};
}

PlanRepairReport repairReport(const std::vector<PlanReason>& failed, std::string_view before, std::string_view after) {
    PlanRepairReport r;
    for (const auto& f : failed) r.failedChecks.push_back({f.code, f.where, f.message});
    r.changes = compareStatements(before, after);
    return r;
}

// MG-3985: the chosen roles of an approval.
Json approvedRunJson(const ApprovedRun& run) {
    Json p = Json::object(), roles = Json::array();
    for (const auto& r : run.roles) roles.push(Json(r));
    p["roles"] = std::move(roles);
    if (run.leadGenre) p["lead_genre"] = Json(*run.leadGenre);
    if (run.leadSeconds) p["lead_seconds"] = Json(*run.leadSeconds);
    if (run.asks) {  // MG-4844
        p["asks"] = Json(JsonObject{{"key", run.asks->key}, {"name", run.asks->name}});
        if (!run.asks->account.empty()) p["asks"]["account"] = run.asks->account;  // MG-5429
    }
    return p;
}

// Without a list of roles that can be read there is no choice, so the person is asked.
std::optional<ApprovedRun> approvedRunFrom(const Json& p) {
    if (!p["roles"].isArray() || p["roles"].asArray().empty()) return std::nullopt;
    ApprovedRun run;
    for (const auto& r : p["roles"].asArray()) {
        if (!r.isString()) return std::nullopt;
        run.roles.push_back(r.asString());
    }
    if (p["lead_genre"].isString()) run.leadGenre = p["lead_genre"].asString();
    if (p["lead_seconds"].isNumber()) run.leadSeconds = p["lead_seconds"].asDouble();
    if (p["asks"].isObject() && p["asks"]["key"].isString()) run.asks = ApprovedRun::NamedAi{p["asks"]["key"].asString(), p["asks"]["name"].asString(), p["asks"]["account"].asString()};
    return run;
}

std::vector<PlanDivergence> divergencesFromJson(const Json& a) {
    std::vector<PlanDivergence> out;
    if (!a.isArray()) return out;
    for (const auto& d : a.asArray())
        if (d.isObject()) out.push_back(PlanDivergence{d["field"].asString(), d["brief"].asString(), d["plan"].asString()});
    return out;
}

std::string meterText(int n, int d) { return std::to_string(n) + "/" + std::to_string(d); }

std::vector<PlanReason> reasonsFromJson(const Json& a) {
    std::vector<PlanReason> out;
    if (!a.isArray()) return out;
    for (const auto& r : a.asArray())
        if (r.isObject()) out.push_back(PlanReason{r["code"].asString(), r["where"].asString(), r["message"].asString(), r["hint"].asString()});
    return out;
}

PlanProvenance provenanceFromJson(const Json& j) {
    PlanProvenance p;
    if (!j.isObject()) return p;
    p.source = j["source"].asString();
    p.provider = j["provider"].asString();
    p.providerKind = j["providerKind"].asString();
    p.model = j["model"].asString();
    p.mock = j["mock"].asBool();
    p.attempts = static_cast<int>(j["attempts"].asInt());
    p.repairTurns = static_cast<int>(j["repairTurns"].asInt());
    p.inputTokens = j["inputTokens"].asInt();
    p.outputTokens = j["outputTokens"].asInt();
    p.usageReported = j["usageReported"].asBool();
    if (j["requestDigests"].isArray())
        for (const auto& d : j["requestDigests"].asArray()) p.requestDigests.push_back(d.asString());
    p.replyHash = j["replyHash"].asString();
    p.mglHash = j["mglHash"].asString();
    p.draftHash = j["draftHash"].asString();
    p.briefHash = j["briefHash"].asString();
    p.fallbackReason = j["fallbackReason"].asString();
    p.continuationTurns = static_cast<int>(j["continuationTurns"].asInt());
    p.personRepaired = j["personRepaired"].asBool();
    return p;
}

// MG-625: the plan prompts live in the versioned catalogue (plan.system v1 = the MG-593 text, v2 = the kit rules,
// MG-628 v3 = the kit rules plus the songwriter guide); the catalogue composes the full system prompt.
std::string systemPrompt(int version) { return composedPlanSystemPrompt(version); }

std::string render(const char* id, int version, const std::map<std::string, std::string>& values) {
    auto r = renderPromptById(id, version, values);  // MG-1018: an unknown id is refused, never dereferenced
    return r.ok() ? r.value() : std::string();
}

std::string upper(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}
std::string lower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

int harmonyBars(const std::vector<mgl::HarmonyBar>& bars) {
    int n = 0;
    for (const auto& b : bars) n += b.group.empty() ? 1 : b.repeat * harmonyBars(b.group);
    return n;
}

std::string at(const mgl::SourceLocation& l) { return l.known() ? std::to_string(l.line) + ":" + std::to_string(l.column) : std::string(); }

// MG-3553: what is required when a plan uses a harmony that it does not declare: the hint of the checker, then the names that
// exist. The list ends where a hint would become too long.
std::string undeclaredHarmonyHint(const std::string& hint, const mgl::Document& doc) {
    constexpr std::size_t kListBytes = 150;
    std::string names;
    std::size_t shown = 0;
    for (const auto& h : doc.harmonies) {
        const std::string next = (names.empty() ? "" : ", ") + clip(h.name, 64);
        if (names.size() + next.size() > kListBytes) break;
        names += next;
        ++shown;
    }
    if (shown < doc.harmonies.size()) names += " and " + std::to_string(doc.harmonies.size() - shown) + " more";
    return "a name is declared before it is used; harmonies declared in this plan: " + (names.empty() ? "none declared" : names) + (hint.empty() ? "" : "; " + hint);
}

// The kit rules (lab K4 guards) over a loaded plan; every finding names the rule, where, what was found and the fix.
std::vector<PlanReason> kitFindings(const mgl::Document& doc, const theory::LowTuning* tuning, int promptVersion) {
    const bool directions = planPromptAllowsDirections(promptVersion);  // MG-3950: lint.directive.no_effect names the uses without effect
    std::vector<PlanReason> out;
    auto add = [&](const char* code, std::string where, std::string message, std::string hint) {
        addReason(out, code, std::move(where), message, hint);
    };
    if (doc.harmonies.empty()) add("plan.kit.no_harmony", "", "the plan has no HARMONY", "add one 4-bar HARMONY loop per section type and name it in its sections");
    bool bass = false, lead = false, harmonyPart = false;
    static const std::vector<std::string> harmonyRoles = {"pad", "piano", "chords", "strings", "arpeggio", "keys", "organ", "guitar"};
    for (const auto& t : doc.tracks) {
        const std::string role = lower(t.role.value_or(""));
        bass = bass || role == "bass";
        lead = lead || role == "lead" || role == "melody";
        harmonyPart = harmonyPart || std::find(harmonyRoles.begin(), harmonyRoles.end(), role) != harmonyRoles.end();
        if (role != "drums" && role != "percussion" && !t.registerLow)
            add("plan.kit.no_register", at(t.loc), "track '" + t.name + "' has no REGISTER", "give every non-drum TRACK a REGISTER band planned for the whole mix");
        auto avoid = [&](const std::optional<std::string>& engine, const std::string& where) {
            if (!engine) return;
            const auto& list = planAvoidEngines();
            if (std::find(list.begin(), list.end(), *engine) != list.end())
                add("plan.kit.avoid_engine", where, "track '" + t.name + "' uses engine " + *engine + ", which is on the avoid list",
                    "choose another engine for the role");
        };
        avoid(t.engine, at(t.loc));
        for (const auto& o : t.overrides) avoid(o.engine, at(t.loc));
        bool unrealised = t.follow.has_value() || t.variation.has_value();
        for (const auto& o : t.overrides) unrealised = unrealised || o.variation.has_value();
        if (unrealised && !directions)
            add("plan.kit.unrealised", at(t.loc), "track '" + t.name + "' uses FOLLOW or VARIATION, which are recorded but not realised",
                "create contrast with IN <SECTION> { ENGINE ...; DENSITY ...; MUTE } instead");
    }
    if (!bass) add("plan.kit.no_bass", "", "the plan has no BASS track", tuning ? "add a TRACK with ROLE BASS, INSTRUMENT " + tuning->bass.name + " and a REGISTER at or above " + theory::midiPitchName(tuning->bass.low)
                         : std::string("add a TRACK with ROLE BASS and a REGISTER at or above E1"));
    if (!lead) add("plan.kit.no_lead", "", "the plan has no LEAD track", "add a TRACK with ROLE LEAD and a REGISTER");
    if (!harmonyPart) add("plan.kit.no_harmony_part", "", "the plan has no harmony part", "add a PAD, PIANO, CHORDS, STRINGS or ARPEGGIO track");
    for (const auto& sec : doc.sections) {
        const std::string type = upper(sec.type.value_or(""));
        const bool edge = type == "INTRO" || type == "OUTRO";
        const bool okLength = sec.bars % 4 == 0 && sec.bars <= 16 && (sec.bars >= 8 || (edge && sec.bars == 4));
        if (!okLength)
            add("plan.kit.section_length", at(sec.loc), "section " + sec.name + " is " + std::to_string(sec.bars) + " bars",
                std::string("8 to 16 bars, a multiple of 4") + (edge ? " (4 allowed for an INTRO or OUTRO)" : ""));
        if (sec.energyTo && !directions)
            add("plan.kit.unrealised", at(sec.loc), "section " + sec.name + " uses ENERGY ... TO, which is recorded but not realised",
                "set one ENERGY per section");
        if (sec.harmony) {
            for (const auto& h : doc.harmonies) {
                if (h.name != *sec.harmony) continue;
                const int loop = harmonyBars(h.bars);
                if (loop > 0 && sec.bars % loop != 0)
                    add("plan.kit.loop_length", at(sec.loc),
                        "section " + sec.name + " (" + std::to_string(sec.bars) + " bars) does not divide by its HARMONY " + h.name + " loop of " +
                            std::to_string(loop) + " bars",
                        "make the section a multiple of " + std::to_string(loop) + " bars");
            }
        }
    }
    return out;
}

}  // namespace

const std::vector<std::string>& planKitRules() {
    static const std::vector<std::string> v = {"plan.kit.no_harmony", "plan.kit.no_bass", "plan.kit.no_lead", "plan.kit.no_harmony_part",
                                               "plan.kit.no_register", "plan.kit.section_length", "plan.kit.loop_length",
                                               "plan.kit.avoid_engine", "plan.kit.unrealised"};
    return v;
}

std::string planLintText(const mgl::LintReport& r, std::size_t maxFindings) {
    const std::size_t e = r.errors(), w = r.warnings();
    std::string out = "Lint report (MG-619): " + std::to_string(e) + (e == 1 ? " error, " : " errors, ") + std::to_string(w) +
                      (w == 1 ? " warning" : " warnings");
    std::size_t shown = 0;
    for (const auto& f : r.findings) {
        if (shown >= maxFindings) break;
        const std::string line = "\n" + mgl::formatLintFinding(f);
        if (out.size() + line.size() > kMaxPlanLintTextBytes - 200) break;
        out += line;
        ++shown;
    }
    if (shown < r.findings.size()) out += "\n(" + std::to_string(r.findings.size() - shown) + " more findings not shown)";
    for (const auto& [rule, why] : r.rulesSkipped) {
        const std::string line = "\nskipped " + rule + ": " + why;
        if (out.size() + line.size() > kMaxPlanLintTextBytes) break;
        out += line;
    }
    return out;
}

namespace {

}  // namespace

std::string_view llmPlanStatusName(LlmPlanStatus s) {
    switch (s) {
        case LlmPlanStatus::Proposed: return "proposed";
        case LlmPlanStatus::NeedsRepair: return "needs_repair";
        case LlmPlanStatus::Refused: return "refused";
        case LlmPlanStatus::ProviderFailed: return "provider_failed";
        case LlmPlanStatus::OfflineFallback: return "offline_fallback";
        case LlmPlanStatus::Uncertain: return "uncertain";
    }
    return "uncertain";
}

namespace {
std::optional<LlmPlanStatus> statusFromName(std::string_view n) {
    for (auto s : {LlmPlanStatus::Proposed, LlmPlanStatus::Refused, LlmPlanStatus::ProviderFailed, LlmPlanStatus::OfflineFallback})
        if (llmPlanStatusName(s) == n) return s;
    return std::nullopt;
}
}  // namespace

PlanProviderLabel labelOf(const ai::ModelProvider& p, std::string model) {
    return PlanProviderLabel{clip(p.name(), 64), ai::providerKindName(p.capabilities().kind), clip(model, 64), p.isMock()};
}

Json PlanProvenance::toJson() const {
    Json j = Json::object();
    j["source"] = Json(source);
    j["provider"] = Json(provider);
    j["providerKind"] = Json(providerKind);
    j["model"] = Json(model);
    j["mock"] = Json(mock);
    j["attempts"] = Json(attempts);
    j["repairTurns"] = Json(repairTurns);
    j["inputTokens"] = Json(inputTokens);
    j["outputTokens"] = Json(outputTokens);
    j["usageReported"] = Json(usageReported);
    Json d = Json::array();
    for (const auto& x : requestDigests) d.push(Json(x));
    j["requestDigests"] = d;
    j["replyHash"] = Json(replyHash);
    j["mglHash"] = Json(mglHash);
    j["draftHash"] = Json(draftHash);
    j["briefHash"] = Json(briefHash);
    j["fallbackReason"] = Json(fallbackReason);
    if (continuationTurns > 0) j["continuationTurns"] = Json(continuationTurns);  // MG-1128: only when sent
    if (personRepaired) j["personRepaired"] = Json(true);  // MG-624: only when set, so earlier records hash the same
    return j;
}

// ---------------- pure helpers ----------------

namespace {
std::atomic<int> sharedPlanPromptVersion{kPlanPromptVersionKit};
}  // namespace
int defaultPlanPromptVersion() { return sharedPlanPromptVersion.load(); }
ScopedPlanPromptDefaultForTests::ScopedPlanPromptDefaultForTests(int version) : before_(sharedPlanPromptVersion.exchange(version)) {}
ScopedPlanPromptDefaultForTests::~ScopedPlanPromptDefaultForTests() { sharedPlanPromptVersion.store(before_); }

ai::StructuredRequest llmPlanRequest(const PlanDraft& base, const std::string& model, int maxTokens, const std::vector<PlanReason>& repairReasons) {
    PlanPromptOptions v1;
    v1.version = kPlanPromptVersionMg593;
    v1.reasoning.clear();
    return llmPlanRequest(base, model, maxTokens, repairReasons, v1);
}

ai::StructuredRequest llmPlanRequest(const PlanDraft& base, const std::string& model, int maxTokens, const std::vector<PlanReason>& repairReasons,
                                     const PlanPromptOptions& options, const std::string& lintText) {
    PlanRepairPayload repair;
    repair.reasons = repairReasons;
    repair.lintText = lintText;
    return llmPlanRepairRequest(base, model, maxTokens, repair, options);
}

std::string planConflictSetText(const std::vector<PlanReason>& hard, const std::vector<PlanReason>& soft) {
    std::set<std::pair<std::string, std::string>> seen;
    std::string out;
    const auto add = [&](const std::vector<PlanReason>& v, const char* label) {
        std::size_t listed = 0, left = 0;
        for (const auto& r : v) {
            if (!seen.insert({r.code, r.where}).second) continue;
            if (listed >= kMaxPlanConflictLines) {
                ++left;
                continue;
            }
            ++listed;
            out += (out.empty() ? "" : "\n") + ("- " + std::string(label) + ": " + r.code + (r.where.empty() ? std::string() : " at " + r.where));
        }
        if (left > 0) out += (out.empty() ? "" : "\n") + ("... " + std::to_string(left) + " more " + label + " left out");
        return listed;
    };
    add(hard, "hard");
    if (add(soft, "soft") == 0) out += (out.empty() ? "" : "\n") + std::string("- soft: none");
    return out;
}

namespace {
std::string rejectedPlanQuote(const std::string& text) {
    if (trimmed(text).empty()) return "The reply held no MGL plan.";
    std::string body = clip(text, kMaxPlanRejectedQuoteBytes);
    const std::size_t left = text.size() - body.size();
    if (!body.empty() && body.back() != '\n') body += "\n";
    return "```\n" + body + "```" + (left > 0 ? "\n(" + std::to_string(left) + " bytes left out)" : std::string());
}
}  // namespace

namespace {
// MG-2708: the planner's own reasons as counterexamples: refusal reasons are hard, advice is soft.
std::vector<mgl::PlanCounterexample> planCounterexamplesOf(const PlanRepairPayload& repair) {
    std::vector<mgl::PlanCounterexample> out;
    for (const bool hard : {true, false}) {
        for (const PlanReason& reason : hard ? repair.reasons : repair.advisories) {
            mgl::PlanCounterexample c;
            c.type = mgl::counterexampleType(reason.code);
            c.hard = hard;
            c.code = reason.code;
            c.found = reason.message;
            c.required = reason.hint;
            // "line:column", or the name of a plan field
            const char* const end = reason.where.data() + reason.where.size();
            const auto line = std::from_chars(reason.where.data(), end, c.line);
            const bool colon = line.ec == std::errc() && line.ptr != end && *line.ptr == ':';
            if (!colon || std::from_chars(line.ptr + 1, end, c.column).ec != std::errc()) {
                c.line = c.column = 0;
                c.statement = reason.where;
            }
            out.push_back(std::move(c));
        }
    }
    return out;
}
}  // namespace

bool planRequestMarksDefaults(const PlanPromptOptions& options) {
    return options.markDefaults && isPlanPromptVersion(options.version) && options.version != kPlanPromptVersionMg593;
}

std::string planRequestBriefText(const PlanDraft& base, const PlanPromptOptions& options) {
    if (!planRequestMarksDefaults(options) || !(base.defaults.tempo || base.defaults.metre)) return planBriefText(base);
    // MG-1965: the brief with every value line present, then the mark after each line nobody chose. The lines follow the
    // prompt, so they are searched for after it.
    PlanDraft shown = base;
    shown.defaults.tempo = shown.defaults.metre = false;
    std::string text = planBriefText(shown);
    const auto mark = [&](bool nobodyChose, const std::string& line) {
        if (!nobodyChose) return;
        const std::size_t at = text.find(line, base.brief.prompt.size());
        if (at == std::string::npos) return;
        const std::size_t end = at + line.size();
        if (end == text.size() || text[end] == '\n') text.insert(end, kPlanDefaultMark);
    };
    mark(base.defaults.tempo, "Tempo: " + std::to_string(base.brief.tempoBpm) + " BPM");
    mark(base.defaults.metre, "Metre: " + meterText(base.brief.meterNumerator, base.brief.meterDenominator));
    return text;
}

ai::StructuredRequest llmPlanRepairRequest(const PlanDraft& base, const std::string& model, int maxTokens, const PlanRepairPayload& repair,
                                     const PlanPromptOptions& options) {
    const std::vector<PlanReason>& repairReasons = repair.reasons;
    const std::string& lintText = repair.lintText;
    const int version = isPlanPromptVersion(options.version) ? options.version : kPlanPromptVersionKit;
    ai::StructuredRequest r;
    r.model = model;
    r.system = systemPrompt(version);
    if (base.brief.layers != 0) r.system += "\n\n" + songLayersPrompt(base.brief.layers);  // MG-3538
    if (!base.brief.tuning.empty()) r.system += "\n\n" + songTuningPrompt(base.brief.tuning);
    if (options.lessons && version != kPlanPromptVersionMg593) r.system += "\n\n" + render("plan.lessons", 1, {});  // MG-1975
    if (options.grammar && version != kPlanPromptVersionMg593)  // MG-2709
        r.system += "\n\n" + render("plan.grammar", 1, {}) + mgl::mglGrammarEbnf();
    r.maxTokens = maxTokens > 0 ? maxTokens : planTokensForLayers(base.brief.layers);
    r.reasoning = ai::validReasoningSetting(options.reasoning) ? options.reasoning : std::string(kDefaultPlanReasoning);
    const std::string names = layerNamesText(base.brief);  // MG-3538
    std::string user = "Brief for the song session:\n" + planRequestBriefText(base, options) + (names.empty() ? names : "\n\n" + names);
    if (version != kPlanPromptVersionMg593 && base.defaults.planDecides) user += "\n\n" + render("plan.names.user", 1, {});  // MG-3553
    user += "\n\nReply with the MGL plan for this song only.";
    if (!repairReasons.empty()) {
        if (version == kPlanPromptVersionMg593) {
            std::string codes;
            for (const auto& x : repairReasons) codes += (codes.empty() ? "" : "\n") + ("- " + x.code + (x.where.empty() ? std::string() : " at " + x.where));
            user += "\n\n" + render("plan.repair", 1, {{"FAILED_CODES", codes}});
        } else {
            std::string checks;
            for (const auto& x : repairReasons)
                checks += (checks.empty() ? "" : "\n") + ("- " + x.code + " | " + x.where + " | " + x.message + " | required: " +
                                                          (x.hint.empty() ? std::string("a plan that passes this check") : x.hint));
            const std::string lint = lintText.empty() ? std::string("No lint report: the reply held no plan that loaded.") : lintText;
            // MG-1964: plan.repair v3 adds the hard/soft conflict set and the rejected plan as the model wrote it.
            user += "\n\n" + render("plan.repair", 3,
                                      {{"FAILED_CHECKS", checks},
                                       {"CONFLICT_SET", planConflictSetText(repairReasons, repair.advisories)},
                                       {"REJECTED_PLAN", rejectedPlanQuote(repair.rejectedMgl)},
                                       {"LINT_REPORT", lint}});
            if (options.counterexamples)
                user += "\n\n" + mgl::counterexamplesText(mgl::counterexampleSet(repair.rejectedMgl, planCounterexamplesOf(repair)));
        }
    }
    r.turns.push_back(ai::ChatTurn{"user", std::move(user), {}, {}});
    if (!options.grammarFormat.empty()) r.grammar = ai::mglDecodingGrammar(options.grammarFormat);  // MG-1254
    return r;
}

std::string llmPlanRequestDigest(const ai::StructuredRequest& req) {
    Json j = Json::object();
    j["model"] = Json(req.model);
    j["system"] = Json(req.system);
    j["maxTokens"] = Json(req.maxTokens);
    if (!req.reasoning.empty()) j["reasoning"] = Json(req.reasoning);  // MG-625: only when set (MG-593 digests unchanged)
    if (req.grammar) j["grammarSha256"] = Json(req.grammar->sha256);   // MG-1254: only when attached
    Json turns = Json::array();
    for (const auto& t : req.turns) {
        Json o = Json::object();
        o["role"] = Json(t.role);
        o["text"] = Json(t.text);
        turns.push(o);
    }
    j["turns"] = turns;
    return sha256Hex(j.dump());
}

std::optional<std::string> extractMgl(std::string_view reply) {
    // First fenced block whose body starts with the MGL header.
    std::size_t pos = 0;
    while ((pos = reply.find("```", pos)) != std::string_view::npos) {
        std::size_t lineEnd = reply.find_first_of("\r\n", pos);  // MG-1979: LF, CRLF or CR line ends
        if (lineEnd == std::string_view::npos) break;
        if (reply.substr(lineEnd, 2) == "\r\n") ++lineEnd;
        std::size_t close = reply.find("```", lineEnd + 1);
        if (close == std::string_view::npos) break;
        std::string body(reply.substr(lineEnd + 1, close - lineEnd - 1));
        if (trimmed(body).rfind("MGL", 0) == 0) return body;
        pos = close + 3;
    }
    // Otherwise from the first line that starts with the header.
    std::size_t start = 0;
    while (start <= reply.size()) {
        std::size_t end = reply.find_first_of("\r\n", start);
        std::string_view line = reply.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start);
        if (trimmed(line).rfind("MGL ", 0) == 0) {
            std::string rest(reply.substr(start));
            std::size_t fence = rest.find("```");
            if (fence != std::string::npos) rest.resize(fence);
            return rest;
        }
        if (end == std::string_view::npos) break;
        start = end + 1;
    }
    return std::nullopt;
}

std::string divergenceText(const PlanDivergence& d, const std::vector<PlanPart>& translation) {
    const bool tempo = d.field == kDivergenceTempo;
    const std::string unit = tempo ? " BPM" : "";
    const std::string part = tempo ? "tempo" : d.field == kDivergenceKey ? "key" : "metre";
    const bool chosen = std::none_of(translation.begin(), translation.end(), [&](const PlanPart& p) { return p.part == part && p.result == kPartDefault; });
    return "The plan proposes " + part + " " + d.plan + unit + (chosen ? "; your brief's " : "; you chose none, so ") + d.brief + unit +
           " is kept (choose the plan's value to use it).";
}

namespace {
bool parseMeter(const std::string& t, int& n, int& den) {
    const auto slash = t.find('/');
    if (slash == std::string::npos || slash == 0 || slash + 1 >= t.size()) return false;
    const std::string a = t.substr(0, slash), b = t.substr(slash + 1);
    if (a.size() > 2 || b.size() > 2 || a.find_first_not_of("0123456789") != std::string::npos || b.find_first_not_of("0123456789") != std::string::npos)
        return false;
    n = std::stoi(a);
    den = std::stoi(b);
    return true;
}
bool parseBpm(const std::string& t, int& bpm) {
    if (t.empty() || t.size() > 3 || t.find_first_not_of("0123456789") != std::string::npos) return false;
    bpm = std::stoi(t);
    return true;
}
}  // namespace

PlanDraft adoptPlanValue(const PlanDraft& draft, const PlanDivergence& d) {
    PlanDraft out = draft;
    if (d.field == kDivergenceTempo) {
        int bpm = 0;
        if (parseBpm(d.plan, bpm)) out.brief.tempoBpm = bpm;
    } else if (d.field == kDivergenceMeter) {
        int n = 0, den = 0;
        if (parseMeter(d.plan, n, den)) {
            out.brief.meterNumerator = n;
            out.brief.meterDenominator = den;
        }
    } else if (d.field == kDivergenceKey) {
        if (mgl::keySpecFromText(d.plan)) out.brief.key = d.plan;  // MG-1966
    }
    return out;
}

namespace {
// Whether the plan's value can be used: it can be read, and the plan editor would accept it.
bool planValueFits(const PlanDraft& draft, const PlanDivergence& d) {
    const PlanDraft next = adoptPlanValue(draft, d);
    if (!usesPlanValue(next, d)) return false;
    const auto errors = [](const PlanDraft& x) {
        const auto found = validatePlanDraft(x);
        return std::count_if(found.begin(), found.end(), [](const PlanDiagnostic& p) { return p.severity == PlanSeverity::Error; });
    };
    return errors(next) <= errors(draft);
}
}  // namespace

namespace {
// The draft's value of a field that can differ, as text; empty for a key field without text and for any other field.
std::string draftValue(const PlanDraft& draft, const std::string& field) {
    if (field == kDivergenceTempo) return std::to_string(draft.brief.tempoBpm);
    if (field == kDivergenceMeter) return meterText(draft.brief.meterNumerator, draft.brief.meterDenominator);
    if (field == kDivergenceKey) return trimmed(draft.brief.key);
    return {};
}

bool sameValue(const std::string& field, const std::string& a, const std::string& b) {
    if (a == b) return true;
    if (field != kDivergenceKey) return false;
    const auto x = planKeyFromText(a), y = planKeyFromText(b);
    return x.ok() && y.ok() && mgl::sameKey(x.value(), y.value());
}
}  // namespace

bool usesPlanValue(const PlanDraft& draft, const PlanDivergence& d) {
    const std::string value = draftValue(draft, d.field);
    return !value.empty() && sameValue(d.field, value, d.plan);
}

const std::vector<std::string>& acceptPlanValueFields() {
    static const std::vector<std::string> fields{kDivergenceTempo, kDivergenceMeter, kDivergenceKey};
    return fields;
}

Result<std::vector<PlanValueDecision>> planValueDecisions(const std::vector<PlanDivergence>& divergences, const std::vector<std::string>& accept) {
    const auto& known = acceptPlanValueFields();
    for (const auto& a : accept)
        if (std::find(known.begin(), known.end(), a) == known.end())
            return fail(kAcceptPlanValueFieldCode, "'" + clip(a, 32) + "' is not a plan value that can be accepted (tempo, meter, key); nothing was adopted");
    std::vector<PlanValueDecision> out;
    for (const auto& d : divergences) {
        const bool take = std::find(accept.begin(), accept.end(), d.field) != accept.end();
        out.push_back(PlanValueDecision{d.field, d.brief, d.plan, take ? kDecisionPlanAccepted : kDecisionBriefKept,
                                        take ? kDecisionSourceAccept : kDecisionSourceDefault});
    }
    return out;
}

PlanDraft applyPlanValueDecisions(const PlanDraft& draft, const std::vector<PlanDivergence>& divergences, std::vector<PlanValueDecision>& decisions) {
    PlanDraft out = draft;
    for (std::size_t i = 0; i < divergences.size() && i < decisions.size(); ++i) {
        const PlanDivergence backToBrief{divergences[i].field, divergences[i].plan, divergences[i].brief};
        const std::string own = draftValue(out, divergences[i].field);
        if (!own.empty() && !usesPlanValue(out, divergences[i]) && !usesPlanValue(out, backToBrief)) {  // MG-3988
            decisions[i].decision = kDecisionEditorValue;
            decisions[i].source = kDecisionSourceEditor;
            decisions[i].value = own;
            continue;
        }
        if (!usesPlanValue(out, backToBrief)) out = adoptPlanValue(out, backToBrief);
        if (decisions[i].decision != kDecisionPlanAccepted) continue;
        PlanDraft next = adoptPlanValue(out, divergences[i]);
        if (!usesPlanValue(next, divergences[i])) {
            decisions[i].decision = kDecisionBriefKept;
            decisions[i].source = kDecisionSourceInvalid;
            continue;
        }
        out = std::move(next);
    }
    return out;
}

Json planValueDecisionsJson(const std::vector<PlanValueDecision>& decisions) {
    Json a = Json::array();
    for (const auto& d : decisions) {
        Json o = Json::object();
        o["field"] = d.field;
        o["brief"] = d.brief;
        o["plan"] = d.plan;
        o["decision"] = d.decision;
        o["source"] = d.source;
        if (!d.value.empty()) o["value"] = d.value;  // MG-3988
        a.push(o);
    }
    return a;
}

std::vector<PlanValueDecision> planValueDecisionsFromJson(const Json& a) {
    std::vector<PlanValueDecision> out;
    if (!a.isArray()) return out;
    for (const auto& d : a.asArray())
        if (d.isObject())
            out.push_back(PlanValueDecision{d["field"].asString(), d["brief"].asString(), d["plan"].asString(), d["decision"].asString(),
                                            d["source"].asString(), d["value"].isString() ? d["value"].asString() : std::string()});
    return out;
}

PlanCheckOptions repairCheckOptions(std::vector<std::string> artistDenyList) {
    PlanCheckOptions options;
    options.artistDenyList = std::move(artistDenyList);
    return options;
}

LlmPlanCheck checkLlmPlanReply(std::string_view reply, const PlanDraft& base) { return checkLlmPlanReply(reply, base, PlanCheckOptions{}); }

LlmPlanCheck checkLlmPlanReply(std::string_view reply, const PlanDraft& base, const PlanCheckOptions& options) {
    LlmPlanCheck out;
    if (reply.size() > kMaxLlmPlanReplyBytes) {
        addCheckReason(out, "plan.llm.too_large", "", "The reply is larger than 64 KiB.");
        return out;
    }
    if (trimmed(reply).empty()) {
        addCheckReason(out, "plan.llm.empty", "", "The reply is empty.");
        return out;
    }
    auto text = extractMgl(reply);
    if (!text) {
        addCheckReason(out, "plan.llm.no_mgl", "", "The reply contains no MGL plan (no line starting with 'MGL 1').");
        return out;
    }
    out.mgl = *text;
    out.sentMgl = *text;
    // MG-1977: artist, band and song names of the owner's list and imitation phrases refuse the plan before it is adopted.
    for (const auto& hit : scanPlanForArtists(*text, options.artistDenyList))
        addCheckReason(out, kPlanArtistReferenceCode, "line " + std::to_string(hit.line),
                  "the plan names a listed artist, band or song or asks for an imitation ('" + hit.matched + "')",
                  "remove artist, band and song names and imitation phrases; write original music");
    auto check = mgl::checkPlan(*text);
    std::vector<PlanPart> added;  // MG-3546 amendment 001: a forgotten line costs no second request; the registered runs stay as they were
    if (check.document && base.defaults.planDecides) {
        AddedLines more = addForgottenLines(*text, *check.document, base.brief);
        if (!more.said.empty()) {
            auto again = mgl::checkPlan(more.mgl);
            if (again.document) {
                out.mgl = std::move(more.mgl);
                check = std::move(again);
                added = std::move(more.said);
            }
        }
    }
    for (const auto& d : check.diagnostics) {
        if (d.severity != mgl::Severity::Error) continue;
        std::string where = d.location.known() ? std::to_string(d.location.line) + ":" + std::to_string(d.location.column) : d.path;
        const bool undeclaredHarmony = d.code == "mgl.sem.unknown_reference" && d.message.rfind("unknown harmony ", 0) == 0;
        const bool listNames = undeclaredHarmony && check.document && base.defaults.planDecides;  // MG-3553: not in the registered runs
        addCheckReason(out, d.code, where, d.message, listNames ? undeclaredHarmonyHint(d.hint, *check.document) : d.hint);
    }
    // MG-625: the MG-619 lint report of every plan that loaded, and the kit rule findings.
    std::vector<PlanReason> lintErrors, kit;
    if (check.document) {
        mgl::LintReport lint = mgl::lintPlan(*check.document);
        for (auto& f : lint.findings)
            if (f.tooLow)
                if (const std::string tuned = lowNotesHint(*check.document, f.track, base.brief); !tuned.empty()) f.hint = tuned;
        out.linted = true;
        out.lintErrors = lint.errors();
        out.lintWarnings = lint.warnings();
        out.lintText = planLintText(lint);
        for (const auto& f : lint.findings) {
            const std::string where = f.location.known() ? at(f.location) : f.path;
            if (f.severity == mgl::Severity::Error) addReason(lintErrors, f.rule, where, f.message, f.hint);
            else addReason(out.advisories, f.rule, where, f.message, f.hint);
        }
        kit = kitFindings(*check.document, theory::findLowTuning(base.brief.tuning), options.promptVersion);
        for (const auto& k : kit)
            if (out.advisories.size() < kMaxLlmPlanReasons) out.advisories.push_back(k);
        if (base.brief.layers != 0)
            for (const auto& f : songLayerFindings(*check.document)) addReason(out.advisories, f.code, f.where, f.message, f.hint);
    }
    const auto addPolicy = [&]() {
        if (options.lintErrorsRefuse)
            for (const auto& r : lintErrors) addCheckReason(out, r.code, r.where, r.message, r.hint);
        if (options.enforceKit)
            for (const auto& r : kit) addCheckReason(out, r.code, r.where, r.message, r.hint);
    };
    if (!check.ok() || !check.document) {
        if (out.reasons.empty()) addCheckReason(out, "mgl.invalid", "", "The MGL plan does not validate.");
        addPolicy();
        return out;
    }
    const mgl::Document& doc = *check.document;
    out.flags = check.flags;  // MG-1982: from the one compile of the check
    if (doc.sections.empty()) {
        addCheckReason(out, "plan.llm.no_sections", "", "The plan has no SECTION statement.");
        return out;
    }
    PlanDraft d = base;  // the person's brief (tempo and metre included), kinds and constraints stay
    if (doc.title && !trimmed(*doc.title).empty()) d.name = clip(trimmed(*doc.title), kMaxPlanNameBytes);
    // MG-1966: a key the brief states is compared like tempo and metre (never silently replaced); a brief without a key
    // takes the plan's, as before.
    const bool briefStatesKey = !d.brief.key.empty();
    if (d.brief.key.empty() && doc.key) d.brief.key = clip(doc.key->tonic + " " + doc.key->mode, kMaxPlanFieldBytes);
    // Research mismatch item 11b: the plan's TEMPO and METER are compared with the brief, never silently adopted. MG-1280
    // amendment 001: a value that nobody chose is the plan's to decide, and the note says so.
    PlanDraft wanted = base;  // the brief, with the values the plan decided
    std::vector<std::string> decidedByPlan;
    const auto compareValue = [&](const PlanDivergence& difference, bool nobodyChose, const char* part) {
        if (nobodyChose && base.defaults.planDecides && planValueFits(wanted, difference)) {
            wanted = adoptPlanValue(wanted, difference);
            decidedByPlan.push_back(part);
        } else {
            out.divergences.push_back(difference);
        }
    };
    if (!doc.tempos.empty()) {
        const int bpm = static_cast<int>(doc.tempos.front().bpm + 0.5);
        if (bpm != d.brief.tempoBpm)
            compareValue(PlanDivergence{kDivergenceTempo, std::to_string(d.brief.tempoBpm), std::to_string(bpm)}, base.defaults.tempo, "tempo");
    }
    if (!doc.meters.empty()) {
        const int n = doc.meters.front().numerator, den = doc.meters.front().denominator;
        if (n != d.brief.meterNumerator || den != d.brief.meterDenominator)
            compareValue(PlanDivergence{kDivergenceMeter, meterText(d.brief.meterNumerator, d.brief.meterDenominator), meterText(n, den)},
                         base.defaults.metre, "metre");
    }
    if (briefStatesKey && doc.key) {
        const auto briefKey = mgl::keySpecFromText(d.brief.key);
        if (briefKey && !mgl::sameKey(*briefKey, *doc.key))
            compareValue(PlanDivergence{kDivergenceKey, d.brief.key, clip(doc.key->tonic + " " + doc.key->mode, kMaxPlanFieldBytes)}, false, "key");
    }
    d.brief.tempoBpm = wanted.brief.tempoBpm;
    d.brief.meterNumerator = wanted.brief.meterNumerator;
    d.brief.meterDenominator = wanted.brief.meterDenominator;
    // MG-1978: the length the song will have (the tempo and metre the draft keeps) against a length the brief states.
    if (base.brief.targetSeconds > 0) {
        mgl::Document basis = doc;
        if (basis.tempos.empty()) basis.tempos.insert(basis.tempos.begin(), mgl::TempoStmt{});
        basis.tempos.front().bpm = d.brief.tempoBpm;
        if (basis.meters.empty()) basis.meters.insert(basis.meters.begin(), mgl::MeterStmt{});
        basis.meters.front().numerator = d.brief.meterNumerator;
        basis.meters.front().denominator = d.brief.meterDenominator;
        if (const auto fit = mgl::planLengthFit(basis, base.brief.targetSeconds); fit && !fit->fits) out.lengthFit = fit;
    }
    out.translation = planTranslation(wanted, doc);  // MG-1982
    for (auto& row : out.translation)
        if (std::find(decidedByPlan.begin(), decidedByPlan.end(), row.part) != decidedByPlan.end()) {
            row.brief.clear();
            row.result = kPartPlanUsed;
        }
    if (base.defaults.planDecides)
        for (auto& row : sharedChannelRows(doc)) added.push_back(std::move(row));
    out.translation.insert(out.translation.begin(), added.begin(), added.end());
    d.sections.clear();
    d.defaults.sections = false;  // they are the plan's from here on
    for (const auto& s : doc.sections) d.sections.push_back(PlanSection{s.name, s.bars});
    for (const auto& p : validatePlanDraft(d))
        if (p.severity == PlanSeverity::Error) addCheckReason(out, p.code, p.field, p.message);
    addPolicy();
    if (!out.reasons.empty()) return out;
    out.ok = true;
    out.draft = std::move(d);
    return out;
}

std::string planStopCode(const ai::StructuredResponse& reply) {
    switch (reply.stopReason) {
        case ai::StopReason::MaxTokens: return kPlanStopMaxTokens;
        case ai::StopReason::ContextWindowExceeded: return kPlanStopContextWindow;
        case ai::StopReason::Refusal: return kPlanStopRefusal;
        case ai::StopReason::PauseTurn: return kPlanStopPauseTurn;
        default: return {};
    }
}

// ---------------- durable planner ----------------

SongSessionPlanner::SongSessionPlanner(ws::WorkspaceService& song, ws::IdGenerator& ids, Clock clock)
    : song_(&song), ids_(&ids), clock_(std::move(clock)) {}

ws::UtcTime SongSessionPlanner::now() const {
    if (clock_) return clock_();
    return ws::UtcTime{std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count()};
}

namespace {

// MG-1980: the rejected reply that a repair request answers (turn, its refusal codes, the text as written).
struct RejectedTurnRecord {
    int turn = 0;
    std::vector<std::string> codes;
    int droppedCodes = 0;
    std::string text;  // "" when the reply held no plan
};

RejectedTurnRecord rejectedTurnOf(int turn, const std::vector<PlanReason>& reasons, int dropped, const std::string& text) {
    RejectedTurnRecord r;
    r.turn = turn;
    for (const auto& x : reasons) r.codes.push_back(x.code);
    r.droppedCodes = dropped;
    r.text = text;
    return r;
}

// One request event in its own transaction; returns the event id text. MG-1980: a repair request also records the
// rejected turn it answers, with the rejected text as a local-only Draft blob in the same transaction.
Result<std::string> recordRequest(ws::WorkspaceService& song, ws::IdGenerator& ids, ws::UtcTime at, const std::string& attempt, int turn,
                                  const std::string& digest, const std::string& briefHash, const PlanProviderLabel& who, bool continuation = false,
                                  bool defaultsMarked = false, const ai::StructuredRequest* request = nullptr,
                                  const RejectedTurnRecord* rejected = nullptr, const std::string& retryOf = {}) {
    if (song.readOnly()) return fail("ws.service.read_only", "the workspace is open read-only; nothing was sent");
    auto eid = ids.next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    Json p = Json::object();
    p["schema"] = Json(kLlmPlanEventSchema);
    p["attempt"] = Json(attempt.empty() ? eid.value().str() : attempt);
    p["turn"] = Json(turn);
    p["requestDigest"] = Json(digest);
    p["briefHash"] = Json(clip(briefHash, 128));
    p["provider"] = Json(clip(who.provider, 64));
    p["providerKind"] = Json(clip(who.providerKind, 64));
    p["model"] = Json(clip(who.model, 64));
    p["mock"] = Json(who.mock);
    if (request && request->grammar) {  // MG-1254: the record says which grammar held the reply
        ai::GrammarDecodingRecord g;
        g.constrained = ai::GrammarConstrained::On;
        g.grammarId = request->grammar->id;
        g.grammarSha256 = request->grammar->sha256;
        p["grammarDecoding"] = ai::grammarRecordToJson(g);
    }
    if (continuation) p["kind"] = Json("continuation");  // MG-1128 (absent on first and repair requests)
    if (!retryOf.empty()) {  // MG-1316: the person's retry of a rate-limited attempt (absent on every other request)
        p["kind"] = Json("retry");
        p["retryOf"] = Json(clip(retryOf, 128));
    }
    if (defaultsMarked) p["defaultsMarked"] = Json(true);  // MG-1965 (absent when the request carried no marks)
    if (rejected) {
        Json r = Json::object();
        r["turn"] = Json(rejected->turn);
        Json codes = Json::array();
        for (std::size_t i = 0; i < rejected->codes.size() && i < kMaxLlmPlanReasons; ++i) codes.push(Json(rejected->codes[i]));
        r["codes"] = codes;
        if (rejected->droppedCodes > 0) r["codes_dropped"] = Json(rejected->droppedCodes);
        if (rejected->text.empty()) r["no_plan"] = Json(true);
        p["rejected"] = r;
        if (!rejected->text.empty()) p[kLocalOnlyDraftField] = Json(ws::contentHash(ws::BlobKind::Draft, rejected->text));
    }
    auto tx = song.store().write();
    if (!tx.ok()) return mapTxError(tx.error());
    auto& w = *tx.value();
    if (rejected && !rejected->text.empty())
        if (auto put = w.writeBlobs().put(ws::BlobKind::Draft, rejected->text); !put.ok()) return put.error();
    if (auto s = w.appendEvent(ws::EventRecord{eid.value(), kLlmPlanRequestEvent, song.info().id.str(), p.dump(), at}); !s.ok()) return s.error();
    if (auto s = w.commit(); !s.ok()) return mapTxError(s.error());
    return attempt.empty() ? eid.value().str() : attempt;
}

}  // namespace

Result<PlanAsk> SongSessionPlanner::begin(const PlanDraft& base, std::string briefHash, const PlanProviderLabel& who, int maxTokens) {
    // MG-4338: the brief and the plan belong to this song, so its private marks count for every request of this attempt.
    const ai::SongContent content = ai::SongContent::askedIn(song_->privateMarksSource());
    if (auto no = ai::privateRefusal(content)) return *no;
    PlanAsk ask;
    ask.base = base;
    ask.briefHash = std::move(briefHash);
    ask.who = who;
    ask.options = options_;
    ask.request = llmPlanRequest(base, who.model, maxTokens, {}, ask.options);
    ask.request.content = content;
    if (auto no = ai::privateWords(ask.request)) return *no;  // before the request is recorded
    ask.digest = llmPlanRequestDigest(ask.request);
    {  // MG-5313: an earlier request without an answer may stand in the part that can't be read
        auto rd = song_->store().read();
        if (!rd.ok()) return rd.error();
        if (auto had = historyFrom(*rd.value()); !had.ok()) return had.error();
        if (auto s = rd.value()->whole(); !s.ok()) return s.error();
    }
    auto id = recordRequest(*song_, *ids_, now(), "", 1, ask.digest, ask.briefHash, who, false, planRequestMarksDefaults(ask.options), &ask.request);
    if (!id.ok()) return id.error();
    ask.attempt = id.value();
    ask.digests.push_back(ask.digest);
    return ask;
}

bool planAttemptRateLimited(const PlanAttemptView& a) {
    return a.status == LlmPlanStatus::ProviderFailed &&
           (a.failureKind == ai::failureKindName(ai::FailureKind::RateLimited) || a.failureCode == ai::kRateLimitWaitCode);
}

bool planTextCanBeRepaired(const PlanAttemptView& a) {
    return a.status == LlmPlanStatus::Refused || (a.status == LlmPlanStatus::ProviderFailed && !a.refusedMglHash.empty());
}

namespace {
// MG-5293 (plan.md, Designs 3 and 5): chooses the text that the song keeps of an attempt that ends without a usable plan, and returns
// the words that it doesn't cover. `first` are the words before this reply when they aren't in a repair's record; `last` are this
// reply's words, with the cut-off part `cutText` that it continues.
std::string keepUnusedWords(const PlanAsk& ask, const ai::StructuredResponse& reply, const std::string& cutText, const std::string& first,
                            LlmPlanOutcome& out) {
    const std::string last = cutText + ai::answerForThePerson(reply);
    const bool otherModel = ai::answeredByOtherModel(reply);  // MG-4969 has chosen already
    bool showFirst = !first.empty(), showLast = false;
    const auto keep = [&out](std::string_view words, bool whole) {  // a part, or a text joined from parts, only when the checks pass
        if (trimmed(words).empty()) return false;
        if (!whole && !ai::partMayBeKept(words)) {
            out.partRefused = true;
            return false;
        }
        out.refusedMgl = clip(whole ? words : ai::withoutHalfCharacter(words), kMaxLlmPlanReplyBytes);
        if (words.size() > kMaxLlmPlanReplyBytes) out.keptPart = kKeptBeginning;
        return true;
    };
    if (!otherModel && !cutText.empty() && !out.refusedMgl.empty() && !ai::partMayBeKept(last)) {
        out.refusedMgl.clear();  // joined from two parts, and only the whole shows what a check refuses
        out.partRefused = true;
        showLast = true;
    } else if (!out.refusedMgl.empty()) {
        if (otherModel && last.empty()) out.keptPart = kKeptEarlierPlan;
        if (otherModel && last.size() > kMaxLlmPlanReplyBytes) out.keptPart = kKeptBeginning;
        showLast = !out.keptPart.empty();
    } else if (!ask.rejectedText.empty()) {
        out.refusedMgl = ask.rejectedText;
        out.keptPart = kKeptEarlierPlan;
        showLast = true;
    } else {
        const bool never = reply.isolationDenied || reply.refusedRaw;
        const bool whole = reply.ok && cutText.empty() && planStopCode(reply).empty();
        if (keep(never ? cutText : last, whole)) {
            showLast = never || out.keptPart == kKeptBeginning;
        } else {
            showLast = true;
            if (keep(first, false)) showFirst = out.keptPart == kKeptBeginning;
        }
    }
    std::string left = showFirst ? first : std::string();
    if (showLast && !trimmed(last).empty()) left += (left.empty() ? "" : "\n\n") + last;
    return left;
}
}  // namespace

Result<PlanAsk> SongSessionPlanner::retryRateLimited(std::string_view failedAttempt, const PlanDraft& base, const PlanProviderLabel& who,
                                                     int maxTokens) {
    auto h = [&]() -> Result<std::vector<PlanAttemptView>> {
        auto rd = song_->store().read();
        if (!rd.ok()) return rd.error();
        auto had = historyFrom(*rd.value());
        if (auto s = rd.value()->whole(); had.ok() && !s.ok()) return s.error();  // MG-5313: a later attempt may stand there
        return had;
    }();
    if (!h.ok()) return h.error();
    if (h.value().empty() || h.value().back().attempt != failedAttempt)
        return fail("orch.llmplan.not_rate_limited", "only the newest plan attempt can be retried; nothing was sent");
    const PlanAttemptView failed = h.value().back();
    if (!planAttemptRateLimited(failed))
        return fail("orch.llmplan.not_rate_limited", "the newest plan attempt did not end rate limited; nothing was sent");
    if (who.provider != failed.provenance.provider || who.model != failed.provenance.model)
        return fail("orch.llmplan.retry_provider", "the rate-limited request went to " + failed.provenance.provider + " (" +
                                                       failed.provenance.model + "); the current connection is " + who.provider + " (" + who.model +
                                                       "); nothing was sent");
    const ai::SongContent content = ai::SongContent::askedIn(song_->privateMarksSource());
    if (auto no = ai::privateRefusal(content)) return *no;
    PlanAsk ask;
    ask.base = base;
    ask.briefHash = failed.provenance.briefHash;
    ask.who = who;
    ask.options = options_;
    ask.request = llmPlanRequest(base, who.model, maxTokens, {}, ask.options);
    ask.request.content = content;
    if (auto no = ai::privateWords(ask.request)) return *no;
    ask.digest = llmPlanRequestDigest(ask.request);
    if (failed.provenance.requestDigests.empty() || ask.digest != failed.provenance.requestDigests.front())
        return fail("orch.llmplan.retry_changed", "the plan request would differ from the rate-limited one; nothing was sent");
    auto id = recordRequest(*song_, *ids_, now(), "", 1, ask.digest, ask.briefHash, who, false, planRequestMarksDefaults(ask.options), &ask.request,
                            nullptr, failed.attempt);
    if (!id.ok()) return id.error();
    ask.attempt = id.value();
    ask.digests.push_back(ask.digest);
    return ask;
}

Result<PlanStep> SongSessionPlanner::receive(PlanAsk& ask, const ai::StructuredResponse& reply) {
    if (ask.finished) return fail("orch.llmplan.state", "this plan attempt already has its result");
    ask.replyRefused = false;
    const std::string before = ask.repairTurns > 0 && ask.rejectedMgl.empty() ? ask.unstoredText : std::string();  // MG-5293
    if (const std::string words = ai::answerForThePerson(reply); !words.empty()) {  // MG-5292: before anything is stored
        if (!ask.continuation && !ask.unstoredText.empty()) ask.unstoredText += "\n\n";
        ask.unstoredText += words;
    }
    if (reply.usage.reported) {
        ask.inputTokens += reply.usage.inputTokens;
        ask.outputTokens += reply.usage.outputTokens;
    } else if (reply.failure.code != kPlanLocked) {  // MG-4740: a request that was not sent used nothing
        ask.usageReported = false;
    }
    LlmPlanOutcome out;
    out.attempt = ask.attempt;
    PlanProvenance& pv = out.provenance;
    pv.source = kPlanSourceModel;
    pv.provider = ask.who.provider;
    pv.providerKind = ask.who.providerKind;
    pv.model = !reply.model.empty() ? clip(reply.model, 64) : ask.who.model;
    pv.mock = ask.who.mock || reply.isMock;
    pv.attempts = static_cast<int>(ask.digests.size());
    pv.repairTurns = ask.repairTurns;
    pv.continuationTurns = ask.continuationTurns;
    pv.inputTokens = ask.usageReported ? ask.inputTokens : 0;
    pv.outputTokens = ask.usageReported ? ask.outputTokens : 0;
    pv.usageReported = ask.usageReported;
    pv.requestDigests = ask.digests;
    pv.briefHash = ask.briefHash;
    if (reply.ok) pv.replyHash = sha256Hex(ask.continuation ? ask.cutText + reply.text : reply.text);  // MG-1128: the joined reply

    // MG-1128: the joined text of a continued reply (the cut-off part, then the continuation).
    const bool continued = ask.continuation;
    const std::string cutText = std::exchange(ask.cutText, {});
    const std::string replyText = continued ? cutText + reply.text : reply.text;
    ask.continuation = false;
    const std::string stopCode = planStopCode(reply);
    // MG-1254: a constrained reply is not continued: the grammar describes a whole plan, not the rest of one.
    const bool canContinue = continuation_.enabled && !ask.request.grammar && ask.repairTurns == 0 && ask.continuationTurns < kMaxLlmPlanContinuationTurns && reply.ok &&
                             reply.stopReason == ai::StopReason::MaxTokens && reply.text.find_first_not_of(" \t\r\n") != std::string::npos;
    const auto mayAskAgain = [this] { return !mayAskAgain_ || mayAskAgain_(); };  // MG-4740
    if (canContinue && mayAskAgain()) {
        // One continuation: the conversation so far (the cut-off reply as the model's turn) plus one continue turn,
        // with the plan limit; its worst case is reserved before it is recorded and handed out.
        ai::StructuredRequest next = ask.request;
        next.turns.push_back(ai::ChatTurn{"assistant", reply.text, {}, {}});
        next.turns.push_back(ai::ChatTurn{"user", kPlanContinueText, {}, {}});
        std::optional<std::string> refused;
        if (continuation_.reserve) refused = continuation_.reserve(next);
        if (!refused) {
            const std::string digest = llmPlanRequestDigest(next);
            auto rec = recordRequest(*song_, *ids_, now(), ask.attempt, ask.turn + 1, digest, ask.briefHash, ask.who, true,
                                     planRequestMarksDefaults(ask.options));
            if (!rec.ok()) return rec.error();
            ask.turn += 1;
            ask.continuationTurns += 1;
            ask.continuation = true;
            ask.cutText = reply.text;
            ask.request = std::move(next);
            ask.digest = digest;
            ask.digests.push_back(digest);
            PlanStep step;
            step.status = LlmPlanStatus::NeedsRepair;  // send ask.request (the continuation) next
            return step;
        }
        out.status = LlmPlanStatus::ProviderFailed;
        out.failureKind = ai::failureKindName(ai::FailureKind::LimitExceeded);
        out.failureCode = kPlanStopReserve;
        out.reasons.push_back(PlanReason{kPlanStopReserve, "continuation", clip(*refused, kMaxLlmPlanReasonBytes), {}});
    } else if (ai::answeredByOtherModel(reply)) {
        // MG-4969: a plan of another model was paid for: kept as a refused plan, which the person can read and repair.
        const std::string text = cutText + reply.refusedText;
        const bool tooLong = text.size() > kMaxLlmPlanReplyBytes, repair = ask.repairTurns > 0;
        std::string why = reply.failure.message;
        if (tooLong) why += ". The plan is larger than 64 KiB, so only its beginning is kept";
        if (repair) why += text.empty() ? ". The plan before the repair is kept" : ". The answer to the repair request is kept, not the plan before it";
        out.status = LlmPlanStatus::Refused;
        out.reasons.push_back(PlanReason{reply.failure.code, "", clip(why, kMaxLlmPlanReasonBytes), {}});
        out.refusedMgl = tooLong ? clip(text, kMaxLlmPlanReplyBytes) : text.empty() ? (repair ? ask.rejectedText : std::string()) : extractMgl(text).value_or(text);
    } else if (!stopCode.empty()) {
        // MG-1128: one code per stop reason (an empty max-token reply is provider.max_tokens too, never
        // response.truncated, and a second cut after the continuation ends the attempt the same way).
        out.status = LlmPlanStatus::ProviderFailed;
        out.failureKind = reply.stopReason == ai::StopReason::Refusal ? "refusal" : "incomplete";
        out.failureCode = stopCode;
    } else if (!reply.ok && reply.failure.code == kPlanLocked && ask.repairTurns > 0) {
        // MG-4740: the repair request was recorded and then not sent. The answer that was paid for stays, refused as it was.
        out.status = LlmPlanStatus::Refused;
        out.reasons = ask.rejectedReasons;
        out.droppedReasons = ask.rejectedDropped;
        if (out.reasons.size() >= kMaxLlmPlanReasons) {
            out.reasons.resize(kMaxLlmPlanReasons - 1);
            ++out.droppedReasons;
        }
        out.reasons.push_back(PlanReason{kPlanLocked, "repair", clip("the repair request was not sent: " + reply.failure.message, kMaxLlmPlanReasonBytes), {}});
        out.refusedMgl = ask.rejectedText;
    } else if (!reply.ok) {
        out.status = LlmPlanStatus::ProviderFailed;
        out.failureKind = ai::failureKindName(reply.failure.kind);
        out.failureCode = clip(reply.failure.code, 64);
    } else {
        // MG-625: lint errors of a model reply are sent back (kit prompt); kit findings only when enforced.
        auto check = checkLlmPlanReply(replyText, ask.base,
                                       PlanCheckOptions{ask.options.version != kPlanPromptVersionMg593, ask.options.enforceKit, artistDenyList_, ask.options.version});
        ask.replyRefused = !check.ok;  // MG-4363
        if (check.ok) {
            out.status = LlmPlanStatus::Proposed;
            out.draft = std::move(check.draft);
            out.mgl = std::move(check.mgl);
            out.divergences = std::move(check.divergences);
            out.lengthFit = check.lengthFit;  // MG-1978
            out.flags = std::move(check.flags);  // MG-1982: accepted with its flags, no further request
            out.translation = std::move(check.translation);
            if (ask.repairTurns > 0) out.repair = repairReport(ask.rejectedReasons, ask.rejectedMgl, check.sentMgl);
        } else if (ask.repairTurns < kMaxLlmPlanRepairTurns && mayAskAgain()) {
            // One repair turn: the new request is recorded before it is handed back for sending.
            // MG-1964: the full payload (reasons hard, advisories soft, the rejected plan as written, the lint report).
            ai::StructuredRequest next = llmPlanRepairRequest(ask.base, ask.who.model, ask.request.maxTokens,
                                                        PlanRepairPayload{check.reasons, check.advisories, check.sentMgl, check.lintText}, ask.options);
            next.content = ask.request.content;
            const std::string digest = llmPlanRequestDigest(next);
            const RejectedTurnRecord rejected = rejectedTurnOf(ask.turn, check.reasons, check.droppedReasons, check.sentMgl);  // MG-1980
            auto rec = recordRequest(*song_, *ids_, now(), ask.attempt, ask.turn + 1, digest, ask.briefHash, ask.who, false,
                                     planRequestMarksDefaults(ask.options), &next, &rejected);
            if (!rec.ok()) return rec.error();
            ask.turn += 1;
            ask.repairTurns += 1;
            if (check.sentMgl == ask.unstoredText) ask.unstoredText.clear();  // MG-5292: the repair's record holds all of it
            ask.rejectedMgl = check.sentMgl;  // MG-1982
            ask.rejectedText = check.mgl;     // MG-4740
            ask.rejectedReasons = check.reasons;
            ask.rejectedDropped = check.droppedReasons;  // MG-4740
            ask.request = std::move(next);
            ask.digest = digest;
            ask.digests.push_back(digest);
            PlanStep step;
            step.status = LlmPlanStatus::NeedsRepair;
            return step;
        } else {
            out.status = LlmPlanStatus::Refused;
            out.reasons = std::move(check.reasons);
            out.droppedReasons = check.droppedReasons;  // MG-1980
            out.mgl.clear();
            out.refusedMgl = std::move(check.mgl);  // MG-624: the text the reasons point into (bounded by the reply limit)
        }
    }
    ask.finished = true;
    std::string left;  // MG-5293
    if (keepUnusedText_ && out.status != LlmPlanStatus::Proposed) left = keepUnusedWords(ask, reply, cutText, before, out);
    auto stored = storeResult(ask.attempt, std::move(out));
    if (!stored.ok()) return stored.error();
    ask.unstoredText = std::move(left);
    PlanStep step;
    step.status = stored.value().status;
    step.outcome = std::move(stored).take();
    return step;
}

Result<LlmPlanOutcome> SongSessionPlanner::storeResult(const std::string& attempt, LlmPlanOutcome out) {
    if (song_->readOnly()) return fail("ws.service.read_only", "the workspace is open read-only; nothing was stored");
    auto eid = ids_->next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    out.attempt = attempt.empty() ? eid.value().str() : attempt;
    const bool hasPlan = out.status == LlmPlanStatus::Proposed || out.status == LlmPlanStatus::OfflineFallback;
    const std::string draftBytes = hasPlan ? planDraftToJson(out.draft).dump() : std::string();
    if (hasPlan) {
        out.provenance.mglHash = ws::contentHash(ws::BlobKind::Brief, out.mgl);
        out.provenance.draftHash = ws::contentHash(ws::BlobKind::Brief, draftBytes);
    }
    Json p = Json::object();
    p["schema"] = Json(kLlmPlanEventSchema);
    p["attempt"] = Json(out.attempt);
    p["status"] = Json(llmPlanStatusName(out.status));
    p["reasons"] = reasonsToJson(out.reasons);
    p["provenance"] = out.provenance.toJson();
    if (hasPlan && !out.divergences.empty()) p["divergences"] = divergencesToJson(out.divergences);  // item 11b
    if (hasPlan) putPlanReports(p, out);  // MG-1982
    const bool keepRefused = !hasPlan && !out.refusedMgl.empty();  // MG-5293: a failed attempt has one only with setKeepUnusedText
    if (keepRefused) p[kLocalOnlyDraftField] = Json(ws::contentHash(ws::BlobKind::Draft, out.refusedMgl));
    if (keepRefused && !out.keptPart.empty()) p[kKeptPartField] = Json(out.keptPart);
    if (out.status == LlmPlanStatus::Refused && out.droppedReasons > 0) p["reasons_dropped"] = Json(out.droppedReasons);  // MG-1980
    if (out.status == LlmPlanStatus::ProviderFailed) {
        Json f = Json::object();
        f["kind"] = Json(out.failureKind);
        f["code"] = Json(out.failureCode);
        p["failure"] = f;
    }
    auto tx = song_->store().write();
    if (!tx.ok()) return mapTxError(tx.error());
    auto& w = *tx.value();
    if (hasPlan) {
        if (auto put = w.writeBlobs().put(ws::BlobKind::Brief, out.mgl); !put.ok()) return put.error();
        if (auto put = w.writeBlobs().put(ws::BlobKind::Brief, draftBytes); !put.ok()) return put.error();
    }
    if (keepRefused)
        if (auto put = w.writeBlobs().put(ws::BlobKind::Draft, out.refusedMgl); !put.ok()) return put.error();
    if (auto s = w.appendEvent(ws::EventRecord{eid.value(), kLlmPlanResultEvent, song_->info().id.str(), p.dump(), now()}); !s.ok())
        return s.error();
    if (auto s = w.commit(); !s.ok()) return mapTxError(s.error());
    return out;
}

Result<LlmPlanOutcome> SongSessionPlanner::run(ai::ModelProvider& provider, const PlanDraft& base, std::string briefHash, std::string model,
                                               int maxTokens) {
    auto ask = begin(base, std::move(briefHash), labelOf(provider, std::move(model)), maxTokens);
    if (!ask.ok()) return ask.error();
    PlanAsk a = std::move(ask).take();
    for (int sends = 0; sends <= kMaxLlmPlanRepairTurns + kMaxLlmPlanContinuationTurns; ++sends) {
        const ai::StructuredResponse reply = provider.send(a.request);
        auto step = receive(a, reply);
        if (!step.ok()) return step.error();
        if (step.value().outcome) return *step.value().outcome;
    }
    return fail("orch.llmplan.state", "the plan attempt did not finish within its repair budget");
}

Result<LlmPlanCheck> builtInPlan(const PlanDraft& base) {
    CompositionBrief full;
    full.text = base.brief.prompt;
    full.reading = base.defaults.reading;  // MG-3948: the brief's own reading
    full.tempo = static_cast<double>(base.brief.tempoBpm);
    full.meter = std::make_pair(base.brief.meterNumerator, base.brief.meterDenominator);
    if (base.brief.targetSeconds > 0) {
        full.durationSeconds = static_cast<double>(base.brief.targetSeconds);
    } else {
        int bars = 0;
        for (const auto& s : base.sections) bars += s.bars;
        if (bars > 0) {
            const double secs = estimatePlanSeconds(bars, base.brief.tempoBpm, base.brief.meterNumerator, base.brief.meterDenominator);
            full.durationSeconds = std::clamp(secs, 2.0, 1200.0);
        }
    }
    CompositionBrief withNames = full;
    if (!base.brief.genre.empty()) withNames.genre = base.brief.genre;
    if (!base.brief.mood.empty()) withNames.mood = base.brief.mood;
    LeadResult lead = planComposition(withNames);
    if (!lead.ok()) lead = planComposition(full);  // a genre or mood the lead composer does not know
    if (!lead.ok()) return fail("orch.llmplan.offline", "the built-in planner could not plan this brief: " + lead.error.message);
    // MG-3986: the planner chose its own key; the brief's is put in here, as it is for the song, so the two are not said to differ.
    if (const auto key = planKeyFromText(base.brief.key); key.ok()) lead.plan->plan.key = key.value();
    auto text = mgl::formatText(lead.plan->plan);
    if (!text.ok()) return fail("orch.llmplan.offline", "the built-in plan could not be written as MGL");
    auto check = checkLlmPlanReply(*text.text, base);
    if (!check.ok)
        return fail("orch.llmplan.offline", "the built-in plan did not validate: " + (check.reasons.empty() ? std::string("unknown") : check.reasons.front().code));
    return check;
}

Result<LlmPlanOutcome> SongSessionPlanner::planOffline(const PlanDraft& base, std::string briefHash, const FallbackAnnouncement& announcement) {
    if (!announcement.shown || trimmed(announcement.reason).empty())
        return fail("orch.llmplan.fallback_not_shown", "the offline plan is made only after the fallback was announced to the person");
    if (song_->readOnly()) return fail("ws.service.read_only", "the workspace is open read-only; nothing was stored");
    auto made = builtInPlan(base);
    if (!made.ok()) return made.error();
    LlmPlanCheck check = std::move(made).take();
    LlmPlanOutcome out;
    out.status = LlmPlanStatus::OfflineFallback;
    out.draft = std::move(check.draft);
    out.mgl = std::move(check.mgl);
    out.divergences = std::move(check.divergences);  // the built-in planner follows the brief, so normally none
    out.lengthFit = check.lengthFit;  // MG-1978
    out.flags = std::move(check.flags);  // MG-1982
    out.translation = std::move(check.translation);
    out.provenance.source = kPlanSourceOffline;
    out.provenance.provider = "offline";
    out.provenance.providerKind = ai::providerKindName(ai::ProviderKind::Offline);
    out.provenance.model = kLeadComposerRole;
    out.provenance.usageReported = false;
    out.provenance.briefHash = clip(briefHash, 128);
    out.provenance.fallbackReason = clip(trimmed(announcement.reason), kMaxLlmPlanReasonBytes);
    return storeResult("", std::move(out));
}

Result<StagedPlanFix> SongSessionPlanner::stageRefusedFix(std::string_view attemptId, const PlanDraft& base) {
    if (song_->readOnly()) return fail("ws.service.read_only", "the workspace is open read-only; nothing was stored");
    auto found = attempt(attemptId);
    if (!found.ok()) return found.error();
    if (!found.value()) return fail("orch.llmplan.unknown", "no plan attempt '" + clip(attemptId, 64) + "' in this workspace");
    const PlanAttemptView& view = *found.value();
    if (view.status != LlmPlanStatus::Refused)
        return fail("orch.llmplan.not_refused", "only a refused plan has a fix to stage (this one is " + std::string(llmPlanStatusName(view.status)) + ")");
    if (view.refusedMgl.empty()) return fail("orch.llmplan.no_fix", "the refused plan's text is not kept in this workspace, so no fix is offered");

    // The announced fix: the first error diagnostic, in the checker's order, that carries an offered fix (MG-750).
    auto check = mgl::checkPlan(view.refusedMgl);
    mgl::attachFixes(check.diagnostics, view.refusedMgl);
    const mgl::Diagnostic* with = nullptr;
    for (const auto& d : check.diagnostics)
        if (d.severity == mgl::Severity::Error && !d.fixes.empty()) {
            with = &d;
            break;
        }
    if (!with) return fail("orch.llmplan.no_fix", "no fix is offered for the refused plan's errors");
    auto fixed = mgl::applyFix(view.refusedMgl, with->fixes.front());
    if (!fixed.ok()) return fail("orch.llmplan.no_fix", "the offered fix does not apply to the refused plan: " + fixed.error().code);
    if (fixed.value().size() > kMaxLlmPlanReplyBytes)
        return fail("orch.llmplan.repair_text", "the staged plan would be larger than 64 KiB");

    StagedPlanFix out;
    out.attempt = view.attempt;
    out.code = with->code;
    out.rationale = clip(with->fixes.front().rationale, kMaxLlmPlanReasonBytes);
    out.text = std::move(fixed).take();
    out.refusedHash = ws::contentHash(ws::BlobKind::Draft, view.refusedMgl);
    out.stagedHash = ws::contentHash(ws::BlobKind::Draft, out.text);
    out.passes = checkLlmPlanReply(out.text, base, repairCheckOptions(artistDenyList_)).ok;  // the same checks as the person's repair

    auto eid = ids_->next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    Json p = Json::object();
    p["schema"] = Json(kLlmPlanEventSchema);
    p["attempt"] = Json(out.attempt);
    p["code"] = Json(out.code);
    p["rationale"] = Json(out.rationale);
    p["passes"] = Json(out.passes);
    p["refused"] = Json(out.refusedHash);
    p[kLocalOnlyDraftField] = Json(out.stagedHash);  // the staged text stays local, like the refused text (MG-624)
    auto tx = song_->store().write();
    if (!tx.ok()) return mapTxError(tx.error());
    auto& w = *tx.value();
    if (auto put = w.writeBlobs().put(ws::BlobKind::Draft, out.text); !put.ok()) return put.error();
    if (auto s = w.appendEvent(ws::EventRecord{eid.value(), kLlmPlanFixStagedEvent, song_->info().id.str(), p.dump(), now()}); !s.ok())
        return s.error();
    if (auto s = w.commit(); !s.ok()) return mapTxError(s.error());
    return out;
}

Result<LlmPlanOutcome> SongSessionPlanner::repairRefused(std::string_view attemptId, std::string_view text, const PlanDraft& base,
                                                        const TaskActor& actor) {
    if (actor.kind != TaskActorKind::User) return fail("orch.llmplan.not_permitted", "only the person repairs a refused plan");
    if (trimmed(text).empty() || text.size() > kMaxLlmPlanReplyBytes)
        return fail("orch.llmplan.repair_text", "the repaired plan must hold MGL text of at most 64 KiB");
    if (planTextHoldsKey(text)) return fail("orch.llmplan.repair_text", keyIssueText("plan text"));  // MG-5023: the edit would be stored
    if (song_->readOnly()) return fail("ws.service.read_only", "the workspace is open read-only; nothing was stored");
    auto found = attempt(attemptId);
    if (!found.ok()) return found.error();
    if (!found.value()) return fail("orch.llmplan.unknown", "no plan attempt '" + clip(attemptId, 64) + "' in this workspace");
    const PlanAttemptView& view = *found.value();
    if (!planTextCanBeRepaired(view))
        return fail("orch.llmplan.not_refused", "only a refused plan can be repaired (this one is " + std::string(llmPlanStatusName(view.status)) + ")");

    // Checked locally with the same checks as a model reply; nothing is sent.
    const std::string edit(text);
    auto check = checkLlmPlanReply(edit, base, repairCheckOptions(artistDenyList_));  // MG-1977: scanned for names, too
    LlmPlanOutcome out;
    out.attempt = view.attempt;
    out.provenance = view.provenance;
    out.refusedMgl = edit;
    std::string draftBytes;
    if (check.ok) {
        out.status = LlmPlanStatus::Proposed;
        out.draft = std::move(check.draft);
        out.mgl = std::move(check.mgl);
        out.divergences = std::move(check.divergences);
        out.lengthFit = check.lengthFit;  // MG-1978
        out.flags = std::move(check.flags);  // MG-1982
        out.translation = std::move(check.translation);
        out.repair = repairReport(view.reasons, view.refusedMgl, check.sentMgl);
        draftBytes = planDraftToJson(out.draft).dump();
        out.provenance.personRepaired = true;
        out.provenance.mglHash = ws::contentHash(ws::BlobKind::Brief, out.mgl);
        out.provenance.draftHash = ws::contentHash(ws::BlobKind::Brief, draftBytes);
    } else {
        out.status = view.status;  // MG-5293: a failed attempt stays failed until its text is valid
        out.failureKind = view.failureKind;
        out.failureCode = view.failureCode;
        out.reasons = std::move(check.reasons);
    }
    auto eid = ids_->next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    Json p = Json::object();
    p["schema"] = Json(kLlmPlanEventSchema);
    p["attempt"] = Json(out.attempt);
    p["actor"] = Json("user");
    p["ok"] = Json(check.ok);
    p["reasons"] = reasonsToJson(out.reasons);
    p[kLocalOnlyDraftField] = Json(ws::contentHash(ws::BlobKind::Draft, edit));
    if (check.ok) p["provenance"] = out.provenance.toJson();
    if (check.ok && !out.divergences.empty()) p["divergences"] = divergencesToJson(out.divergences);  // item 11b
    if (check.ok) putPlanReports(p, out);  // MG-1982
    auto tx = song_->store().write();
    if (!tx.ok()) return mapTxError(tx.error());
    auto& w = *tx.value();
    if (auto put = w.writeBlobs().put(ws::BlobKind::Draft, edit); !put.ok()) return put.error();
    if (check.ok) {
        if (auto put = w.writeBlobs().put(ws::BlobKind::Brief, out.mgl); !put.ok()) return put.error();
        if (auto put = w.writeBlobs().put(ws::BlobKind::Brief, draftBytes); !put.ok()) return put.error();
    }
    if (auto s = w.appendEvent(ws::EventRecord{eid.value(), kLlmPlanRepairEvent, song_->info().id.str(), p.dump(), now()}); !s.ok())
        return s.error();
    if (auto s = w.commit(); !s.ok()) return mapTxError(s.error());
    return out;
}

Result<std::vector<PlanAttemptView>> SongSessionPlanner::history() {
    auto rd = song_->store().read();
    if (!rd.ok()) return rd.error();
    return historyFrom(*rd.value());
}

Result<std::vector<PlanAttemptView>> SongSessionPlanner::historyFrom(ws::StoreReader& r) {
    auto song = r.workspace();
    if (!song.ok()) return song.error();
    std::vector<PlanAttemptView> out;
    if (!song.value()) return out;
    auto evs = r.eventsFor(song.value()->id.str());
    if (!evs.ok()) return evs.error();
    std::map<std::string, std::size_t> index;
    for (const auto& e : evs.value()) {
        if (e.kind.rfind(kLlmPlanPrefix, 0) != 0) continue;
        auto j = Json::parse(e.payload);
        if (!j.ok() || !j.value().isObject() || j.value()["schema"].asString() != kLlmPlanEventSchema) continue;
        const Json& p = j.value();
        const std::string attempt = p["attempt"].asString();
        if (attempt.empty()) continue;
        auto it = index.find(attempt);
        if (it == index.end()) {
            index.emplace(attempt, out.size());
            out.push_back(PlanAttemptView{});
            out.back().attempt = attempt;
            it = index.find(attempt);
        }
        PlanAttemptView& v = out[it->second];
        v.at = e.createdAt;
        // MG-624: the kept text (refused reply or the person's latest edit), read back when this copy holds it.
        const auto readKept = [&]() {
            const std::string h = p[kLocalOnlyDraftField].asString();
            if (h.empty()) return;
            v.refusedMglHash = h;
            auto t = r.blobs().get(h, ws::BlobKind::Draft);
            v.refusedMgl = t.ok() ? t.value() : std::string();
            v.refusedMglMissing = !t.ok();
            v.keptPart = p[kKeptPartField].asString();
        };
        const auto readPlan = [&]() {
            if (!v.provenance.mglHash.empty()) {
                auto m = r.blobs().get(v.provenance.mglHash, ws::BlobKind::Brief);
                if (m.ok()) v.mgl = m.value();
            }
            if (!v.provenance.draftHash.empty()) {
                auto b = r.blobs().get(v.provenance.draftHash, ws::BlobKind::Brief);
                if (b.ok()) {
                    auto dj = Json::parse(b.value());
                    if (dj.ok()) {
                        auto d = planDraftFromJson(dj.value());
                        if (d.ok() && planDraftHash(d.value()) == v.provenance.draftHash) v.draft = std::move(d).take();
                    }
                }
            }
        };
        if (e.kind == kLlmPlanRequestEvent) {
            v.requests += 1;
            if (v.provenance.provider.empty()) {
                v.provenance.provider = p["provider"].asString();
                v.provenance.providerKind = p["providerKind"].asString();
                v.provenance.model = p["model"].asString();
                v.provenance.mock = p["mock"].asBool();
                v.provenance.briefHash = p["briefHash"].asString();
            }
            v.provenance.requestDigests.push_back(p["requestDigest"].asString());
            if (p["kind"].asString() == "retry") v.retryOf = p["retryOf"].asString();  // MG-1316
            // MG-1980: the rejected turn this repair request answers (old events carry none).
            if (p["rejected"].isObject()) {
                const Json& rj = p["rejected"];
                PlanRejectedTurn t;
                t.turn = static_cast<int>(rj["turn"].asInt());
                for (const auto& c : rj["codes"].isArray() ? rj["codes"].asArray() : JsonArray{}) t.codes.push_back(c.asString());
                t.droppedCodes = static_cast<int>(rj["codes_dropped"].asInt());
                if (rj["no_plan"].asBool()) {
                    t.availability = "no_plan";
                } else {
                    t.textHash = p[kLocalOnlyDraftField].asString();
                    auto b = r.blobs().get(t.textHash, ws::BlobKind::Draft);
                    t.availability = b.ok() ? "present" : "not_in_copy";
                    if (b.ok()) t.text = b.value();
                }
                v.rejectedTurns.push_back(std::move(t));
            }
        } else if (e.kind == kLlmPlanResultEvent) {
            auto st = statusFromName(p["status"].asString());
            v.status = st ? *st : LlmPlanStatus::Uncertain;
            v.reasons = reasonsFromJson(p["reasons"]);
            v.provenance = provenanceFromJson(p["provenance"]);
            v.failureKind = p["failure"]["kind"].asString();
            v.failureCode = p["failure"]["code"].asString();
            v.divergences = divergencesFromJson(p["divergences"]);
            readPlanReports(p, v);
            readPlan();
            readKept();
            // MG-1980: the final turn of a refused attempt, from this event alone (person repairs never change it).
            if (v.status == LlmPlanStatus::Refused) {
                PlanRejectedTurn t;
                t.turn = v.requests;
                for (const auto& x : v.reasons) t.codes.push_back(x.code);
                t.droppedCodes = static_cast<int>(p["reasons_dropped"].asInt());
                // MG-5293: a reply in which the check found no plan; the text kept for the person is then no rejected plan.
                const bool noPlan = std::any_of(t.codes.begin(), t.codes.end(), [](const std::string& c) {
                    return c == "plan.llm.no_mgl" || c == "plan.llm.too_large" || c == "plan.llm.empty";
                });
                if (!noPlan) t.textHash = p[kLocalOnlyDraftField].asString();
                if (t.textHash.empty()) {
                    t.availability = "no_plan";
                } else {
                    t.availability = v.refusedMglMissing ? "not_in_copy" : "present";
                    t.text = v.refusedMgl;
                }
                v.rejectedTurns.push_back(std::move(t));
            }
        } else if (e.kind == kLlmPlanRepairEvent) {
            // MG-624: the person's local repair of a refused attempt, or of a failed one with a kept text (MG-5293).
            if (!planTextCanBeRepaired(v)) continue;
            const LlmPlanStatus unrepaired = v.status;
            v.repairs += 1;
            readKept();
            v.reasons = reasonsFromJson(p["reasons"]);
            if (p["ok"].asBool()) {
                v.status = LlmPlanStatus::Proposed;
                v.provenance = provenanceFromJson(p["provenance"]);
                v.divergences = divergencesFromJson(p["divergences"]);
                readPlanReports(p, v);
                readPlan();
                if (!v.draft) v.status = unrepaired;  // the plan blobs are not in this copy
            }
        } else if (e.kind == kLlmPlanAdoptedEvent) {
            v.adoptedPlan = p["plan"].asString();
            v.runsNoted = p["runs_noted"].asBool();
            v.approvedRun = approvedRunFrom(p["run"]);
            v.provenance.attempt = attempt;
            v.provenance.plan = p["plan"].asString();
            v.provenance.revisionHash = p["revisionHash"].asString();
            v.provenance.edited = p["edited"].asBool();
            v.adoptedDivergences.clear();
            v.planValueDecisions = planValueDecisionsFromJson(p["decisions"]);
            for (const auto& d : p["divergences"].isArray() ? p["divergences"].asArray() : JsonArray{})
                if (d["adopted"].asBool()) v.adoptedDivergences.push_back(d["field"].asString());
            if (auto sid = ws::SessionId::parse(p["session"].asString()); sid.ok()) {
                v.session = sid.value();
                v.provenance.session = sid.value();
            }
        } else if (e.kind == kLlmPlanRunEvent) {
            v.runStarted = true;
        }
    }
    return out;
}

namespace {
Result<std::optional<PlanAttemptView>> attemptFrom(ws::StoreReader& reader, std::string_view id) {
    auto h = SongSessionPlanner::historyFrom(reader);
    if (!h.ok()) return h.error();
    for (auto& v : h.value())
        if (v.attempt == id) return std::optional<PlanAttemptView>(std::move(v));
    return std::optional<PlanAttemptView>();
}
}  // namespace

Result<std::optional<PlanAttemptView>> SongSessionPlanner::attempt(std::string_view id) {
    auto rd = song_->store().read();
    if (!rd.ok()) return rd.error();
    return attemptFrom(*rd.value(), id);
}

Result<std::optional<PlanProvenance>> SongSessionPlanner::provenanceOf(std::string_view plan) {
    auto h = history();
    if (!h.ok()) return h.error();
    for (auto& v : h.value())
        if (v.adoptedPlan && *v.adoptedPlan == plan) return std::optional<PlanProvenance>(std::move(v.provenance));
    return std::optional<PlanProvenance>();
}

std::string storedUnreadCode(const Error& e) {
    const auto from = e.message.rfind('('), to = e.message.rfind(')');
    return from == std::string::npos || to == std::string::npos || to < from ? e.code : e.message.substr(from + 1, to - from - 1);
}

Result<PlanAdoption> SongSessionPlanner::adoptAndStart(std::string_view attemptId, const PlanDraft& reviewed, const std::vector<std::string>& acceptPlanValue,
                                                       DurableSessionConfig config, SessionService& sessions, const TaskActor& actor, bool asksModel,
                                                       const std::optional<ApprovedRun>& run) {
    auto found = attempt(attemptId);
    if (!found.ok()) return found.error();
    const std::vector<PlanDivergence> divergences = found.value() ? found.value()->divergences : std::vector<PlanDivergence>{};
    auto decided = planValueDecisions(divergences, acceptPlanValue);
    if (!decided.ok()) return decided.error();
    std::vector<PlanValueDecision> decisions = std::move(decided).take();
    const PlanDraft resolved = applyPlanValueDecisions(reviewed, divergences, decisions);
    pendingDecisions_ = decisions;
    auto out = adoptAndStart(attemptId, resolved, std::move(config), sessions, actor, asksModel, run);
    pendingDecisions_.reset();
    return out;
}

Result<PlanAdoption> SongSessionPlanner::adoptAndStart(std::string_view attemptId, const PlanDraft& reviewed, DurableSessionConfig config,
                                                       SessionService& sessions, const TaskActor& actor, bool asksModel,
                                                       const std::optional<ApprovedRun>& run) {
    if (actor.kind != TaskActorKind::User) return fail("orch.llmplan.not_permitted", "only the person approves a proposed plan");
    if (song_->readOnly()) return fail("ws.service.read_only", "the workspace is open read-only; nothing was saved");
    Status whole = okStatus();
    auto found = [&]() -> Result<std::optional<PlanAttemptView>> {
        auto rd = song_->store().read();
        if (!rd.ok()) return rd.error();
        auto one = attemptFrom(*rd.value(), attemptId);
        if (asksModel) whole = rd.value()->whole();
        return one;
    }();
    if (!found.ok()) return found.error();
    // MG-5313: an approval that was found counts first; without one it may stand in the part that wasn't read.
    if (!whole.ok() && !(found.value() && found.value()->adoptedPlan)) return whole.error();
    if (!found.value()) return fail("orch.llmplan.unknown", "no plan attempt '" + clip(attemptId, 64) + "' in this workspace");
    PlanAttemptView view = std::move(*found.value());
    if ((view.status != LlmPlanStatus::Proposed && view.status != LlmPlanStatus::OfflineFallback) || !view.draft)
        return fail("orch.llmplan.not_proposed", "this plan attempt has no proposed plan (" + std::string(llmPlanStatusName(view.status)) + ")");
    if (view.adoptedPlan) return fail("orch.llmplan.adopted", "this proposal was already approved as plan " + *view.adoptedPlan);

    // MG-4871 (research sweep AC-3): the approval is one store transaction. The plan, its session, the plan's start
    // decision, the link to the proposal, the session's plan approval and the first ready tasks are stored together, or
    // none of them is, so approving again after a failure stores exactly one plan and one session. Nothing is sent.
    PlanEditor editor(*song_, *ids_, clock_);
    const ws::SessionMode mode = config.mode;
    std::string planId;
    std::string revision;
    ws::SessionId sessionId;
    std::vector<ws::TaskId> readied;
    {
        auto tx = song_->store().write();
        if (!tx.ok()) return tx.error().code == "ws.store.read_only" ? Error{"ws.service.read_only", tx.error().message} : tx.error();
        auto& w = *tx.value();
        auto saved = editor.saveIn(w, reviewed, actor);
        if (!saved.ok()) return saved.error();
        planId = saved.value().plan;
        revision = saved.value().headHash;
        auto graph = planGraphFor(reviewed);
        if (!graph.ok()) return graph.error();
        config.brief = planBriefText(reviewed);
        auto created = sessions.createIn(w, config, graph.value(), actor);
        if (!created.ok()) return created.error();
        sessionId = created.value();
        if (auto st = editor.recordStartIn(w, planId, revision, sessionId); !st.ok()) return st.error();
        const bool edited = revision != view.provenance.draftHash;
        auto eid = ids_->next<ws::IdKind::Event>();
        if (!eid.ok()) return eid.error();
        Json p = Json::object();
        p["schema"] = Json(kLlmPlanEventSchema);
        p["attempt"] = Json(view.attempt);
        p["plan"] = Json(planId);
        p["revisionHash"] = Json(revision);
        p["proposedHash"] = Json(view.provenance.draftHash);
        p["edited"] = Json(edited);
        if (!view.divergences.empty()) {  // item 11b: which plan values the person chose (brief values otherwise)
            Json ds = divergencesToJson(view.divergences);
            for (std::size_t i = 0; i < view.divergences.size(); ++i)
                ds.mutArray()[i]["adopted"] = Json(usesPlanValue(reviewed, view.divergences[i]));
            p["divergences"] = std::move(ds);
        }
        if (pendingDecisions_ && !pendingDecisions_->empty()) p["decisions"] = planValueDecisionsJson(*pendingDecisions_);  // MG-674
        p["session"] = Json(sessionId.str());
        p["actor"] = Json("user");
        p["runs_noted"] = Json(true);  // MG-4871 (ruling 502): absent in approvals of earlier versions
        if (run) p["run"] = approvedRunJson(*run);  // MG-3985
        if (auto st = w.appendEvent(ws::EventRecord{eid.value(), kLlmPlanAdoptedEvent, song_->info().id.str(), p.dump(), now()}); !st.ok())
            return st.error();
        if (mode == ws::SessionMode::Guided) {
            auto v = loadSessionFrom(w, sessionId);
            if (!v.ok()) return v.error();
            auto decided = decidePlanIn(w, *ids_, now(), v.value(), DecisionChoice::Approve, actor, "approved in the plan review (MG-593)");
            if (!decided.ok()) return decided.error();
            for (const auto& t : v.value().tasks) {
                if (!t.prerequisites.empty() || t.state != TaskState::Queued) continue;
                auto moved = sessions.transitionIn(w, t.record.id, TaskState::Queued, t.transitionCount(), TaskState::Ready, TaskActor::systemActor(),
                                                   "prerequisites met: the person approved the plan");
                if (!moved.ok()) return moved.error();
                readied.push_back(t.record.id);
            }
        }
        if (asksModel)
            if (auto st = w.whole(); !st.ok()) return st.error();  // MG-5313: nothing of it is stored then
        if (auto st = w.commit(); !st.ok()) return st.error();
    }
    // MG-4871 (judge): the approval is stored now; a failure to read it back says so (orch.llmplan.stored_unread), so the
    // studio offers Start generation instead of "approve it again".
    const auto unread = [](const Error& e) {
        return Error{"orch.llmplan.stored_unread", "the plan was approved and stored, but reading it back failed (" + e.code + ")"};
    };
    auto loaded = editor.load(planId);
    if (!loaded.ok()) return unread(loaded.error());
    auto session = sessions.load(sessionId);
    if (!session.ok()) return unread(session.error());
    PlanAdoption out;
    out.start = PlanStart{loaded.value().record, std::move(session).take()};
    out.provenance = view.provenance;
    out.provenance.attempt = view.attempt;
    out.provenance.plan = planId;
    out.provenance.revisionHash = revision;
    out.provenance.edited = revision != view.provenance.draftHash;
    out.provenance.session = sessionId;
    out.readied = std::move(readied);
    return out;
}

Status SongSessionPlanner::noteRunStarted(std::string_view attemptId) {
    if (song_->readOnly()) return Status::fail("ws.service.read_only", "the workspace is open read-only; nothing was saved");
    auto found = attempt(attemptId);
    if (!found.ok()) return found.error();
    if (!found.value()) return Status::fail("orch.llmplan.unknown", "no plan attempt '" + clip(attemptId, 64) + "' in this workspace");
    const PlanAttemptView& view = *found.value();
    if (!view.adoptedPlan || !view.session) return Status::fail("orch.llmplan.not_adopted", "this plan is not approved yet; approve it first");
    if (view.runStarted) return okStatus();
    auto tx = song_->store().write();
    if (!tx.ok()) return tx.error();
    auto eid = ids_->next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    Json p = Json::object();
    p["schema"] = Json(kLlmPlanEventSchema);
    p["attempt"] = Json(view.attempt);
    p["session"] = Json(view.session->str());
    if (auto st = tx.value()->appendEvent(ws::EventRecord{eid.value(), kLlmPlanRunEvent, song_->info().id.str(), p.dump(), now()}); !st.ok())
        return st;
    return tx.value()->commit();
}

Result<PlanAdoption> SongSessionPlanner::resumeApproved(std::string_view attemptId, SessionService&, bool asksModel) {
    // MG-5313: one reader, so that one question covers all of it. What it found of a run counts first.
    auto reader = song_->store().read();
    if (!reader.ok()) return reader.error();
    auto& rd = *reader.value();
    const auto partRead = [&](Error otherwise) {
        const Status whole = asksModel ? rd.whole() : okStatus();
        return whole.ok() ? otherwise : whole.error();
    };
    auto found = attemptFrom(rd, attemptId);
    if (!found.ok()) return found.error();
    if (!found.value()) return partRead(fail("orch.llmplan.unknown", "no plan attempt '" + clip(attemptId, 64) + "' in this workspace"));
    const PlanAttemptView& view = *found.value();
    if (!view.adoptedPlan || !view.session) return partRead(fail("orch.llmplan.not_adopted", "this plan is not approved yet; approve it first"));
    if (view.runStarted) return fail("orch.llmplan.has_run", "the approved plan's generation has already run");  // offline ones too
    auto session = loadSessionFrom(rd, *view.session);
    if (!session.ok()) return partRead(session.error());
    const SessionView& sv = session.value();
    if (sv.record.status != ws::SessionStatus::Active)
        return fail("orch.llmplan.has_run", "the approved plan's session is " + std::string(ws::sessionStatusName(sv.record.status)));
    std::vector<ws::TaskId> ready;
    for (const auto& t : sv.tasks) {
        if (t.state == TaskState::Ready) ready.push_back(t.record.id);
        else if (t.state != TaskState::Queued) return fail("orch.llmplan.has_run", "the approved plan's generation has already started");
    }
    auto attempts = rd.attemptsForSession(*view.session);
    if (!attempts.ok()) return attempts.error();
    if (!attempts.value().empty()) return fail("orch.llmplan.has_run", "the approved plan's generation has already sent requests");
    // MG-4871 (judge 2026-12-26): a run's role tool loops record their turns on the session's tasks before any proposal
    // is saved; a recorded turn (sent, maybe paid) means the run has begun, and it is resumed, never started again.
    for (const auto& t : sv.tasks) {
        auto evs = rd.eventsFor(t.record.id.str());
        if (!evs.ok()) return evs.error();
        for (const auto& e : evs.value())
            if (e.kind.rfind("toolloop.", 0) == 0)
                return fail("orch.llmplan.has_run", "the approved plan's generation has already sent requests");
    }
    if (asksModel)
        if (auto s = rd.whole(); !s.ok()) return s.error();
    reader.value().reset();  // the editor opens its own
    PlanEditor editor(*song_, *ids_, clock_);
    auto loaded = editor.load(*view.adoptedPlan);
    if (!loaded.ok()) return loaded.error();
    PlanAdoption out;
    out.start = PlanStart{loaded.value().record, std::move(session).take()};
    out.provenance = view.provenance;
    out.provenance.attempt = view.attempt;
    out.provenance.plan = *view.adoptedPlan;
    out.provenance.session = *view.session;
    out.readied = std::move(ready);
    return out;
}

}  // namespace mg::orch
