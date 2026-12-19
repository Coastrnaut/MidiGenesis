// MG-3761: an MGL skeleton from an arrangement template. Contract: specs/3761-mg-3761-template-mgl-skeleton/contracts/mgl-scaffold.md.
#include "midigenesis/mgl/scaffold.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <vector>

#include "midigenesis/generators/arrangement_templates.h"
#include "midigenesis/generators/engine_limits.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"

namespace mg::mgl {

namespace {

std::string upper(std::string s) {
    for (auto& ch : s) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    return s;
}

std::string number(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%g", v);
    return buf;
}

// The role letter order of the template catalog: D B K C P S A G L W R X.
const std::vector<TrackRole>& roleOrder() {
    static const std::vector<TrackRole> order{TrackRole::Drums,  TrackRole::Bass,     TrackRole::Piano,  TrackRole::Chords,
                                              TrackRole::Pad,    TrackRole::Strings,  TrackRole::Arpeggio, TrackRole::Guitar,
                                              TrackRole::Lead,   TrackRole::Winds,    TrackRole::Brass,  TrackRole::Percussion};
    return order;
}

}  // namespace

Result<std::string> scaffoldText(const ScaffoldOptions& options) {
    auto found = gen::findArrangementTemplate(options.templateId);
    if (!found.ok()) {
        std::string ids;
        for (const auto& t : gen::arrangementTemplates()) ids += (ids.empty() ? "" : ", ") + t.id;
        return Result<std::string>::fail("mgl.scaffold.unknown_template", "unknown template '" + options.templateId + "'; templates: " + ids);
    }
    const gen::ArrangementTemplate& t = found.value();
    const bool anyRoles = std::any_of(t.sections.begin(), t.sections.end(), [](const gen::TemplateSection& s) { return !s.roles.empty(); });
    const std::vector<TrackRole> defaults{TrackRole::Drums, TrackRole::Bass, TrackRole::Piano, TrackRole::Lead};
    const auto plays = [&](const gen::TemplateSection& s, TrackRole r) {
        if (!anyRoles) return true;
        return std::find(s.roles.begin(), s.roles.end(), r) != s.roles.end();
    };

    std::string text = "MGL 1\n";
    std::string title = t.name;
    std::erase(title, '"');
    std::erase(title, '\\');
    text += "COMPOSITION \"" + title + "\"\n";
    text += "KEY " + options.key + "\n";
    text += "TEMPO " + number(t.tempo) + "\n";
    text += "METER " + std::to_string(t.meterNumerator) + "/" + std::to_string(t.meterDenominator) + "\n";
    for (const auto& s : t.sections)
        text += "SECTION " + upper(s.label) + " " + std::to_string(s.bars) + " BARS { TYPE " + s.type + "; ENERGY " + number(s.energy) + " }\n";
    text += "HARMONY main { I | IV | V | I }\n";
    for (TrackRole r : roleOrder()) {
        if (anyRoles ? std::none_of(t.sections.begin(), t.sections.end(), [&](const gen::TemplateSection& s) { return plays(s, r); })
                     : std::find(defaults.begin(), defaults.end(), r) == defaults.end())
            continue;
        const auto& chain = gen::fallbackChain(r);
        if (chain.empty()) continue;
        const std::string name = upper(roleName(r));
        text += "TRACK " + name + " { ENGINE " + chain.front() + "; ROLE " + name;
        std::vector<std::string> in;
        for (const auto& s : t.sections)
            if (plays(s, r)) in.push_back(upper(s.label));
        if (in.size() < t.sections.size()) {
            text += "; SECTIONS ";
            for (std::size_t i = 0; i < in.size(); ++i) text += (i ? ", " : "") + in[i];
        }
        text += " }\n";
    }
    auto parsed = parseText(text);
    if (!parsed.ok()) {
        std::string why = parsed.diagnostics.empty() ? std::string("the skeleton does not parse") : parsed.diagnostics.front().message;
        return Result<std::string>::fail("mgl.scaffold.bad_key", "the skeleton with KEY " + options.key + " does not parse: " + why);
    }
    auto formatted = formatText(*parsed.document);
    if (!formatted.ok()) return Result<std::string>::fail("mgl.scaffold.format", "the skeleton cannot be formatted");
    return *formatted.text;
}

}  // namespace mg::mgl
