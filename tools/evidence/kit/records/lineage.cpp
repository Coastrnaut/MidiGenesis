// MG-1044 `kit lineage --run-dir DIR` (mg.kit.lineage/1): attempts, units, first attempts and retry links. A retry
// names the attempt it repeats in `retry_of` and shares its unit; an analysis counts units, never retries. Exit 5
// evidence.kit.lineage on a retry across units, a retry of an unknown attempt, two lines of one attempt with different
// units, two terminal lines for one attempt or a unit with two first attempts.
#include "record.h"

namespace mgevidence::kit::rec {

Command lineageCommand() {
    Command c;
    c.name = "kit lineage";
    c.summary = "MG-1044: attempts, units, first attempts and retry links of a kit run folder";
    c.schema = "mg.kit.lineage/1";
    c.usage = "--run-dir DIR";
    c.valueOptions = {"run-dir"};
    c.run = [](const Args& a) {
        const Ledger L = readLedger(pathFromUtf8(need(a, "run-dir")));
        std::map<std::string, std::vector<std::string>> units;  // unit -> attempt ids, ledger order
        std::vector<std::string> unitOrder;
        mg::Json attempts = mg::Json::array(), links = mg::Json::array();
        for (const auto& at : L.attempts) {
            std::set<std::string> seenUnits;
            int terminals = 0;
            for (const auto& l : at.lines) {
                if (l.doc.contains("unit")) seenUnits.insert(unitOf(l.doc, at.id));
                if (terminalStatuses().count(l.doc["status"].asString())) ++terminals;
            }
            if (seenUnits.size() > 1)
                fail5("lineage", "attempt " + at.id + " is claimed by two units (" + *seenUnits.begin() + ", " + *seenUnits.rbegin() + ")");
            if (terminals > 1) fail5("lineage", "attempt " + at.id + " has " + std::to_string(terminals) + " terminal lines (duplicate id)");
            if (!at.retryOf.empty()) {
                const Attempt* first = L.find(at.retryOf);
                if (!first) fail5("lineage", "attempt " + at.id + " retries " + at.retryOf + ", which is not in the ledger");
                if (first->unit != at.unit)
                    fail5("lineage", "retry " + at.id + " (unit " + at.unit + ") names " + at.retryOf + " in another unit (" + first->unit + ")");
                mg::Json link = mg::Json::object();
                link["attempt_id"] = at.id;
                link["retry_of"] = at.retryOf;
                links.push(link);
            }
            if (!units.count(at.unit)) unitOrder.push_back(at.unit);
            units[at.unit].push_back(at.id);
            mg::Json row = mg::Json::object();
            row["attempt_id"] = at.id;
            row["unit"] = at.unit;
            row["retry_of"] = at.retryOf;
            row["status"] = at.status;
            row["refusal_code"] = at.merged["refusal_code"].isString() ? at.merged["refusal_code"] : mg::Json("");
            row["reason"] = redact(at.merged["reason"].isString() ? at.merged["reason"].asString() : at.merged["message"].asString());
            attempts.push(row);
        }
        mg::Json us = mg::Json::array();
        for (const auto& u : unitOrder) {
            std::string first;
            for (const auto& id : units[u])
                if (L.find(id)->retryOf.empty()) {
                    if (!first.empty()) fail5("lineage", "unit " + u + " has two first attempts (" + first + ", " + id + ")");
                    first = id;
                }
            if (first.empty()) fail5("lineage", "unit " + u + " has no first attempt");
            const Attempt* f = L.find(first);
            mg::Json row = mg::Json::object();
            row["unit"] = u;
            row["first_attempt"] = first;
            row["first_status"] = f->status;
            row["first_refusal_code"] = f->merged["refusal_code"].isString() ? f->merged["refusal_code"] : mg::Json("");
            mg::Json ids = mg::Json::array();
            for (const auto& id : units[u]) ids.push(id);
            row["attempts"] = ids;
            us.push(row);
        }
        mg::Json r = mg::Json::object();
        r["schema"] = "mg.kit.lineage/1";
        r["attempts_total"] = static_cast<std::int64_t>(L.attempts.size());
        r["units_total"] = static_cast<std::int64_t>(unitOrder.size());
        r["attempts"] = attempts;
        r["units"] = us;
        r["retry_links"] = links;
        r["invalid_lines"] = L.invalidLines;
        r["tool_version"] = toolVersion();
        return Outcome::ok(r);
    };
    return c;
}

}  // namespace mgevidence::kit::rec
