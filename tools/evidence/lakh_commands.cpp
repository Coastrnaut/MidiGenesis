// MG-3704: `mg_evidence lakh-select` and `mg_evidence lakh-summary` (specs/3704-mg-3704-lakh-metric-scoring,
// contracts/cli.md). File I/O only; the rules are in lakh.cpp.
//
//   mg_evidence lakh-select --root LAKH --out-dir DIR [--overwrite]
//       Checks the sha256 of match_scores.json, msd/unique_tracks.txt and msd-mismatch/sid_mismatches.txt against
//       lmd_full.tar.gz.sha256, then writes DIR/corpus.tsv (stage 1), artist_keys.tsv, sample1000.tsv, rest.tsv (stage 2)
//       and selection.json (counts and input hashes only). DIR must not lie inside a Git working tree.
//   mg_evidence lakh-summary --selection selection.json --table TABLE [--rest-table TABLE2] --out summary.json [--overwrite]
//       Counts only: never a path, md5, track id, artist or per-file value.
// Exit: 0 written, 2 usage, 3 io, 5 validation, 7 an output exists without --overwrite. Offline; no process is started.
#include "cli.h"
#include "commands.h"
#include "files.h"
#include "lakh.h"

#include "midigenesis/analysis/lead_lane_rule.h"
#include "midigenesis/analysis/metrics_batch.h"

#include <algorithm>
#include <sstream>
#include <system_error>

