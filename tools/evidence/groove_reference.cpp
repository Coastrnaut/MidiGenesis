// MG-3708: `mg_evidence groove-reference list|stats`, the Groove MIDI funk drum reference (research-datasets.md "Groove
// MIDI drum reference: plan" and "Groove addendum"). Offline. `list` selects the beat files from the dataset's info.csv;
// `stats` turns the part-mode window tables of `studio metrics batch` (Groove and the funk 200) into one canonical file of
// aggregates: no path, file name, per-file or per-window value. Descriptive only: not a profile, gate, score term or
// target. Contract: specs/3708-mg-3708-groove-drum-reference/contracts/groove-reference-command.md and
// groove-statistics-file.md.
#include "canonjson.h"
#include "cli.h"
#include "commands.h"
#include "files.h"

#include "midigenesis/analysis/drum_descriptives.h"
#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/analysis/metrics_batch.h"
#include "midigenesis/core/random.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace mgevidence {

namespace {

namespace xs = mg::xstats;

const char* kStatsSchema = "mg.groove.drum_reference";
const char* kCountsSchema = "mg.groove.counts";
const std::vector<std::string> kStyles = {"funk", "soul", "hiphop", "rock"};
const std::vector<std::string> kMetrics = {"rhythm.syncopation",         "rhythm.onset_entropy",        "rhythm.lhl_syncopation",
                                           "rhythm.pattern_similarity",  "rhythm.groove_consistency",   "rhythm.density_consistency",
                                           "rhythm.meter_coherence",     "rhythm.diversity",            "rhythm.measured_swing_ratio"};
constexpr int kResamples = 2000;
constexpr std::uint64_t kSeed = 3708;
constexpr double kLevel = 0.95;

[[noreturn]] void usage(const std::string& m) { throw EvidenceError(kExitUsage, "evidence.usage.groove_reference", m); }
[[noreturn]] void invalid(const std::string& code, const std::string& m) { throw EvidenceError(kExitValidation, "evidence.validation." + code, m); }

std::string needed(const Args& a, const std::string& name) {
    auto v = a.value(name);
    if (!v || v->empty()) usage("give --" + name);
    return *v;
}

std::string readOrFail(const std::string& path, const char* what) {
    auto b = readBytes(pathFromUtf8(path));
    if (!b) throw EvidenceError(kExitIo, "evidence.io.read", std::string("cannot read the ") + what + " " + path);
    return *b;
}

std::vector<std::string> lines(const std::string& text) {
    std::vector<std::string> out;
    std::istringstream in(text);
    std::string l;
    while (std::getline(in, l)) {
        while (!l.empty() && l.back() == '\r') l.pop_back();
        out.push_back(l);
    }
    return out;
}

std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::size_t start = 0;
    for (;;) {
        const auto at = s.find(sep, start);
        out.push_back(s.substr(start, at == std::string::npos ? std::string::npos : at - start));
        if (at == std::string::npos) return out;
        start = at + 1;
    }
}

// One CSV record (double quotes allowed around a field, "" inside quotes).
std::vector<std::string> csvFields(const std::string& line) {
    std::vector<std::string> out(1);
    bool quoted = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (quoted) {
            if (c == '"' && i + 1 < line.size() && line[i + 1] == '"') { out.back() += '"'; ++i; }
            else if (c == '"') quoted = false;
            else out.back() += c;
        } else if (c == '"') quoted = true;
        else if (c == ',') out.emplace_back();
        else out.back() += c;
    }
    return out;
}

void refuseExisting(const std::string& path) {
    std::error_code ec;
    if (fs::exists(pathFromUtf8(path), ec))
        throw EvidenceError(kExitRefused, "evidence.refused.output_exists", path + " exists and was not changed");
}

void writeOrFail(const std::string& path, const std::string& text) {
    if (!atomicWrite(pathFromUtf8(path), text)) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + path);
}

// Rounded half away from zero to 6 decimals; -0 written as 0; NaN as null.
mg::Json num(double x) {
    if (!std::isfinite(x)) return mg::Json();
    double r = std::round(x * 1e6) / 1e6;
    if (r == 0.0) r = 0.0;
    return mg::Json(r);
}
mg::Json count(std::size_t n) { return mg::Json(static_cast<std::int64_t>(n)); }

