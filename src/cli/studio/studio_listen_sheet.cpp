// MG-1140 S6: sheet v2 parser (b5 section 9) and `studio listen unblind` (b5 section 10). Qt-free, offline.
// Descriptive counts only: no sign test, p-value, interval or pooling. Writes results.csv and counts.json beside the key.
#include <algorithm>
#include <filesystem>
#include <map>
#include <set>
#include <sstream>

#include "studio_listen.h"

#include "midigenesis/core/output_files.h"
#include "midigenesis/core/paths.h"
#include "midigenesis/core/project.h"

namespace mg::studio {

namespace fs = std::filesystem;

namespace listen {

namespace {

Result<std::vector<std::string>> splitCsvLine(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    bool quoted = false, wasQuoted = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        const char ch = line[i];
        if (quoted) {
            if (ch == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    cur += '"';
                    ++i;
                } else {
                    quoted = false;
                }
            } else {
                cur += ch;
            }
        } else if (ch == '"' && cur.empty() && !wasQuoted) {
            quoted = wasQuoted = true;
        } else if (ch == ',') {
            out.push_back(cur);
            cur.clear();
            wasQuoted = false;
        } else {
            cur += ch;
        }
    }
    if (quoted) return Result<std::vector<std::string>>::fail("listen.sheet", "an unterminated quote");
    out.push_back(cur);
    return out;
}

std::string trim(std::string s) {
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t')) s.pop_back();
    std::size_t i = 0;
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) ++i;
    return s.substr(i);
}

}  // namespace

std::optional<int> parseClock(const std::string& s) {
    int parts[3] = {0, 0, 0};
    int n = 0;
    std::string cur;
    for (std::size_t i = 0; i <= s.size(); ++i) {
        if (i == s.size() || s[i] == ':') {
            if (cur.size() != 2 || n >= 3) return std::nullopt;
            parts[n++] = (cur[0] - '0') * 10 + (cur[1] - '0');
            cur.clear();
        } else if (s[i] >= '0' && s[i] <= '9') {
            cur += s[i];
        } else {
            return std::nullopt;
        }
    }
    if (n < 2 || parts[0] > 23 || parts[1] > 59 || parts[2] > 59) return std::nullopt;
    return parts[0] * 3600 + parts[1] * 60 + parts[2];
}

Result<Sheet> parseSheet(const std::string& bytesIn) {
    using RS = Result<Sheet>;
    auto bad = [](const std::string& m) { return RS::fail("listen.sheet", m); };
    std::string bytes = bytesIn;
    if (bytes.rfind("\xEF\xBB\xBF", 0) == 0) bytes.erase(0, 3);
    std::vector<std::string> lines;
    {
        std::istringstream ss(bytes);
        for (std::string l; std::getline(ss, l);) {
            if (!l.empty() && l.back() == '\r') l.pop_back();
            lines.push_back(l);
        }
    }
    while (!lines.empty() && lines.back().empty()) lines.pop_back();
    if (lines.empty() || lines[0] != "# midigenesis owner listening sheet v2") return bad("not a sheet v2 (first line)");
    Sheet s;
    const std::vector<std::pair<const char*, std::string*>> heads = {
        {"packet_id", &s.packetId},         {"provenance", &s.provenance},   {"session_start_est", &s.sessionStart},
        {"pause_start_est", &s.pauseStart}, {"pause_end_est", &s.pauseEnd},  {"session_end_est", &s.sessionEnd},
        {"part_b_stopped_after", &s.partBStoppedAfter}};
    if (lines.size() < 1 + heads.size() + 1) return bad("the sheet header is incomplete");
    for (std::size_t k = 0; k < heads.size(); ++k) {
        auto cells = splitCsvLine(lines[1 + k]);
        if (!cells) return cells.error();
        if (cells.value().size() != 2 || cells.value()[0] != heads[k].first)
            return bad(std::string("header line ") + heads[k].first + " is missing or malformed");
        *heads[k].second = trim(cells.value()[1]);
    }
    if (lines[1 + heads.size()] != "part,item,file_a,file_b,choice,rating,time_est,reason") return bad("the item header differs from sheet v2");
    std::set<std::string> seen;
    bool anyFilled = false;
    for (std::size_t i = 2 + heads.size(); i < lines.size(); ++i) {
        if (lines[i].empty()) continue;
        auto cells = splitCsvLine(lines[i]);
        if (!cells) return cells.error();
        const auto& c = cells.value();
        if (c.size() != 8) return bad("line " + std::to_string(i + 1) + " has " + std::to_string(c.size()) + " cells, not 8");
        SheetRow r;
        if (c[0] != "A" && c[0] != "B") return bad("line " + std::to_string(i + 1) + ": unknown part");
        r.part = c[0][0];
        r.item = trim(c[1]);
        r.fileA = trim(c[2]);
        r.fileB = trim(c[3]);
        r.choice = trim(c[4]);
        r.rating = trim(c[5]);
        r.timeEst = trim(c[6]);
        r.reason = c[7];
        if (!seen.insert(r.item).second) return bad("duplicate item " + r.item);
        if (r.part == 'A') {
            if (!r.rating.empty()) return bad(r.item + ": a rating in part A");
            if (!r.choice.empty() && r.choice != "A" && r.choice != "B" && r.choice != "none")
                return bad(r.item + ": unknown choice '" + r.choice + "'");
        } else {
            if (!r.choice.empty()) return bad(r.item + ": a choice in part B");
            if (!r.rating.empty() && r.rating != "usable" && r.rating != "weak" && r.rating != "garbage")
                return bad(r.item + ": unknown rating '" + r.rating + "'");
        }
        if (r.reason.size() > 200 || r.reason.find('\n') != std::string::npos) return bad(r.item + ": the reason is over 200 characters");
        if (!r.choice.empty() || !r.rating.empty() || !r.timeEst.empty() || !r.reason.empty()) anyFilled = true;
        s.rows.push_back(r);
    }
    if (s.provenance.empty() && (anyFilled || !s.sessionStart.empty())) return bad("provenance is missing but cells are filled");
    if (!s.provenance.empty() && s.provenance != "owner-run" && s.provenance != "synthetic-test")
        return bad("unknown provenance '" + s.provenance + "'");
    return s;
}

}  // namespace listen

