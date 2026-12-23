// MG-1974: a long plan by outline first, then one request per harmony. Contract:
// specs/1974-mg-1974-mgl-plan-and-diagnostics-system-interact-part-2/contracts/outline-plan.md.
#include "midigenesis/orchestration/long_plan.h"

#include <algorithm>
#include <cctype>
#include <sstream>
#include <string_view>

#include "midigenesis/orchestration/prompt_kit.h"

namespace mg::orch {

namespace {

bool identChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-' || c == '.'; }

std::vector<std::string> lines(const std::string& text) {
    std::vector<std::string> out;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        out.push_back(line);
    }
    return out;
}

std::string trimLeft(const std::string& s) {
    std::size_t i = 0;
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) ++i;
    return s.substr(i);
}

std::string startsWord(const std::string& line, std::string_view word) {
    const std::string t = trimLeft(line);
    if (t.size() <= word.size() || t.compare(0, word.size(), word) != 0 || (t[word.size()] != ' ' && t[word.size()] != '\t'))
        return {};
    return t;
}

// The name after "HARMONY " at position `at` of `text`.
std::string nameAt(const std::string& text, std::size_t at) {
    std::size_t i = at + 7;
    while (i < text.size() && (text[i] == ' ' || text[i] == '\t')) ++i;
    std::size_t j = i;
    while (j < text.size() && identChar(text[j])) ++j;
    return text.substr(i, j - i);
}

// The section name: the word after SECTION.
std::string sectionName(const std::string& t) {
    std::size_t i = 7;
    while (i < t.size() && t[i] == ' ') ++i;
    std::size_t j = i;
    while (j < t.size() && t[j] != ' ' && t[j] != '{') ++j;
    return t.substr(i, j - i);
}

struct Wanted {
    std::string name;
    std::vector<std::string> sections;
};

std::string joined(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& x : v) s += (s.empty() ? "" : ", ") + x;
    return s;
}

}  // namespace

OutlinePlanResult planByOutline(const PlanDraft& base, ai::ModelProvider& provider, const std::string& model,
                                const OutlinePlanOptions& options, const PlanRequestRecorder& record) {
    OutlinePlanResult out;
    const auto send = [&](ai::StructuredRequest& req, OutlinePlanStep step, std::string truncatedReason,
                          std::string& text) -> bool {
        step.requestDigest = llmPlanRequestDigest(req);
        if (record && !record(req)) {
            out.steps.push_back(step);
            out.reason = kOutlineStopRecordRefused;
            return false;
        }
        const ai::StructuredResponse r = provider.send(req);
        step.stopReason = ai::stopReasonName(r.stopReason);
        out.steps.push_back(step);
        if (!r.ok) {
            out.reason = kOutlineStopSendFailed;
            return false;
        }
        if (r.stopReason == ai::StopReason::MaxTokens) {
            out.reason = std::move(truncatedReason);
            return false;
        }
        text = r.text;
        return true;
    };

    // 1. The outline: the one-shot request plus the outline instruction.
    ai::StructuredRequest outlineReq = llmPlanRequest(base, model, options.outlineMaxTokens, {}, options.prompt);
    auto outlineText = renderPromptById("plan.outline", 1, {});
    if (!outlineText.ok() || outlineReq.turns.empty()) {
        out.reason = kOutlineStopSendFailed;
        return out;
    }
    outlineReq.turns.back().text += "\n\n" + outlineText.value();
    std::string reply;
    if (!send(outlineReq, OutlinePlanStep{"outline", {}, {}, {}, {}}, kOutlineStopOutlineTruncated, reply)) return out;
    const std::string outline = extractMgl(reply).value_or(reply);

    // 2. The harmony names the sections use and the outline does not define, in order of first use.
    std::vector<std::string> defined;
    std::vector<Wanted> wanted;
    const std::vector<std::string> outlineLines = lines(outline);
    for (const auto& line : outlineLines) {
        const std::string h = startsWord(line, "HARMONY");
        if (!h.empty() && h.find('{') != std::string::npos) defined.push_back(nameAt(h, 0));
    }
    for (const auto& line : outlineLines) {
        const std::string sec = startsWord(line, "SECTION");
        if (sec.empty()) continue;
        const std::string section = sectionName(sec);
        for (std::size_t at = sec.find("HARMONY"); at != std::string::npos; at = sec.find("HARMONY", at + 7)) {
            const std::string name = nameAt(sec, at);
            if (name.empty() || std::find(defined.begin(), defined.end(), name) != defined.end()) continue;
            auto it = std::find_if(wanted.begin(), wanted.end(), [&](const Wanted& w) { return w.name == name; });
            if (it == wanted.end()) wanted.push_back(Wanted{name, {section}});
            else if (std::find(it->sections.begin(), it->sections.end(), section) == it->sections.end()) it->sections.push_back(section);
        }
    }
    if (wanted.size() > options.maxHarmonies) {
        out.reason = kOutlineStopTooManyHarmonies;
        return out;
    }

    // 3. One detail request per harmony.
    std::vector<std::string> statements;
    for (const auto& w : wanted) {
        auto detail = renderPromptById("plan.detail", 1, {{"OUTLINE", outline}, {"HARMONY_NAME", w.name}, {"SECTIONS", joined(w.sections)}});
        if (!detail.ok()) {
            out.reason = kOutlineStopSendFailed;
            return out;
        }
        ai::StructuredRequest req;
        req.model = outlineReq.model;
        req.system = outlineReq.system;
        req.reasoning = outlineReq.reasoning;
        req.maxTokens = options.detailMaxTokens;
        ai::ChatTurn turn;
        turn.role = "user";
        turn.text = detail.value();
        req.turns.push_back(turn);
        std::string text;
        if (!send(req, OutlinePlanStep{"detail", w.name, w.sections, {}, {}}, kOutlineStopDetailTruncated, text)) return out;
        std::string found;
        for (const auto& line : lines(text)) {
            const std::string h = startsWord(line, "HARMONY");
            if (!h.empty() && nameAt(h, 0) == w.name && h.find('{') != std::string::npos && h.find('}') != std::string::npos) {
                found = h;
                break;
            }
        }
        if (found.empty()) {
            out.reason = kOutlineStopDetailMissing;
            return out;
        }
        statements.push_back(found);
    }

    // 4. Assemble: the harmony statements before the first section, then the normal plan check.
    std::string assembled;
    bool inserted = false;
    for (const auto& line : outlineLines) {
        if (!inserted && !startsWord(line, "SECTION").empty()) {
            for (const auto& s : statements) assembled += s + "\n";
            inserted = true;
        }
        assembled += line + "\n";
    }
    if (!inserted)
        for (const auto& s : statements) assembled += s + "\n";
    out.mgl = assembled;
    out.check = checkLlmPlanReply(std::string("```mgl\n") + assembled + "```", base, PlanCheckOptions{true, options.prompt.enforceKit, options.artistDenyList, options.prompt.version});
    out.ok = out.check.ok;
    if (!out.ok) out.reason = kOutlineStopPlanRefused;
    return out;
}

}  // namespace mg::orch
