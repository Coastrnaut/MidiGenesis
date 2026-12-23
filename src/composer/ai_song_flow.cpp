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

namespace {

// The first three messages; the status line of the window has to stay readable.
std::string firstMessages(const std::vector<std::string>& messages) {
    constexpr std::size_t kShown = 3;
    std::string s;
    for (std::size_t i = 0; i < messages.size() && i < kShown; ++i) s += (i == 0 ? "" : "; ") + messages[i];
    if (messages.size() > kShown) s += "; and " + std::to_string(messages.size() - kShown) + " more";
    return s;
}

std::string planFlagsNote(const std::vector<mgl::SongFlag>& flags) {
    std::vector<std::string> problems, hints;
    bool noNotes = false;
    for (const auto& f : flags) {
        (f.countsApart ? problems : hints).push_back(f.message);
        if (f.code == mgl::kFlagNoNotes) noNotes = true;
    }
    std::string s;
    if (!problems.empty())
        s = "Look at this plan before you approve it: " + firstMessages(problems) + ". Ask for a new plan, or approve this one and " +
            (noNotes ? "add a track with notes yourself." : "write the missing or other notes yourself.");
    if (!hints.empty()) s += (s.empty() ? "" : " ") + std::string("Hint: ") + firstMessages(hints) + ".";
    return s;
}

void addSentence(std::string& text, const std::string& sentence) {
    if (!text.empty() && !sentence.empty()) text += " ";
    text += sentence;
}

}  // namespace

std::string planReviewNote(const std::vector<mgl::SongFlag>& flags, const std::vector<orch::PlanPart>& translation,
                           const orch::PlanRepairReport& repair) {
    std::string note = planFlagsNote(flags);
    if (const std::string used = orch::planValuesUsedText(translation); !used.empty()) addSentence(note, used);  // MG-1280 amendment 001
    addSentence(note, orch::planAddedText(translation));  // MG-3546 amendment 001
    std::vector<orch::PlanPart> parts;
    for (const auto& p : translation)
        if (p.part != "tempo" && p.part != "metre") parts.push_back(p);
    if (const std::string lost = orch::planTranslationText(parts); !lost.empty()) addSentence(note, "Brief and plan differ: " + lost + ".");
    if (const std::string dropped = orch::planRepairText(repair); !dropped.empty()) addSentence(note, "The repair dropped: " + dropped + ".");
    return note;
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
            if (!v.adoptedPlan) {
                for (const auto& d : v.divergences) addSentence(snap.note, orch::divergenceText(d, v.translation));
                addSentence(snap.note, planReviewNote(v.flags, v.translation, v.repair));  // MG-1982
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

std::string standInPlanText(const orch::PlanDraft& base) {
    auto plan = orch::builtInPlan(base);
    if (!plan.ok()) return {};
    auto text = generationPlanText(plan.value().mgl, plan.value().draft);
    return text.ok() ? std::move(text).take() : std::string();
}

// MG-3775: see the header.
std::vector<PlanSectionState> planSectionStates(const orch::PlanDraft& plan, const orch::SessionView* session, bool planApproved) {
    std::vector<PlanSectionState> out;
    for (const auto& r : orch::previewPlan(plan).ranges) {
        PlanSectionState row{r.label, r.fromBar, r.toBar, {}};
        if (!planApproved) {
            row.state = kSectionPlanNotApproved;
            out.push_back(std::move(row));
            continue;
        }
        bool any = false, waiting = false, attention = false, allDone = true;
        if (session)
            for (const auto& t : session->tasks) {
                if (t.region.song || t.region.toBar < r.fromBar || t.region.fromBar > r.toBar) continue;
                any = true;
                switch (t.state) {
                    case orch::TaskState::WaitingApproval: waiting = true; break;
                    case orch::TaskState::Failed:
                    case orch::TaskState::Cancelled:
                    case orch::TaskState::Interrupted:
                    case orch::TaskState::Uncertain: attention = true; break;
                    default: break;
                }
                if (t.state != orch::TaskState::Succeeded) allDone = false;
            }
        if (!session) row.state = kSectionNotFinished;
        else if (!any) row.state = kSectionNoWork;
        else if (waiting) row.state = kSectionWaiting;
        else if (attention) row.state = kSectionAttention;
        else if (allDone) row.state = kSectionApproved;
        else row.state = kSectionNotFinished;
        out.push_back(std::move(row));
    }
    return out;
}

}  // namespace mg::composer