namespace {

using namespace listen;
using R = Result<Json>;

// MG-5012 test only: the result file (by its name) whose final put-in-place fails as if the system call had failed.
std::function<bool(const std::string& fileName)>& unblindWriteFault() {
    static std::function<bool(const std::string&)> f;
    return f;
}

constexpr const char* kCountsLabel = "one listener's preferences (owner), exploratory; garbage screen";

std::string csvCell(const std::string& v) {
    if (v.find_first_of(",\"\n") == std::string::npos) return v;
    std::string q = "\"";
    for (char ch : v) q += ch == '"' ? std::string("\"\"") : std::string(1, ch);
    return q + "\"";
}

Json halfCounts() {
    Json h = Json::object();
    for (const char* k : {"o_preferred", "f_preferred", "no_preference", "not_rated", "side_a_chosen"}) h[k] = 0;
    return h;
}
void bump(Json& o, const std::string& k) { o[k] = o[k].asInt() + 1; }

// MG-5012 (ruling 363): --save-as NAME is 1 to 40 letters, digits, '-' or '_', and not "results" or "counts".
bool saveAsNameOk(const std::string& n) {
    if (n.empty() || n.size() > 40 || n == "results" || n == "counts") return false;
    return std::all_of(n.begin(), n.end(), [](char c) {
        return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
    });
}


}  // namespace

