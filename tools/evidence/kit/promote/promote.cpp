// MG-1046 `kit promote --input FILE --out-dir DIR [--records DIR]` (mg.kit.promotion/1).
//
// Validates a reviewer's promotion decision against a closed schema and the evidence-level rules, then writes it once
// as DIR/<sha256>.json (the record id; F19/MG-1069 reads records by that id and owns every lifecycle write). Fields:
//   subject {kind strategy|recipe, id, version}, base {id, version}, use_case[], corpus {id, version, sha256},
//   comparisons [{definition_id, definition_sha256, attempt_ids[], roles[], subjects [{id, version}]}],
//   evidence_level technical|owner_listening|study, evidence {packet_key_sha256, pairs_judged, roles_judged[] |
//   registration_id}, decision promote|keep_experimental|demote|retire_candidate, limits, next_hypothesis, date
//   (YYYY-MM-DD), reviewer (1-100 characters), supersedes? (a record id), callers[] and callers_checked
//   (retire_candidate only). Any other field (for example `score`) is refused: exit 7 evidence.kit.schema.
// Evidence levels (data-model table): technical may name only use cases among the comparisons' roles, and a technical
// promote must name the corpus version in its limits; owner_listening needs a listening packet key sha256 (MG-1045),
// pairs_judged >= 1 and use cases among roles_judged; study needs a registration id. A broader claim is
// evidence.kit.claim_too_broad, missing evidence evidence.kit.evidence_missing. The subject version must appear in a
// cited comparison (subject_not_compared). With --records, `base` must be the subject's last promoted version
// (evidence.kit.base_stale). The record is written through a temporary name and a rename; an existing file with the
// same bytes is a no-op.
#include "promote.h"

#include "canonjson.h"

#include <regex>
#include <set>

