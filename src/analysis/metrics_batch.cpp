// MG-3703: the all-metrics batch table (see include/midigenesis/analysis/metrics_batch.h). The values come from the same
// calls `midigenesis analyze --all` makes (openSongForAnalysis, registryReport and the --melody-track replacement of the
// baseline Melody metrics), so a cell can never differ from the analyze output; this unit changes no metric.
#include "midigenesis/analysis/metrics_batch.h"

#include <algorithm>
#include <atomic>
#include <ostream>
#include <set>
#include <sstream>
#include <thread>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/registry_report.h"
#include "midigenesis/composer/song_text.h"
#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/musicxml_import.h"
#include "midigenesis/midi/song_open.h"
#include "midigenesis/theory/opened_song.h"

namespace mg::analysis {

namespace {

// One line of LIST or MAP: nullopt for blank and comment lines; trailing CRs removed.
std::optional<std::string> contentLine(std::string line) {
    while (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.empty() || line[0] == '#') return std::nullopt;
    if (line.find_first_not_of(" \t") == std::string::npos) return std::nullopt;
    return line;
}

std::vector<std::string> contentLines(std::string_view text) {
    std::vector<std::string> out;
    std::size_t start = 0;
    while (start <= text.size()) {
        const auto end = text.find('\n', start);
        const auto line = text.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start);
        if (auto l = contentLine(std::string(line))) out.push_back(std::move(*l));
        if (end == std::string_view::npos) break;
        start = end + 1;
    }
    return out;
}

std::string cell(std::string s) {
    for (auto& ch : s)
        if (ch == '\t' || ch == '\r' || ch == '\n') ch = ' ';
    return s;
}

BatchRow failedRow(BatchRow row, std::string status) {
    const std::size_t n = metricRegistry().size();
    row.status = std::move(status);
    row.values.assign(n, std::nullopt);
    row.statuses.assign(n, "not scored");
    return row;
}

}  // namespace

Result<Composition> openSongForAnalysis(const std::string& path, std::ostream& notes) {
    if (path.size() > 7 && path.substr(path.size() - 7) == ".mgproj") return loadProject(path);
    if (songtext::isSongTextPath(path)) return songtext::loadScore(path, notes);
    if (exporter::isScorePath(path)) return exporter::loadScoreFile(path, notes);  // MG-1603
    auto opened = midi::openSongFile(path);
    if (!opened) return opened.error();
    for (const auto& w : opened->report.warnings)  // MG-2234
        if (midi::isOpenNote(w.code)) notes << "note: " << w.message << "\n";
    midi::OpenedSong song = std::move(opened).take();
    for (const std::string& remark : theory::completeOpenedSong(song.song, song.report.tracksWithoutProgram))
        notes << "remark: " << remark << "\n";  // MG-3549, MG-3552
    return std::move(song.song);
}

const Track* melodyTrackByName(const Composition& c, const std::string& name, std::string* why) {
    const Track* selected = nullptr;
    for (const auto& t : c.tracks) {
        if (t.name != name) continue;
        if (selected) {
            if (why) *why = "ambiguous melody track '" + name + "'";
            return nullptr;
        }
        selected = &t;
    }
    if (name.empty() || !selected || selected->notes.empty() || selected->role == TrackRole::Drums || selected->role == TrackRole::Percussion) {
        if (why) *why = "--melody-track must name one sounding pitched track";
        return nullptr;
    }
    return selected;
}

std::optional<std::size_t> leadTrackIndex(const std::string& value) {
    if (value.size() < 2 || value.size() > 7 || value[0] != '#') return std::nullopt;
    if (value.find_first_not_of("0123456789", 1) != std::string::npos) return std::nullopt;
    return static_cast<std::size_t>(std::stoul(value.substr(1)));
}