R cmdUnblind(Invocation& inv) {
    const Json& p = inv.params;
    auto s = [&](const char* k) { return p[k].isString() ? p[k].asString() : std::string(); };
    const std::string packetId = s("packet_id"), keyDir = s("key_dir"), sheetPath = s("sheet"), locked = lowerAscii(s("locked_sha256"));
    const bool ofRecord = p["of_record"].asBool(false);
    if (packetId.empty() || keyDir.empty() || sheetPath.empty() || locked.empty())
        return R::fail("listen.usage", "give --packet-id, --key-dir, --sheet and --locked-sha256");
    // MG-5012: the result pair's names (checked before anything is read).
    if (p["overwrite"].asBool(false))
        return R::fail("listen.usage", "listen unblind never replaces a result, so --overwrite is refused here; nothing was read. To keep "
                                       "a second result, run with --save-as NAME (it writes results-NAME.csv and counts-NAME.json).");
    const bool saveAs = p.contains("save_as");
    const std::string saveAsName = s("save_as");
    if (saveAs && !saveAsNameOk(saveAsName))
        return R::fail("listen.usage", "--save-as takes 1 to 40 letters, digits, - or _ (not results or counts)");
    const std::string resultsName = saveAs ? "results-" + saveAsName + ".csv" : std::string("results.csv");
    const std::string countsName = saveAs ? "counts-" + saveAsName + ".json" : std::string("counts.json");
    for (const auto& a : {keyDir, sheetPath})
        if (forbiddenPath(a)) return R::fail("listen.forbidden_path", "a given path names a forbidden folder; nothing was read");
    auto sheetBytes = readBytes(sheetPath, 4u * 1024u * 1024u);
    if (!sheetBytes) return sheetBytes.error();
    if (sha256Hex(sheetBytes.value()) != locked)
        return R::fail("listen.sheet_changed", "the sheet's sha256 differs from the locked value; nothing is unblinded");
    auto keyBytes = readBytes((fs::path(keyDir) / "key.json").generic_string(), 64u * 1024u * 1024u);
    if (!keyBytes) return keyBytes.error();
    auto keyJ = Json::parse(keyBytes.value());
    if (!keyJ || keyJ.value()["schema"].asString() != "mg.listen.key/1" || keyJ.value()["status"].asString() != "built")
        return R::fail("listen.validation", "key.json is not a built mg.listen.key/1 key");
    const Json& key = keyJ.value();
    const Json& h = key["header"];
    if (h["packet_id"].asString() != packetId) return R::fail("listen.packet_id", "--packet-id differs from the key's packet id");
    std::string limitationText;
    for (const auto& [fileK, shaK] : {std::pair{"limitation_text_file", "limitation_sha256"}, std::pair{"report_table_file", "report_table_sha256"}}) {
        auto b = readBytes(h[fileK].asString(), 4u * 1024u * 1024u);
        if (!b || sha256Hex(b.value()) != h[shaK].asString())
            return R::fail("listen.limitation_changed", std::string("the ") + fileK + " changed since the build (or cannot be read)");
        if (std::string(fileK) == "limitation_text_file") limitationText = b.value();
    }
    auto sheet = parseSheet(sheetBytes.value());
    if (!sheet) return sheet.error();
    const Sheet& sh = sheet.value();
    if (sh.packetId != packetId) return R::fail("listen.packet_id", "the sheet's packet_id differs from --packet-id");
    if (ofRecord && sh.provenance != "owner-run")
        return R::fail("listen.not_owner_run", "--of-record needs an owner-run sheet");
    const bool synthetic = sh.provenance != "owner-run";

    // Key items by name.
    std::map<std::string, const Json*> aItems, bItems;
    for (const auto& t : key["part_a"].asArray()) aItems[t["trial"].asString()] = &t;
    for (const auto& b : key["part_b"].asArray()) bItems[b["item"].asString()] = &b;
    std::map<std::string, const SheetRow*> rows;
    for (const auto& r : sh.rows) {
        const auto& items = r.part == 'A' ? aItems : bItems;
        auto it = items.find(r.item);
        if (it == items.end()) return R::fail("listen.sheet", "unknown item " + r.item);
        const Json& k = *it->second;
        const bool filesOk = r.part == 'A' ? (r.fileA == k["file_a"].asString() && r.fileB == k["file_b"].asString())
                                           : (r.fileA == k["filename"].asString() && r.fileB.empty());
        if (!filesOk) return R::fail("listen.sheet", r.item + ": its file names differ from the packet");
        rows[r.item] = &r;
    }

    // Part A counts, halves, LUFS, sections.
    Json counts = Json::object();
    counts["schema"] = "mg.listen.counts/1";
    counts["label"] = kCountsLabel;
    counts["synthetic"] = synthetic;
    counts["provenance"] = sh.provenance;
    counts["packet_id"] = packetId;
    counts["sheet_sha256"] = locked;
    Json partA = halfCounts(), first = halfCounts(), second = halfCounts();
    const auto& trials = key["part_a"].asArray();
    const std::size_t n = trials.size(), firstN = (n + 1) / 2;
    std::string results = "part,item,code,arm_or_lane,build,brief_id,seed_label,choice,rating,reason\n";
    int lufsFlagged = 0, sectionKnown = 0, sectionSame = 0;
    double lufsMax = -1.0;
    Json lufsItems = Json::array(), sectionStatus = Json::object();
    for (std::size_t i = 0; i < n; ++i) {
        const Json& t = trials[i];
        const std::string item = t["trial"].asString();
        const SheetRow* r = rows.count(item) ? rows[item] : nullptr;
        const std::string choice = r ? r->choice : std::string();
        Json& half = i < firstN ? first : second;
        std::string k;
        if (choice.empty()) k = "not_rated";
        else if (choice == "none") k = "no_preference";
        else k = (choice == t["o_side"].asString()) ? "o_preferred" : "f_preferred";
        bump(partA, k);
        bump(half, k);
        if (choice == "A") {
            bump(partA, "side_a_chosen");
            bump(half, "side_a_chosen");
        }
        if (t["lufs_pair_flag"].asBool(false)) {
            ++lufsFlagged;
            lufsItems.push(item);
        }
        if (t["lufs_diff_lu"].isNumber()) lufsMax = std::max(lufsMax, t["lufs_diff_lu"].asDouble());
        if (!t["section_type_match"].isNull()) {
            ++sectionKnown;
            if (t["section_type_match"].asBool(false)) ++sectionSame;
        }
        for (const char* side : {"side_a", "side_b"}) {
            const std::string st = t[side]["record"]["section_status"].asString("unknown");
            sectionStatus[st] = sectionStatus[st].asInt() + 1;
        }
        const std::string chosenArm = choice == "A" ? t["side_a"]["arm"].asString() : choice == "B" ? t["side_b"]["arm"].asString() : std::string();
        results += "A," + item + "," + t["code"].asString() + "," + csvCell(chosenArm) + ",," + csvCell(t["brief_id"].asString()) + "," +
                   csvCell(t["seed_label"].asString()) + "," + choice + ",," + csvCell(r ? r->reason : std::string()) + "\n";
    }
    counts["part_a"] = partA;
    counts["part_a_first_half"] = first;
    counts["part_a_second_half"] = second;
    counts["half_split"] = n == 0 ? std::string("none") : "A01-A" + std::string(firstN < 10 ? "0" : "") + std::to_string(firstN) + " / rest";
    counts["lufs_pairs_flagged"] = lufsFlagged;
    counts["lufs_flagged_pair_items"] = lufsItems;
    counts["lufs_max_pair_diff_lu"] = lufsMax < 0 ? Json() : Json(lufsMax);
    counts["section_pairs_known"] = sectionKnown;
    counts["section_same_type_pairs"] = sectionSame;
    counts["section_status_counts"] = sectionStatus;

    // Part B counts, per lane, process defects.
    Json partB = Json::object(), perLane = Json::object(), defects = Json::array();
    for (const char* k : {"usable", "weak", "garbage", "not_rated"}) partB[k] = 0;
    for (const auto& b : key["part_b"].asArray()) {
        const std::string item = b["item"].asString(), lane = b["lane"].asString();
        const SheetRow* r = rows.count(item) ? rows[item] : nullptr;
        const std::string rating = r && !r->rating.empty() ? r->rating : std::string("not_rated");
        bump(partB, rating);
        if (!perLane.contains(lane)) {
            Json l = Json::object();
            for (const char* k : {"usable", "weak", "garbage", "not_rated"}) l[k] = 0;
            perLane[lane] = l;
        }
        bump(perLane[lane], rating);
        if (rating == "garbage") {
            Json d = Json::object();
            d["item"] = item;
            d["lane"] = lane;
            d["build"] = b["build"].asString("unknown");
            d["source_path"] = b["source_path"].asString();
            d["sha256"] = b["sha256"].asString();
            Json f = b["record"]["flags"];
            d["silent"] = f["silent"].asBool(false);
            d["no_notes"] = f["no_notes"].asBool(false);
            d["pad_seconds"] = b["record"]["pad_seconds"];
            defects.push(d);
        }
        results += "B," + item + "," + b["code"].asString() + "," + csvCell(lane) + "," + csvCell(b["build"].asString()) + ",,," + "," +
                   (r ? r->rating : std::string()) + "," + csvCell(r ? r->reason : std::string()) + "\n";
    }
    counts["part_b"] = partB;
    counts["part_b_per_lane"] = perLane;
    counts["part_b_stopped_after"] = sh.partBStoppedAfter.empty() ? Json() : Json(sh.partBStoppedAfter);
    counts["process_defects"] = defects;

    // Time stamps (lenient): sheet order, part A then part B.
    int present = 0, missing = 0, invalid = 0, breaks = 0;
    std::optional<int> prev = parseClock(sh.sessionStart), lastValid = prev;
    Json itemSeconds = Json::object();
    for (const auto& r : sh.rows) {
        std::optional<int> t;
        if (r.timeEst.empty()) {
            ++missing;
        } else if (!(t = parseClock(r.timeEst))) {
            ++invalid;
        } else {
            ++present;
            if (lastValid && *t < *lastValid) ++breaks;
            lastValid = t;
        }
        itemSeconds[r.item] = (t && prev) ? Json(*t - *prev) : Json();
        prev = t;
    }
    counts["time_stamps_present"] = present;
    counts["time_stamps_missing"] = missing;
    counts["time_invalid"] = invalid;
    counts["time_order_breaks"] = breaks;
    counts["item_seconds"] = itemSeconds;
    const auto ps = parseClock(sh.pauseStart), pe = parseClock(sh.pauseEnd);
    counts["pause_minutes"] = (ps && pe) ? Json(roundTo((*pe - *ps) / 60.0, 2)) : Json();
    counts["limitation"] = limitationText;

    const std::string countsText = counts.dump(1) + "\n";
    // MG-4917, MG-5012 (ruling 363): what this run read is never replaced, and a different earlier result is never replaced
    // either: `listen unblind` is the named exception to --overwrite, and --save-as NAME keeps a second result under its own
    // name. The same result again writes nothing. Both files or none (written as one set).
    const std::vector<FileToWrite> files = {{pathToUtf8(pathFromUtf8(keyDir) / resultsName), results},
                                            {pathToUtf8(pathFromUtf8(keyDir) / countsName), countsText}};
    std::vector<FileToWrite> changed;
    for (const auto& f : files) {
        std::error_code ec;
        const bool exists = fs::exists(pathFromUtf8(f.path), ec);
        const std::string name = pathToUtf8(pathFromUtf8(f.path).filename());
        if (ec)
            return R::fail("listen.io", "cannot tell whether " + name + " is in the key folder (" + ec.message() + "); nothing was written");
        if (exists && !fs::is_regular_file(pathFromUtf8(f.path), ec))
            return R::fail("listen.io", name + " in the key folder is not a file; nothing was written");
        const auto now = exists ? readBytes(f.path, 64u * 1024u * 1024u) : Result<std::string>(std::string());
        if (exists && now && now.value() == f.bytes) continue;
        inv.alsoReads.insert(inv.alsoReads.end(), {h["limitation_text_file"].asString(), h["report_table_file"].asString()});
        if (auto kept = inv.keepInputs({f.path}); !kept.ok()) return kept.error();
        if (exists)
            return R::fail("studio.output.exists", name + " in the key folder already holds a different result; nothing was written. "
                                                          "To keep this result as well, run again with --save-as NAME (it writes "
                                                          "results-NAME.csv and counts-NAME.json).");
        changed.push_back(f);
    }
    if (!changed.empty() && !inv.dryRun)  // MG-5008
        if (auto w = writeFilesTogether(changed, [](const std::string& path, bool puttingBack) {
                const auto& fails = unblindWriteFault();
                return !puttingBack && fails && fails(pathToUtf8(pathFromUtf8(path).filename())) ? platform::SaveStep::Replace
                                                                                                 : platform::SaveStep::None;
            });
            !filesInPlace(w))
            return R::fail("listen.io", withFileNames(w.error(), changed));
    Json out = Json::object();
    out["schema"] = "mg.listen.unblind/1";
    out["label"] = kCountsLabel;
    out["synthetic"] = synthetic;
    out["packet_id"] = packetId;
    out["counts_sha256"] = sha256Hex(countsText);
    out["results_sha256"] = sha256Hex(results);
    out["written"] = !changed.empty();  // MG-5012: false when the same result was already there
    out["results_file"] = resultsName;
    out["counts_file"] = countsName;
    return out;
}

void setUnblindWriteFaultForTest(std::function<bool(const std::string& fileName)> failsAt) { unblindWriteFault() = std::move(failsAt); }

}  // namespace mg::studio
