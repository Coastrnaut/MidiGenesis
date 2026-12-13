// AI song creation flow, Qt-free part (MG-592). See include/midigenesis/composer/ai_song_flow.h.
#include "midigenesis/composer/ai_song_flow.h"

#include <cctype>
#include <map>

#include "midigenesis/composer/brief.h"
#include "midigenesis/mgl/authored_leads.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/format.h"

namespace mg::composer {

std::string_view aiFlowStepName(AiFlowStep s) {
    switch (s) {
        case AiFlowStep::Brief: return "brief";
        case AiFlowStep::Plan: return "plan";
        case AiFlowStep::Review: return "review";
        case AiFlowStep::Generate: return "generate";
        case AiFlowStep::Approve: return "approve";
    }
    return "brief";
}

std::string_view aiFlowStepLabel(AiFlowStep s) {
    switch (s) {
        case AiFlowStep::Brief: return "Brief";
        case AiFlowStep::Plan: return "AI plan";
        case AiFlowStep::Review: return "Plan review";
        case AiFlowStep::Generate: return "Generate the song";
        case AiFlowStep::Approve: return "Approve";
    }
    return "Brief";
}

int aiFlowStepNumber(AiFlowStep s) { return static_cast<int>(s) + 1; }

// MG-1982: "" without flags.
static std::string planFlagsNote(const std::vector<analysis::SongFlag>& flags) {
    if (flags.empty()) return {};
    return std::string(analysis::countsApart(flags) ? "This plan is valid, but it is not counted as a success: " : "Please check the plan: ") +
           analysis::songFlagsText(flags) + ".";
}

Result<AiFlowSnapshot> flowSnapshot(ws::WorkspaceService& song, std::string_view branch) {
    AiFlowSnapshot snap;
    auto brief = loadBriefDraft(song, branch);
    if (!brief.ok()) return brief.error();
    snap.briefSaved = brief.value().has_value() && !briefIsEmpty(*brief.value());
    orch::SongSessionPlanner planner(song);
    auto h = planner.history();
    if (!h.ok()) return h.error();
    if (!h.value().empty()) snap.latest = h.value().back();
    if (!snap.latest) {
        snap.step = snap.briefSaved ? AiFlowStep::Plan : AiFlowStep::Brief;
        return snap;
    }
    const auto& v = *snap.latest;
    switch (v.status) {
        case orch::LlmPlanStatus::Uncertain:
            snap.step = AiFlowStep::Plan;
            snap.note = "A plan request was recorded but no answer was stored (for example the studio closed); its outcome is "
                        "unknown and nothing was sent again. Ask for a plan when you are ready.";
            break;
        case orch::LlmPlanStatus::Refused:
            snap.step = AiFlowStep::Plan;
            snap.note = "The last plan was refused: " + (v.reasons.empty() ? std::string("no reason stored") : v.reasons.front().code) + ".";
            // MG-624: the refused text is kept locally beside its reasons and can be repaired without sending anything.
            if (!v.refusedMgl.empty()) snap.note += " Its text is kept in this song: choose Show refused plan to read and repair it.";
            else if (v.refusedMglMissing) snap.note += " Its text is not in this copy (archives leave refused plans out).";
            snap.note += " Ask again or continue offline.";
            break;
        case orch::LlmPlanStatus::ProviderFailed:
            snap.step = AiFlowStep::Plan;
            snap.note = "The last plan request failed (" + v.failureKind + "). Ask again or continue offline.";
            break;
        case orch::LlmPlanStatus::Proposed:
        case orch::LlmPlanStatus::OfflineFallback:
        case orch::LlmPlanStatus::NeedsRepair:
            snap.step = v.adoptedPlan ? AiFlowStep::Generate : AiFlowStep::Review;
            // Research mismatch item 11b: a plan tempo or metre that differs from the brief is announced, never adopted silently.
            if (!v.adoptedPlan)
                for (const auto& d : v.divergences) snap.note += (snap.note.empty() ? "" : " ") + orch::divergenceText(d);
            snap.note += (snap.note.empty() || v.flags.empty() ? "" : " ") + planFlagsNote(v.flags);
            // MG-1982: before the plan is used, say what it left out of the brief and what a repair removed.
            if (!v.adoptedPlan) {
                if (const std::string lost = orch::planTranslationText(v.translation); !lost.empty())
                    snap.note += (snap.note.empty() ? "" : " ") + std::string("Brief and plan differ: ") + lost + ".";
                if (const std::string dropped = orch::planRepairText(v.repair); !dropped.empty())
                    snap.note += (snap.note.empty() ? "" : " ") + std::string("The repair dropped: ") + dropped + ".";
            }
            break;
    }
    return snap;
}

namespace {

std::optional<mgl::KeySpec> keyFromText(const std::string& text) {
    const auto sp = text.find(' ');
    if (sp == std::string::npos || sp == 0 || sp + 1 >= text.size()) return std::nullopt;
    mgl::KeySpec k;
    k.tonic = text.substr(0, sp);
    k.mode = text.substr(sp + 1);
    for (char& c : k.mode) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return k;
}

}  // namespace

Result<std::string> generationPlanText(std::string_view proposedMgl, const orch::PlanDraft& reviewed) {
    auto loaded = mgl::loadPlanSource(proposedMgl);
    if (!loaded.document) return Error{"composer.flow.mgl", "the proposed MGL plan no longer loads"};
    mgl::Document doc = std::move(*loaded.document);
    doc.title = reviewed.name;
    if (auto k = keyFromText(reviewed.brief.key)) doc.key = *k;
    if (doc.tempos.empty()) doc.tempos.push_back(mgl::TempoStmt{});
    doc.tempos.front().bpm = static_cast<double>(reviewed.brief.tempoBpm);
    if (doc.meters.empty()) doc.meters.push_back(mgl::MeterStmt{});
    doc.meters.front().numerator = reviewed.brief.meterNumerator;
    doc.meters.front().denominator = reviewed.brief.meterDenominator;
    std::map<std::string, mgl::SectionStmt> old;
    for (const auto& s : doc.sections) old.emplace(s.name, s);
    std::vector<mgl::SectionStmt> sections;
    for (const auto& s : reviewed.sections) {
        mgl::SectionStmt st;
        if (auto it = old.find(s.label); it != old.end()) st = it->second;  // keep the section's type, energy and harmony
        st.name = s.label;
        st.bars = s.bars;
        sections.push_back(std::move(st));
    }
    doc.sections = std::move(sections);
    // MG-621 amendment 2026-12-03 (second): the lead an AI or the built-in planner wrote runs with chord_snap = 1 when
    // its engine declares it; explicit values stay. The stored proposal keeps the model's exact text.
    mgl::snapAuthoredLeads(doc);
    auto text = mgl::formatText(doc);
    if (!text.ok()) return Error{"composer.flow.plan", "the reviewed plan cannot be written as MGL"};
    auto check = mgl::checkPlan(*text.text);
    if (!check.ok()) {
        std::string codes;
        int n = 0;
        for (const auto& d : check.diagnostics) {
            if (d.severity != mgl::Severity::Error || n >= 3) continue;
            codes += (codes.empty() ? "" : ", ") + d.code;
            ++n;
        }
        return Error{"composer.flow.plan", "the reviewed plan does not validate as MGL (" + codes + ")"};
    }
    return *text.text;
}

}  // namespace mg::composer
