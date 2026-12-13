// MG-1044 `kit verify` and `kit recover`.
//   verify --run-dir DIR             DIR/index.csv against DIR; unlisted = files under DIR/artifacts not listed
//   verify --index FILE --root DIR   any index.csv (FB-015); unlisted = files under DIR not listed (the index excepted)
//                                    MG-1506: FILE may also be a CSV with columns path and sha256, or a SHA256SUMS file
//   verify --bundle DIR              MG-1506: bundle.zip, whole or in parts, and the files inside it (bundle_parts.h)
// Files and folders with a sealed name ("holdout", any letter case) are counted as skipped, never named or opened.
// Every row's path and its real place, links followed, are checked before any song is opened (exit 7 evidence.kit.path_escape
// or evidence.kit.sealed_name). Each listed file: listed_twice, missing,
// size_mismatch, sha256_mismatch; a .mid/.midi file is re-read with the core SMF reader and written back canonically
// (parse_failed names the reader's code). Exit 5 when any finding exists.
//   recover --run-dir DIR            every attempt that started and has no terminal line gets one appended line
// `incomplete` with `stopped_at`: `artifact` (a .part file or nothing written), `index` (renamed artifact, no index
// row), `terminal` (index row, no terminal line). Nothing is renamed, removed or rewritten.
#include "record.h"

#include "bundle_parts.h"
#include "canonjson.h"
#include "refusals.h"
#include "midigenesis/midi/smf.h"

#include <algorithm>
#include <fstream>
#include <sstream>

