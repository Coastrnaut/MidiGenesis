// Plan editing (MG-452). See include/midigenesis/orchestration/plan_editing.h.
#include "midigenesis/orchestration/plan_editing.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <utility>

#include "midigenesis/ai/ai.h"
#include "midigenesis/core/key_text.h"
#include "midigenesis/theory/low_tuning.h"
#include "midigenesis/theory/theory.h"
#include "midigenesis/workspace/content_hash.h"

namespace mg::orch {

namespace {

using K = TaskKind;

Error fail(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

const std::vector<TaskKind>& songKindOrder() {
    static const std::vector<TaskKind> v{K::Form, K::Harmony, K::Motif, K::Review};
    return v;
}
const std::vector<TaskKind>& sectionKindOrder() {
    static const std::vector<TaskKind> v{K::Bass, K::Rhythm, K::Orchestration, K::Expression};
    return v;
}

std::string asciiLower(std::string_view s) {
    std::string out(s);
    for (auto& c : out)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return out;
}

std::string keyTrimmed(std::string_view text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string_view::npos) return {};
    return std::string(text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1));
}

// "D minor", "D:minor", "D_MINOR", "E minor pentatonic": a note, then a mode of the program's list.
std::optional<mgl::KeySpec> noteAndMode(const std::string& text) {
    const auto cut = text.find_first_of(" :_");
    if (cut == std::string::npos) return std::nullopt;
    const auto modeAt = text.find_first_not_of(" :_", cut);
    if (modeAt == std::string::npos) return std::nullopt;
    mgl::KeySpec k;
    k.tonic = text.substr(0, cut);
    k.mode = asciiLower(std::string_view(text).substr(modeAt));
    for (char& c : k.mode)
        if (c == ' ' || c == '-') c = '_';
    if (!mgl::isPitchClassName(k.tonic) || !theory::findScale(k.mode).ok()) return std::nullopt;
    return k;
}

// The forms a key has in a prompt ("F#m", "B-flat", "E"), when the text holds one key and nothing else.
std::optional<mgl::KeySpec> promptKey(const std::string& text) {
    static const std::string kBefore = "in ";  // the prompt reader takes a note alone only after such a word
    const auto stated = ai::statedKeysInPrompt(kBefore + text);
    if (stated.size() != 1 || stated[0].offset != kBefore.size() || stated[0].text.size() != text.size()) return std::nullopt;
    if (!theory::findScale(stated[0].key.scale).ok()) return std::nullopt;
    for (const char* sign : {"", "#", "b"}) {  // spelled with the person's letter
        const std::string tonic = text.substr(0, 1) + sign;
        const auto pc = theory::pitchClassFromName(tonic);
        if (pc.ok() && pc.value() == stated[0].key.tonic) return mgl::KeySpec{tonic, stated[0].key.scale, {}};
    }
    return std::nullopt;
}

// Valid UTF-8 without control characters; newlines and tabs only when `multiline`.
bool cleanText(std::string_view s, bool multiline) {
    std::size_t i = 0;
    while (i < s.size()) {
        const auto c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            if (c == 0x7f) return false;
            if (c < 0x20 && !(multiline && (c == '\n' || c == '\t' || c == '\r'))) return false;
            ++i;
            continue;
        }
        int n = 0;
        if ((c & 0xE0) == 0xC0 && c >= 0xC2) n = 1;
        else if ((c & 0xF0) == 0xE0) n = 2;
        else if ((c & 0xF8) == 0xF0 && c <= 0xF4) n = 3;
        else return false;
        if (i + static_cast<std::size_t>(n) >= s.size()) return false;
        for (int k = 1; k <= n; ++k)
            if ((static_cast<unsigned char>(s[i + static_cast<std::size_t>(k)]) & 0xC0) != 0x80) return false;
        i += static_cast<std::size_t>(n) + 1;
    }
    return true;
}

void add(std::vector<PlanDiagnostic>& out, std::string code, std::string field, std::string message,
         PlanSeverity sev = PlanSeverity::Error) {
    out.push_back(PlanDiagnostic{std::move(code), std::move(field), std::move(message), sev});
}

void checkLine(std::vector<PlanDiagnostic>& out, std::string_view value, std::size_t maxBytes, bool required, const std::string& code,
               const std::string& field, const std::string& what) {
    if (required && value.empty()) {
        add(out, code, field, what + " is required");
        return;
    }
    if (value.size() > maxBytes) add(out, code, field, what + " has at most " + std::to_string(maxBytes) + " bytes");
    else if (!cleanText(value, false)) add(out, code, field, what + " must be one line of text without control characters");
}

// MG-5023: every text of a plan that looks like it holds an access key, by its field. The message doesn't repeat the text.
void keyRules(const PlanDraft& d, std::vector<PlanDiagnostic>& out) {
    const auto check = [&](const std::string& text, const char* code, const std::string& field) {
        if (looksLikeKey(text)) add(out, code, field, keyIssueText("plan"));
    };
    const auto& b = d.brief;
    check(d.name, "plan.name", "name");
    check(b.prompt, "plan.prompt", "brief.prompt");
    check(b.genre, "plan.genre", "brief.genre");
    check(b.mood, "plan.mood", "brief.mood");
    check(b.key, "plan.key", "brief.key");
    check(b.tuning, "plan.tuning", "brief.tuning");
    for (std::size_t i = 0; i < b.instruments.size(); ++i) check(b.instruments[i], "plan.instruments", "brief.instruments[" + std::to_string(i) + "]");
    for (std::size_t i = 0; i < b.constraints.size(); ++i) check(b.constraints[i], "plan.constraints", "brief.constraints[" + std::to_string(i) + "]");
    for (std::size_t i = 0; i < d.sections.size(); ++i) {
        check(d.sections[i].label, "plan.section_label", "sections[" + std::to_string(i) + "].label");
        check(d.sections[i].from, "plan.section_label", "sections[" + std::to_string(i) + "].from");
    }
}