namespace mgevidence {

namespace {

using mg::Json;
using mg::JsonArray;
using mg::JsonObject;

[[noreturn]] void fail(int exit, const std::string& code, const std::string& message) { throw EvidenceError(exit, code, message); }

std::string required(const Args& a, const char* name) {
    const auto v = a.value(name);
    if (!v || v->empty()) fail(kExitUsage, "evidence.usage.argument", std::string("--") + name + " is required");
    return *v;
}

std::string readOrFail(const fs::path& p) {
    auto b = readBytes(p);
    if (!b) fail(kExitIo, "evidence.io.read", "cannot read " + pathToUtf8(p));
    return std::move(*b);
}

void refuseExisting(const std::vector<fs::path>& outs, bool overwrite) {
    if (overwrite) return;
    for (const auto& p : outs) {
        std::error_code ec;
        if (fs::exists(p, ec)) fail(kExitRefused, "evidence.refused.exists", pathToUtf8(p) + " exists (use --overwrite)");
    }
}

void writeOrFail(const fs::path& p, const std::string& data) {
    if (!atomicWrite(p, data)) fail(kExitIo, "evidence.io.write", "cannot write " + pathToUtf8(p));
}

// FR-016: refuse an output folder inside a Git working tree (a .git entry in it or any parent).
void refuseInsideGit(const fs::path& dir) {
    std::error_code ec;
    fs::path p = fs::absolute(dir, ec).lexically_normal();
    for (;;) {
        if (fs::exists(p / ".git", ec))
            fail(kExitValidation, "evidence.validation.inside_repository",
                 pathToUtf8(dir) + " lies inside a Git working tree (" + pathToUtf8(p) + "); per-file outputs stay outside every repository");
        if (!p.has_parent_path() || p.parent_path() == p) break;
        p = p.parent_path();
    }
}

// The lead lane of one kept file under the shared rule (FR-017), on the song as `analyze` opens a MIDI file.
struct Lead {
    std::string track, median, name;  // cells; empty when there is no lead lane
    bool loadFailed = false;
};
Lead leadOf(const fs::path& file) {
    Lead l;
    std::ostringstream notes;  // loader notes are not needed here
    auto song = mg::analysis::openSongForAnalysis(pathToUtf8(file), notes);  // MG-3703: the loader of the batch scorer
    if (!song) {
        l.loadFailed = true;
        return l;
    }
    const auto choice = mg::analysis::leadLaneByRule(song.value());
    if (!choice.track) return l;
    const auto& tracks = song.value().tracks;
    const std::string& name = tracks[*choice.track].name;
    l.track = std::to_string(*choice.track);
    l.median = Json(*choice.medianPitch).dump();
    l.name = name;
    return l;
}

std::vector<std::string_view> lines(std::string_view text) {
    std::vector<std::string_view> out;
    std::size_t pos = 0;
    while (pos < text.size()) {
        std::size_t nl = text.find('\n', pos);
        if (nl == std::string_view::npos) nl = text.size();
        std::string_view l = text.substr(pos, nl - pos);
        if (!l.empty() && l.back() == '\r') l.remove_suffix(1);
        out.push_back(l);
        pos = nl + 1;
    }
    return out;
}

Outcome runSelect(const Args& a) {
    const fs::path root = pathFromUtf8(required(a, "root"));
    const fs::path outDir = pathFromUtf8(required(a, "out-dir"));
    refuseInsideGit(outDir);
    const std::vector<fs::path> outs = {outDir / "corpus.tsv",     outDir / "artist_keys.tsv", outDir / "sample1000.tsv",
                                        outDir / "rest.tsv",       outDir / "selection.json",  outDir / "lead_map.tsv",
                                        outDir / "sample1000_lead_map.tsv"};
    refuseExisting(outs, a.flag("overwrite"));

    // FR-002: input hashes before any MIDI file is read.
    const auto sums = lakh::sha256List(readOrFail(root / "lmd_full.tar.gz.sha256"));
    JsonObject inputs;
    std::map<std::string, std::string> texts;
    for (const char* rel : {"match_scores.json", "msd/unique_tracks.txt", "msd-mismatch/sid_mismatches.txt"}) {
        const auto it = sums.find(rel);
        if (it == sums.end())
            fail(kExitValidation, "evidence.validation.sha256_missing", std::string(rel) + " has no entry in lmd_full.tar.gz.sha256");
        std::string bytes = readOrFail(root / rel);
        const std::string got = sha256(bytes);
        if (got != it->second)
            fail(kExitValidation, "evidence.validation.sha256_mismatch",
                 std::string(rel) + " sha256 " + got + " differs from the recorded " + it->second);
        inputs[rel] = got;
        texts[rel] = std::move(bytes);
    }

    auto parsed = Json::parse(texts["match_scores.json"]);
    if (!parsed) fail(kExitValidation, "evidence.validation.match_scores", "match_scores.json: " + parsed.error().message);
    std::map<std::string, lakh::BestMatch> best;
    std::string error;
    if (!lakh::bestTracks(parsed.value(), best, error)) fail(kExitValidation, "evidence.validation.match_scores", error);
    texts.erase("match_scores.json");

    std::size_t mismatchUnparsed = 0;
    const auto mismatch = lakh::mismatchTracks(texts["msd-mismatch/sid_mismatches.txt"], mismatchUnparsed);

    JsonObject summary;
    summary["removed"] = Json::object();
    auto kept = lakh::selectByMatch(best, mismatch, summary);
    JsonObject& removed = summary["removed"].mutObject();
    JsonArray& steps = summary["steps"].mutArray();
    auto step = [&](const char* name, std::size_t k, std::size_t gone) {
        JsonObject s;
        s["step"] = name;
        s["kept"] = static_cast<std::int64_t>(k);
        s["removed"] = static_cast<std::int64_t>(gone);
        steps.emplace_back(std::move(s));
    };

    // Artist keys for every MSD track (artist_keys.tsv) and for the kept tracks.
    std::map<std::string, std::string> keyOfKeptTrack;
    std::set<std::string> keptTracks;
    for (const auto& [md5, k] : kept) keptTracks.insert(k.track);
    std::string artistKeys = "track\tartist_key\n";
    std::size_t trackLinesUnparsed = 0;
    std::set<std::string> limitedTracks;
    for (const auto line : lines(texts["msd/unique_tracks.txt"])) {
        if (line.empty()) continue;
        std::vector<std::string_view> f;
        std::size_t start = 0;
        for (;;) {
            const std::size_t s = line.find("<SEP>", start);
            f.push_back(line.substr(start, s == std::string_view::npos ? std::string_view::npos : s - start));
            if (s == std::string_view::npos) break;
            start = s + 5;
        }
        if (f.size() < 3) {
            ++trackLinesUnparsed;
            continue;
        }
        bool limited = false;
        const std::string key = lakh::artistKey(f[2], limited);
        const std::string track(f[0]);
        artistKeys += lakh::escapeCell(track) + "\t" + lakh::escapeCell(key) + "\n";
        if (keptTracks.count(track)) {
            keyOfKeptTrack[track] = key;
            if (limited) limitedTracks.insert(track);
        }
    }
    texts.clear();
    std::map<std::string, lakh::Kept> withArtist;
    for (const auto& [md5, k] : kept)
        if (keyOfKeptTrack.count(k.track)) withArtist.emplace(md5, k);
    step("artist", withArtist.size(), kept.size() - withArtist.size());
    removed["no_artist"] = static_cast<std::int64_t>(kept.size() - withArtist.size());

    // Validity (FR-003 step 6), ascending md5.
    for (const char* r : {"missing_file", "parse", "length_below_60s", "length_above_600s", "pitched_tracks_below_3",
                          "no_drum_track", "metre_4_4_below_90pct"})
        removed[r] = std::int64_t(0);
    const fs::path lmd = root / "lmd_full";
    const std::string corpusHeader = "# path\tmd5\ttrack\tscore\tfold\tartist_key\tlead_track\tlead_median_pitch\tlead_name\n";
    std::string corpus = corpusHeader;
    std::vector<std::string> corpusRows, mapRows;
    std::int64_t leadNone = 0, leadMapped = 0, leadLoadFailed = 0;
    std::set<std::string> corpusMd5, keys;
    std::array<std::int64_t, 5> folds{};
    std::int64_t limitedKept = 0;
    for (const auto& [md5, k] : withArtist) {
        const fs::path file = lmd / md5.substr(0, 1) / (md5 + ".mid");
        const auto bytes = readBytes(file);
        std::string reason;
        if (!bytes) reason = "missing_file";
        else reason = lakh::validityReason(lakh::fileFacts(std::vector<std::uint8_t>(bytes->begin(), bytes->end())));
        if (!reason.empty()) {
            removed[reason] = removed[reason].asInt() + 1;
            continue;
        }
        const std::string& key = keyOfKeptTrack[k.track];
        const int fold = lakh::artistFold(key);
        ++folds[static_cast<std::size_t>(fold)];
        keys.insert(key);
        if (limitedTracks.count(k.track)) ++limitedKept;
        corpusMd5.insert(md5);
        const std::string path = pathToUtf8(fs::absolute(file));
        const Lead lead = leadOf(file);
        if (lead.loadFailed) ++leadLoadFailed;
        else if (lead.track.empty()) ++leadNone;
        else ++leadMapped;
        corpusRows.push_back(path + "\t" + md5 + "\t" + k.track + "\t" + Json(k.score).dump() + "\t" + std::to_string(fold) + "\t" +
                             lakh::escapeCell(key) + "\t" + lead.track + "\t" + lead.median + "\t" + lakh::escapeCell(lead.name) + "\n");
        // MG-3703 lead by index: `#N` is Composition::tracks[N] of the same loader (openSongForAnalysis).
        mapRows.push_back(lead.track.empty() ? std::string() : path + "\t#" + lead.track + "\n");
    }
    step("validity", corpusRows.size(), withArtist.size() - corpusRows.size());
    std::string sample = corpusHeader;
    std::string leadMap = "# lead rule " + std::string(mg::analysis::kLeadLaneRuleName) + "\n", sampleLeadMap = leadMap;
    for (std::size_t i = 0; i < corpusRows.size(); ++i) {
        corpus += corpusRows[i];
        leadMap += mapRows[i];
        if (i < 1000) {
            sample += corpusRows[i];
            sampleLeadMap += mapRows[i];
        }
    }

    // Stage 2: every other lmd_full/*/*.mid, ascending md5, unfiltered.
    std::vector<std::pair<std::string, std::string>> all;  // md5, path
    std::error_code ec;
    if (!fs::is_directory(lmd, ec)) fail(kExitIo, "evidence.io.read", pathToUtf8(lmd) + " is not a folder");
    for (const auto& sub : fs::directory_iterator(lmd, ec)) {
        if (!sub.is_directory()) continue;
        for (const auto& e : fs::directory_iterator(sub.path(), ec)) {
            if (!e.is_regular_file() || e.path().extension() != ".mid") continue;
            all.push_back({pathToUtf8(e.path().stem()), pathToUtf8(fs::absolute(e.path()))});
        }
    }
    if (ec) fail(kExitIo, "evidence.io.read", "cannot list " + pathToUtf8(lmd) + ": " + ec.message());
    std::sort(all.begin(), all.end());
    std::string rest = "# path\tmd5\n";  // "# ": a comment line for the batch list reader
    std::int64_t restRows = 0;
    for (const auto& [md5, path] : all) {
        if (corpusMd5.count(md5)) continue;
        rest += path + "\t" + md5 + "\n";
        ++restRows;
    }

    JsonArray foldList;
    for (auto n : folds) foldList.emplace_back(n);
    summary["schema"] = "mg.lakh.selection.v1";
    summary["inputs"] = Json(std::move(inputs));
    summary["mismatch_tracks"] = static_cast<std::int64_t>(mismatch.size());
    summary["mismatch_lines_unparsed"] = static_cast<std::int64_t>(mismatchUnparsed);
    summary["track_list_lines_unparsed"] = static_cast<std::int64_t>(trackLinesUnparsed);
    summary["folds"] = Json(std::move(foldList));
    summary["artist_keys"] = static_cast<std::int64_t>(keys.size());
    summary["artist_fold_limited"] = limitedKept;
    summary["lmd_full_files"] = static_cast<std::int64_t>(all.size());
    summary["stage1_rows"] = static_cast<std::int64_t>(corpusRows.size());
    summary["stage2_rows"] = restRows;
    summary["sample_rows"] = static_cast<std::int64_t>(std::min<std::size_t>(corpusRows.size(), 1000));
    summary["attribution"] = lakh::kAttribution;
    JsonObject lead;
    lead["rule"] = mg::analysis::kLeadLaneRuleName;
    lead["mapped"] = leadMapped;
    lead["no_lead"] = leadNone;
    lead["load_failed"] = leadLoadFailed;
    summary["lead"] = Json(std::move(lead));
    Json doc(std::move(summary));

    fs::create_directories(outDir, ec);
    writeOrFail(outs[0], corpus);
    writeOrFail(outs[1], artistKeys);
    writeOrFail(outs[2], sample);
    writeOrFail(outs[3], rest);
    writeOrFail(outs[4], doc.dump(2) + "\n");
    writeOrFail(outs[5], leadMap);
    writeOrFail(outs[6], sampleLeadMap);
    return Outcome::ok(doc);
}

// `lakh-lead-map --list LIST --out MAP`: the stage 1 lead map for any batch list (lead-lane rule FR-017, `#N` lines
// as in lead_map.tsv). The entry is the list line's first tab field; blank and '#' lines are skipped.
Outcome runLeadMap(const Args& a) {
    const fs::path listPath = pathFromUtf8(required(a, "list"));
    const fs::path out = pathFromUtf8(required(a, "out"));
    refuseExisting({out}, a.flag("overwrite"));
    const std::string text = readOrFail(listPath);
    std::string map = "# lead rule " + std::string(mg::analysis::kLeadLaneRuleName) + "\n";
    std::int64_t entries = 0, mapped = 0, none = 0, failed = 0;
    for (const auto line : lines(text)) {
        if (line.empty() || line.front() == '#') continue;
        const std::string entry(line.substr(0, line.find('\t')));
        if (entry.empty()) continue;
        ++entries;
        fs::path p = pathFromUtf8(entry);
        if (p.is_relative()) p = listPath.parent_path() / p;
        const Lead lead = leadOf(p);
        if (lead.loadFailed) ++failed;
        else if (lead.track.empty()) ++none;
        else {
            ++mapped;
            map += entry + "\t#" + lead.track + "\n";
        }
    }
    writeOrFail(out, map);
    JsonObject r;
    r["schema"] = "mg.lakh.lead_map.v1";
    r["rule"] = mg::analysis::kLeadLaneRuleName;
    r["entries"] = entries;
    r["mapped"] = mapped;
    r["no_lead"] = none;
    r["load_failed"] = failed;
    return Outcome::ok(Json(std::move(r)));
}

Outcome runSummary(const Args& a) {
    const fs::path selPath = pathFromUtf8(required(a, "selection"));
    const fs::path out = pathFromUtf8(required(a, "out"));
    refuseExisting({out}, a.flag("overwrite"));
    auto sel = Json::parse(readOrFail(selPath));
    if (!sel || !sel.value().isObject() || sel.value()["schema"].asString() != "mg.lakh.selection.v1")
        fail(kExitValidation, "evidence.validation.selection", pathToUtf8(selPath) + " is not an mg.lakh.selection.v1 document");
    JsonObject stages;
    auto stage = [&](const char* name, const std::string& tablePath) {
        JsonObject s;
        std::string error;
        if (!lakh::stageSummary(readOrFail(pathFromUtf8(tablePath)), s, error))
            fail(kExitValidation, "evidence.validation.table", tablePath + ": " + error);
        stages[name] = Json(std::move(s));
    };
    stage("stage1", required(a, "table"));
    {
        // The stage 1 run is under the declared lead rule when its table maps lead tracks (studio metrics batch
        // --lead-lane-from lead_map.tsv); the count of mapped rows is recorded beside it.
        JsonObject& s1 = stages["stage1"].mutObject();
        const bool mapped = s1["lead_mapped_rows"].asInt() > 0;
        s1["lead_rule"] = mapped ? sel.value()["lead"]["rule"] : Json();
    }
    if (const auto r = a.value("rest-table")) stage("stage2", *r);
    JsonObject doc;
    doc["schema"] = "mg.lakh.summary.v1";
    doc["selection"] = sel.value();
    doc["stages"] = Json(std::move(stages));
    doc["attribution"] = lakh::kAttribution;
    doc["interpretation"] = "diagnostic values, not quality judgements";
    Json d(std::move(doc));
    writeOrFail(out, d.dump(2) + "\n");
    return Outcome::ok(d);
}

}  // namespace

std::vector<Command> lakhCommands() {
    Command sel;
    sel.name = "lakh-select";
    sel.summary = "MG-3704: select the Lakh stage 1 corpus by research's rules, the stage 2 list and drop counts (files stay outside repositories)";
    sel.schema = "mg.lakh.selection.v1";
    sel.usage = "--root <lakh folder> --out-dir <folder> [--overwrite]";
    sel.valueOptions = {"root", "out-dir"};
    sel.flagOptions = {"overwrite"};
    sel.run = runSelect;

    Command sum;
    sum.name = "lakh-summary";
    sum.summary = "MG-3704: counts-only summary of the Lakh selection and the studio metrics batch tables (no path, md5, track or artist)";
    sum.schema = "mg.lakh.summary.v1";
    sum.usage = "--selection <selection.json> --table <stage 1 table> [--rest-table <stage 2 table>] --out <summary.json> [--overwrite]";
    sum.valueOptions = {"selection", "table", "rest-table", "out"};
    sum.flagOptions = {"overwrite"};
    sum.run = runSummary;
    Command lm;
    lm.name = "lakh-lead-map";
    lm.summary = "MG-3704: lead map (#N lines, rule mg3706-highest-median-30pct-v1) for any studio metrics batch list";
    lm.schema = "mg.lakh.lead_map.v1";
    lm.usage = "--list <list> --out <map> [--overwrite]";
    lm.valueOptions = {"list", "out"};
    lm.flagOptions = {"overwrite"};
    lm.run = runLeadMap;
    return {sel, sum, lm};
}

}  // namespace mgevidence
