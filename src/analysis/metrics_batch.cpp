// MG-3703: the all-metrics batch table (see include/midigenesis/analysis/metrics_batch.h). The values come from the same
// calls `midigenesis analyze --all` makes (openSongForAnalysis, registryReport and the --melody-track replacement of the
// baseline Melody metrics), so a cell can never differ from the analyze output; this unit changes no metric.
#include "midigenesis/analysis/metrics_batch.h"

#include <algorithm>
#include <map>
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
#include "midigenesis/mgl/input_kind.h"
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

Result<Composition> openSongForAnalysis(const std::string& path, std::ostream& notes, std::ostream* warnings, midi::RoleReading reading, bool keepFileSounds) {
    // MG-2238: a plan given as the song is refused by its content; every other input keeps its branch.
    if (const auto kind = mgl::classifyFile(path); kind == mgl::InputKind::MglText || kind == mgl::InputKind::MglJson)
        return Result<Composition>::fail(mgl::kInputMglPlanCode, mgl::kInputMglPlanMessage);
    if (path.size() > 7 && path.substr(path.size() - 7) == ".mgproj") return loadProject(path);
    if (songtext::isSongTextPath(path)) return songtext::loadScore(path, notes);
    if (exporter::isScorePath(path)) return exporter::loadScoreFile(path, notes);  // MG-1603
    midi::OpenOptions options;
    options.roleReading = reading;  // MG-4724
    options.keepFileSounds = keepFileSounds;
    auto opened = midi::openSongFile(path, options);
    if (!opened) return opened.error();
    midi::writeImportLines(opened->report, notes, warnings);  // MG-2234, MG-2742, MG-4163
    midi::OpenedSong song = std::move(opened).take();
    for (const std::string& remark : theory::completeOpenedSong(song.song, song.report.tracksWithoutProgram, song.report.sounds ? &*song.report.sounds : nullptr))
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

LeadLookup leadLookup(const Composition& c, const std::string& value, std::string* why) {
    LeadLookup out;
    if (const auto index = leadTrackIndex(value)) {  // `#N`: the N-th track as the song opens (MG-3703 clarification)
        out.track = melodyTrackByIndex(c, *index, why);
        out.state = out.track ? "mapped" : "invalid";
        return out;
    }
    const bool named = std::any_of(c.tracks.begin(), c.tracks.end(), [&](const Track& t) { return t.name == value; });
    out.track = melodyTrackByName(c, value, why);  // gives today's reason in every failing case
    out.state = out.track ? "mapped" : named ? "invalid" : "no_match";
    return out;
}

std::map<std::string, std::uint64_t> leadStateCounts(const std::vector<BatchRow>& rows) {
    std::map<std::string, std::uint64_t> counts{{"mapped", 0}, {"missing", 0}, {"no_match", 0}, {"invalid", 0}, {"not_looked_up", 0}};
    for (const auto& r : rows) ++counts[r.leadState.empty() ? "missing" : r.leadState];
    return counts;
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
    if (!sha) {
        row.leadState = "not_looked_up";  // MG-3044
        return failedRow(std::move(row), "error: io: " + sha.error().message);
    }
    row.sha256 = sha->first;
    std::ostringstream discarded;  // loader notes: printed by analyze, not part of the table
    auto c = openSongForAnalysis(path, discarded);
    if (!c) {
        row.leadState = "not_looked_up";  // MG-3044
        return failedRow(std::move(row), std::string(c.error().code.rfind("io.", 0) == 0 ? "error: io: " : "error: parse: ") + c.error().message);
    }
    const Composition& song = c.value();
    const Track* selected = nullptr;
    if (!leadTrack.empty()) {
        std::string why;
        const auto lookup = leadLookup(song, leadTrack, &why);  // MG-3044: the state comes before today's reason
        row.leadState = lookup.state;
        selected = lookup.track;
        if (!selected) return failedRow(std::move(row), "error: melody-track: " + lookup.state + ": " + why);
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

// ---------------------------------------------------------------- MG-2998 coverage report

namespace {
// The reason with every number (digits, with a decimal part) as '#': "0 eighth pair(s), at least 4 needed" and "3 eighth pair(s), at
// least 4 needed" are one reason.
std::string withoutNumbers(const std::string& reason) {
    const auto digit = [&](std::size_t i) { return i < reason.size() && reason[i] >= '0' && reason[i] <= '9'; };
    std::string out;
    for (std::size_t i = 0; i < reason.size();) {
        if (!digit(i)) {
            out += reason[i++];
            continue;
        }
        while (digit(i) || (reason[i] == '.' && digit(i + 1))) ++i;
        out += '#';
    }
    return out;
}
}  // namespace

std::vector<CoverageLine> metricsBatchCoverage(const std::vector<const BatchRow*>& rows) {
    const auto& registry = metricRegistry();
    std::vector<CoverageLine> out;
    out.reserve(registry.size());
    for (std::size_t i = 0; i < registry.size(); ++i) {
        CoverageLine line;
        line.metric = registry[i].id;
        line.failureCondition = registry[i].unknownWhen;
        struct Reason {
            std::string smallest;
            std::uint64_t count = 0;
        };
        std::map<std::string, Reason> reasons;
        for (const BatchRow* r : rows) {
            if (!r->ok()) {
                ++line.notScored;
            } else if (i < r->statuses.size() && r->statuses[i] == "known") {
                ++line.eligible;
            } else {
                ++line.missing;
                const std::string text = i < r->statuses.size() ? r->statuses[i] : std::string("not scored");
                Reason& reason = reasons[withoutNumbers(text)];
                if (reason.count++ == 0 || text < reason.smallest) reason.smallest = text;
            }
        }
        for (const auto& [form, reason] : reasons)
            if (reason.count > line.topReasonCount || (reason.count == line.topReasonCount && reason.smallest < line.topReason)) {
                line.topReason = reason.smallest;
                line.topReasonCount = reason.count;
            }
        out.push_back(std::move(line));
    }
    return out;
}

std::string metricsBatchCoverageText(const std::vector<CoverageLine>& lines, const std::string& scorerSha256, std::uint64_t rows,
                                     std::string_view unit, const std::string& table) {
    std::string out = std::string("# ") + kMetricsBatchCoverageSchema + "\n# scorer_sha256 " + scorerSha256 + "\n# rows " +
                      std::to_string(rows) + " " + std::string(unit) + "\n# table_sha256 " + sha256Hex(table) + "\n";
    out += "metric\teligible\tmissing\tnot_scored\tfailure_condition\ttop_reason\ttop_reason_count\n";
    for (const auto& l : lines)
        out += cell(l.metric) + "\t" + std::to_string(l.eligible) + "\t" + std::to_string(l.missing) + "\t" + std::to_string(l.notScored) +
               "\t" + cell(l.failureCondition) + "\t" + cell(l.topReason) + "\t" + std::to_string(l.topReasonCount) + "\n";
    return out;
}

Status validateCoverage(const std::vector<CoverageLine>& lines, const std::vector<const BatchRow*>& rows) {
    const auto& registry = metricRegistry();
    const auto expected = metricsBatchCoverage(rows);
    if (lines.size() != registry.size())
        return Status::fail("coverage.lines", std::to_string(lines.size()) + " lines for " + std::to_string(registry.size()) + " metrics");
    const std::uint64_t n = rows.size();
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const auto& l = lines[i];
        if (l.metric != registry[i].id) return Status::fail("coverage.order", "line " + std::to_string(i) + " is " + l.metric + ", not " + registry[i].id);
        if (l.eligible + l.missing + l.notScored != n)
            return Status::fail("coverage.sum", l.metric + ": eligible + missing + not scored is not " + std::to_string(n));
        const auto& e = expected[i];
        if (l.eligible != e.eligible || l.missing != e.missing || l.notScored != e.notScored)
            return Status::fail("coverage.recount", l.metric + ": the counts disagree with the table's rows");
        if (l.failureCondition.empty() || l.failureCondition != e.failureCondition)
            return Status::fail("coverage.condition", l.metric + ": the failure condition is blank or not the registry's");
        if (l.topReason != e.topReason || l.topReasonCount != e.topReasonCount)
            return Status::fail("coverage.reason", l.metric + ": the top reason disagrees with the rows");
    }
    return okStatus();
}

// ---------------------------------------------------------------- MG-3708 drum-part mode

namespace {

std::optional<int> pitchField(const std::string& f) {
    if (f.empty() || f.size() > 3 || f.find_first_not_of("0123456789") != std::string::npos) return std::nullopt;
    const int v = std::stoi(f);
    if (v > 127) return std::nullopt;
    return v;
}

// The registry values of `analyze --all` for an extract (the MG-3703 scoring without a lead track).
void scoreInto(const Composition& song, BatchRow& row) {
    const auto values = registryReport(song).values;
    row.values.resize(values.size());
    row.statuses.resize(values.size());
    std::map<std::string, std::size_t> index;
    auto put = [&](std::size_t i, double value, bool unknown, const std::string& explanation) {
        row.values[i] = unknown ? std::nullopt : std::optional<std::string>(Json(value).dump());
        row.statuses[i] = unknown ? explanation : std::string("known");
    };
    for (std::size_t i = 0; i < values.size(); ++i) {
        index[values[i].id] = i;
        put(i, values[i].value, values[i].unknown, values[i].explanation);
    }
    for (const auto& metric : computeMetricsLegacyV1(song))  // the baseline entries as `analyze --all` (MG-3527)
        if (auto it = index.find(metric.id); it != index.end()) put(it->second, metric.value, metric.unknown, metric.explanation);
    row.status = "ok";
}

std::size_t noteCount(const Composition& c) {
    std::size_t n = 0;
    for (const auto& t : c.tracks) n += t.notes.size();
    return n;
}

std::string optionalNumber(const std::optional<std::size_t>& v) { return v ? std::to_string(*v) : std::string(); }
std::string optionalNumber(const std::optional<int>& v) { return v ? std::to_string(*v) : std::string(); }

}  // namespace

Result<DrumMap> parseDrumMap(std::string_view text) {
    DrumMap map;
    map.sha256 = sha256Hex(std::string(text));
    std::size_t lineNo = 0, start = 0;
    while (start <= text.size()) {
        const auto end = text.find('\n', start);
        std::string line(text.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start));
        ++lineNo;
        start = end == std::string_view::npos ? text.size() + 1 : end + 1;
        auto content = contentLine(line);
        if (!content) continue;
        const auto tab = content->find('\t');
        const std::string from = content->substr(0, tab);
        const std::string to = tab == std::string::npos ? std::string("\x01") : content->substr(tab + 1);
        const auto f = pitchField(from);
        std::optional<int> target;
        bool ok = f.has_value() && to != "\x01" && to.find('\t') == std::string::npos;
        if (ok && !(to.empty() || to == "-")) {
            target = pitchField(to);
            ok = target.has_value();
        }
        if (!ok)
            return Result<DrumMap>::fail("metrics_batch.drum_map_line",
                                         "drum map line " + std::to_string(lineNo) + " must be FROM<TAB>TO with pitches 0..127 (TO empty or - drops the note): '" + *content + "'");
        if (!map.to.emplace(*f, target).second)
            return Result<DrumMap>::fail("metrics_batch.drum_map_duplicate", "drum map line " + std::to_string(lineNo) + " repeats pitch " + from);
    }
    return map;
}

bool isDrumTrack(const Track& t) {
    return t.channel == kPercussionChannel || t.role == TrackRole::Drums || t.role == TrackRole::Percussion;
}

Composition drumPart(const Composition& c) {
    Composition part = c;
    part.tracks.clear();
    for (const auto& t : c.tracks)
        if (isDrumTrack(t)) part.tracks.push_back(t);
    part.chords.clear();
    part.motifs.clear();
    return part;
}

std::size_t applyDrumMap(Composition& c, const DrumMap& map) {
    std::size_t dropped = 0;
    for (auto& t : c.tracks) {
        std::vector<Note> kept;
        kept.reserve(t.notes.size());
        for (auto n : t.notes) {
            auto it = map.to.find(n.pitch);
            if (it != map.to.end()) {
                if (!it->second) { ++dropped; continue; }
                n.pitch = *it->second;
            }
            kept.push_back(std::move(n));
        }
        t.notes = std::move(kept);
    }
    return dropped;
}

int onsetBars(const Composition& c) {
    std::optional<Tick> last;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) last = last ? std::max(*last, n.start) : n.start;
    return last ? c.timeMap.tickToBar(*last).bar + 1 : 0;
}

