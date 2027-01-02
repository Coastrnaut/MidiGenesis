// MG-3780: adherence card from the CLI's adherence JSON (see the header).
#include "midigenesis/shell/adherence_card.h"

#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/core/json.h"

namespace mg::shell {

namespace {
std::string text(const Json& v) {
    if (v.isString()) return v.asString();
    if (v.isNull()) return "none";
    return v.dump();
}
}  // namespace

AdherenceCard adherenceCard(const std::string& description, const Composition& song) {
    AdherenceCard card;
    auto brief = analysis::adherenceBriefFromJson(analysis::typedBriefJson(description));  // MG-4254: typed now, the newest reading
    if (!brief) {
        card.note = "The description cannot be checked: " + brief.error().message + ".";
        return card;
    }
    auto doc = analysis::briefAdherenceJson(brief.value(), song);  // the call `adherence --prompt` prints
    if (!doc) {
        card.note = "The description states nothing the check can measure.";
        return card;
    }
    card.ok = true;
    for (const char* section : {"prompt", "structure"}) {
        if (!doc.value().contains(section)) continue;
        for (const Json& it : doc.value()[section]["items"].asArray()) {
            if (!it["judged"].asBool(true)) {  // MG-4920
                card.notJudged.push_back({section, it["constraint"].asString(), text(it["requested"]), text(it["actual"]), it["hard"].asBool()});
                continue;
            }
            ++card.checked;
            if (it["satisfied"].asBool()) continue;
            card.unmet.push_back({section, it["constraint"].asString(), text(it["requested"]), text(it["actual"]), it["hard"].asBool()});
        }
    }
    return card;
}

std::vector<std::string> adherenceCardLines(const AdherenceCard& card) {
    if (!card.ok) return {card.note};
    std::vector<std::string> out;
    if (card.unmet.empty() && (card.checked > 0 || card.notJudged.empty()))
        out.push_back("Every checked item is met (" + std::to_string(card.checked) + " items).");
    if (!card.unmet.empty()) out.push_back("Not met in this song (" + std::to_string(card.unmet.size()) + " of " + std::to_string(card.checked) + " checked items)");
    for (const auto& u : card.unmet) out.push_back(u.constraint + ": asked " + u.requested + ", got " + u.actual + (u.hard ? " (hard)" : ""));
    for (const auto& n : card.notJudged) {
        const std::string why = n.actual.rfind("not run: ", 0) == 0 ? n.actual.substr(9) : n.actual;
        out.push_back("Not judged: " + n.constraint + ", asked " + n.requested + " (" + why + ")");
    }
    return out;
}

}  // namespace mg::shell
