// MG-1044 `kit verify` and `kit recover`.
//   verify --run-dir DIR             DIR/index.csv against DIR; unlisted = files under DIR/artifacts not listed
//   verify --index FILE --root DIR   any index.csv (FB-015); unlisted = files under DIR not listed (the index excepted)
// Every row's path is checked before any file is opened (exit 7 evidence.kit.path_escape). Each listed file: missing,
// size_mismatch, sha256_mismatch; a .mid/.midi file is re-read with the core SMF reader and written back canonically
// (parse_failed names the reader's code). Exit 5 when any finding exists.
//   recover --run-dir DIR            every attempt that started and has no terminal line gets one appended line
// `incomplete` with `stopped_at`: `artifact` (a .part file or nothing written), `index` (renamed artifact, no index
// row), `terminal` (index row, no terminal line). Nothing is renamed, removed or rewritten.
#include "record.h"

#include "canonjson.h"
#include "midigenesis/midi/smf.h"

#include <algorithm>
#include <fstream>

namespace mgevidence::kit::rec {

namespace {

bool isMidi(const std::string& p) {
    const auto dot = p.rfind('.');
    if (dot == std::string::npos) return false;
    std::string ext = p.substr(dot);
    for (auto& ch : ext) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return ext == ".mid" || ext == ".midi";
}

mg::Json finding(const std::string& path, const std::string& code, const std::string& detail) {
    mg::Json f = mg::Json::object();
    f["path"] = path;
    f["code"] = code;
    f["detail"] = detail;
    return f;
}

}  // namespace

Command verifyCommand() {
    Command c;
    c.name = "kit verify";
    c.summary = "MG-1044: re-check a run folder's index.csv (or any index.csv): sha256, size, canonical MIDI parse, missing, unlisted";
    c.schema = "mg.kit.verify/1";
    c.usage = "--run-dir DIR | --index FILE --root DIR";
    c.valueOptions = {"run-dir", "index", "root"};
    c.run = [](const Args& a) {
        fs::path root, index, unlistedDir;
        if (const auto d = a.value("run-dir")) {
            root = pathFromUtf8(*d);
            index = root / "index.csv";
            unlistedDir = root / "artifacts";
        } else {
            index = pathFromUtf8(need(a, "index"));
            root = pathFromUtf8(need(a, "root"));
            unlistedDir = root;
        }
        std::error_code ec;
        if (!fs::is_directory(root, ec)) throw EvidenceError(kExitIo, "evidence.io.not_found", pathToUtf8(root) + " is not a folder");
        const auto rows = readIndex(index);
        for (const auto& r : rows)
            if (escapesRoot(r.path)) refuse7("path_escape", "index.csv line " + std::to_string(r.line) + ": path '" + r.path + "' escapes the root");
        mg::Json findings = mg::Json::array(), checked = mg::Json::array();
        std::set<std::string> listed;
        for (const auto& r : rows) {
            listed.insert(r.path);
            const fs::path p = root / pathFromUtf8(r.path);
            const auto bytes = fs::is_regular_file(p, ec) ? readBytes(p) : std::nullopt;
            if (!bytes) {
                findings.push(finding(r.path, "missing", "listed in index.csv line " + std::to_string(r.line) + ", not on disk"));
                continue;
            }
            mg::Json row = mg::Json::object();
            row["path"] = r.path;
            row["bytes"] = static_cast<std::int64_t>(bytes->size());
            row["sha256"] = sha256(*bytes);
            if (static_cast<std::int64_t>(bytes->size()) != r.bytes)
                findings.push(finding(r.path, "size_mismatch", "index " + std::to_string(r.bytes) + ", file " + std::to_string(bytes->size())));
            if (sha256(*bytes) != r.sha256) findings.push(finding(r.path, "sha256_mismatch", "index " + r.sha256 + ", file " + sha256(*bytes)));
            if (isMidi(r.path)) {
                const std::vector<std::uint8_t> v(bytes->begin(), bytes->end());
                auto smf = mg::midi::readSmf(v);
                if (!smf.ok()) {
                    row["parse"] = smf.error().code;
                    findings.push(finding(r.path, "parse_failed", smf.error().code + ": " + smf.error().message));
                } else {
                    const auto canon = mg::midi::writeSmf(smf.value());
                    row["parse"] = "ok";
                    row["canonical_sha256"] = sha256(std::string(canon.begin(), canon.end()));
                }
            }
            checked.push(row);
        }
        if (fs::is_directory(unlistedDir, ec)) {
            std::vector<std::string> extra;
            for (auto it = fs::recursive_directory_iterator(unlistedDir, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
                if (!it->is_regular_file(ec)) continue;
                if (fs::equivalent(it->path(), index, ec)) continue;
                std::string rel = pathToUtf8(fs::relative(it->path(), root, ec));
                std::replace(rel.begin(), rel.end(), '\\', '/');
                if (!listed.count(rel)) extra.push_back(rel);
            }
            std::sort(extra.begin(), extra.end());
            for (const auto& e : extra) findings.push(finding(e, "unlisted", "on disk, not in index.csv"));
        }
        mg::Json r = mg::Json::object();
        r["schema"] = "mg.kit.verify/1";
        r["files_checked"] = static_cast<std::int64_t>(checked.size());
        r["files"] = checked;
        r["findings"] = findings;
        r["tool_version"] = toolVersion();
        if (findings.size() > 0) {
            std::string list;
            for (const auto& f : findings.asArray()) list += (list.empty() ? "" : "; ") + f["code"].asString() + " " + f["path"].asString();
            throw EvidenceError(kExitValidation, "evidence.kit.verify", std::to_string(findings.size()) + " finding(s): " + list);
        }
        return Outcome::ok(r);
    };
    return c;
}

Command recoverCommand() {
    Command c;
    c.name = "kit recover";
    c.summary = "MG-1044: mark every started attempt without a terminal line incomplete with the step it stopped at (append only)";
    c.schema = "mg.kit.recover/1";
    c.usage = "--run-dir DIR";
    c.valueOptions = {"run-dir"};
    c.run = [](const Args& a) {
        const fs::path dir = pathFromUtf8(need(a, "run-dir"));
        const Ledger L = readLedger(dir);
        std::set<std::string> indexed;
        for (const auto& r : readIndex(dir / "index.csv")) indexed.insert(r.path);
        std::error_code ec;
        mg::Json out = mg::Json::array();
        std::string append;
        for (const auto& at : L.attempts) {
            if (at.terminal) continue;
            bool started = false;
            for (const auto& l : at.lines) started = started || l.doc["status"].asString() == "started";
            if (!started && L.invalidLines.size() == 0) continue;  // planned only: never entered; a resumed run runs it
            std::string stoppedAt = "artifact", artifact;
            for (const auto& e : fs::directory_iterator(dir / "artifacts", ec)) {
                const std::string name = pathToUtf8(e.path().filename());
                if (name.rfind(at.id + "-", 0) != 0) continue;
                if (e.path().extension() == ".part") {
                    stoppedAt = "artifact";
                    artifact = name;
                    break;
                }
                artifact = name;
                stoppedAt = indexed.count("artifacts/" + name) ? "terminal" : "index";
            }
            mg::Json line = mg::Json::object();
            line["attempt_id"] = at.id;
            line["status"] = "incomplete";
            line["stopped_at"] = stoppedAt;
            line["unit"] = at.unit;
            line["retry_of"] = at.retryOf;
            line["refusal_code"] = "";
            line["reason"] = "recovered: the run stopped before this attempt's " + stoppedAt + " step";
            line["code"] = "evidence.kit.incomplete";
            line["message"] = line["reason"];
            append += dumps(line, Form::Compact) + "\n";
            mg::Json row = mg::Json::object();
            row["attempt_id"] = at.id;
            row["stopped_at"] = stoppedAt;
            row["artifact"] = artifact.empty() ? mg::Json(nullptr) : mg::Json(artifact);
            out.push(row);
        }
        if (!append.empty()) {
            std::ofstream f(dir / "attempts.jsonl", std::ios::binary | std::ios::app);
            f << append;
            f.flush();
            if (!f) throw EvidenceError(kExitIo, "evidence.io.write", "cannot append to attempts.jsonl");
        }
        mg::Json r = mg::Json::object();
        r["schema"] = "mg.kit.recover/1";
        r["incomplete"] = out;
        r["invalid_lines"] = L.invalidLines;
        r["tool_version"] = toolVersion();
        return Outcome::ok(r);
    };
    return c;
}

}  // namespace mgevidence::kit::rec