Composition cutBars(const Composition& c, int startBar, int bars) {
    const Tick from = c.timeMap.barToTick(startBar), to = c.timeMap.barToTick(startBar + bars);
    Composition w = c;
    TimeMap map(c.timeMap.ppq());
    std::vector<TempoChange> tempos{{0, c.timeMap.microsAt(from)}};
    for (const auto& t : c.timeMap.tempos())
        if (t.tick > from && t.tick < to) tempos.push_back({t.tick - from, t.microsPerQuarter});
    map.setTempos(tempos);
    const auto m0 = c.timeMap.meterAtBar(startBar);
    std::vector<MeterChange> meters{{0, m0.numerator, m0.denominator}};
    for (const auto& m : c.timeMap.meters())
        if (m.bar > startBar && m.bar < startBar + bars) meters.push_back({m.bar - startBar, m.numerator, m.denominator});
    map.setMeters(meters);
    w.timeMap = map;
    w.keyChanges.clear();
    for (const auto& k : c.keyChanges) {
        if (k.bar <= startBar) w.key = k.key;
        else if (k.bar < startBar + bars) w.keyChanges.push_back({k.bar - startBar, k.key});
    }
    w.sections.clear();
    for (const auto& s : c.sections) {
        const int a = std::max(s.startBar, startBar), b = std::min(s.startBar + s.bars, startBar + bars);
        if (a >= b) continue;
        Section cut = s;
        cut.startBar = a - startBar;
        cut.bars = b - a;
        w.sections.push_back(cut);
    }
    for (auto& t : w.tracks) {
        std::vector<Note> notes;
        for (const auto& n : t.notes) {
            if (n.start < from || n.start >= to) continue;
            Note k = n;
            k.start = n.start - from;
            k.duration = std::min(n.duration, to - n.start);
            notes.push_back(k);
        }
        t.notes = std::move(notes);
        std::vector<ControlEvent> controls;
        for (const auto& e : t.controls)
            if (e.tick >= from && e.tick < to) {
                ControlEvent k = e;
                k.tick = e.tick - from;
                controls.push_back(k);
            }
        t.controls = std::move(controls);
    }
    w.chords.clear();
    w.motifs.clear();
    return w;
}