// Text-shape rules only (shared by validation and save).
void textRules(const PlanDraft& d, std::vector<PlanDiagnostic>& out) {
    keyRules(d, out);
    if (!out.empty()) return;  // first, because another message can repeat a word
    checkLine(out, d.name, kMaxPlanNameBytes, true, "plan.name", "name", "The plan name");
    const auto& b = d.brief;
    if (b.prompt.size() > kMaxBriefBytes) add(out, "plan.prompt", "brief.prompt", "The prompt has at most 16384 bytes");
    else if (!cleanText(b.prompt, true)) add(out, "plan.prompt", "brief.prompt", "The prompt contains control characters or invalid text");
    checkLine(out, b.genre, kMaxPlanFieldBytes, false, "plan.genre", "brief.genre", "The genre");
    checkLine(out, b.mood, kMaxPlanFieldBytes, false, "plan.mood", "brief.mood", "The mood");
    checkLine(out, b.key, kMaxPlanFieldBytes, false, "plan.key", "brief.key", "The key");
    if (b.instruments.size() > kMaxPlanListItems) add(out, "plan.instruments", "brief.instruments", "At most 32 instruments");
    std::set<std::string> seen;
    for (std::size_t i = 0; i < b.instruments.size() && i < kMaxPlanListItems; ++i) {
        const std::string f = "brief.instruments[" + std::to_string(i) + "]";
        const auto before = out.size();
        checkLine(out, b.instruments[i], kMaxPlanFieldBytes, true, "plan.instruments", f, "An instrument name");
        if (out.size() == before && !seen.insert(asciiLower(b.instruments[i])).second)
            add(out, "plan.instruments", f, "Instrument '" + b.instruments[i] + "' is listed twice");
    }
    if (b.constraints.size() > kMaxPlanListItems) add(out, "plan.constraints", "brief.constraints", "At most 32 constraints");
    for (std::size_t i = 0; i < b.constraints.size() && i < kMaxPlanListItems; ++i)
        checkLine(out, b.constraints[i], kMaxPlanConstraintBytes, true, "plan.constraints", "brief.constraints[" + std::to_string(i) + "]",
                  "A constraint");
    if (d.sections.size() > kMaxPlanSections) add(out, "plan.sections", "sections", "A plan has at most 64 sections");
    for (std::size_t i = 0; i < d.sections.size() && i < kMaxPlanSections; ++i) {
        const std::string f = "sections[" + std::to_string(i) + "]";
        checkLine(out, d.sections[i].label, kMaxRegionLabelBytes, false, "plan.section_label", f + ".label", "A section name");
        checkLine(out, d.sections[i].from, kMaxRegionLabelBytes, false, "plan.section_label", f + ".from", "A section's earlier name");  // MG-3986
    }
}

int totalBarsOf(const PlanDraft& d) {
    long long n = 0;
    for (const auto& s : d.sections) n += std::max(0, s.bars);
    return n > kMaxPlanBar ? kMaxPlanBar + 1 : static_cast<int>(n);
}

bool kindEnabled(const PlanDraft& d, TaskKind k) {
    const auto& v = isSongKind(k) ? d.songKinds : d.sectionKinds;
    return std::find(v.begin(), v.end(), k) != v.end();
}

std::string kindsText(const std::vector<TaskKind>& kinds) {
    std::string s;
    for (auto k : kinds) {
        if (!s.empty()) s += ", ";
        s += taskKindName(k);
    }
    return s.empty() ? "none" : s;
}

std::string fmtSeconds(double sec) {
    const long long total = std::llround(sec);
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%lld:%02lld", total / 60, total % 60);
    return buf;
}

Json kindsJson(const std::vector<TaskKind>& kinds) {
    Json a = Json::array();
    for (auto k : kinds) a.push(Json(taskKindName(k)));
    return a;
}

Json listJson(const std::vector<std::string>& v) {
    Json a = Json::array();
    for (const auto& s : v) a.push(Json(s));
    return a;
}

// Kinds in canonical order, deduplicated.
std::vector<TaskKind> canonicalKinds(const std::vector<TaskKind>& in, const std::vector<TaskKind>& order) {
    std::vector<TaskKind> out;
    for (auto k : order)
        if (std::find(in.begin(), in.end(), k) != in.end()) out.push_back(k);
    return out;
}

bool userActor(const TaskActor& a) { return a.kind == TaskActorKind::User; }

// ---------------- durable fold ----------------

struct Folded {
    std::vector<PlanRecord> plans;  // creation order
};