namespace mgevidence::kit::rec {

namespace {

bool isMidi(const std::string& p) {
    const auto dot = p.rfind('.');
    if (dot == std::string::npos) return false;
    std::string ext = p.substr(dot);
    for (auto& ch : ext) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return ext == ".mid" || ext == ".midi";
}

// One file a list names. Only an index.csv always gives the size.
struct ListRow {
    std::string path, sha256;
    std::optional<std::int64_t> bytes;
    long long line = 0;
};

// The fields of one CSV line; a comma or a doubled quote may stand inside a quoted field.
std::vector<std::string> csvFields(const std::string& line) {
    std::vector<std::string> fields(1);
    bool quoted = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (c == '"' && quoted && i + 1 < line.size() && line[i + 1] == '"') fields.back() += line[++i];
        else if (c == '"') quoted = !quoted;
        else if (c == ',' && !quoted) fields.emplace_back();
        else fields.back() += c;
    }
    return fields;
}

[[noreturn]] void badRow(const std::string& file, long long line, const std::string& expected) {
    throw EvidenceError(kExitValidation, "evidence.kit.index_row", file + " line " + std::to_string(line) + ": expected " + expected);
}

// Lines `<64 hex digits>  <path>`, as sha256sum writes them.
std::vector<ListRow> readSums(const std::string& text, const std::string& file) {
    std::vector<ListRow> rows;
    std::istringstream in(text);
    long long number = 0;
    for (std::string line; std::getline(in, line);) {
        ++number;
        if (line.empty()) continue;
        if (line.size() < 67 || line[64] != ' ' || (line[65] != ' ' && line[65] != '*')) badRow(file, number, "a hash and a path");
        std::string path = line.substr(66);
        if (path.rfind("./", 0) == 0) path.erase(0, 2);
        rows.push_back({path, line.substr(0, 64), std::nullopt, number});
    }
    return rows;
}

bool namesPathAndHash(const std::vector<std::string>& header) {
    return std::count(header.begin(), header.end(), "path") == 1 && std::count(header.begin(), header.end(), "sha256") == 1;
}

// A CSV whose header names the columns `path` and `sha256`; other columns are ignored.
std::vector<ListRow> readCsvList(const std::string& text, const std::string& file) {
    std::vector<ListRow> rows;
    std::istringstream in(text);
    std::string line;
    std::getline(in, line);
    const auto header = csvFields(line);
    const auto pathColumn = std::find(header.begin(), header.end(), "path") - header.begin();
    const auto hashColumn = std::find(header.begin(), header.end(), "sha256") - header.begin();
    for (long long number = 2; std::getline(in, line); ++number) {
        if (line.empty()) continue;
        const auto fields = csvFields(line);
        if (fields.size() != header.size()) badRow(file, number, std::to_string(header.size()) + " fields");
        rows.push_back({fields[static_cast<std::size_t>(pathColumn)], fields[static_cast<std::size_t>(hashColumn)], std::nullopt, number});
    }
    return rows;
}

// Every song a list names. A run's own index.csv may have no rows; the other two forms may not.
struct SongList {
    std::vector<ListRow> rows;
    bool mayBeEmpty = false;
};

SongList readList(const fs::path& file) {
    const std::string name = pathToUtf8(file.filename());
    const std::string text = crlfToLf(readBytes(file).value_or(""));
    const std::string header = text.substr(0, text.find('\n'));
    if (name == "SHA256SUMS") return {readSums(text, name)};
    if (header != "path,bytes,sha256" && namesPathAndHash(csvFields(header))) return {readCsvList(text, name)};
    std::vector<ListRow> rows;
    for (const auto& r : readIndex(file)) rows.push_back({r.path, r.sha256, r.bytes, r.line});
    return {std::move(rows), true};
}

// The files under `folder` as paths below `root`, sorted, the list itself left out. Sealed entries are only counted.
std::vector<std::string> filesUnder(const fs::path& folder, const fs::path& root, const fs::path& realRoot, const fs::path& list,
                                    int& skipped) {
    std::vector<std::string> files;
    std::error_code ec;
    if (!fs::is_directory(folder, ec)) return files;
    std::set<fs::path> folders{realRoot, realPlace(folder, "the folder of the songs", realRoot)};
    for (auto it = fs::recursive_directory_iterator(folder, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
        if (hasSealedName(pathToUtf8(it->path().filename()))) {
            ++skipped;
            it.disable_recursion_pending();
            continue;
        }
        const std::string name = pathToUtf8(it->path().lexically_relative(root));
        const fs::path place = realPlace(it->path(), name, realRoot);
        std::error_code other;  // a file that cannot be looked at must not end the walk
        if (it->is_directory(other) && !folders.insert(place).second) it.disable_recursion_pending();  // a link back
        if (!it->is_regular_file(other) || fs::equivalent(it->path(), list, other)) continue;
        files.push_back(name);
    }
    if (ec) throw EvidenceError(kExitIo, "evidence.io.list", "cannot list every file of " + pathToUtf8(folder));
    std::sort(files.begin(), files.end());
    return files;
}

void refuseSealedName(const std::string& argument) {
    if (hasSealedName(argument)) refuse7("sealed_name", "an argument names the sealed set");
}

// The result, or exit 5 when there is any finding.
Outcome finish(mg::Json result, const mg::Json& findings) {
    result["findings"] = findings;
    result["tool_version"] = toolVersion();
    if (findings.size() == 0) return Outcome::ok(result);
    std::string list;
    for (const auto& f : findings.asArray()) list += (list.empty() ? "" : "; ") + f["code"].asString() + " " + f["path"].asString();
    throw EvidenceError(kExitValidation, "evidence.kit.verify", std::to_string(findings.size()) + " finding(s): " + list);
}

Outcome verifyBundle(const std::string& folder) {
    refuseSealedName(folder);
    std::error_code ec;
    const fs::path dir = pathFromUtf8(folder);
    if (!fs::is_directory(dir, ec)) throw EvidenceError(kExitIo, "evidence.io.not_found", folder + " is not a folder");
    const BundleCheck check = checkBundleFolder(dir);
    mg::Json r = mg::Json::object();
    r["schema"] = "mg.kit.verify/1";
    r["parts_checked"] = check.partsChecked;
    r["bundle_files"] = check.filesInside;
    r["skipped"] = check.skipped;
    return finish(r, check.findings);
}

// The names in the folder of the artifacts, in order. One with a sealed name is counted in `skipped`; one that links out of
// the run folder is refused. A run that stopped early has no such folder.
std::vector<std::string> artifactNames(const fs::path& folder, const fs::path& realRoot, int& skipped) {
    std::vector<std::string> names;
    std::error_code ec;
    if (!fs::exists(folder, ec)) return names;
    for (auto it = fs::directory_iterator(folder, ec); !ec && it != fs::directory_iterator(); it.increment(ec)) {
        const std::string name = pathToUtf8(it->path().filename());
        if (hasSealedName(name)) {
            ++skipped;
            continue;
        }
        realPlace(it->path(), name, realRoot);
        names.push_back(name);
    }
    if (ec) throw EvidenceError(kExitIo, "evidence.io.list", "cannot list the artifacts of the run");
    std::sort(names.begin(), names.end());
    return names;
}

}  // namespace

Command verifyCommand() {
    Command c;
    c.name = "kit verify";
    c.summary = "MG-1044: re-check a run folder's index.csv (or any index.csv): sha256, size, canonical MIDI parse, missing, unlisted; "
                "MG-1506: also a SHA256SUMS list, or a bundle in parts";
    c.schema = "mg.kit.verify/1";
    c.usage = "--run-dir DIR | --index FILE --root DIR | --bundle DIR";
    c.valueOptions = {"run-dir", "index", "root", "bundle"};
    c.run = [](const Args& a) {
        if (const auto folder = a.value("bundle")) return verifyBundle(*folder);
        for (const char* option : {"run-dir", "index", "root"}) refuseSealedName(a.value(option).value_or(""));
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
        if (a.value("index") && !fs::is_regular_file(index, ec))
            throw EvidenceError(kExitIo, "evidence.io.not_found", pathToUtf8(index) + " is not a file");
        const std::string listName = pathToUtf8(index.filename());
        const fs::path realRoot = realPlace(root, "the folder");
        // the list of a run lies in the run folder; a list given by name may lie elsewhere
        if (a.value("index")) realPlace(index, listName);
        else realPlace(index, listName, realRoot);
        int skipped = 0;
        std::vector<ListRow> rows;
        SongList list = readList(index);
        for (auto& r : list.rows) {
            if (hasSealedName(r.path)) ++skipped;
            else rows.push_back(std::move(r));
        }
        for (const auto& r : rows)
            if (escapesRoot(r.path)) refuse7("path_escape", listName + " line " + std::to_string(r.line) + ": path '" + r.path + "' escapes the root");
        mg::Json findings = mg::Json::array(), checked = mg::Json::array();
        if (list.rows.empty() && !list.mayBeEmpty) findings.push(finding(listName, "empty_list", "names no file"));
        // No song is opened before the place of every one is known.
        std::set<std::string> listed;
        std::set<fs::path> places;
        for (const auto& r : rows) {
            listed.insert(r.path);
            const std::string line = listName + " line " + std::to_string(r.line);
            if (!places.insert(realPlace(root / pathFromUtf8(r.path), line, realRoot)).second)
                findings.push(finding(r.path, "listed_twice", line + " names a file that is already listed"));
        }
        const std::vector<std::string> onDisk = filesUnder(unlistedDir, root, realRoot, index, skipped);
        for (const auto& r : rows) {
            const fs::path p = root / pathFromUtf8(r.path);
            const auto bytes = fs::is_regular_file(p, ec) ? readBytes(p) : std::nullopt;
            if (!bytes) {
                findings.push(finding(r.path, "missing", "listed in " + listName + " line " + std::to_string(r.line) + ", not on disk"));
                continue;
            }
            mg::Json row = mg::Json::object();
            row["path"] = r.path;
            row["bytes"] = static_cast<std::int64_t>(bytes->size());
            row["sha256"] = sha256(*bytes);
            if (r.bytes && static_cast<std::int64_t>(bytes->size()) != *r.bytes)
                findings.push(finding(r.path, "size_mismatch", "index " + std::to_string(*r.bytes) + ", file " + std::to_string(bytes->size())));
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
        for (const auto& name : onDisk)
            if (!listed.count(name)) findings.push(finding(name, "unlisted", "on disk, not in " + listName));
        mg::Json r = mg::Json::object();
        r["schema"] = "mg.kit.verify/1";
        r["files_checked"] = static_cast<std::int64_t>(checked.size());
        r["files"] = checked;
        r["skipped"] = skipped;
        return finish(r, findings);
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
        const std::string runFolder = need(a, "run-dir");
        refuseSealedName(runFolder);
        const fs::path dir = pathFromUtf8(runFolder);
        // MG-1506: where everything really lies is known before anything is opened or written.
        const fs::path realRoot = realPlace(dir, "the folder");
        for (const char* name : {"attempts.jsonl", "index.csv", "artifacts"}) realPlace(dir / name, name, realRoot);
        int skipped = 0;  // artifacts and attempts with a sealed name; they are counted, never named
        const std::vector<std::string> artifacts = artifactNames(dir / "artifacts", realRoot, skipped);
        const Ledger L = readLedger(dir);
        std::set<std::string> indexed;
        for (const auto& r : readIndex(dir / "index.csv")) indexed.insert(r.path);
        mg::Json out = mg::Json::array();
        std::string append;
        for (const auto& at : L.attempts) {
            if (at.terminal) continue;
            bool started = false;
            for (const auto& l : at.lines) started = started || l.doc["status"].asString() == "started";
            if (!started && L.invalidLines.size() == 0) continue;  // planned only: never entered; a resumed run runs it
            if (hasSealedName(at.id) || hasSealedName(at.unit) || hasSealedName(at.retryOf)) {
                ++skipped;
                continue;
            }
            std::string stoppedAt = "artifact", artifact;
            for (const std::string& name : artifacts) {
                if (!name.starts_with(at.id + "-")) continue;
                if (name.ends_with(".part")) {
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
        mg::Json invalid = mg::Json::array();
        for (const auto& bad : L.invalidLines.asArray()) {
            if (hasSealedName(bad["attempt_id"].asString())) ++skipped;
            else invalid.push(bad);
        }
        r["incomplete"] = out;
        r["invalid_lines"] = invalid;
        r["skipped"] = skipped;
        r["tool_version"] = toolVersion();
        return Outcome::ok(r);
    };
    return c;
}

}  // namespace mgevidence::kit::rec