PartExtracts partExtracts(const Composition& song, const PartOptions& options) {
    PartExtracts out;
    const Composition part = drumPart(song);
    if (noteCount(part) == 0) {
        out.failure = "error: drum-part: the song has no drum notes (channel 10 or a Drums/Percussion track)";
        return out;
    }
    Composition mapped = part;
    const std::size_t dropped = options.map ? applyDrumMap(mapped, *options.map) : 0;
    if (noteCount(mapped) == 0) {
        out.failure = "error: drum-part: the drum map drops every drum note";
        return out;
    }
    if (!options.windowBars) {
        out.extracts.push_back({std::nullopt, std::nullopt, mapped, noteCount(mapped), dropped});
        return out;
    }
    const int n = *options.windowBars, total = onsetBars(mapped);
    const int windows = total / n;
    out.partialWindowsSkipped = total % n ? 1 : 0;
    if (windows == 0) {
        out.failure = "error: window: the drum part has " + std::to_string(total) + " bars, fewer than one " + std::to_string(n) + "-bar window";
        return out;
    }
    for (int k = 0; k < windows; ++k) {
        PartExtract e;
        e.window = static_cast<std::size_t>(k);
        e.windowStartBar = k * n;
        e.song = cutBars(mapped, k * n, n);
        e.notes = noteCount(e.song);
        if (options.map) {
            Composition raw = cutBars(part, k * n, n);
            for (const auto& t : raw.tracks)
                for (const auto& note : t.notes)
                    if (auto it = options.map->to.find(note.pitch); it != options.map->to.end() && !it->second) ++e.droppedNotes;
        }
        out.extracts.push_back(std::move(e));
    }
    return out;
}