const Track* melodyTrackByIndex(const Composition& c, std::size_t index, std::string* why) {
    const Track* t = index < c.tracks.size() ? &c.tracks[index] : nullptr;
    if (!t || t->notes.empty() || t->role == TrackRole::Drums || t->role == TrackRole::Percussion) {
        if (why) *why = "lead track #" + std::to_string(index) + " must be one sounding pitched track of the " + std::to_string(c.tracks.size()) + " tracks";
        return nullptr;
    }
    return t;
}

Result<std::vector<BatchEntry>> parseBatchList(std::string_view text, const std::filesystem::path& listFolder) {
    std::vector<BatchEntry> entries;
    std::set<std::string> seen;
    for (auto& line : contentLines(text)) {
        std::string entry = line.substr(0, line.find('\t'));
        if (entry.empty()) continue;  // a line whose first field is empty names no file
        if (!seen.insert(entry).second)
            return Result<std::vector<BatchEntry>>::fail("metrics_batch.duplicate_entry", "the list names '" + entry + "' twice");
        std::filesystem::path p = pathFromUtf8(entry);
        if (p.is_relative()) p = listFolder / p;
        entries.push_back({entry, p});
    }
    if (entries.empty()) return Result<std::vector<BatchEntry>>::fail("metrics_batch.empty_list", "the list names no file");
    return entries;
}

Result<std::map<std::string, std::string>> parseLeadMap(std::string_view text, const std::vector<BatchEntry>& entries) {
    using R = Result<std::map<std::string, std::string>>;
    std::set<std::string> listed;
    for (const auto& e : entries) listed.insert(e.text);
    std::map<std::string, std::string> map;
    for (auto& line : contentLines(text)) {
        const auto tab = line.find('\t');
        const std::string entry = line.substr(0, tab);
        std::string track = tab == std::string::npos ? std::string() : line.substr(tab + 1);
        if (const auto t2 = track.find('\t'); t2 != std::string::npos) track.resize(t2);
        if (entry.empty() || track.empty()) return R::fail("metrics_batch.map_line", "each lead map line is FILE<TAB>TRACK NAME: '" + line + "'");
        if (!listed.count(entry)) return R::fail("metrics_batch.map_unknown_entry", "the lead map names '" + entry + "', which the list does not");
        if (!map.emplace(entry, track).second) return R::fail("metrics_batch.map_duplicate", "the lead map names '" + entry + "' twice");
    }
    return map;
}

BatchRow scoreBatchEntry(const BatchEntry& entry, const std::string& leadTrack) {
    BatchRow row;
    row.file = entry.text;
    row.leadTrack = leadTrack;
    const std::string path = pathToUtf8(entry.path);
    auto sha = sha256File(path);
    if (!sha) return failedRow(std::move(row), "error: io: " + sha.error().message);
    row.sha256 = sha->first;
    std::ostringstream discarded;  // loader notes: printed by analyze, not part of the table
    auto c = openSongForAnalysis(path, discarded);
    if (!c) return failedRow(std::move(row), std::string(c.error().code.rfind("io.", 0) == 0 ? "error: io: " : "error: parse: ") + c.error().message);
    const Composition& song = c.value();
    const Track* selected = nullptr;
    if (!leadTrack.empty()) {
        std::string why;
        const auto index = leadTrackIndex(leadTrack);  // `#N`: the N-th track as the song opens (MG-3703 clarification)
        selected = index ? melodyTrackByIndex(song, *index, &why) : melodyTrackByName(song, leadTrack, &why);
        if (!selected) return failedRow(std::move(row), "error: melody-track: " + why);
    }
    // As `analyze --all`: every registered metric from the one registry-wide engine (MG-667) ...
    const auto values = registryReport(song).values;
    std::map<std::string, std::size_t> index;
    row.values.resize(values.size());
    row.statuses.resize(values.size());
    auto put = [&](std::size_t i, double value, bool unknown, const std::string& explanation) {
        row.values[i] = unknown ? std::nullopt : std::optional<std::string>(Json(value).dump());
        row.statuses[i] = unknown ? explanation : std::string("known");
    };
    for (std::size_t i = 0; i < values.size(); ++i) {
        index[values[i].id] = i;
        put(i, values[i].value, values[i].unknown, values[i].explanation);
    }
    // ... with the baseline entries as mg.metrics.v1 reports them (MG-3527 option a: `analyze --all` overlays
    // computeMetricsLegacyV1, equal to the registry except the four v2-unknown fallbacks) ...
    auto metrics = computeMetricsLegacyV1(song);
    // ... and with --melody-track, the baseline Melody metrics of the isolated line (the same rule as cmdAnalyze).
    std::vector<MetricResult> chosen;
    if (selected) {
        Composition line = song;
        line.tracks = {*selected};
        line.tracks.front().role = TrackRole::Lead;
        chosen = computeMetricsLegacyV1(line);
    }
    for (auto& metric : metrics) {
        if (selected && metric.category == MetricCategory::Melody)
            if (auto replacement = findMetric(chosen, metric.id)) metric = *replacement;
        if (auto it = index.find(metric.id); it != index.end()) put(it->second, metric.value, metric.unknown, metric.explanation);
    }
    row.status = "ok";
    return row;
}