// ---------------------------------------------------------------- list

Outcome runList(const Args& a) {
    const std::string info = needed(a, "info"), out = needed(a, "out"), countsOut = needed(a, "counts");
    refuseExisting(out);
    refuseExisting(countsOut);
    const auto rows = lines(readOrFail(info, "info file"));
    if (rows.empty()) invalid("groove_info", "the info file is empty");
    const auto header = csvFields(rows[0]);
    std::map<std::string, std::size_t> col;
    for (std::size_t i = 0; i < header.size(); ++i) col[header[i]] = i;
    for (const char* need : {"drummer", "session", "style", "beat_type", "midi_filename"})
        if (!col.count(need)) invalid("groove_info", std::string("the info file has no column ") + need);
    struct Drummer { std::size_t beats = 0, fills = 0, evalExcluded = 0; };
    std::map<std::string, Drummer> drummers;
    struct Style {
        std::size_t infoBeats = 0, evalBeats = 0, beats = 0, fills = 0;  // beats and fills outside eval sessions
        std::map<std::string, std::size_t> beatsByDrummer;
    };
    std::map<std::string, Style> styles;  // research ruling 1: the step-by-step membership count per style
    for (const auto& s : kStyles) styles[s] = {};
    std::size_t evalExcluded = 0, listed = 0;
    std::string list = "# MG-3708 Groove beat list: file (relative to this list)<TAB>drummer<TAB>style (stays outside every repository)\n";
    std::error_code ec;
    const fs::path infoFolder = fs::absolute(pathFromUtf8(info), ec).parent_path();
    const fs::path listFolder = fs::absolute(pathFromUtf8(out), ec).parent_path();
    for (std::size_t r = 1; r < rows.size(); ++r) {
        if (rows[r].empty()) continue;
        const auto f = csvFields(rows[r]);
        if (f.size() != header.size()) invalid("groove_info", "info line " + std::to_string(r + 1) + " has " + std::to_string(f.size()) + " fields");
        const std::string drummer = f[col["drummer"]], session = f[col["session"]], type = f[col["beat_type"]];
        const std::string style = f[col["style"]].substr(0, f[col["style"]].find('/'));
        auto& d = drummers[drummer];
        const bool beat = type == "beat";
        auto it = styles.find(style);
        if (it != styles.end() && beat) ++it->second.infoBeats;
        if (session.find("eval_session") != std::string::npos) {
            ++d.evalExcluded;
            ++evalExcluded;
            if (it != styles.end() && beat) ++it->second.evalBeats;
            continue;
        }
        (beat ? d.beats : d.fills) += 1;
        if (it == styles.end()) continue;
        (beat ? it->second.beats : it->second.fills) += 1;
        if (!beat) continue;
        ++it->second.beatsByDrummer[drummer];
        const fs::path file = (infoFolder / pathFromUtf8(f[col["midi_filename"]])).lexically_normal();
        const fs::path rel = file.lexically_relative(listFolder);
        list += pathToUtf8(rel.empty() ? file : rel) + "\t" + drummer + "\t" + style + "\n";
        ++listed;
    }
    mg::Json counts = mg::Json::object();
    counts["schema"] = kCountsSchema;
    counts["schema_version"] = 1;
    counts["eval_excluded"] = count(evalExcluded);
    counts["listed"] = count(listed);
    mg::Json dj = mg::Json::object();
    for (const auto& [name, d] : drummers) {
        mg::Json o = mg::Json::object();
        o["beats"] = count(d.beats);
        o["fills"] = count(d.fills);
        o["eval_excluded"] = count(d.evalExcluded);
        o["fill_beat_ratio"] = d.beats ? num(static_cast<double>(d.fills) / static_cast<double>(d.beats)) : mg::Json();
        dj[name] = o;
    }
    counts["drummers"] = dj;
    mg::Json sj = mg::Json::object();
    for (const auto& [name, st] : styles) {
        mg::Json o = mg::Json::object();
        o["info_beats"] = count(st.infoBeats);
        o["eval_beats_excluded"] = count(st.evalBeats);
        o["beats"] = count(st.beats);
        o["fills"] = count(st.fills);
        mg::Json by = mg::Json::object();
        for (const auto& [drummer, n] : st.beatsByDrummer) by[drummer] = count(n);
        o["beats_by_drummer"] = by;
        sj[name] = o;
    }
    counts["styles"] = sj;
    writeOrFail(out, list);
    writeOrFail(countsOut, dumps(counts, Form::Pretty));
    mg::Json result = mg::Json::object();
    result["listed"] = count(listed);
    result["eval_excluded"] = count(evalExcluded);
    return Outcome::ok(result);
}