PartFileRows scoreBatchEntryPart(const BatchEntry& entry, const PartOptions& options) {
    PartFileRows out;
    BatchRow base;
    base.file = entry.text;
    const std::string path = pathToUtf8(entry.path);
    auto fail = [&](std::string status) {
        PartRow r;
        r.row = failedRow(std::move(base), std::move(status));
        out.rows.push_back(std::move(r));
        return out;
    };
    auto sha = sha256File(path);
    if (!sha) return fail("error: io: " + sha.error().message);
    base.sha256 = sha->first;
    std::ostringstream discarded;
    auto c = openSongForAnalysis(path, discarded);
    if (!c) return fail(std::string(c.error().code.rfind("io.", 0) == 0 ? "error: io: " : "error: parse: ") + c.error().message);
    auto extracts = partExtracts(c.value(), options);
    out.partialWindowsSkipped = extracts.partialWindowsSkipped;
    if (!extracts.failure.empty()) return fail(extracts.failure);
    for (auto& e : extracts.extracts) {
        PartRow r;
        r.row = base;
        r.window = e.window;
        r.windowStartBar = e.windowStartBar;
        r.notes = e.notes;
        r.droppedNotes = e.droppedNotes;
        scoreInto(e.song, r.row);
        out.rows.push_back(std::move(r));
    }
    return out;
}

