// MG-1973: the transition information report (see include/midigenesis/mgl/transition_report.h).
#include "midigenesis/mgl/transition_report.h"

#include <algorithm>
#include <optional>
#include <set>

#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/editor.h"

namespace mg::mgl {
namespace {

bool isTransition(const std::string& id, const gen::GeneratorRegistry& reg) {
    if (!reg.contains(id)) return false;
    const auto info = reg.info(id);
    return info.ok() && info.value().category == "transition";
}

// Transition engines that play in `section`.
std::set<std::string> transitionsIn(const Document& doc, const std::string& section, const gen::GeneratorRegistry& reg) {
    std::set<std::string> out;
    for (const auto& t : doc.tracks) {
        if (!t.sections.empty() && std::find(t.sections.begin(), t.sections.end(), section) == t.sections.end()) continue;
        std::optional<std::string> engine = t.engine;
        bool muted = false;
        for (const auto& o : t.overrides) {
            if (o.section != section) continue;
            if (o.mute) muted = true;
            if (o.engine) engine = o.engine;
        }
        if (!muted && engine && isTransition(*engine, reg)) out.insert(*engine);
    }
    return out;
}

std::size_t withTransition(const TransitionEntry& e) {
    return static_cast<std::size_t>(std::count_if(e.changes.begin(), e.changes.end(), [](const TransitionChange& c) { return !c.engines.empty(); }));
}

}  // namespace

TransitionEntry transitionEntry(const std::string& file, std::string_view source, const gen::GeneratorRegistry& reg) {
    TransitionEntry e;
    e.file = file;
    const PlanCheck c = checkPlan(source);
    if (!c.ok()) {
        for (const auto& d : c.diagnostics)
            if (d.severity == Severity::Error) {
                e.code = d.code;
                break;
            }
        if (e.code.empty()) e.code = "mgl.not_loaded";
        return e;
    }
    e.checked = true;
    const Document& doc = *c.document;
    e.sections = static_cast<int>(doc.sections.size());
    std::vector<std::set<std::string>> per;
    for (const auto& s : doc.sections) per.push_back(transitionsIn(doc, s.name, reg));
    for (std::size_t i = 1; i < doc.sections.size(); ++i) {
        TransitionChange ch;
        ch.from = doc.sections[i - 1].name;
        ch.to = doc.sections[i].name;
        std::set<std::string> both = per[i - 1];
        both.insert(per[i].begin(), per[i].end());
        ch.engines.assign(both.begin(), both.end());
        e.changes.push_back(std::move(ch));
    }
    e.none = !e.changes.empty() && withTransition(e) == 0;
    return e;
}

std::string transitionReportText(const std::vector<TransitionEntry>& entries) {
    std::string out;
    std::size_t with = 0, without = 0, notChecked = 0;
    for (const auto& e : entries) {
        if (!e.checked) {
            ++notChecked;
            out += e.file + ": not checked (" + e.code + ")\n";
            continue;
        }
        const std::size_t n = e.changes.size(), w = withTransition(e);
        if (e.none) {
            ++without;
            out += e.file + ": no transition at any of its " + std::to_string(n) + " section changes (information)\n";
        } else {
            if (w > 0) ++with;
            out += e.file + ": " + std::to_string(n) + " section changes, " + std::to_string(w) + " with a transition";
            for (const auto& c : e.changes)
                if (!c.engines.empty()) {
                    out += "; " + c.from + " to " + c.to + ":";
                    for (const auto& id : c.engines) out += " " + id;
                }
            out += "\n";
        }
    }
    out += "songs " + std::to_string(entries.size()) + ", with a transition " + std::to_string(with) + ", without " + std::to_string(without) +
           ", not checked " + std::to_string(notChecked) + "\n";
    return out;
}

Json transitionReportJson(const std::vector<TransitionEntry>& entries) {
    Json j = Json::object();
    j["schema"] = kTransitionReportSchema;
    Json list = Json::array();
    std::size_t with = 0, without = 0, notChecked = 0;
    for (const auto& e : entries) {
        Json x = Json::object();
        x["file"] = e.file;
        x["status"] = e.checked ? "checked" : "not_checked";
        if (!e.checked) x["code"] = e.code;
        x["sections"] = e.sections;
        Json changes = Json::array();
        for (const auto& c : e.changes) {
            Json cj = Json::object();
            cj["from"] = c.from;
            cj["to"] = c.to;
            Json engines = Json::array();
            for (const auto& id : c.engines) engines.push(id);
            cj["engines"] = std::move(engines);
            changes.push(std::move(cj));
        }
        x["changes"] = std::move(changes);
        x["none"] = e.none;
        list.push(std::move(x));
        if (!e.checked) ++notChecked;
        else if (e.none) ++without;
        else if (withTransition(e) > 0) ++with;
    }
    j["entries"] = std::move(list);
    Json s = Json::object();
    s["songs"] = static_cast<int>(entries.size());
    s["with"] = static_cast<int>(with);
    s["without"] = static_cast<int>(without);
    s["notChecked"] = static_cast<int>(notChecked);
    j["summary"] = std::move(s);
    return j;
}

}  // namespace mg::mgl