Result<Folded> foldPlans(ws::StoreReader& rd, const std::string& subject) {
    // MG-4169: every record of the workspace's own subject, oldest first (no window that could cut off a plan's first
    // revision); a failed read names the history instead of listing part of it.
    auto evs = rd.eventsFor(subject);
    if (!evs.ok())
        return Result<Folded>::fail("orch.plan.history_unreadable",
                                    "the plan history of this workspace could not be read (" + evs.error().code + ": " +
                                        evs.error().message + "); no plan is listed until it can be read");
    Folded f;
    std::map<std::string, std::size_t> index;
    const auto& list = evs.value();
    for (auto it = list.begin(); it != list.end(); ++it) {
        if (it->subject.value_or("") != subject) continue;
        if (it->kind != kPlanRevisionEvent && it->kind != kPlanDecisionEvent) continue;
        auto j = Json::parse(it->payload);
        if (!j.ok() || !j->isObject() || j.value()["schema"].asString() != kPlanEventSchema)
            return Result<Folded>::fail("orch.plan.record", "an unreadable plan record " + it->id.str());
        const Json& p = j.value();
        const std::string plan = p["plan"].asString();
        if (it->kind == kPlanRevisionEvent) {
            auto pos = index.find(plan);
            if (pos == index.end()) {
                if (plan != it->id.str()) return Result<Folded>::fail("orch.plan.record", "a plan's first revision names another plan");
                PlanRecord r;
                r.id = plan;
                if (p["source"].isObject()) {
                    r.sourcePlan = p["source"]["plan"].asString();
                    r.sourceHash = p["source"]["hash"].asString();
                }
                if (p["aiPlan"].isString()) r.aiPlan = p["aiPlan"].asString();  // MG-3985
                index[plan] = f.plans.size();
                f.plans.push_back(std::move(r));
                pos = index.find(plan);
            }
            auto& r = f.plans[pos->second];
            PlanRevisionInfo rev;
            rev.number = static_cast<int>(r.revisions.size()) + 1;
            rev.hash = p["hash"].asString();
            if (p["parent"].isString()) rev.parent = p["parent"].asString();
            rev.name = p["name"].asString();
            rev.event = it->id;
            rev.at = it->createdAt;
            r.name = rev.name;
            r.headHash = rev.hash;
            if (r.status != PlanStatus::Started) r.status = PlanStatus::Draft;
            r.revisions.push_back(std::move(rev));
        } else {
            auto pos = index.find(plan);
            if (pos == index.end()) return Result<Folded>::fail("orch.plan.record", "a plan decision names an unknown plan");
            auto& r = f.plans[pos->second];
            PlanDecisionInfo d;
            d.choice = p["choice"].asString();
            d.revisionHash = p["revisionHash"].asString();
            d.rationale = p["rationale"].asString();
            if (p["session"].isString()) {
                auto sid = ws::SessionId::parse(p["session"].asString());
                if (sid.ok()) d.session = sid.value();
            }
            d.event = it->id;
            d.at = it->createdAt;
            if (d.choice == "reject" && r.status != PlanStatus::Started && d.revisionHash == r.headHash) r.status = PlanStatus::Rejected;
            if (d.choice == "start") {
                r.status = PlanStatus::Started;
                r.session = d.session;
            }
            r.decisions.push_back(std::move(d));
        }
    }
    // Verify every head is readable; a damaged head is reported, not used.
    for (auto& r : f.plans) {
        auto bytes = rd.blobs().get(r.headHash, ws::BlobKind::Brief);
        if (!bytes.ok()) {
            r.status = PlanStatus::Damaged;
            r.damage = bytes.error().code + ": " + bytes.error().message;
            continue;
        }
        auto j = Json::parse(bytes.value());
        if (!j.ok() || !planDraftFromJson(j.value()).ok()) {
            r.status = PlanStatus::Damaged;
            r.damage = "the stored plan revision is not a readable plan draft";
        }
    }
    return f;
}

Result<PlanRecord*> findPlan(Folded& f, std::string_view plan) {
    for (auto& r : f.plans)
        if (r.id == plan) return &r;
    return Result<PlanRecord*>::fail("orch.plan.unknown", "no plan '" + std::string(plan) + "' in this workspace");
}

Result<PlanDraft> readDraft(ws::StoreReader& rd, const std::string& hash) {
    auto bytes = rd.blobs().get(hash, ws::BlobKind::Brief);
    if (!bytes.ok()) return Result<PlanDraft>::fail("orch.plan.damaged", "the plan revision cannot be read: " + bytes.error().message);
    auto j = Json::parse(bytes.value());
    if (!j.ok()) return Result<PlanDraft>::fail("orch.plan.damaged", "the plan revision is not JSON");
    auto d = planDraftFromJson(j.value());
    if (!d.ok()) return Result<PlanDraft>::fail("orch.plan.damaged", d.error().message);
    if (planDraftHash(d.value()) != hash) return Result<PlanDraft>::fail("orch.plan.damaged", "the plan revision is not canonical");
    return d;
}

Status writable(ws::WorkspaceService& song, const TaskActor& actor) {
    if (!userActor(actor)) return Status::fail("orch.plan.not_permitted", "only the person edits, rejects or starts a plan");
    if (song.readOnly()) return Status::fail("ws.service.read_only", "the workspace is open read-only; nothing was saved");
    return okStatus();
}

Error mapTxError(const Error& e) {
    if (e.code == "ws.store.read_only") return fail("ws.service.read_only", e.message);
    return e;
}

}  // namespace

Result<mgl::KeySpec> planKeyFromText(std::string_view text) {
    std::string t = keyTrimmed(text);
    for (const std::string_view before : {"in the key of ", "in ", "key of ", "key: ", "key "})
        if (asciiLower(t).rfind(before, 0) == 0) {
            t = keyTrimmed(std::string_view(t).substr(before.size()));
            break;
        }
    if (!t.empty()) t[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(t[0])));
    if (auto k = noteAndMode(t)) return *k;
    if (auto k = promptKey(t)) return *k;
    return Error{"composer.flow.key", "\"" + keyTrimmed(text) + "\" can't be read as a key; write it like F#m, F# minor or E"};
}

bool isSongKind(TaskKind k) { return k == K::Form || k == K::Harmony || k == K::Motif || k == K::Review; }

PlanDraft defaultPlanDraft() {
    PlanDraft d;
    d.name = "Plan";
    d.sections = {{"intro", 4}, {"verse", 8}, {"chorus", 8}};
    d.songKinds = songKindOrder();
    d.sectionKinds = sectionKindOrder();
    return d;
}

double estimatePlanSeconds(int totalBars, int tempoBpm, int numerator, int denominator) {
    if (tempoBpm <= 0 || denominator <= 0) return 0.0;
    return static_cast<double>(totalBars) * numerator * 4.0 / denominator * 60.0 / tempoBpm;
}

std::vector<PlanDiagnostic> planTextProblems(const PlanDraft& draft) {
    std::vector<PlanDiagnostic> out;
    textRules(draft, out);
    return out;
}

