// MG-973 (the platform plan HB): shared code of the converted lineage tests, the C++ counterpart of lineage_common.py: the
// committed synthetic run folder (fixtures/run, entries E-81 and E-82) copied to a temporary folder and bundled with
// `mg_evidence bundle write`, a runner for `mg_evidence lineage ...`, the fixture's planted hashes (sha256 of short
// labels) and the independent PROV-JSON structure validator (copied from lineage_common.validate_prov).
#pragma once

#include "files.h"
#include "hb_evidence.h"
#include "json_canon.h"

#include <map>
#include <set>
#include <string>
#include <system_error>
#include <vector>

namespace lin {

namespace fs = std::filesystem;

inline fs::path fixtures(const hb::Bins& b) { return b.source / "tests/r6/paper/lineage/fixtures"; }
inline fs::path tablesList(const hb::Bins& b) { return fixtures(b) / "tables.json"; }

// The fixture's planted hashes are sha256 of short labels.
inline std::string h(const std::string& text) { return mgh::sha256Hex(text); }

inline hb::EvidenceRun run(const hb::Bins& b, const std::vector<std::string>& args) {
    return hb::runEvidence(b, args, {}, {}, 300.0);
}

// `bundle write <d>` (bundle.zip inside); "" or what failed.
inline std::string rebundle(const hb::Bins& b, const fs::path& d) {
    const auto r = run(b, {"bundle", "write", d.string()});
    return r.code() == 0 ? std::string() : "bundle failed: " + r.r.err;
}

// A bundled copy of the fixture run folder at tmp/name; "" or what failed.
inline std::string makeRun(const hb::Bins& b, const fs::path& tmp, const std::string& name = "run") {
    const fs::path d = tmp / name;
    std::error_code ec;
    fs::create_directories(d.parent_path(), ec);
    fs::copy(fixtures(b) / "run", d, fs::copy_options::recursive, ec);
    if (ec) return "copy of the fixture run failed: " + ec.message();
    return rebundle(b, d);
}

// {file name: parsed record} of every *.prov.json in a folder.
inline std::map<std::string, mgh::JsonValue> records(const fs::path& folder) {
    std::map<std::string, mgh::JsonValue> out;
    std::error_code ec;
    for (auto it = fs::directory_iterator(folder, ec); !ec && it != fs::directory_iterator(); it.increment(ec)) {
        const std::string n = it->path().filename().string();
        if (n.size() > 10 && n.compare(n.size() - 10, 10, ".prov.json") == 0) {
            try {
                out[n] = mgh::parseJson(mgh::readBytes(it->path()));
            } catch (const std::exception&) {
                out[n] = mgh::JsonValue();
            }
        }
    }
    return out;
}

// {file name: bytes} of every *.prov.json in a folder.
inline std::map<std::string, std::string> recordBytes(const fs::path& folder) {
    std::map<std::string, std::string> out;
    for (const auto& [rel, bytes] : hb::snapshot(folder))
        if (rel.find('/') == std::string::npos && rel.size() > 10 && rel.compare(rel.size() - 10, 10, ".prov.json") == 0)
            out[rel] = bytes;
    return out;
}

// Independent PROV-JSON structure check: known sections only, every entity and activity typed, every relation's
// endpoints defined in the record. One problem string per defect, in the order the old validator listed them.
inline std::vector<std::string> validateProv(const mgh::JsonValue& doc) {
    using K = mgh::JsonValue::Kind;
    static const std::set<std::string> sections = {"prefix", "entity", "activity", "agent", "used", "wasGeneratedBy",
                                                   "wasDerivedFrom", "wasAssociatedWith", "wasAttributedTo",
                                                   "wasInformedBy", "bundle"};
    std::vector<std::string> bad;
    for (const auto& kv : doc.members)
        if (!sections.count(kv.first)) bad.push_back("unknown section " + kv.first);
    for (const char* k : {"prefix", "entity", "activity", "used", "wasGeneratedBy", "wasDerivedFrom"}) {
        const auto* s = doc.find(k);
        if (!s || s->kind != K::Object || s->members.empty()) bad.push_back(std::string("section ") + k + " missing or empty");
    }
    const mgh::JsonValue empty;
    const auto* ents = doc.find("entity");
    const auto* acts = doc.find("activity");
    for (const auto* pool : {ents, acts})
        if (pool && pool->kind == K::Object)
            for (const auto& [i, attrs] : pool->members)
                if (attrs.kind != K::Object || !attrs.find("prov:type")) bad.push_back(i + " has no prov:type");
    const std::vector<std::pair<std::string, std::pair<std::string, std::string>>> endpoints = {
        {"used", {"prov:activity", "prov:entity"}},
        {"wasGeneratedBy", {"prov:entity", "prov:activity"}},
        {"wasDerivedFrom", {"prov:generatedEntity", "prov:usedEntity"}}};
    for (const auto& [rel, ab] : endpoints) {
        const auto* section = doc.find(rel);
        if (!section || section->kind != K::Object) continue;
        for (const auto& [rid, r] : section->members)
            for (const std::string& key : {ab.first, ab.second}) {
                const auto* refv = r.kind == K::Object ? r.find(key) : nullptr;
                const std::string ref = refv && refv->kind == K::String ? refv->text : std::string();
                const auto* pool = key == "prov:activity" ? acts : ents;
                const bool defined = refv && refv->kind == K::String && pool && pool->kind == K::Object &&
                                     pool->members.count(ref);
                if (!defined) bad.push_back(rel + " " + rid + ": " + key + " " + (refv ? hb::text(refv) : "None") + " not defined");
            }
    }
    return bad;
}

inline mgh::JsonValue readJson(const fs::path& p) {
    try {
        return mgh::parseJson(mgh::readBytes(p));
    } catch (const std::exception&) {
        return mgh::JsonValue();
    }
}

// json.dumps(doc, indent=2, sort_keys=True) + "\n", as the old tests rewrote a record.
inline void writeJson(const fs::path& p, const mgh::JsonValue& doc) { mgh::writeBytes(p, hb::pyDumps(doc) + "\n"); }

}  // namespace lin
