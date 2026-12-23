// AI song creation flow, Qt-free part (MG-592). See include/midigenesis/composer/ai_song_flow.h.
#include "midigenesis/composer/ai_song_flow.h"

#include <algorithm>
#include <cctype>
#include <map>
#include <set>

#include "midigenesis/ai/ai.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/mgl/authored_leads.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/theory/theory.h"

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

std::string lowered(std::string_view text) {
    std::string s(text);
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::string trimmed(std::string_view text) {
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
    k.mode = lowered(std::string_view(text).substr(modeAt));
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

// The reason why the sections' names cannot be used, or "". Capitals make no difference, except between two names that the AI's
// plan has itself (`planned`): a plan without edits stays as it is.
std::string sectionNameProblem(const std::vector<orch::PlanSection>& rows, const std::map<std::string, std::size_t>& planned) {
    std::map<std::string, std::size_t> seen;
    std::vector<std::string> names;
    for (const auto& r : rows) names.push_back(r.label);
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const std::string number = std::to_string(i + 1);
        const std::string& name = rows[i].label;
        if (name.empty()) return "section " + number + " has no name";
        if (!mgl::isIdentifier(name))
            return "section " + number + ": \"" + name + "\" can't be a section name; use letters, digits and _, for example " + allowedSectionName(name, names);
        const auto [first, isNew] = seen.emplace(lowered(name), i + 1);
        const std::string& other = rows[first->second - 1].label;
        if (!isNew && (name == other || !planned.count(name) || !planned.count(other)))
            return "sections " + std::to_string(first->second) + " and " + number + " have the same name \"" + name + "\"; give one of them another name";
    }
    return {};
}

// The person's rows with the details of the plan's sections; the tracks name the sections as the person does.
Result<bool> applySections(mgl::Document& doc, const std::vector<orch::PlanSection>& rows) {
    constexpr std::size_t kNone = static_cast<std::size_t>(-1);
    std::map<std::string, std::size_t> planned;  // name in the AI's plan -> its section
    for (std::size_t i = 0; i < doc.sections.size(); ++i) planned.emplace(doc.sections[i].name, i);
    if (const std::string why = sectionNameProblem(rows, planned); !why.empty()) return Error{"composer.flow.section", why};
    std::map<std::string, std::string> newName;  // name in the AI's plan -> name of the row that has the section
    std::vector<std::size_t> source(rows.size(), kNone);
    const auto take = [&](std::size_t row, const std::string& name) {
        const auto it = planned.find(name);
        if (it != planned.end() && newName.emplace(name, rows[row].label).second) source[row] = it->second;
    };
    for (std::size_t r = 0; r < rows.size(); ++r)
        if (!rows[r].from.empty()) take(r, rows[r].from);
    for (std::size_t r = 0; r < rows.size(); ++r)
        if (source[r] == kNone) take(r, rows[r].label);

    std::vector<mgl::SectionStmt> sections;
    std::set<std::string> labels;
    for (std::size_t r = 0; r < rows.size(); ++r) {
        mgl::SectionStmt st;
        if (source[r] != kNone) st = doc.sections[source[r]];  // the section's type, energy, harmony and the rest
        st.name = rows[r].label;
        st.bars = rows[r].bars;
        sections.push_back(std::move(st));
        labels.insert(rows[r].label);
    }
    for (auto& t : doc.tracks) {
        std::vector<std::string*> names;
        for (auto& s : t.sections) names.push_back(&s);
        for (auto& o : t.overrides) names.push_back(&o.section);
        for (std::string* n : names) {
            if (const auto it = newName.find(*n); it != newName.end()) *n = it->second;
            else if (planned.count(*n) && labels.count(*n))
                return Error{"composer.flow.section", "track \"" + t.name + "\" plays in section \"" + *n +
                                                          "\", which was removed, and another section now has that name; give that section another name"};
        }
    }
    doc.sections = std::move(sections);
    return true;
}

}  // namespace

Result<mgl::KeySpec> planKeyFromText(std::string_view text) {
    std::string t = trimmed(text);
    for (const std::string_view before : {"in the key of ", "in ", "key of ", "key: ", "key "})
        if (lowered(t).rfind(before, 0) == 0) {
            t = trimmed(std::string_view(t).substr(before.size()));
            break;
        }
    if (!t.empty()) t[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(t[0])));
    if (auto k = noteAndMode(t)) return *k;
    if (auto k = promptKey(t)) return *k;
    return Error{"composer.flow.key", "\"" + trimmed(text) + "\" can't be read as a key; write it like F#m, F# minor or E"};
}

std::string allowedSectionName(std::string_view wanted, const std::vector<std::string>& taken) {
    std::string base;
    for (const char c : wanted) {
        if (static_cast<unsigned char>(c) < 0x80 && (std::isalnum(static_cast<unsigned char>(c)) || c == '_')) base += c;
        else if (!base.empty() && base.back() != '_') base += '_';
    }
    while (!base.empty() && base.back() == '_') base.pop_back();
    if (base.empty()) base = "section";
    if (std::isdigit(static_cast<unsigned char>(base.front()))) base = "section_" + base;
    base.resize(std::min<std::size_t>(base.size(), 56));  // room for a number; a name has at most 64 characters
    std::set<std::string> used;
    for (const auto& n : taken) used.insert(lowered(n));
    std::string name = base;
    for (int n = 2; used.count(lowered(name)); ++n) name = base + "_" + std::to_string(n);
    return name;
}

Result<std::string> generationPlanText(std::string_view proposedMgl, const orch::PlanDraft& reviewed) {
    auto loaded = mgl::loadPlanSource(proposedMgl);
    if (!loaded.document) return Error{"composer.flow.mgl", "the proposed MGL plan no longer loads"};
    mgl::Document doc = std::move(*loaded.document);
    doc.title = reviewed.name;
    if (!trimmed(reviewed.brief.key).empty()) {
        auto k = planKeyFromText(reviewed.brief.key);
        if (!k.ok()) return Error{k.error().code, "the key field: " + k.error().message};
        doc.key = std::move(k).take();
    }
    if (doc.tempos.empty()) doc.tempos.push_back(mgl::TempoStmt{});
    doc.tempos.front().bpm = static_cast<double>(reviewed.brief.tempoBpm);
    if (doc.meters.empty()) doc.meters.push_back(mgl::MeterStmt{});
    doc.meters.front().numerator = reviewed.brief.meterNumerator;
    doc.meters.front().denominator = reviewed.brief.meterDenominator;
    if (auto done = applySections(doc, reviewed.sections); !done.ok()) return done.error();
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