std::vector<PlanDiagnostic> validatePlanDraft(const PlanDraft& d) {
    std::vector<PlanDiagnostic> out;
    textRules(d, out);
    if (std::any_of(out.begin(), out.end(), [&](const PlanDiagnostic& x) { return x.message == keyIssueText("plan"); })) return out;
    const auto& b = d.brief;
    if (b.tempoBpm < kMinPlanTempo || b.tempoBpm > kMaxPlanTempo)
        add(out, "plan.tempo", "brief.tempoBpm", "The tempo must be between 20 and 300 BPM");
    if (b.meterNumerator < 1 || b.meterNumerator > 32)
        add(out, "plan.meter", "brief.meterNumerator", "The beats per bar must be between 1 and 32");
    const int den = b.meterDenominator;
    if (den != 1 && den != 2 && den != 4 && den != 8 && den != 16 && den != 32)
        add(out, "plan.meter", "brief.meterDenominator", "The beat unit must be 1, 2, 4, 8, 16 or 32");
    if (b.targetSeconds < 0 || b.targetSeconds > kMaxPlanTargetSeconds)
        add(out, "plan.duration", "brief.targetSeconds", "The target duration must be unspecified (0) or 1 to 3600 seconds");
    if (b.layers != 0 && (b.layers < kMinSongLayers || b.layers > kMaxSongLayers))
        add(out, "plan.layers", "brief.layers", "The number of layers must be between 2 and 32, or not chosen");
    if (!b.tuning.empty() && !theory::findLowTuning(b.tuning))
        add(out, "plan.tuning", "brief.tuning", "The tuning must be drop_d, drop_c_sharp or drop_c, or not chosen");
    if (d.sections.empty()) add(out, "plan.sections", "sections", "A plan needs at least one section");
    std::set<std::string> labels;
    for (std::size_t i = 0; i < d.sections.size() && i < kMaxPlanSections; ++i) {
        const auto& s = d.sections[i];
        const std::string f = "sections[" + std::to_string(i) + "]";
        if (s.label.empty()) add(out, "plan.section_label", f + ".label", "Section " + std::to_string(i + 1) + " needs a name");
        else if (!labels.insert(asciiLower(s.label)).second)
            add(out, "plan.section_label", f + ".label", "The section name '" + s.label + "' is used twice");
        if (s.bars < 1 || s.bars > kMaxPlanBar) add(out, "plan.section_bars", f + ".bars", "Section '" + s.label + "' needs at least one bar");
    }
    const int total = totalBarsOf(d);
    if (total > kMaxPlanBar) add(out, "plan.sections", "sections", "The plan is longer than 100000 bars");
    if (d.songKinds.empty() && d.sectionKinds.empty()) add(out, "plan.kinds", "kinds", "Turn on at least one kind of work");
    for (auto k : d.songKinds)
        if (!isSongKind(k)) add(out, "plan.kinds", "songKinds", std::string(taskKindName(k)) + " is planned per section, not song-wide");
    for (auto k : d.sectionKinds)
        if (isSongKind(k)) add(out, "plan.kinds", "sectionKinds", std::string(taskKindName(k)) + " is planned song-wide, not per section");
    if (planBriefText(d).size() > kMaxBriefBytes && b.prompt.size() <= kMaxBriefBytes)
        add(out, "plan.prompt", "brief.prompt", "The prompt and the structured fields together exceed 16384 bytes");
    if (!hasPlanErrors(out) && b.targetSeconds > 0) {
        const double est = estimatePlanSeconds(total, b.tempoBpm, b.meterNumerator, b.meterDenominator);
        if (std::fabs(est - b.targetSeconds) > kPlanDurationWarnRatio * b.targetSeconds)
            add(out, "plan.duration", "brief.targetSeconds",
                "The sections last about " + fmtSeconds(est) + ", not the target " + fmtSeconds(b.targetSeconds) +
                    "; change the sections or the tempo, or keep it as it is",
                PlanSeverity::Warning);
    }
    return out;
}

bool hasPlanErrors(const std::vector<PlanDiagnostic>& diagnostics) {
    return std::any_of(diagnostics.begin(), diagnostics.end(), [](const PlanDiagnostic& x) { return x.severity == PlanSeverity::Error; });
}

Result<TaskGraph> planGraphFor(const PlanDraft& d) {
    auto diags = validatePlanDraft(d);
    for (const auto& x : diags)
        if (x.severity == PlanSeverity::Error) return Result<TaskGraph>::fail("orch.plan.invalid", x.field + ": " + x.message);
    std::vector<SongSection> sections;
    int bar = 1;
    for (const auto& s : d.sections) {
        sections.push_back({s.label, bar, bar + s.bars - 1});
        bar += s.bars;
    }
    auto full = planSongDag(sections);
    if (!full.ok()) return full.error();
    // Keep enabled tasks; a removed prerequisite is replaced by its own (effective) prerequisites, in order.
    std::map<std::string, std::vector<std::string>, std::less<>> effective;  // key -> enabled prerequisites
    TaskGraph out;
    for (const auto& t : full.value().tasks()) {
        std::vector<std::string> pre;
        for (const auto& p : t.prerequisites) {
            const auto* pt = full.value().find(p);
            if (pt && kindEnabled(d, pt->kind)) {
                if (std::find(pre.begin(), pre.end(), p) == pre.end()) pre.push_back(p);
            } else {
                for (const auto& q : effective[p])
                    if (std::find(pre.begin(), pre.end(), q) == pre.end()) pre.push_back(q);
            }
        }
        effective[t.key] = pre;
        if (!kindEnabled(d, t.kind)) continue;
        PlannedTask copy = t;
        copy.prerequisites = pre;
        if (auto s = out.addTask(std::move(copy)); !s.ok()) return s.error();
    }
    return out;
}