std::vector<PartFileRows> scoreBatchPart(const std::vector<BatchEntry>& entries, const PartOptions& options, int jobs) {
    std::vector<PartFileRows> files(entries.size());
    jobs = std::clamp(jobs, 1, kMetricsBatchMaxJobs);
    std::atomic<std::size_t> next{0};
    auto work = [&] {
        for (std::size_t i = next++; i < entries.size(); i = next++) files[i] = scoreBatchEntryPart(entries[i], options);
    };
    if (jobs == 1 || entries.size() < 2) {
        work();
        return files;
    }
    std::vector<std::thread> pool;
    const std::size_t n = std::min<std::size_t>(static_cast<std::size_t>(jobs), entries.size());
    for (std::size_t t = 0; t < n; ++t) pool.emplace_back(work);
    for (auto& t : pool) t.join();
    return files;
}

std::string metricsBatchPartTable(const std::vector<PartFileRows>& files, const std::string& scorerSha256) {
    const auto& registry = metricRegistry();
    std::string out = "file\tsha256\tscorer_sha256\tlead_track\tpart\twindow\twindow_start_bar\tnotes\tdropped_notes\trow_status";
    for (const auto& m : registry) out += "\t" + cell(m.id);
    for (const auto& m : registry) out += "\tstatus:" + cell(m.id);
    out += "\n";
    for (const auto& f : files)
        for (const auto& pr : f.rows) {
            const BatchRow& r = pr.row;
            out += cell(r.file) + "\t" + r.sha256 + "\t" + scorerSha256 + "\t\tdrums\t" + optionalNumber(pr.window) + "\t" +
                   optionalNumber(pr.windowStartBar) + "\t" + (r.ok() ? std::to_string(pr.notes) : std::string()) + "\t" +
                   (r.ok() ? std::to_string(pr.droppedNotes) : std::string()) + "\t" + cell(r.status);
            for (std::size_t i = 0; i < registry.size(); ++i) out += "\t" + (i < r.values.size() && r.values[i] ? cell(*r.values[i]) : std::string());
            for (std::size_t i = 0; i < registry.size(); ++i) out += "\t" + (i < r.statuses.size() ? cell(r.statuses[i]) : std::string("not scored"));
            out += "\n";
        }
    return out;
}

}  // namespace mg::analysis
