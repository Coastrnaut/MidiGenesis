// MG-1044 `kit sanitize` and `kit curate`.
//   sanitize --run-dir DIR --out VIEW   VIEW gets attempts.jsonl with only allow-listed fields (spec Clarifications;
//     `reason` redacted; a non-loopback `endpoint_host` becomes `remote`), index.csv and artifacts/ copied unchanged,
//     and view.json {raw_listing_sha256, dropped_fields, dropped_files}. Other files are not copied. VIEW inside or
//     equal to DIR is refused (exit 7 evidence.kit.view_inside_raw); VIEW must not exist or be empty. DIR is only read.
//   curate --run-dir DIR --pick FILE --out FILE   mg.kit.curated/1 (selection curated, evidence_use not_unbiased); a
//     pick that is not ok, has no artifact, whose artifact does not verify against its terminal line and index row, or
//     whose reason, rights or chooser is empty or too long is refused (exit 7 evidence.kit.curate_refused).
#include "record.h"

#include "canonjson.h"
#include "midigenesis/core/platform.h"

#include <algorithm>
#include <sstream>

namespace mgevidence::kit::rec {

namespace {

const std::set<std::string> kKeep = {"attempt_id",   "unit",         "retry_of",        "brief_id",         "arm",
                                     "replicate",    "paired_attempt_id", "status",     "refusal_code",     "route",
                                     "reply_kind",   "effort",       "seed",            "brief_seed",       "arm_order_index",
                                     "provider_calls", "repairs",    "model_requested", "model_pinned",     "model_served",
                                     "stopped_at",   "artifact",     "responses"};

bool isLoopback(const std::string& h) {
    return h == "localhost" || h == "::1" || h == "[::1]" || h.rfind("127.", 0) == 0;
}

bool keepField(const std::string& k) {
    return kKeep.count(k) || (k.size() > 7 && k.compare(k.size() - 7, 7, "_sha256") == 0);
}

fs::path canonicalOf(const fs::path& p) {
    std::error_code ec;
    fs::path c = fs::weakly_canonical(fs::absolute(p, ec), ec);
    return c;
}

bool inside(const fs::path& child, const fs::path& parent) {
    const auto c = canonicalOf(child), p = canonicalOf(parent);
    auto ci = c.begin();
    for (auto pi = p.begin(); pi != p.end(); ++pi, ++ci) {
        if (ci == c.end()) return false;
        std::string a = pathToUtf8(*pi), b = pathToUtf8(*ci);
        if (mg::platform::kCaseInsensitiveFileNames) {
            std::transform(a.begin(), a.end(), a.begin(), [](unsigned char x) { return static_cast<char>(std::tolower(x)); });
            std::transform(b.begin(), b.end(), b.begin(), [](unsigned char x) { return static_cast<char>(std::tolower(x)); });
        }
        if (a != b && !a.empty()) return false;
    }
    return true;
}

std::size_t utf8Len(const std::string& s) {
    std::size_t n = 0;
    for (unsigned char ch : s) n += (ch & 0xC0) != 0x80;
    return n;
}

}  // namespace

Command sanitizeCommand() {
    Command c;
    c.name = "kit sanitize";
    c.summary = "MG-1044: write a published view of a kit run folder (allow-listed record fields, redaction, raw listing sha256)";
    c.schema = "mg.kit.view/1";
    c.usage = "--run-dir DIR --out VIEW";
    c.valueOptions = {"run-dir", "out"};
    c.run = [](const Args& a) {
        const fs::path dir = pathFromUtf8(need(a, "run-dir")), view = pathFromUtf8(need(a, "out"));
        if (inside(view, dir)) refuse7("view_inside_raw", "the view " + pathToUtf8(view) + " is inside or equal to the raw run folder");
        std::error_code ec;
        if (fs::exists(view, ec) && !fs::is_empty(view, ec)) refuse7("view_exists", pathToUtf8(view) + " exists and is not empty");
        const Ledger L = readLedger(dir);  // status_unknown refuses before anything is written
        const std::string rawListing = listingSha256(dir);
        fs::create_directories(view, ec);
        std::set<std::string> dropped, droppedFiles;
        std::string out;
        if (const auto bytes = readBytes(dir / "attempts.jsonl")) {
            std::istringstream in(*bytes);
            for (std::string text; std::getline(in, text);) {
                if (!text.empty() && text.back() == '\r') text.pop_back();
                auto parsed = mg::Json::parse(text);
                if (!parsed.ok() || !parsed.value().isObject()) {
                    dropped.insert("(invalid line)");
                    continue;
                }
                mg::Json kept = mg::Json::object();
                for (const auto& [k, v] : parsed.value().asObject()) {
                    if (k == "reason") {
                        kept[k] = redact(v.asString());
                    } else if (k == "endpoint_host") {
                        mg::Json hosts = mg::Json::array();
                        if (v.isArray())
                            for (const auto& h : v.asArray()) hosts.push(isLoopback(h.asString()) ? h : mg::Json("remote"));
                        else
                            hosts.push(isLoopback(v.asString()) ? v : mg::Json("remote"));
                        kept[k] = hosts;
                    } else if (keepField(k)) {
                        kept[k] = v;
                    } else {
                        dropped.insert(k);
                    }
                }
                out += dumps(kept, Form::Compact) + "\n";
            }
        }
        if (!writeBytes(view / "attempts.jsonl", out)) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write the view");
        // index.csv and the artifacts are copied unchanged (they are hashes and MIDI); every other file is left out
        for (auto it = fs::recursive_directory_iterator(dir, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
            if (!it->is_regular_file(ec)) continue;
            std::string rel = pathToUtf8(fs::relative(it->path(), dir, ec));
            std::replace(rel.begin(), rel.end(), '\\', '/');
            if (rel == "attempts.jsonl") continue;
            if (rel == "index.csv" || (rel.rfind("artifacts/", 0) == 0 && it->path().extension() != ".part")) {
                fs::create_directories((view / pathFromUtf8(rel)).parent_path(), ec);
                const auto b = readBytes(it->path());
                if (!b || !writeBytes(view / pathFromUtf8(rel), *b)) throw EvidenceError(kExitIo, "evidence.io.write", "cannot copy " + rel);
            } else {
                droppedFiles.insert(rel);
            }
        }
        mg::Json vj = mg::Json::object();
        vj["schema"] = "mg.kit.view/1";
        vj["raw_listing_sha256"] = rawListing;
        mg::Json df = mg::Json::array(), dff = mg::Json::array();
        for (const auto& d : dropped) df.push(d);
        for (const auto& d : droppedFiles) dff.push(d);
        vj["dropped_fields"] = df;
        vj["dropped_files"] = dff;
        vj["attempts"] = static_cast<std::int64_t>(L.attempts.size());
        vj["tool_version"] = toolVersion();
        if (!writeBytes(view / "view.json", dumps(vj, Form::PrettyUnicode) + "\n")) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write view.json");
        return Outcome::ok(vj);
    };
    return c;
}

Command curateCommand() {
    Command c;
    c.name = "kit curate";
    c.summary = "MG-1044: write a curated collection record (selection curated, evidence_use not_unbiased) from verified ok attempts";
    c.schema = "mg.kit.curated/1";
    c.usage = "--run-dir DIR --pick FILE --out FILE";
    c.valueOptions = {"run-dir", "pick", "out"};
    c.run = [](const Args& a) {
        const fs::path dir = pathFromUtf8(need(a, "run-dir"));
        const std::string out = need(a, "out");
        refuseExisting(out);
        const Input pin = readInput(need(a, "pick"));
        if (pin.doc["schema"].asString() != "mg.kit.pick/1" || !pin.doc["picks"].isArray())
            refuse("version_unknown", "schema", "a pick file is mg.kit.pick/1 with picks");
        const Ledger L = readLedger(dir);
        std::map<std::string, IndexRow> index;
        for (const auto& r : readIndex(dir / "index.csv")) index[r.path] = r;
        const std::string listing = listingSha256(dir);
        mg::Json picks = mg::Json::array();
        for (const auto& p : pin.doc["picks"].asArray()) {
            const std::string id = p["attempt_id"].asString();
            for (const char* f : {"reason", "rights"}) {
                const std::string v = p[f].isString() ? p[f].asString() : "";
                if (utf8Len(v) < 1 || utf8Len(v) > 300) refuse7("curate_refused", "pick " + id + ": " + f + " must be 1-300 characters");
            }
            if (!p["chooser"].isString() || p["chooser"].asString().empty() || p["chooser"].asString().size() > 256)
                refuse7("curate_refused", "pick " + id + ": chooser is required");
            const Attempt* at = L.find(id);
            if (!at) refuse7("curate_refused", "pick " + id + " is not in the run's ledger");
            if (at->status != "ok") refuse7("curate_refused", "pick " + id + " is " + at->status + ", not ok");
            const mg::Json& art = at->merged["artifact"];
            if (!art.isObject()) refuse7("curate_refused", "pick " + id + " has no artifact");
            const std::string rel = "artifacts/" + art["name"].asString();
            const auto bytes = readBytes(dir / pathFromUtf8(rel));
            const bool verified = bytes && sha256(*bytes) == art["sha256"].asString() && index.count(rel) &&
                                  index[rel].sha256 == art["sha256"].asString();
            if (!verified) refuse7("curate_refused", "pick " + id + ": its artifact does not verify against the ledger and index.csv");
            mg::Json row = mg::Json::object();
            row["run_listing_sha256"] = listing;
            row["attempt_id"] = id;
            row["artifact_sha256"] = art["sha256"];
            row["reason"] = p["reason"];
            row["chooser"] = p["chooser"];
            row["rights"] = p["rights"];
            picks.push(row);
        }
        mg::Json r = mg::Json::object();
        r["schema"] = "mg.kit.curated/1";
        r["selection"] = "curated";
        r["evidence_use"] = "not_unbiased";
        r["picks"] = picks;
        r["tool_version"] = toolVersion();
        writeNew(out, dumps(r, Form::PrettyUnicode) + "\n");
        return Outcome::ok(r);
    };
    return c;
}

}  // namespace mgevidence::kit::rec