PlanPreview previewPlan(const PlanDraft& d) {
    PlanPreview p;
    p.diagnostics = validatePlanDraft(d);
    p.valid = !hasPlanErrors(p.diagnostics);
    int bar = 1;
    for (const auto& s : d.sections) {
        const int bars = std::max(0, s.bars);
        p.ranges.push_back({s.label, bar, bar + std::max(bars, 1) - 1});
        bar += bars;
    }
    p.totalBars = totalBarsOf(d);
    p.estimatedSeconds = estimatePlanSeconds(p.totalBars, d.brief.tempoBpm, d.brief.meterNumerator, d.brief.meterDenominator);
    std::string t;
    t += "Plan \"" + d.name + "\": " + std::to_string(d.sections.size()) + " sections, " + std::to_string(p.totalBars) + " bars at " +
         std::to_string(d.brief.tempoBpm) + " BPM in " + std::to_string(d.brief.meterNumerator) + "/" +
         std::to_string(d.brief.meterDenominator) + " (estimate " + fmtSeconds(p.estimatedSeconds) +
         " from the plan, not a measurement of music).\n";
    for (const auto& r : p.ranges) t += "- " + r.label + ": bars " + std::to_string(r.fromBar) + "-" + std::to_string(r.toBar) + "\n";
    t += "Song-wide work: " + kindsText(canonicalKinds(d.songKinds, songKindOrder())) +
         ". Per section: " + kindsText(canonicalKinds(d.sectionKinds, sectionKindOrder())) + ".\n";
    if (p.valid) {
        auto g = planGraphFor(d);
        if (g.ok()) {
            p.graph = std::move(g).take();
            t += std::to_string(p.graph.tasks().size()) + " tasks would be planned (all queued; nothing starts until approved):\n";
            for (const auto& task : p.graph.tasks()) {
                t += "- " + task.key + " (" + task.role + ", " +
                     (task.region.song ? std::string("whole song")
                                       : task.region.label + " bars " + std::to_string(task.region.fromBar) + "-" +
                                             std::to_string(task.region.toBar)) +
                     ")";
                if (!task.prerequisites.empty()) {
                    t += " after ";
                    for (std::size_t i = 0; i < task.prerequisites.size(); ++i) t += (i ? ", " : "") + task.prerequisites[i];
                }
                t += "\n";
            }
        } else {
            p.valid = false;
            p.diagnostics.push_back({g.error().code, "sections", g.error().message, PlanSeverity::Error});
        }
    }
    const std::size_t errors = static_cast<std::size_t>(std::count_if(p.diagnostics.begin(), p.diagnostics.end(),
                                                                      [](const PlanDiagnostic& x) { return x.severity == PlanSeverity::Error; }));
    if (!p.diagnostics.empty()) {
        t += std::to_string(errors) + " problem(s), " + std::to_string(p.diagnostics.size() - errors) + " warning(s):\n";
        for (const auto& x : p.diagnostics)
            t += std::string(x.severity == PlanSeverity::Error ? "Problem" : "Warning") + " (" + x.field + "): " + x.message + "\n";
    }
    if (!p.valid) t += "This plan cannot start until the problems are fixed.\n";
    p.text = std::move(t);
    return p;
}

std::string planBriefText(const PlanDraft& d) {
    const auto& b = d.brief;
    std::string s = b.prompt;
    auto line = [&](const std::string& label, const std::string& v) {
        if (v.empty()) return;
        if (!s.empty()) s += "\n";
        s += label + ": " + v;
    };
    line("Genre", b.genre);
    line("Mood", b.mood);
    line("Key", b.key);
    // MG-1288: a tempo or metre nobody chose is not sent while the plan decides such values (the registered-run client,
    // planDecides false, keeps both lines).
    if (!(d.defaults.tempo && d.defaults.planDecides)) line("Tempo", std::to_string(b.tempoBpm) + " BPM");
    if (!(d.defaults.metre && d.defaults.planDecides))
        line("Metre", std::to_string(b.meterNumerator) + "/" + std::to_string(b.meterDenominator));
    if (b.targetSeconds > 0) line("Target duration", fmtSeconds(b.targetSeconds));
    std::string inst;
    for (const auto& i : b.instruments) inst += (inst.empty() ? "" : ", ") + i;
    line("Instruments", inst);
    for (const auto& c : b.constraints) line("Constraint", c);
    std::string secs;
    for (const auto& x : d.sections) secs += (secs.empty() ? "" : ", ") + x.label + " " + std::to_string(x.bars);
    line("Sections (bars)", secs);
    return s;
}

PlanStatedValues planStatedValues(const PlanDraft& d) {  // MG-2222
    PlanStatedValues v;
    v.tempo = !d.defaults.tempo;
    v.metre = !d.defaults.metre;
    v.key = !d.brief.key.empty() || !ai::statedKeysInPrompt(d.brief.prompt).empty();
    return v;
}

Json planDraftToJson(const PlanDraft& d) {
    Json j = Json::object();
    j["schema"] = Json(kPlanDraftSchema);
    j["name"] = Json(d.name);
    Json b = Json::object();
    b["prompt"] = Json(d.brief.prompt);
    b["genre"] = Json(d.brief.genre);
    b["mood"] = Json(d.brief.mood);
    b["key"] = Json(d.brief.key);
    b["tempoBpm"] = Json(d.brief.tempoBpm);
    b["meterNumerator"] = Json(d.brief.meterNumerator);
    b["meterDenominator"] = Json(d.brief.meterDenominator);
    b["targetSeconds"] = Json(d.brief.targetSeconds);
    b["instruments"] = listJson(d.brief.instruments);
    b["constraints"] = listJson(d.brief.constraints);
    if (d.brief.layers != 0) b["layers"] = Json(d.brief.layers);  // MG-3538: older drafts keep their bytes
    if (!d.brief.tuning.empty()) b["tuning"] = Json(d.brief.tuning);
    j["brief"] = b;
    Json secs = Json::array();
    for (const auto& s : d.sections) {
        Json o = Json::object();
        o["label"] = Json(s.label);
        o["bars"] = Json(s.bars);
        if (!s.from.empty() && s.from != s.label) o["from"] = Json(s.from);  // MG-3986: other plans keep their bytes
        secs.push(o);
    }
    j["sections"] = secs;
    j["songKinds"] = kindsJson(canonicalKinds(d.songKinds, songKindOrder()));
    j["sectionKinds"] = kindsJson(canonicalKinds(d.sectionKinds, sectionKindOrder()));
    return j;
}