namespace mgevidence::kit::prom {

namespace {

const std::set<std::string> kFields = {"schema",         "subject",  "base",          "use_case", "corpus",     "comparisons",
                                       "evidence_level", "evidence", "decision",      "limits",   "next_hypothesis", "date",
                                       "reviewer",       "supersedes", "callers",     "callers_checked"};
const std::set<std::string> kEvidenceFields = {"packet_key_sha256", "pairs_judged", "roles_judged", "registration_id"};

[[noreturn]] void bad(const std::string& msg) { refuse7("schema", msg); }

bool isHex64(const mg::Json& v) {
    static const std::regex hex("^[0-9a-f]{64}$");
    return v.isString() && std::regex_match(v.asString(), hex);
}

void closed(const mg::Json& o, const std::set<std::string>& allowed, const std::string& where) {
    if (!o.isObject()) bad(where + " must be an object");
    for (const auto& [k, v] : o.asObject())
        if (!allowed.count(k)) bad(where + " has the field `" + k + "`, which is not in mg.kit.promotion/1 (no score or other field)");
}

std::string text(const mg::Json& o, const std::string& k, std::size_t max, bool allowEmpty = false) {
    if (!o[k].isString() || (!allowEmpty && o[k].asString().empty()) || o[k].asString().size() > max)
        bad("`" + k + "` must be text of " + (allowEmpty ? "0" : "1") + "-" + std::to_string(max) + " characters");
    return o[k].asString();
}

std::set<std::string> strings(const mg::Json& a, const std::string& where) {
    if (!a.isArray()) bad(where + " must be a list");
    std::set<std::string> s;
    for (const auto& v : a.asArray()) {
        if (!v.isString() || v.asString().empty()) bad(where + " holds non-empty text only");
        s.insert(v.asString());
    }
    return s;
}

void idVersion(const mg::Json& o, const std::string& where) {
    closed(o, {"id", "version"}, where);
    if (!o["id"].isString() || o["id"].asString().empty() || !o["version"].isInt() || o["version"].asInt() < 1)
        bad(where + " is {id, version >= 1}");
}

}  // namespace

Command promoteCommand() {
    Command c;
    c.name = "kit promote";
    c.summary = "MG-1046: write a write-once promotion record (evidence level, limits and versions explicit; no score)";
    c.schema = "mg.kit.promotion/1";
    c.usage = "--input FILE --out-dir DIR [--records DIR]";
    c.valueOptions = {"input", "out-dir", "records"};
    c.run = [](const Args& a) {
        mg::Json in = loadJson(pathFromUtf8(need(a, "input")), "promotion input");
        const fs::path outDir = pathFromUtf8(need(a, "out-dir"));
        closed(in, kFields, "the record");
        if (in.contains("schema") && in["schema"].asString() != "mg.kit.promotion/1") bad("schema is mg.kit.promotion/1");
        in["schema"] = "mg.kit.promotion/1";
        const mg::Json& R = in;  // reads never add a key

        const mg::Json& subj = R["subject"];
        closed(subj, {"kind", "id", "version"}, "subject");
        if (subj["kind"].asString() != "strategy" && subj["kind"].asString() != "recipe") bad("subject.kind is strategy or recipe");
        if (!subj["id"].isString() || subj["id"].asString().empty() || !subj["version"].isInt() || subj["version"].asInt() < 1)
            bad("subject is {kind, id, version >= 1}");
        idVersion(R["base"], "base");
        const std::set<std::string> useCase = strings(R["use_case"], "use_case");
        if (useCase.empty()) bad("use_case names at least one role or use case");
        closed(R["corpus"], {"id", "version", "sha256"}, "corpus");
        if (!R["corpus"]["id"].isString() || !R["corpus"]["version"].isInt() || !isHex64(R["corpus"]["sha256"]))
            bad("corpus is {id, version, sha256}");
        if (!R["comparisons"].isArray() || R["comparisons"].size() == 0) bad("comparisons cites at least one comparison");
        std::set<std::string> roles;
        bool subjectSeen = false;
        for (const auto& cmp : R["comparisons"].asArray()) {
            closed(cmp, {"definition_id", "definition_sha256", "attempt_ids", "roles", "subjects"}, "a comparison");
            if (!cmp["definition_id"].isString() || !isHex64(cmp["definition_sha256"])) bad("a comparison names definition_id and definition_sha256");
            if (strings(cmp["attempt_ids"], "attempt_ids").empty()) bad("a comparison lists its attempt ids");
            for (const auto& r : strings(cmp["roles"], "roles")) roles.insert(r);
            if (!cmp["subjects"].isArray()) bad("a comparison lists the subjects it compared");
            for (const auto& s : cmp["subjects"].asArray()) {
                idVersion(s, "a compared subject");
                if (s["id"] == subj["id"] && s["version"] == subj["version"]) subjectSeen = true;
            }
        }
        const std::string level = R["evidence_level"].asString(), decision = R["decision"].asString();
        if (level != "technical" && level != "owner_listening" && level != "study") bad("evidence_level is technical, owner_listening or study");
        if (decision != "promote" && decision != "keep_experimental" && decision != "demote" && decision != "retire_candidate")
            bad("decision is promote, keep_experimental, demote or retire_candidate");
        const std::string limits = text(R, "limits", 2000);
        text(R, "next_hypothesis", 2000, true);
        text(R, "reviewer", 100);
        static const std::regex date("^[0-9]{4}-(0[1-9]|1[0-2])-(0[1-9]|[12][0-9]|3[01])$");
        if (!R["date"].isString() || !std::regex_match(R["date"].asString(), date)) bad("date is an ISO date YYYY-MM-DD");
        if (in.contains("supersedes") && !isHex64(R["supersedes"])) bad("supersedes names a record id (64 hex)");
        if (decision == "retire_candidate") {
            const std::set<std::string> callers = strings(R["callers"], "callers");
            if (!R["callers_checked"].isBool()) bad("retire_candidate lists callers[] and callers_checked");
            if (callers.empty() && !R["callers_checked"].asBool()) bad("an empty callers list needs callers_checked true");
        } else if (in.contains("callers") || in.contains("callers_checked")) {
            bad("callers and callers_checked belong to retire_candidate only");
        }
        if (!subjectSeen)
            refuse7("subject_not_compared", "subject " + subj["id"].asString() + " version " + std::to_string(subj["version"].asInt()) +
                                                " appears in no cited comparison");

        // evidence-level rules
        const mg::Json& ev = R["evidence"];
        if (in.contains("evidence")) closed(ev, kEvidenceFields, "evidence");
        auto outside = [&](const std::set<std::string>& allowed) {
            for (const auto& u : useCase)
                if (!allowed.count(u)) return u;
            return std::string();
        };
        if (level == "technical") {
            if (const auto u = outside(roles); !u.empty())
                refuse7("claim_too_broad", "technical evidence promotes only for the comparisons' roles; use case '" + u + "' is not among them");
            const std::string ver = std::to_string(R["corpus"]["version"].asInt());
            if (decision == "promote" && (limits.find(R["corpus"]["id"].asString()) == std::string::npos ||
                                          (limits.find("v" + ver) == std::string::npos && limits.find("version " + ver) == std::string::npos)))
                refuse7("claim_too_broad", "a technical promote names the corpus and its version (for example " + R["corpus"]["id"].asString() + " v" + ver +
                                               ") in its limits");
        } else if (level == "owner_listening") {
            if (!isHex64(ev["packet_key_sha256"]) || !ev["pairs_judged"].isInt() || ev["pairs_judged"].asInt() < 1)
                refuse7("evidence_missing", "owner_listening cites a listening packet key sha256 and pairs_judged >= 1");
            if (const auto u = outside(strings(ev["roles_judged"], "evidence.roles_judged")); !u.empty())
                refuse7("claim_too_broad", "owner_listening promotes only for the roles judged; use case '" + u + "' was not judged");
        } else {
            if (!ev["registration_id"].isString() || ev["registration_id"].asString().empty())
                refuse7("evidence_missing", "study evidence names its registration id");
        }

        // base: the subject's last promoted version among the given records
        if (const auto rd = a.value("records")) {
            std::error_code e;
            std::string lastDate;
            std::int64_t lastVersion = -1;
            for (auto it = fs::directory_iterator(pathFromUtf8(*rd), e); !e && it != fs::directory_iterator(); it.increment(e)) {
                if (it->path().extension() != ".json") continue;
                const mg::Json r = loadJson(it->path(), "promotion record");
                if (r["schema"].asString() != "mg.kit.promotion/1" || r["decision"].asString() != "promote") continue;
                if (r["subject"]["id"] != subj["id"] || r["subject"]["kind"] != subj["kind"]) continue;
                const std::string d = r["date"].asString();
                const std::int64_t v = r["subject"]["version"].asInt();
                if (d > lastDate || (d == lastDate && v > lastVersion)) {
                    lastDate = d;
                    lastVersion = v;
                }
            }
            if (lastVersion >= 0 && (R["base"]["id"] != subj["id"] || R["base"]["version"].asInt() != lastVersion))
                refuse7("base_stale", "the base is " + R["base"]["id"].asString() + " version " + std::to_string(R["base"]["version"].asInt()) +
                                          " but the last promoted version of " + subj["id"].asString() + " is " + std::to_string(lastVersion));
        }

        const std::string bytes = dumps(in, Form::PrettyUnicode) + "\n";
        const std::string id = sha256(bytes);
        std::error_code e;
        fs::create_directories(outDir, e);
        const fs::path target = outDir / (id + ".json");
        bool written = false;
        if (const auto old = readBytes(target)) {
            if (*old != bytes) refuse7("record_exists", pathToUtf8(target) + " exists with other bytes");
        } else {
            const fs::path tmp = outDir / (id + ".json.part");
            if (!writeBytes(tmp, bytes)) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + pathToUtf8(tmp));
            fs::rename(tmp, target, e);
            if (e) throw EvidenceError(kExitIo, "evidence.io.write", "cannot rename " + pathToUtf8(tmp));
            written = true;
        }
        mg::Json r = mg::Json::object();
        r["schema"] = "mg.kit.promotion/1";
        r["record_id"] = id;
        r["file"] = id + ".json";
        r["written"] = written;
        r["decision"] = decision;
        r["evidence_level"] = level;
        return Outcome::ok(r);
    };
    return c;
}

}  // namespace mgevidence::kit::prom
