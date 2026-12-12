// MG-1042: the legacy registry entry (scripts/experiments/evidence_registry.json form, read from an explicit copy)
// turned into a version-1 draft (kit migrate) or recorded beside its successor (kit map). The registry is read only;
// legacy `inputs` and `outputs` are copied as text and never opened. Equivalence is never claimed by default.
#include "kit.h"

#include "canonjson.h"
#include "error_map.h"
#include "files.h"
#include "midigenesis/core/platform.h"

#include <algorithm>
#include <filesystem>

namespace mgevidence::kit {

namespace {

struct Disposition {
    const char* field;
    const char* disposition;
    const char* note;
};

// FR-009 fixed order and the data-model disposition table (cost is filled per value).
const std::vector<Disposition>& legacyTable() {
    static const std::vector<Disposition> t = {
        {"cost", "", ""},
        {"depends_on", "research_decision", "ordering between kit definitions is not a field of mg.kit.definition/1"},
        {"depends_reason", "research_decision", "ordering between kit definitions is not a field of mg.kit.definition/1"},
        {"entry_sha256", "mapped", "kept in migration.legacy_entry_sha256 only"},
        {"feature", "mapped", "kept in the migration block only"},
        {"id", "mapped", "definition id is legacy- and the entry id in lower case"},
        {"inputs", "not_representable", "file paths (never opened); a definition names a brief set and catalogs by id"},
        {"outputs", "not_representable", "result folders; kit outputs are records, not folders"},
        {"r6", "mapped", "kept in the migration block only"},
        {"runner", "research_decision", "choose the catalog operations of the arms"},
        {"studio_steps", "research_decision", "choose the catalog operations of the arms"},
    };
    return t;
}

std::string lower(std::string s) {
    for (auto& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

}  // namespace

Legacy readLegacy(const std::string& registryFile, const std::string& entryId) {
    const Input in = readInput(registryFile, kMaxRegistryBytes);
    if (!in.doc.isObject() || !in.doc["entries"].isArray()) refuse("type", "entries", "the registry has no entries list (" + registryFile + ")");
    const auto& entries = in.doc["entries"].asArray();
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const mg::Json& e = entries[i];
        if (!e.isObject() || e["id"].asString() != entryId) continue;
        const std::string path = "entries[" + std::to_string(i) + "]";
        for (const auto& [k, v] : e.asObject()) {
            (void)v;
            const auto& t = legacyTable();
            if (std::none_of(t.begin(), t.end(), [&](const Disposition& d) { return k == d.field; }))
                refuse("unknown_field", path + "." + k, "is not a legacy registry field");
        }
        for (const auto& d : legacyTable())
            if (!e.contains(d.field)) refuse("missing_field", path + "." + d.field, "is required in a legacy entry");
        if (!e["entry_sha256"].isString()) refuse("type", path + ".entry_sha256", "must be a string");
        Legacy l;
        l.registrySha256 = lfSha256(in.bytes);
        l.entry = e;
        l.id = entryId;
        l.entrySha256 = e["entry_sha256"].asString();
        return l;
    }
    refuse("legacy_unknown", "entries", "the registry lists no entry " + entryId);
}

mg::Json dispositionRows(const Legacy& legacy) {
    mg::Json rows = mg::Json::array();
    for (const auto& d : legacyTable()) {
        mg::Json row = mg::Json::object();
        row["field"] = d.field;
        row["legacy"] = legacy.entry[d.field];
        std::string disp = d.disposition, note = d.note;
        if (std::string(d.field) == "cost") {
            const std::string cost = legacy.entry["cost"].asString();
            if (cost == "offline") {
                disp = "mapped";
                note = "requested_mode offline_development, requested_budget_usd 0";
            } else if (cost == "paid") {
                disp = "research_decision";
                note = "requested_mode paid; the budget and its authorization record are a research decision";
            } else {
                disp = "research_decision";
                note = "cost class not known to the kit";
            }
        }
        row["disposition"] = disp;
        row["note"] = note;
        rows.push(row);
    }
    return rows;
}

mg::Json migrationDraft(const Legacy& legacy) {
    mg::Json d = mg::Json::object();
    d["schema"] = kDefinitionSchema;
    d["draft"] = true;
    const std::string id = "legacy-" + lower(legacy.id);
    requireSimpleId(mg::Json(id), "id");
    d["id"] = id;
    const std::string cost = legacy.entry["cost"].asString();
    if (cost == "offline") {
        d["requested_mode"] = "offline_development";
        d["requested_budget_usd"] = "0";
    } else if (cost == "paid") {
        d["requested_mode"] = "paid";
    }
    mg::Json m = mg::Json::object();
    m["legacy_entry"] = legacy.id;
    m["legacy_entry_sha256"] = legacy.entrySha256;
    m["registry_sha256"] = legacy.registrySha256;
    m["fields"] = dispositionRows(legacy);
    d["migration"] = m;
    return d;
}

mg::Json readDifferences(const std::string& file) {
    const Input in = readInput(file);
    const mg::Json& d = in.doc;
    if (!d.isObject()) refuse("type", "$", "a differences file is a JSON object (" + file + ")");
    for (const auto& [k, v] : d.asObject()) {
        (void)v;
        if (k != "schema" && k != "rows") refuse("unknown_field", k, "is not a field (" + file + ")");
    }
    if (!d.contains("schema")) refuse("missing_field", "schema", "is required (" + file + ")");
    if (d["schema"].asString() != kDifferencesSchema) refuse("version_unknown", "schema", "must be " + std::string(kDifferencesSchema));
    if (!d.contains("rows")) refuse("missing_field", "rows", "is required (" + file + ")");
    if (!d["rows"].isArray()) refuse("type", "rows", "must be a list");
    const auto& rows = d["rows"].asArray();
    if (rows.empty()) refuse("differences_empty", "rows", "an empty difference list would claim equivalence; write each difference");
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const std::string p = "rows[" + std::to_string(i) + "]";
        const mg::Json& r = rows[i];
        if (!r.isObject()) refuse("type", p, "a row is an object");
        for (const auto& [k, v] : r.asObject()) {
            (void)v;
            if (k != "field" && k != "legacy" && k != "successor" && k != "note") refuse("unknown_field", p + "." + k, "is not a row field");
        }
        for (const char* f : {"field", "legacy", "successor", "note"}) {
            if (!r.contains(f)) refuse("missing_field", p + "." + f, "is required");
            if (!r[f].isString()) refuse("type", p + "." + f, "must be a string");
            const std::size_t maxLen = std::string(f) == "note" ? 1000 : 256;
            std::size_t n = 0;
            for (unsigned char c : r[f].asString()) n += (c & 0xC0) != 0x80;
            if (n < 1 || n > maxLen) refuse("range", p + "." + f, "must be 1-" + std::to_string(maxLen) + " characters");
        }
    }
    return d["rows"];
}

void refuseExisting(const std::string& out) {
    std::error_code ec;
    if (std::filesystem::exists(pathFromUtf8(out), ec)) refuse("exists", "--out", out + " exists; a kit output is never overwritten");
}

void writeNew(const std::string& out, const std::string& bytes) {
    refuseExisting(out);
    const auto st = mg::platform::saveAtomic(pathFromUtf8(out), bytes);
    if (!st.ok()) throw fromHelperError(st.error());
}

}  // namespace mgevidence::kit