std::vector<BatchRow> scoreBatch(const std::vector<BatchEntry>& entries, const std::map<std::string, std::string>& leads, int jobs) {
    std::vector<BatchRow> rows(entries.size());
    auto leadOf = [&](const BatchEntry& e) {
        auto it = leads.find(e.text);
        return it == leads.end() ? std::string() : it->second;
    };
    jobs = std::clamp(jobs, 1, kMetricsBatchMaxJobs);
    if (jobs == 1 || entries.size() < 2) {
        for (std::size_t i = 0; i < entries.size(); ++i) rows[i] = scoreBatchEntry(entries[i], leadOf(entries[i]));
        return rows;
    }
    std::atomic<std::size_t> next{0};
    auto work = [&] {
        for (std::size_t i = next++; i < entries.size(); i = next++) rows[i] = scoreBatchEntry(entries[i], leadOf(entries[i]));
    };
    std::vector<std::thread> pool;
    const std::size_t n = std::min<std::size_t>(static_cast<std::size_t>(jobs), entries.size());
    for (std::size_t t = 0; t < n; ++t) pool.emplace_back(work);
    for (auto& t : pool) t.join();
    return rows;
}

std::string metricsBatchScorerSha256() {
    const auto& build = thisBuild();
    std::string text = std::string(kMetricsBatchSchema) + "\n" + build.sourceCommit + "\n" + build.engineVersion + "\n";
    for (const auto& m : metricRegistry())
        text += m.id + "\t" + std::to_string(m.version) + "\t" + m.family + "\t" + kindName(m.kind) + "\n";
    return sha256Hex(text);
}

std::string metricsBatchTable(const std::vector<BatchRow>& rows, const std::string& scorerSha256) {
    const auto& registry = metricRegistry();
    std::string out = "file\tsha256\tscorer_sha256\tlead_track\trow_status";
    for (const auto& m : registry) out += "\t" + cell(m.id);
    for (const auto& m : registry) out += "\tstatus:" + cell(m.id);
    out += "\n";
    for (const auto& r : rows) {
        out += cell(r.file) + "\t" + r.sha256 + "\t" + scorerSha256 + "\t" + cell(r.leadTrack) + "\t" + cell(r.status);
        for (std::size_t i = 0; i < registry.size(); ++i) out += "\t" + (i < r.values.size() && r.values[i] ? cell(*r.values[i]) : std::string());
        for (std::size_t i = 0; i < registry.size(); ++i) out += "\t" + (i < r.statuses.size() ? cell(r.statuses[i]) : std::string("not scored"));
        out += "\n";
    }
    return out;
}

}  // namespace mg::analysis