Result<PlanDraft> planDraftFromJson(const Json& j) {
    using R = Result<PlanDraft>;
    if (!j.isObject() || j["schema"].asString() != kPlanDraftSchema) return R::fail("orch.plan.record", "not an mg.plan.draft/1 record");
    const Json& b = j["brief"];
    if (!j["name"].isString() || !b.isObject() || !j["sections"].isArray() || !j["songKinds"].isArray() || !j["sectionKinds"].isArray())
        return R::fail("orch.plan.record", "a plan draft record is missing fields");
    PlanDraft d;
    d.name = j["name"].asString();
    for (const char* f : {"prompt", "genre", "mood", "key"})
        if (!b[f].isString()) return R::fail("orch.plan.record", std::string("brief.") + f + " is not text");
    for (const char* f : {"tempoBpm", "meterNumerator", "meterDenominator", "targetSeconds"})
        if (!b[f].isInt()) return R::fail("orch.plan.record", std::string("brief.") + f + " is not an integer");
    d.brief.prompt = b["prompt"].asString();
    d.brief.genre = b["genre"].asString();
    d.brief.mood = b["mood"].asString();
    d.brief.key = b["key"].asString();
    auto toInt = [](const Json& v) { return static_cast<int>(std::clamp<std::int64_t>(v.asInt(), -1000000000, 1000000000)); };
    d.brief.tempoBpm = toInt(b["tempoBpm"]);
    d.brief.meterNumerator = toInt(b["meterNumerator"]);
    d.brief.meterDenominator = toInt(b["meterDenominator"]);
    d.brief.targetSeconds = toInt(b["targetSeconds"]);
    if (b.contains("layers")) {
        if (!b["layers"].isInt()) return R::fail("orch.plan.record", "brief.layers is not an integer");
        d.brief.layers = toInt(b["layers"]);
    }
    if (b.contains("tuning")) {
        if (!b["tuning"].isString()) return R::fail("orch.plan.record", "brief.tuning is not text");
        d.brief.tuning = b["tuning"].asString();
    }
    for (const char* f : {"instruments", "constraints"}) {
        if (!b[f].isArray()) return R::fail("orch.plan.record", std::string("brief.") + f + " is not a list");
        for (const auto& v : b[f].asArray()) {
            if (!v.isString()) return R::fail("orch.plan.record", std::string("brief.") + f + " holds a non-text item");
            (std::string(f) == "instruments" ? d.brief.instruments : d.brief.constraints).push_back(v.asString());
        }
    }
    for (const auto& s : j["sections"].asArray()) {
        if (!s.isObject() || !s["label"].isString() || !s["bars"].isInt()) return R::fail("orch.plan.record", "a section is malformed");
        if (s.contains("from") && !s["from"].isString()) return R::fail("orch.plan.record", "a section's earlier name is not text");
        d.sections.push_back({s["label"].asString(), toInt(s["bars"]), s["from"].asString()});
    }
    for (const char* f : {"songKinds", "sectionKinds"})
        for (const auto& v : j[f].asArray()) {
            auto k = taskKindFromName(v.asString());
            if (!k) return R::fail("orch.plan.record", "unknown kind of work '" + v.asString() + "'");
            (std::string(f) == "songKinds" ? d.songKinds : d.sectionKinds).push_back(*k);
        }
    return d;
}

std::string planDraftHash(const PlanDraft& d) { return ws::contentHash(ws::BlobKind::Brief, planDraftToJson(d).dump()); }

std::string_view planStatusName(PlanStatus s) {
    switch (s) {
        case PlanStatus::Draft: return "draft";
        case PlanStatus::Rejected: return "rejected";
        case PlanStatus::Started: return "started";
        case PlanStatus::Damaged: return "damaged";
    }
    return "draft";
}

// ---------------- PlanEditor ----------------

PlanEditor::PlanEditor(ws::WorkspaceService& song, ws::IdGenerator& ids, Clock clock) : song_(&song), ids_(&ids), clock_(std::move(clock)) {}

ws::UtcTime PlanEditor::now() const {
    if (clock_) return clock_();
    return ws::UtcTime{std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count()};
}