// ---------------------------------------------------------------- stats

struct TableRow {
    std::string file;
    bool ok = false;
    std::size_t dropped = 0;
    std::map<std::string, std::optional<double>> values;
};
struct Table {
    std::string scorer;
    std::vector<TableRow> rows;
};

Table readTable(const std::string& path, const char* what) {
    const auto ls = lines(readOrFail(path, what));
    if (ls.empty()) invalid("groove_table", std::string("the ") + what + " is empty");
    const auto header = split(ls[0], '\t');
    if (header.size() < 10 || header[4] != "part" || header[5] != "window" || header[9] != "row_status")
        invalid("groove_table", std::string("the ") + what + " is not a part-mode metrics batch table");
    std::map<std::string, std::size_t> col;
    for (std::size_t i = 10; i < header.size(); ++i) col[header[i]] = i;
    for (const auto& m : kMetrics)
        if (!col.count(m)) invalid("groove_table", std::string("the ") + what + " has no column " + m);
    Table t;
    for (std::size_t r = 1; r < ls.size(); ++r) {
        if (ls[r].empty()) continue;
        const auto c = split(ls[r], '\t');
        if (c.size() != header.size()) invalid("groove_table", std::string("the ") + what + " row " + std::to_string(r) + " has the wrong width");
        TableRow row;
        row.file = c[0];
        row.ok = c[9] == "ok";
        if (t.scorer.empty()) t.scorer = c[2];
        if (row.ok && !c[8].empty()) row.dropped = std::stoull(c[8]);
        for (const auto& m : kMetrics) {
            const std::string& v = c[col[m]];
            row.values[m] = v.empty() ? std::nullopt : std::optional<double>(std::stod(v));
        }
        t.rows.push_back(std::move(row));
    }
    return t;
}

struct Pool {
    std::vector<std::vector<double>> byFile;  // known values per file (files in first-seen order)
    std::size_t unknown = 0;
};

std::vector<double> flat(const std::vector<std::vector<double>>& clusters) {
    std::vector<double> v;
    for (const auto& c : clusters) v.insert(v.end(), c.begin(), c.end());
    return v;
}

// One-stage file-cluster bootstrap: files drawn with replacement, all windows of each drawn file kept.
mg::Json ci(const std::vector<std::vector<double>>& clusters, double p, const std::string& stream) {
    std::vector<std::vector<double>> used;
    for (const auto& c : clusters)
        if (!c.empty()) used.push_back(c);
    if (used.size() < 2) return mg::Json();
    mg::RandomStream rng = mg::RandomStream(kSeed).substream(stream);
    std::vector<double> stats;
    stats.reserve(kResamples);
    for (int r = 0; r < kResamples; ++r) {
        std::vector<double> sample;
        for (std::size_t i : xs::drawIndices(rng, used.size())) sample.insert(sample.end(), used[i].begin(), used[i].end());
        stats.push_back(xs::quantile7(sample, p));
    }
    const auto [lo, hi] = xs::limits(stats, kLevel);
    mg::Json j = mg::Json::array();
    j.push(num(lo));
    j.push(num(hi));
    return j;
}

mg::Json summary(const std::vector<double>& v, std::size_t unknown) {
    mg::Json o = mg::Json::object();
    o["n"] = count(v.size());
    o["unknown"] = count(unknown);
    o["median"] = v.empty() ? mg::Json() : num(xs::quantile7(v, 0.5));
    o["p5"] = v.empty() ? mg::Json() : num(xs::quantile7(v, 0.05));
    o["p95"] = v.empty() ? mg::Json() : num(xs::quantile7(v, 0.95));
    return o;
}

struct Listed {
    std::string drummer, style;
};

