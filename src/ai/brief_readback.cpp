// MG-3329 (DRAFT-02a): the brief read-back (midigenesis/ai/brief_readback.h). Qt-free, offline, no provider.
#include "midigenesis/ai/brief_readback.h"

#include <algorithm>
#include <cctype>
#include <cmath>

#include "midigenesis/ai/ai.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/theory/theory.h"

namespace mg::ai {

namespace {

std::string lowerText(std::string s) {
    for (auto& ch : s) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}

ReadBackField field(std::string name, std::string value, std::string source, std::string span, std::string preset) {
    return ReadBackField{std::move(name), std::move(value), std::move(source), std::move(span), std::move(preset)};
}

// The planner's section split (planFromConstraints): the preset form scaled to `target` bars.
std::vector<PlanSection> scaledSections(const std::vector<PlanSection>& form, int target) {
    int templateBars = 0;
    for (const auto& f : form) templateBars += f.bars;
    std::vector<PlanSection> out;
    if (templateBars <= 0) return form;
    target = std::max(target, static_cast<int>(form.size()));
    int assigned = 0;
    for (std::size_t i = 0; i < form.size(); ++i) {
        int bars = i + 1 == form.size() ? target - assigned : std::max(1, static_cast<int>(std::lround(double(form[i].bars) * target / templateBars)));
        if (i + 1 < form.size() && assigned + bars > target - static_cast<int>(form.size() - i - 1)) bars = std::max(1, target - assigned - static_cast<int>(form.size() - i - 1));
        assigned += bars;
        PlanSection s = form[i];
        s.bars = std::max(1, bars);
        out.push_back(s);
    }
    return out;
}

std::string sectionsText(const std::vector<PlanSection>& ss) {
    std::string out;
    for (const auto& s : ss) out += (out.empty() ? "" : ", ") + s.label + " " + std::to_string(s.bars);
    return out;
}

int totalBars(const std::vector<PlanSection>& ss) {
    int n = 0;
    for (const auto& s : ss) n += s.bars;
    return n;
}

}  // namespace

Result<BriefReadBack> briefReadBack(const std::string& prompt, const ReadBackEdits& edits, std::uint64_t seed) {
    auto c = compileNewPrompt(prompt);  // MG-3948: a typed request, the newest reading (as `generate --prompt`)
    std::vector<std::string> notes;  // MG-4134: the refusals and corrections are said plainly
    for (const auto& line : c.conflicts)
        if (line.find("\" is not understood: the text cannot leave a part out") != std::string::npos ||
            (line.rfind("tempo ", 0) == 0 && line.find(" corrected to ") != std::string::npos))
            notes.push_back(line);
    applyTempoWords(c, prompt);  // as `generate --prompt` reads it
    auto planR = planFromConstraints(c, seed);
    if (!planR) return planR.error();
    const SongPlan& plan = planR.value();
    BriefReadBack r;
    r.prompt = prompt;
    r.notes = std::move(notes);
    r.preset = plan.genre;
    const std::string& preset = plan.genre;

    // tempo
    if (edits.tempo) r.fields.push_back(field("tempo", formatBpm(*edits.tempo) + " BPM", "edited", "--tempo " + formatBpm(*edits.tempo), ""));
    else if (c.tempoResolution.stated && !c.tempoResolution.word.empty()) {
        r.fields.push_back(field("tempo", formatBpm(plan.tempo) + " BPM", "inferred", c.tempoResolution.word, c.tempoResolution.wordPreset));
        for (const auto& t : tempoWordsInPrompt(prompt))  // the band end the word chose (contract: low end, high end, default)
            if (lowerText(t.word) == lowerText(c.tempoResolution.word)) { r.fields.back().band = t.kind; break; }
    }
    else if (c.tempoResolution.stated) r.fields.push_back(field("tempo", formatBpm(plan.tempo) + " BPM", "stated", c.tempoResolution.matched, ""));
    else r.fields.push_back(field("tempo", formatBpm(plan.tempo) + " BPM", "default", "", preset));

    // key (the announced spelling; a bare tonic says its mode is a default, MG-3381)
    if (edits.key) {
        const std::string k = describeKey(*edits.key);
        r.fields.push_back(field("key", k, "edited", "--key " + theory::spellPitchClass(edits.key->tonic, false) + ":" + edits.key->scale, ""));
    } else if (c.keyResolution.stated) {
        std::string line = keyAnnouncement(c, plan.key, preset);  // "prompt key: E major (stated "in E")"
        const std::string head = "prompt key: ";
        std::string value = line.rfind(head, 0) == 0 ? line.substr(head.size(), line.find(" (") - head.size()) : describeKey(plan.key);
        if (!c.keyResolution.modeStated) value += " (mode not stated, major by default)";
        r.fields.push_back(field("key", value, "stated", c.keyResolution.matched, ""));
    } else r.fields.push_back(field("key", describeKey(plan.key), "default", "", preset));

    // metre
    const std::pair<int, int> planMeter{plan.meterNumerator, plan.meterDenominator};
    const auto meterText = [](std::pair<int, int> m) { return std::to_string(m.first) + "/" + std::to_string(m.second); };
    if (edits.meter) r.fields.push_back(field("metre", meterText(*edits.meter), "edited", "--meter " + meterText(*edits.meter), ""));
    else if (c.meter) r.fields.push_back(field("metre", meterText(planMeter), "stated", c.meterText, ""));
    else r.fields.push_back(field("metre", meterText(planMeter), "default", "", preset));

    // length and sections
    std::vector<PlanSection> sections = plan.sections;
    if (edits.bars) {
        sections = scaledSections(plan.sections, *edits.bars);
        r.fields.push_back(field("length", std::to_string(*edits.bars) + " bars", "edited", "--bars " + std::to_string(*edits.bars), ""));
        r.fields.push_back(field("sections", sectionsText(sections), "inferred", "--bars " + std::to_string(*edits.bars), ""));
    } else if (c.durationSeconds) {
        r.fields.push_back(field("length", std::to_string(totalBars(sections)) + " bars", "stated", c.durationText, ""));
        r.fields.push_back(field("sections", sectionsText(sections), "inferred", c.durationText, ""));
    } else {
        r.fields.push_back(field("length", std::to_string(totalBars(sections)) + " bars", "default", "", preset));
        r.fields.push_back(field("sections", sectionsText(sections), "default", "", preset));
    }

    // instruments
    std::string parts;
    for (const auto& t : plan.tracks) parts += (parts.empty() ? "" : ", ") + roleName(t.role);
    if (!c.instruments.empty()) {
        std::string words;  // MG-3948 FR-003: the planner's own matcher
        for (const auto& kw : statedInstrumentWords(prompt, kNewestRequestReading)) words += (words.empty() ? "" : ", ") + kw;
        r.fields.push_back(field("instruments", parts, "stated", words, ""));
    } else r.fields.push_back(field("instruments", parts, "default", "", preset));

    // unresolved words: the unsupported words, without the tempo words `generate` reads
    std::vector<std::string> used;
    for (const auto& t : tempoWordsInPrompt(prompt)) {
        std::string part;
        for (const char ch : lowerText(t.word) + " ") {
            if (ch == ' ') { if (!part.empty()) used.push_back(part); part.clear(); }
            else part += ch;
        }
    }
    for (const auto& w : unsupportedPromptWords(prompt, kNewestRequestReading))
        if (std::find(used.begin(), used.end(), lowerText(w)) == used.end()) r.unresolved.push_back(w);
    return r;
}

Json readBackJson(const BriefReadBack& r) {
    Json j = Json::object();
    j["schema"] = kBriefReadBackSchema;
    j["prompt"] = r.prompt;
    j["preset"] = r.preset;
    Json fields = Json::array();
    for (const auto& f : r.fields) {
        Json e = Json::object();
        e["field"] = f.field;
        e["value"] = f.value;
        e["source"] = f.source;
        e["span"] = f.span;
        e["preset"] = f.preset;
        fields.push(std::move(e));
    }
    j["fields"] = fields;
    Json un = Json::array();
    for (const auto& w : r.unresolved) un.push(Json(w));
    j["unresolved"] = un;
    if (!r.notes.empty()) {
        Json notes = Json::array();
        for (const auto& n : r.notes) notes.push(Json(n));
        j["notes"] = notes;
    }
    return j;
}

std::string readBackText(const BriefReadBack& r) {
    std::string out;
    for (const auto& f : r.fields) {
        std::string how;
        if (f.source == "stated") how = "stated \"" + f.span + "\"";
        else if (f.source == "inferred") {
            const std::string end = f.band == "slow" ? "low end of" : f.band == "fast" ? "high end of" : "default of";
            how = "inferred from \"" + f.span + "\"" + (f.preset.empty() ? "" : ", " + end + " preset " + f.preset);
        } else if (f.source == "edited") how = "edited";
        else how = "default of preset " + f.preset;
        out += "read-back " + f.field + ": " + f.value + " (" + how + ")\n";
    }
    std::string un;
    for (const auto& w : r.unresolved) un += (un.empty() ? "" : ", ") + std::string("\"") + w + "\"";
    out += "read-back unresolved: " + (un.empty() ? std::string("none") : un) + "\n";
    for (const auto& n : r.notes) out += "read-back note: " + n + "\n";
    return out;
}

}  // namespace mg::ai
