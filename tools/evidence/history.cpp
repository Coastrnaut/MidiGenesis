// MG-2082: revision history verification and PROV export (see history.h).
#include "history.h"

#include "canonjson.h"
#include "files.h"

#include "midigenesis/workspace/experiment_io.h"

#include <algorithm>
#include <map>
#include <set>
#include <system_error>

namespace mgevidence::history {

namespace fs = std::filesystem;
using mg::Json;

namespace {

struct Record {
    std::string file, id, title, kind, parent, status, source, midi;
    bool parsed = false;
    std::vector<std::pair<std::string, std::string>> own;  // problems of the record itself: code, detail
};

void problem(Record& r, const std::string& code, const std::string& detail) { r.own.emplace_back(code, detail); }

// FR-001: the record's own checks.
Record readRecord(const fs::path& store, const fs::path& file) {
    Record r;
    r.file = pathToUtf8(file.filename());
    r.id = pathToUtf8(file.stem());
    const auto j = mg::exper::readJson(file);
    if (!j.ok() || !j.value().isObject()) {
        problem(r, "unreadable", "the file is not a JSON object");
        return r;
    }
    const Json& v = j.value();
    r.parsed = true;
    r.title = v["title"].asString();
    r.kind = v["kind"].asString();
    r.parent = v["parent"].asString();
    r.status = v["status"].asString();
    r.source = v["pair"]["source_sha256"].asString();
    r.midi = v["pair"]["midi_sha256"].asString();
    const std::string stored = v["id"].asString();
    const std::string digest = mg::exper::digestOf(mg::exper::without(v, "id"));
    if (stored != r.id) problem(r, "digest_mismatch", "the record's id " + stored + " differs from its file name");
    else if (digest != r.id) problem(r, "digest_mismatch", "the record's content hashes to " + digest);
    if (r.kind == "original" ? !r.parent.empty() : r.parent.empty())
        problem(r, "lineage_invalid", r.kind == "original" ? "an original names a parent" : "a derived revision names no parent");
    if (r.status == "verified")
        for (const std::string& sha : {r.source, r.midi})
            if (sha.empty() || mg::exper::fileDigest(store / "artifacts" / pathFromUtf8(sha)) != sha)
                problem(r, "artifact_changed", "artifact " + (sha.empty() ? std::string("(none)") : sha) + " is missing or changed");
    return r;
}

std::map<std::string, Record> readStore(const fs::path& store) {
    std::error_code ec;
    if (!fs::is_directory(store, ec))
        throw EvidenceError(kExitIo, "evidence.io.store", "--store " + pathToUtf8(store.filename()) + " is not a folder");
    std::map<std::string, Record> out;  // by file stem, sorted
    const fs::path dir = store / "revisions";
    if (!fs::is_directory(dir, ec)) return out;
    for (const auto& e : fs::directory_iterator(dir, ec))
        if (e.is_regular_file(ec) && e.path().extension() == ".json") {
            Record r = readRecord(store, e.path());
            out[r.id] = std::move(r);
        }
    return out;
}

// FR-002: the whole-ancestry problems of `r` (its own first).
std::vector<std::pair<std::string, std::string>> chainProblems(const std::map<std::string, Record>& all, const Record& r) {
    auto out = r.own;
    if (!r.parsed) return out;
    std::set<std::string> seen = {r.id};
    std::string next = r.parent;
    while (!next.empty()) {
        if (seen.count(next)) {
            out.emplace_back("cycle", "the parent walk returns to " + next);
            break;
        }
        seen.insert(next);
        const auto it = all.find(next);
        if (it == all.end()) {
            out.emplace_back("parent_missing", "no stored revision " + next);
            break;
        }
        const Record& a = it->second;
        if (!a.own.empty()) {
            out.emplace_back("ancestor_broken", a.id + ": " + a.own.front().first);
            break;
        }
        if (a.title != r.title) {
            out.emplace_back("parent_title_mismatch", a.id + " has title " + a.title);
            break;
        }
        next = a.parent;
    }
    return out;
}

Json strOrNull(const std::string& s) { return s.empty() ? Json() : Json(s); }

}  // namespace

Json verifyHistory(const fs::path& store, const std::optional<std::string>& title) {
    const auto all = readStore(store);
    Json rows = Json::array();
    std::int64_t intact = 0, broken = 0;
    for (const auto& [id, r] : all) {
        if (title && r.title != *title) continue;
        const auto probs = chainProblems(all, r);
        Json row = Json::object();
        row["id"] = Json(r.id);
        row["file"] = Json(r.file);
        row["title"] = strOrNull(r.title);
        row["kind"] = strOrNull(r.kind);
        row["parent"] = strOrNull(r.parent);
        row["status"] = strOrNull(r.status);
        row["intact"] = Json(probs.empty());
        Json p = Json::array();
        for (const auto& [code, detail] : probs) {
            Json o = Json::object();
            o["code"] = Json(code);
            o["detail"] = Json(detail);
            p.push(std::move(o));
        }
        row["problems"] = std::move(p);
        (probs.empty() ? intact : broken) += 1;
        rows.push(std::move(row));
    }
    Json counts = Json::object();
    counts["revisions"] = Json(intact + broken);
    counts["intact"] = Json(intact);
    counts["broken"] = Json(broken);
    Json res = Json::object();
    res["schema"] = Json(kVerifySchema);
    res["store"] = Json(pathToUtf8(fs::absolute(store).lexically_normal().filename()));
    res["title"] = title ? Json(*title) : Json();
    res["revisions"] = std::move(rows);
    res["counts"] = std::move(counts);
    res["outcome"] = Json(broken == 0 ? "verified" : "failed");
    return res;
}

Json provDocument(const fs::path& store, const std::string& title) {
    const Json v = verifyHistory(store, title);
    if (v["counts"]["revisions"].asInt() == 0)
        throw EvidenceError(kExitValidation, "evidence.validation.history", "title " + title + " has no stored revisions");
    if (v["outcome"].asString() != "verified")
        throw EvidenceError(kExitValidation, "evidence.validation.history",
                            "title " + title + " does not verify (" + std::to_string(v["counts"]["broken"].asInt()) +
                                " broken revisions); nothing exported");
    const auto all = readStore(store);
    Json prefix = Json::object();
    prefix["mgrev"] = Json("urn:midigenesis:revision:");
    prefix["mgart"] = Json("urn:midigenesis:artifact:");
    prefix["mg"] = Json("urn:midigenesis:prov#");
    Json entity = Json::object(), derived = Json::object(), member = Json::object();
    int d = 0, m = 0;
    for (const auto& row : v["revisions"].asArray()) {
        const Record& r = all.at(row["id"].asString());
        Json e = Json::object();
        e["prov:type"] = Json("mg:revision");
        e["mg:title"] = Json(r.title);
        e["mg:kind"] = Json(r.kind);
        e["mg:status"] = Json(r.status);
        entity["mgrev:" + r.id] = std::move(e);
        if (!r.parent.empty()) {
            Json rel = Json::object();
            rel["prov:generatedEntity"] = Json("mgrev:" + r.id);
            rel["prov:usedEntity"] = Json("mgrev:" + r.parent);
            rel["prov:type"] = Json("prov:Revision");
            derived["_:d" + std::to_string(++d)] = std::move(rel);
        }
        std::vector<std::string> arts;
        for (const std::string& sha : {r.source, r.midi})
            if (!sha.empty() && std::find(arts.begin(), arts.end(), sha) == arts.end()) arts.push_back(sha);
        for (const auto& sha : arts) {
            Json a = Json::object();
            a["prov:type"] = Json("mg:artifact");
            entity["mgart:" + sha] = std::move(a);
            Json rel = Json::object();
            rel["prov:collection"] = Json("mgrev:" + r.id);
            rel["prov:entity"] = Json("mgart:" + sha);
            member["_:m" + std::to_string(++m)] = std::move(rel);
        }
    }
    Json doc = Json::object();
    doc["prefix"] = std::move(prefix);
    doc["entity"] = std::move(entity);
    doc["wasDerivedFrom"] = std::move(derived);
    doc["hadMember"] = std::move(member);
    return doc;
}

std::vector<Command> historyCommands() {
    Command verify;
    verify.name = "history verify";
    verify.summary = "check every stored revision and its whole ancestry in a revision store (MG-2082)";
    verify.schema = kVerifySchema;
    verify.usage = "--store DIR [--title NNN]";
    verify.valueOptions = {"store", "title"};
    verify.run = [](const Args& a) {
        const auto store = a.value("store");
        if (!store) throw EvidenceError(kExitUsage, "evidence.usage.argument", "history verify needs --store DIR");
        Outcome o = Outcome::ok(verifyHistory(pathFromUtf8(*store), a.value("title")));
        if (o.result["outcome"].asString() != "verified") o.exit = kExitValidation;
        return o;
    };
    Command prov;
    prov.name = "history prov";
    prov.summary = "export one verified title's revision history as a PROV-JSON document (MG-2082)";
    prov.schema = "prov-json";
    prov.usage = "--store DIR --title NNN [--out FILE]";
    prov.valueOptions = {"store", "title", "out"};
    prov.run = [](const Args& a) {
        const auto store = a.value("store"), title = a.value("title");
        if (!store || !title) throw EvidenceError(kExitUsage, "evidence.usage.argument", "history prov needs --store DIR --title NNN");
        Json doc = provDocument(pathFromUtf8(*store), *title);
        if (const auto out = a.value("out"))
            if (!atomicWrite(pathFromUtf8(*out), dumps(doc, Form::Pretty)))
                throw EvidenceError(kExitIo, "evidence.io.write", "cannot write --out");
        return Outcome::ok(std::move(doc));
    };
    return {verify, prov};
}

}  // namespace mgevidence::history