Outcome runStats(const Args& a) {
    const std::string listPath = needed(a, "groove-list"), countsPath = needed(a, "groove-counts"), groovePath = needed(a, "groove-table"),
                      funkPath = needed(a, "funk-table"), mapPath = needed(a, "drum-map"), research = needed(a, "research"),
                      zip = needed(a, "zip"), status = needed(a, "funk-status"), out = needed(a, "out");
    const std::string barsText = needed(a, "window-bars");
    if (barsText.empty() || barsText.size() > 2 || barsText.find_first_not_of("0123456789") != std::string::npos) usage("--window-bars takes 1 to 64");
    const int bars = std::stoi(barsText);
    if (bars < 1 || bars > mg::analysis::kMetricsBatchMaxWindowBars) usage("--window-bars takes 1 to 64");
    refuseExisting(out);

    // The list: entry -> drummer, style.
    std::map<std::string, Listed> listed;
    std::vector<std::string> order;
    for (const auto& l : lines(readOrFail(listPath, "Groove list"))) {
        if (l.empty() || l[0] == '#') continue;
        const auto f = split(l, '\t');
        if (f.size() < 3) invalid("groove_list", "each list line is FILE<TAB>DRUMMER<TAB>STYLE");
        listed[f[0]] = {f[1], f[2]};
        order.push_back(f[0]);
    }
    auto countsJson = parseJson(readOrFail(countsPath, "Groove counts"));
    if (!countsJson || (*countsJson)["schema"].asString() != kCountsSchema) invalid("groove_counts", "the counts file is not " + std::string(kCountsSchema));
    const std::string mapText = readOrFail(mapPath, "drum map");
    auto map = mg::analysis::parseDrumMap(mapText);
    if (!map.ok()) invalid("drum_map", map.error().message);
    const Table groove = readTable(groovePath, "Groove table"), funk = readTable(funkPath, "funk 200 table");

    // Groove pools per style, metric and file; drummer pools per style and metric.
    std::map<std::string, std::map<std::string, Pool>> pools;
    std::map<std::string, std::map<std::string, std::map<std::string, std::vector<double>>>> byDrummer;
    std::map<std::string, std::set<std::string>> styleFiles, styleDrummers;
    std::map<std::string, std::size_t> styleWindows;
    std::map<std::string, std::set<std::string>> funkDrummerFiles;  // research ruling (drummer imbalance): reference files
    std::map<std::string, std::size_t> funkDrummerWindows;          // and windows per drummer, beside every share
    std::set<std::string> failedFiles;
    std::size_t dropped = 0;
    std::map<std::string, std::map<std::string, std::size_t>> fileIndex;  // style, metric -> file -> index in byFile
    for (const auto& r : groove.rows) {
        auto it = listed.find(r.file);
        if (it == listed.end()) invalid("groove_table", "the Groove table has a row the list does not name");
        if (!r.ok) {
            failedFiles.insert(r.file);
            continue;
        }
        const auto& [drummer, style] = it->second;
        styleFiles[style].insert(r.file);
        styleDrummers[style].insert(drummer);
        ++styleWindows[style];
        if (style == "funk") {
            funkDrummerFiles[drummer].insert(r.file);
            ++funkDrummerWindows[drummer];
        }
        dropped += r.dropped;
        for (const auto& m : kMetrics) {
            Pool& p = pools[style][m];
            auto& idx = fileIndex[style + "\n" + m];
            if (!idx.count(r.file)) {
                idx[r.file] = p.byFile.size();
                p.byFile.emplace_back();
            }
            if (const auto& v = r.values.at(m)) {
                p.byFile[idx[r.file]].push_back(*v);
                byDrummer[style][m][drummer].push_back(*v);
            } else {
                ++p.unknown;
            }
        }
    }

    mg::Json stylesJson = mg::Json::object();
    std::map<std::string, std::pair<double, double>> funkRange;
    for (const auto& style : kStyles) {
        mg::Json s = mg::Json::object();
        s["role"] = style == "funk" ? "reference" : (style == "rock" ? "descriptive" : "neighbour");
        s["files"] = count(styleFiles[style].size());
        s["drummers"] = count(styleDrummers[style].size());
        s["windows"] = count(styleWindows[style]);
        const bool thin = styleFiles[style].size() < 2;
        s["thin"] = thin;
        mg::Json stats = mg::Json::object();
        for (const auto& m : kMetrics) {
            const Pool& p = pools[style][m];
            const auto all = flat(p.byFile);
            mg::Json o = summary(all, p.unknown);
            const std::string stream = style + "/" + m;
            o["median_ci"] = thin ? mg::Json() : ci(p.byFile, 0.5, stream + "/median");
            o["p5_ci"] = thin ? mg::Json() : ci(p.byFile, 0.05, stream + "/p5");
            o["p95_ci"] = thin ? mg::Json() : ci(p.byFile, 0.95, stream + "/p95");
            mg::Json dm = mg::Json::object();
            for (const auto& [drummer, v] : byDrummer[style][m]) dm[drummer] = num(xs::quantile7(v, 0.5));
            o["drummer_medians"] = dm;
            if (style == "funk" && !all.empty()) funkRange[m] = {xs::quantile7(all, 0.05), xs::quantile7(all, 0.95)};
            stats[m] = o;
        }
        s["stats"] = stats;
        stylesJson[style] = s;
    }

    // The funk 200 against the Groove funk P5-P95.
    mg::Json funkJson = mg::Json::object();
    std::set<std::string> funkFiles, funkFailed;
    std::size_t funkWindows = 0;
    for (const auto& r : funk.rows) {
        funkFiles.insert(r.file);
        if (!r.ok) funkFailed.insert(r.file);
        else ++funkWindows;
    }
    funkJson["files"] = count(funkFiles.size());
    funkJson["files_failed"] = count(funkFailed.size());
    funkJson["windows"] = count(funkWindows);
    // Research rulings (accepted MG-3708, reporting fixes): (1) the reference files and windows per drummer stand beside
    // every share, with a descriptive leave-one-drummer-out sensitivity; a share that moves by more than 0.10 when the
    // largest drummer (by reference windows) is removed is labelled "mostly one drummer". (2) A metric unknown on more
    // than 10% of reference windows is "not applicable", not a share.
    mg::Json byDrummerCounts = mg::Json::object();
    std::string largest;
    for (const auto& [drummer, files] : funkDrummerFiles) {
        mg::Json o = mg::Json::object();
        o["files"] = count(files.size());
        o["windows"] = count(funkDrummerWindows[drummer]);
        byDrummerCounts[drummer] = o;
        if (largest.empty() || funkDrummerWindows[drummer] > funkDrummerWindows[largest]) largest = drummer;
    }
    funkJson["reference_by_drummer"] = byDrummerCounts;
    funkJson["largest_drummer"] = largest.empty() ? mg::Json() : mg::Json(largest);
    // The outside share of the funk 200 against a reference range; nullopt when there is no range or no known window.
    struct Share { std::size_t n = 0, unknown = 0, below = 0, above = 0; };
    auto share = [&](const std::string& m, const std::optional<std::pair<double, double>>& range) {
        Share sh;
        for (const auto& r : funk.rows) {
            if (!r.ok) continue;
            const auto& v = r.values.at(m);
            if (!v) { ++sh.unknown; continue; }
            ++sh.n;
            if (range) {
                if (*v < range->first) ++sh.below;
                else if (*v > range->second) ++sh.above;
            }
        }
        return sh;
    };
    auto shareOf = [](std::size_t a, std::size_t n) { return num(static_cast<double>(a) / static_cast<double>(n)); };
    constexpr double kUnknownScreen = 0.10, kMoveLimit = 0.10;
    std::vector<std::string> mostlyOne;
    mg::Json fm = mg::Json::object();
    for (const auto& m : kMetrics) {
        const std::size_t refWindows = styleWindows["funk"];
        const std::size_t refUnknown = pools["funk"][m].unknown;
        const double unknownShare = refWindows ? static_cast<double>(refUnknown) / static_cast<double>(refWindows) : 1.0;
        const bool applicable = unknownShare <= kUnknownScreen;
        std::optional<std::pair<double, double>> range;
        if (auto it = funkRange.find(m); it != funkRange.end()) range = it->second;
        const Share sh = share(m, range);
        mg::Json o = mg::Json::object();
        o["n"] = count(sh.n);
        o["unknown"] = count(sh.unknown);
        o["reference_unknown_share"] = num(unknownShare);
        o["reference_by_drummer"] = byDrummerCounts;
        const bool ranged = applicable && range && sh.n > 0;
        if (!applicable) {
            o["status"] = "not applicable (unknown on " + std::to_string(static_cast<long long>(std::llround(unknownShare * 100.0))) +
                          "% of reference windows)";
        } else {
            o["status"] = ranged ? "share" : "no range";
        }
        o["below_p5"] = ranged ? shareOf(sh.below, sh.n) : mg::Json();
        o["above_p95"] = ranged ? shareOf(sh.above, sh.n) : mg::Json();
        o["outside"] = ranged ? shareOf(sh.below + sh.above, sh.n) : mg::Json();
        mg::Json loo = mg::Json::object();
        bool flagged = false;
        if (ranged) {
            const double full = static_cast<double>(sh.below + sh.above) / static_cast<double>(sh.n);
            for (const auto& [drummer, files] : funkDrummerFiles) {
                std::vector<double> rest;
                for (const auto& [other, v] : byDrummer["funk"][m])
                    if (other != drummer) rest.insert(rest.end(), v.begin(), v.end());
                mg::Json e = mg::Json::object();
                e["reference_files"] = count(styleFiles["funk"].size() - files.size());
                e["reference_windows"] = count(refWindows - funkDrummerWindows[drummer]);
                if (rest.empty()) {
                    e["outside"] = mg::Json();
                    e["move"] = mg::Json();
                } else {
                    const Share s2 = share(m, std::make_pair(xs::quantile7(rest, 0.05), xs::quantile7(rest, 0.95)));
                    const double looOut = static_cast<double>(s2.below + s2.above) / static_cast<double>(s2.n);
                    e["outside"] = num(looOut);
                    e["move"] = num(looOut - full);
                    if (drummer == largest && std::abs(looOut - full) > kMoveLimit) flagged = true;
                }
                loo[drummer] = e;
            }
        }
        o["leave_one_drummer_out"] = loo;
        o["label"] = flagged ? mg::Json("mostly one drummer") : mg::Json();
        if (flagged) mostlyOne.push_back(m);
        fm[m] = o;
    }
    funkJson["metrics"] = fm;
    funkJson["sensitivity_label"] = "descriptive leave-one-drummer-out; 'mostly one drummer' = the share moves by more than 0.10 "
                                    "when the largest drummer is removed";

    // Descriptive statistics from the listed Groove files (same map and windows).
    mg::analysis::PartOptions options;
    options.drums = true;
    options.map = map.value();
    options.windowBars = bars;
    const fs::path listFolder = fs::absolute(pathFromUtf8(listPath)).parent_path();
    struct Desc {
        std::vector<double> ghost, gap, iqr;
        std::size_t ghostUnknown = 0, gapUnknown = 0, iqrUnknown = 0, non44 = 0, files = 0;
        std::map<int, std::map<int, std::vector<double>>> offsets;  // group, position -> ms
    };
    std::map<std::string, Desc> desc;
    for (const auto& entry : order) {
        const auto& who = listed[entry];
        if (failedFiles.count(entry)) continue;
        std::ostringstream notes;
        auto song = mg::analysis::openSongForAnalysis(pathToUtf8(listFolder / pathFromUtf8(entry)), notes);
        if (!song) continue;
        const auto ex = mg::analysis::partExtracts(song.value(), options);
        if (!ex.failure.empty()) continue;
        Desc& d = desc[who.style];
        ++d.files;
        for (const auto& e : ex.extracts) {
            const auto w = mg::analysis::describeDrumWindow(e.song);
            if (w.ghostShare) d.ghost.push_back(*w.ghostShare); else ++d.ghostUnknown;
            if (w.velocityGap) d.gap.push_back(*w.velocityGap); else ++d.gapUnknown;
            if (w.hatIqr) d.iqr.push_back(*w.hatIqr); else ++d.iqrUnknown;
            d.non44 += w.non44Onsets;
            for (const auto& o : w.offsets) d.offsets[static_cast<int>(o.group)][o.position].push_back(o.offsetMs);
        }
    }
    mg::Json descJson = mg::Json::object();
    descJson["label"] = mg::analysis::kDrumDescriptivesLabel;
    mg::Json ds = mg::Json::object();
    for (const auto& style : kStyles) {
        Desc& d = desc[style];
        mg::Json s = mg::Json::object();
        s["files"] = count(d.files);
        s["ghost_share"] = summary(d.ghost, d.ghostUnknown);
        s["velocity_gap"] = summary(d.gap, d.gapUnknown);
        s["hat_velocity_iqr"] = summary(d.iqr, d.iqrUnknown);
        s["non_4_4_onsets"] = count(d.non44);
        mg::Json mt = mg::Json::object();
        for (auto g : {mg::analysis::DrumGroup::Kick, mg::analysis::DrumGroup::Snare, mg::analysis::DrumGroup::Hat}) {
            mg::Json positions = mg::Json::array();
            for (int pos = 0; pos < 16; ++pos) {
                const auto& v = d.offsets[static_cast<int>(g)][pos];
                mg::Json o = mg::Json::object();
                o["position"] = pos;
                o["n"] = count(v.size());
                double mean = std::numeric_limits<double>::quiet_NaN(), sd = mean;
                if (!v.empty()) {
                    mean = 0;
                    for (double x : v) mean += x;
                    mean /= static_cast<double>(v.size());
                }
                if (v.size() >= 2) {
                    double ss = 0;
                    for (double x : v) ss += (x - mean) * (x - mean);
                    sd = std::sqrt(ss / static_cast<double>(v.size() - 1));
                }
                o["mean"] = num(mean);
                o["sd"] = num(sd);
                positions.push(o);
            }
            mt[mg::analysis::drumGroupName(g)] = positions;
        }
        s["microtiming_ms"] = mt;
        ds[style] = s;
    }
    descJson["styles"] = ds;
    mg::Json ratio = mg::Json::object();  // FR-015: fills are separate files, so only the file ratio per drummer
    for (const auto& [drummer, d] : (*countsJson)["drummers"].asObject()) ratio[drummer] = d["fill_beat_ratio"];
    descJson["fill_beat_ratio"] = ratio;

    // Research ruling 1: the step-by-step membership count per style (info.csv beats -> eval sessions excluded -> listed
    // -> shorter than one window -> scored), with the scored beats per drummer.
    mg::Json membership = mg::Json::object();
    for (const auto& style : kStyles) {
        const mg::Json& c = (*countsJson)["styles"][style];
        std::size_t shortFiles = 0;
        for (const auto& f : failedFiles)
            if (listed[f].style == style) ++shortFiles;
        std::map<std::string, std::size_t> scoredBy;
        for (const auto& f : styleFiles[style]) ++scoredBy[listed[f].drummer];
        mg::Json o = mg::Json::object();
        o["1_info_beats"] = c["info_beats"];
        o["2_eval_session_excluded"] = c["eval_beats_excluded"];
        o["3_listed"] = c["beats"];
        o["4_failed_shorter_than_one_window"] = count(shortFiles);
        o["5_scored"] = count(styleFiles[style].size());
        mg::Json by = mg::Json::object();
        for (const auto& [drummer, n] : scoredBy) by[drummer] = count(n);
        o["scored_by_drummer"] = by;
        membership[style] = o;
    }

    // Counts, inputs, attribution.
    mg::Json counts = mg::Json::object();
    counts["drummers"] = (*countsJson)["drummers"];
    counts["styles"] = (*countsJson)["styles"];
    counts["eval_excluded"] = (*countsJson)["eval_excluded"];
    counts["files_failed"] = count(failedFiles.size());
    counts["dropped_notes"] = count(dropped);
    counts["membership"] = membership;
    mg::Json inputs = mg::Json::object();
    auto hashOf = [&](const std::string& p, const char* what) {
        auto h = fileSha256(pathFromUtf8(p));
        if (!h) throw EvidenceError(kExitIo, "evidence.io.read", std::string("cannot read the ") + what + " " + p);
        return *h;
    };
    inputs["research_sha256"] = hashOf(research, "research file");
    inputs["zip_sha256"] = hashOf(zip, "dataset zip");
    inputs["drum_map_sha256"] = map.value().sha256;
    inputs["funk_status_sha256"] = hashOf(status, "funk 200 status file");
    inputs["groove_scorer_sha256"] = groove.scorer;
    inputs["funk_scorer_sha256"] = funk.scorer;
    mg::Json method = mg::Json::object();
    method["window_bars"] = bars;
    method["quantile_rule"] = "hyndman_fan_7";
    mg::Json boot = mg::Json::object();
    boot["cluster"] = "file";
    boot["stage"] = "one (all windows of each drawn file)";
    boot["resamples"] = kResamples;
    boot["seed"] = static_cast<std::int64_t>(kSeed);
    boot["level"] = kLevel;
    boot["label"] = "rough: files resampled within only 4 drummers, so drummer-to-drummer variation is under-represented";
    method["bootstrap"] = boot;
    mg::Json attribution = mg::Json::array();
    mg::Json s1265 = mg::Json::object();
    s1265["id"] = "S1265";
    s1265["name"] = "Groove MIDI Dataset";
    s1265["licence"] = "CC BY 4.0";
    s1265["cite"] = "Gillick, Roberts, Engel, Eck and Bamman, Learning to Groove with Inverse Sequence Transformations, ICML 2019";
    attribution.push(s1265);
    mg::Json metrics = mg::Json::array();
    for (const auto& m : kMetrics) metrics.push(m);

    mg::Json doc = mg::Json::object();
    doc["schema"] = kStatsSchema;
    doc["schema_version"] = 1;
    doc["interpretation"] = "descriptive reference; not a profile, gate, score term or target";
    // Research ruling 3: the citation wording and the two limits travel with every number; ruling 5: visibility.
    doc["allowed_claim"] = "the funk 200's drum parts sit inside or outside the range of " + std::to_string(styleFiles["funk"].size()) +
                           " human funk beats by " + std::to_string(styleDrummers["funk"].size()) + " drummers on metric M";
    doc["citation_wording"] = "compared with " + std::to_string(styleFiles["funk"].size()) + " funk beats played by " +
                              std::to_string(styleDrummers["funk"].size()) +
                              " session drummers in the Groove MIDI Dataset (Gillick et al. 2019, CC BY 4.0; S1265)";
    if (!mostlyOne.empty()) {
        std::string names;
        for (const auto& m : mostlyOne) names += (names.empty() ? "" : ", ") + m;
        doc["citation_wording"] = doc["citation_wording"].asString() + "; on " + names +
                                  " the share is mostly one drummer (it moves by more than 0.10 when " + largest + " is removed)";
    }
    mg::Json limits = mg::Json::array();
    limits.push("4 drummers is a very small reference");
    limits.push("human performance versus composed (quantised) charts");
    doc["limits"] = limits;
    doc["use"] = "no pass/fail and no score built from it";
    doc["visibility"] = "not shown to Music until v4's edit passes and blind set are hashed";
    doc["attribution"] = attribution;
    doc["inputs"] = inputs;
    doc["method"] = method;
    doc["counts"] = counts;
    doc["metrics"] = metrics;
    doc["styles"] = stylesJson;
    doc["funk200"] = funkJson;
    doc["descriptive"] = descJson;
    writeOrFail(out, dumps(doc, Form::Pretty));
    mg::Json result = mg::Json::object();
    result["funk_files"] = count(styleFiles["funk"].size());
    result["funk200_windows"] = count(funkWindows);
    return Outcome::ok(result);
}

}  // namespace

std::vector<Command> grooveReferenceCommands() {
    Command list;
    list.name = "groove-reference list";
    list.summary = "Groove MIDI beat list and counts from info.csv (MG-3708; offline; the list stays outside every repository)";
    list.schema = kCountsSchema;
    list.usage = "--info INFO.csv --out LIST.tsv --counts COUNTS.json [--json]";
    list.valueOptions = {"info", "out", "counts"};
    list.run = runList;
    Command stats;
    stats.name = "groove-reference stats";
    stats.summary = "Groove funk drum reference statistics from part-mode window tables (MG-3708; aggregates only, descriptive)";
    stats.schema = kStatsSchema;
    stats.usage = "--groove-list LIST --groove-counts COUNTS --groove-table T --funk-table T --drum-map MAP --research FILE "
                  "--zip ZIP --funk-status STATUS --window-bars N --out STATS.json [--json]";
    stats.valueOptions = {"groove-list", "groove-counts", "groove-table", "funk-table", "drum-map", "research", "zip", "funk-status", "window-bars", "out"};
    stats.run = runStats;
    return {list, stats};
}

}  // namespace mgevidence