namespace {

// Appends one revision in an open transaction. `plan` empty = new plan (its id is the event id).
Result<std::string> appendRevision(ws::StoreTransaction& w, ws::IdGenerator& ids, const std::string& subject, const std::string& plan,
                                   const PlanDraft& draft, const std::optional<std::string>& parent,
                                   const std::optional<std::pair<std::string, std::string>>& source, const std::string& aiPlan, ws::UtcTime at) {
    const std::string bytes = planDraftToJson(draft).dump();
    auto put = w.writeBlobs().put(ws::BlobKind::Brief, bytes);
    if (!put.ok()) return put.error();
    auto eid = ids.next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    Json p = Json::object();
    p["schema"] = Json(kPlanEventSchema);
    p["plan"] = Json(plan.empty() ? eid.value().str() : plan);
    p["hash"] = Json(ws::contentHash(ws::BlobKind::Brief, bytes));
    p["parent"] = parent ? Json(*parent) : Json();
    p["name"] = Json(draft.name);
    p["actor"] = Json("user");
    if (source) {
        Json s = Json::object();
        s["plan"] = Json(source->first);
        s["hash"] = Json(source->second);
        p["source"] = s;
    }
    if (plan.empty() && !aiPlan.empty()) p["aiPlan"] = Json(aiPlan);  // MG-3985: other plans keep their bytes
    if (auto st = w.appendEvent(ws::EventRecord{eid.value(), kPlanRevisionEvent, subject, p.dump(), at}); !st.ok()) return st.error();
    return plan.empty() ? eid.value().str() : plan;
}

Status appendDecision(ws::StoreTransaction& w, ws::IdGenerator& ids, const std::string& subject, const std::string& plan,
                      const std::string& choice, const std::string& revisionHash, const std::string& rationale,
                      const std::optional<ws::SessionId>& session, ws::UtcTime at) {
    auto eid = ids.next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    Json p = Json::object();
    p["schema"] = Json(kPlanEventSchema);
    p["plan"] = Json(plan);
    p["choice"] = Json(choice);
    p["revisionHash"] = Json(revisionHash);
    p["rationale"] = Json(rationale);
    p["actor"] = Json("user");
    if (session) p["session"] = Json(session->str());
    return w.appendEvent(ws::EventRecord{eid.value(), kPlanDecisionEvent, subject, p.dump(), at});
}

Result<PlanRecord> recordOf(ws::WorkspaceService& song, const std::string& plan) {
    auto rd = song.store().read();
    if (!rd.ok()) return rd.error();
    auto f = foldPlans(*rd.value(), song.info().id.str());
    if (!f.ok()) return f.error();
    auto r = findPlan(f.value(), plan);
    if (!r.ok()) return r.error();
    return *r.value();
}

Status checkHead(const PlanRecord& r, std::string_view expectedHead) {
    if (r.status == PlanStatus::Started) return Status::fail("orch.plan.started", "the plan already started a session; it can no longer change");
    if (r.status == PlanStatus::Damaged) return Status::fail("orch.plan.damaged", "the plan's newest revision is damaged: " + r.damage);
    if (r.headHash != expectedHead)
        return Status::fail("orch.plan.stale", "the plan was saved since you opened it; reload it and apply your changes again");
    return okStatus();
}

}  // namespace

Result<PlanEditor::SavedIn> PlanEditor::saveIn(ws::StoreTransaction& w, const PlanDraft& draft, const TaskActor& actor) {
    if (auto s = writable(*song_, actor); !s.ok()) return s.error();
    auto text = planTextProblems(draft);
    if (!text.empty()) return fail("orch.plan.invalid_text", text.front().field + ": " + text.front().message);
    const std::string subject = song_->info().id.str();
    auto f = foldPlans(w, subject);  // MG-4169: an unreadable history stores nothing
    if (!f.ok() && f.error().code == "orch.plan.history_unreadable") return f.error();
    auto id = appendRevision(w, *ids_, subject, "", draft, std::nullopt, std::nullopt, "", now());
    if (!id.ok()) return id.error();
    return SavedIn{id.value(), planDraftHash(draft)};
}

Status PlanEditor::recordStartIn(ws::StoreTransaction& w, std::string_view plan, std::string_view expectedHead, const ws::SessionId& session) {
    const std::string subject = song_->info().id.str();
    auto f = foldPlans(w, subject);
    if (!f.ok()) return f.error();
    auto r = findPlan(f.value(), plan);
    if (!r.ok()) return r.error();
    if (auto s = checkHead(*r.value(), expectedHead); !s.ok()) return s;
    if (r.value()->status == PlanStatus::Rejected) return Status::fail("orch.plan.rejected", "the plan is rejected; edit and save it before starting");
    return appendDecision(w, *ids_, subject, r.value()->id, "start", r.value()->headHash, "", session, now());
}

Result<PlanRecord> PlanEditor::save(std::string_view plan, const PlanDraft& draft, std::string_view expectedHead, const TaskActor& actor,
                                    std::string_view aiPlan) {
    if (auto s = writable(*song_, actor); !s.ok()) return s.error();
    auto text = planTextProblems(draft);
    if (!text.empty()) return fail("orch.plan.invalid_text", text.front().field + ": " + text.front().message);
    const std::string subject = song_->info().id.str();
    const ws::UtcTime at = now();
    auto tx = song_->store().write();
    if (!tx.ok()) return mapTxError(tx.error());
    auto& w = *tx.value();
    std::optional<std::string> parent;
    // MG-4169: the history is read before anything is written, also for a new plan, so an unreadable history stores
    // nothing (the record read back after the commit would otherwise fail on a revision already stored).
    auto f = foldPlans(w, subject);
    if (plan.empty()) {
        if (!expectedHead.empty()) return fail("orch.plan.stale", "a new plan has no previous revision");
        if (!f.ok() && f.error().code == "orch.plan.history_unreadable") return f.error();
    } else {
        if (!f.ok()) return f.error();
        auto r = findPlan(f.value(), plan);
        if (!r.ok()) return r.error();
        if (auto s = checkHead(*r.value(), expectedHead); !s.ok()) return s.error();
        parent = r.value()->headHash;
    }
    auto id = appendRevision(w, *ids_, subject, std::string(plan), draft, parent, std::nullopt, std::string(aiPlan), at);
    if (!id.ok()) return id.error();
    if (auto s = w.commit(); !s.ok()) return s.error();
    tx.value().reset();  // MG-592 follow-up: a store has one transaction at a time (SQLite); release it before reading
    return recordOf(*song_, id.value());
}

Result<PlanRecord> PlanEditor::reject(std::string_view plan, std::string_view expectedHead, std::string rationale, const TaskActor& actor) {
    if (auto s = writable(*song_, actor); !s.ok()) return s.error();
    if (rationale.size() > kMaxPlanRationaleBytes || !cleanText(rationale, true))
        return fail("orch.plan.rationale", "a reason has at most 2000 bytes of text without control characters");
    const std::string subject = song_->info().id.str();
    const ws::UtcTime at = now();
    auto tx = song_->store().write();
    if (!tx.ok()) return mapTxError(tx.error());
    auto& w = *tx.value();
    auto f = foldPlans(w, subject);
    if (!f.ok()) return f.error();
    auto r = findPlan(f.value(), plan);
    if (!r.ok()) return r.error();
    if (auto s = checkHead(*r.value(), expectedHead); !s.ok()) return s.error();
    if (r.value()->status == PlanStatus::Rejected) return fail("orch.plan.rejected", "this revision of the plan is already rejected");
    if (auto s = appendDecision(w, *ids_, subject, r.value()->id, "reject", r.value()->headHash, rationale, std::nullopt, at); !s.ok())
        return s.error();
    if (auto s = w.commit(); !s.ok()) return s.error();
    tx.value().reset();  // MG-592 follow-up: a store has one transaction at a time (SQLite); release it before reading
    return recordOf(*song_, std::string(plan));
}

Result<PlanRecord> PlanEditor::createAlternative(std::string_view plan, std::string name, const TaskActor& actor) {
    if (auto s = writable(*song_, actor); !s.ok()) return s.error();
    const std::string subject = song_->info().id.str();
    const ws::UtcTime at = now();
    auto tx = song_->store().write();
    if (!tx.ok()) return mapTxError(tx.error());
    auto& w = *tx.value();
    auto f = foldPlans(w, subject);
    if (!f.ok()) return f.error();
    auto r = findPlan(f.value(), plan);
    if (!r.ok()) return r.error();
    if (r.value()->status == PlanStatus::Damaged) return fail("orch.plan.damaged", "the source plan's newest revision is damaged");
    auto draft = readDraft(w, r.value()->headHash);
    if (!draft.ok()) return draft.error();
    PlanDraft copy = std::move(draft).take();
    copy.name = std::move(name);
    auto text = planTextProblems(copy);
    if (!text.empty()) return fail("orch.plan.invalid_text", text.front().field + ": " + text.front().message);
    auto id = appendRevision(w, *ids_, subject, "", copy, std::nullopt, std::make_pair(r.value()->id, r.value()->headHash), r.value()->aiPlan, at);
    if (!id.ok()) return id.error();
    if (auto s = w.commit(); !s.ok()) return s.error();
    tx.value().reset();  // MG-592 follow-up: a store has one transaction at a time (SQLite); release it before reading
    return recordOf(*song_, id.value());
}

Result<std::vector<PlanRecord>> PlanEditor::list() {
    auto rd = song_->store().read();
    if (!rd.ok()) return rd.error();
    auto f = foldPlans(*rd.value(), song_->info().id.str());
    if (!f.ok()) return f.error();
    return std::move(f).take().plans;
}

Result<LoadedPlan> PlanEditor::load(std::string_view plan) {
    auto rd = song_->store().read();
    if (!rd.ok()) return rd.error();
    auto f = foldPlans(*rd.value(), song_->info().id.str());
    if (!f.ok()) return f.error();
    auto r = findPlan(f.value(), plan);
    if (!r.ok()) return r.error();
    if (r.value()->status == PlanStatus::Damaged) return fail("orch.plan.damaged", "the plan's newest revision is damaged: " + r.value()->damage);
    auto d = readDraft(*rd.value(), r.value()->headHash);
    if (!d.ok()) return d.error();
    return LoadedPlan{*r.value(), std::move(d).take()};
}

Result<PlanStart> PlanEditor::start(std::string_view plan, std::string_view expectedHead, DurableSessionConfig config, SessionService& sessions,
                                    const TaskActor& actor) {
    if (auto s = writable(*song_, actor); !s.ok()) return s.error();
    auto loaded = load(plan);
    if (!loaded.ok()) return loaded.error();
    const auto& rec = loaded.value().record;
    if (auto s = checkHead(rec, expectedHead); !s.ok()) return s.error();
    if (rec.status == PlanStatus::Rejected) return fail("orch.plan.rejected", "the plan is rejected; edit and save it before starting");
    std::vector<PlanDiagnostic> keys;  // MG-5023: a plan of an earlier version; starting it would store its text once more
    keyRules(loaded.value().draft, keys);
    if (!keys.empty()) return fail("orch.plan.invalid_text", keys.front().field + ": " + keys.front().message);
    auto graph = planGraphFor(loaded.value().draft);
    if (!graph.ok()) return graph.error();
    config.brief = planBriefText(loaded.value().draft);
    auto view = sessions.create(config, graph.value(), actor);
    if (!view.ok()) return view.error();
    const std::string subject = song_->info().id.str();
    auto tx = song_->store().write();
    Status recorded = tx.ok() ? okStatus() : Status(tx.error());
    if (recorded.ok()) {
        auto& w = *tx.value();
        // Re-check inside the transaction: nobody saved or started meanwhile.
        auto f = foldPlans(w, subject);
        if (!f.ok()) recorded = f.error();
        else if (auto r = findPlan(f.value(), plan); !r.ok()) recorded = r.error();
        else if (auto s = checkHead(*r.value(), expectedHead); !s.ok()) recorded = s;
        else if (auto a = appendDecision(w, *ids_, subject, rec.id, "start", rec.headHash, "", view.value().record.id, now()); !a.ok())
            recorded = a;
        else recorded = w.commit();
    }
    if (tx.ok()) tx.value().reset();  // MG-592 follow-up: release the transaction before reading the record back
    if (!recorded.ok())
        return fail("orch.plan.start_record", "session " + view.value().record.id.str() +
                                                  " was created but the plan's start could not be recorded (" + recorded.error().code +
                                                  "); review the session before starting the plan again");
    auto after = recordOf(*song_, rec.id);
    if (!after.ok()) return after.error();
    return PlanStart{std::move(after).take(), std::move(view).take()};
}

}  // namespace mg::orch
