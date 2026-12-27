// MG-3672: rebuild a song's MIDI from its recorded chart with the product's chart builder, as a recorded event.
// See include/midigenesis/orchestration/factory_record.h (rebuildMidi) and specs/3672-mg-3672-factory-rebuild.
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/orchestration/factory_record.h"

namespace mg::factory {

namespace fs = std::filesystem;

namespace {

bool readFile(const fs::path& p, std::string& out) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

// The last recorded after-hash of a path, or "" when no event names it.
std::string lastAfter(const fs::path& dir, const std::string& rel) {
    std::string log, last;
    if (!readFile(dir / kEventsFile, log)) return last;
    std::istringstream in(log);
    for (std::string line; std::getline(in, line);) {
        auto e = Json::parse(line);
        if (!e) continue;
        for (const auto& f : e.value()["files"].asArray())
            if (f["path"].asString() == rel) last = f["after"].asString();
    }
    return last;
}

// MG-4253: where a filled drum row is heard: its pattern and the sections that use it, also through a copied pattern.
std::string placeOf(const chart::ChartDocument& doc, const chart::FilledRow& row) {
    std::set<std::string> patterns{row.pattern};
    for (const auto& p : doc.patterns)  // definition order: a copy comes after its original
        if (patterns.count(p.copiedFrom)) patterns.insert(p.name);
    std::string sections;
    int n = 0;
    for (const auto& s : doc.sections)
        if (std::any_of(s.uses.begin(), s.uses.end(), [&](const chart::Use& u) { return patterns.count(u.pattern) > 0; }))
            sections += (n++ ? ", \"" : "\"") + s.name + "\"";
    return "pattern " + row.pattern + (n == 0 ? ", in no section" : (n == 1 ? ", section " : ", sections ") + sections);
}

}  // namespace

bool importedSeveralReplies(const std::string& dir) {
    const fs::path song = pathFromUtf8(dir);
    std::string text;
    if (readFile(song / kRecordFile, text))
        if (auto j = Json::parse(text); j.ok() && j.value()["from_cell"]["joined_reply"].asBool(false)) return true;
    if (!readFile(song / kEventsFile, text)) return false;
    std::istringstream lines(text);
    for (std::string line; std::getline(lines, line);)
        if (auto e = Json::parse(line); e.ok() && e.value()["kind"].asString() == "result" && e.value()["data"]["joined_reply"].asBool(false)) return true;
    return false;
}

SongReplies songReplies(const std::string& dir) {
    if (importedSeveralReplies(dir)) return SongReplies::Several;
    const fs::path song = pathFromUtf8(dir);
    std::string text;
    if (readFile(song / kEventsFile, text)) {
        std::istringstream lines(text);
        for (std::string line; std::getline(lines, line);)
            if (auto e = Json::parse(line); e.ok() && e.value()["kind"].asString() == "join") return SongReplies::Several;
    }
    const std::string first = "attempt-1/post.json";
    if (!readFile(song / fs::path(first), text) || lastAfter(song, first) != sha256Hex(text)) return SongReplies::Unknown;
    const auto post = Json::parse(text);
    if (!post.ok()) return SongReplies::Unknown;
    if (post.value()["joined_reply"].asBool(false)) return SongReplies::Several;
    return chart::rulesFillDrumRows(post.value()["check"]["rules"].asString()) ? SongReplies::One : SongReplies::Unknown;
}

Result<RebuildResult> rebuildMidi(const std::string& dir, const RebuildInput& in) {
    using R = Result<RebuildResult>;
    if (in.builder != chart::kTimingRules)
        return R::fail("factory.rebuild_builder", "builder '" + in.builder + "' is not the product's chart builder " +
                                                      std::string(chart::kTimingRules) + "; a record names only a builder that ran");
    const auto dialect = chart::dialectFromName(in.dialect);
    if (!dialect) return R::fail("factory.record_schema", "dialect '" + in.dialect + "' is not funk or industrial");
    for (const auto* p : {&in.chart, &in.midi})
        if (auto why = pathProblem(*p); !why.empty()) return R::fail("factory.record_schema", why);
    if (in.chart == in.midi) return R::fail("factory.record_schema", "the chart and the MIDI are the same file");
    if (in.event.reason.empty()) return R::fail("factory.record_schema", "a rebuild needs a reason");

    const fs::path d{dir};
    const auto check = checkRecord(dir);
    if (check.state == "unreadable") return R::fail("factory.record_schema", "no readable record.json in " + dir);
    for (const auto& p : check.problems)
        if (p.code == "factory.record_chain" || p.code == "factory.record_schema" || p.code == "factory.record_secret")
            return R::fail(p.code, "the record is broken; nothing is rebuilt: " + p.detail);
    for (const auto& p : check.problems)
        if (p.code == "factory.record_mismatch" && (p.detail.rfind(in.chart + ":", 0) == 0 || p.detail.rfind(in.midi + ":", 0) == 0))
            return R::fail(p.code, "changed since its last event; record it before rebuilding: " + p.detail);

    std::string chartText;
    if (lastAfter(d, in.chart).empty() || !readFile(d / fs::path(in.chart), chartText))
        return R::fail("factory.record_mismatch", in.chart + ": the chart is not a recorded file of this song");
    std::error_code ec;
    if (lastAfter(d, in.midi).empty() && fs::exists(d / fs::path(in.midi), ec))
        return R::fail("factory.record_unrecorded", in.midi + ": the MIDI exists but no event names it");

    chart::ExpandOptions opt;
    opt.credit = in.credit.empty() ? std::string("MG Chart") : in.credit;
    const SongReplies replies = songReplies(dir);
    opt.wholeDrumRows = replies != SongReplies::One;  // MG-4253: such a row is filled only in a song from one reply
    auto built = chart::compileChart(chartText, *dialect, opt);
    if (!built) return R::fail("factory.rebuild_chart", in.chart + ": " + built.error().message);
    int warnings = 0;
    for (const auto& p : built.value().doc.problems) {
        if (p.severity == chart::Severity::Error) {
            std::string why;
            if (p.code == "chart.count.bar_steps")
                why = replies == SongReplies::Several
                          ? " (this song came from several replies, so text may be missing here and the row is not filled with rests)"
                          : " (the record does not say how many replies this song came from, so text may be missing here and the row is not filled "
                            "with rests)";
            return R::fail("factory.rebuild_chart", in.chart + ": " + p.text() + why);
        }
        ++warnings;
    }
    const auto& smf = built.value().smf;
    if (smf.empty()) return R::fail("factory.rebuild_chart", in.chart + ": the chart has no sounding notes");

    std::string old;
    const bool had = readFile(d / fs::path(in.midi), old);
    const std::string bytes(smf.begin(), smf.end());
    RebuildResult out;
    const auto& doc = built.value().doc;
    for (const auto& row : doc.filledRows)
        for (const auto& p : doc.problems)
            if (p.code == "chart.count.bar_steps" && p.span.line == row.line) {
                out.filledRows.push_back(p.code + ": line " + std::to_string(row.line) + ": " + p.message + "; " + placeOf(doc, row));
                break;
            }
    {  // MG-4188: the marks and options of the rebuilt chart that have no effect (information only)
        chart::CheckOptions co;
        co.wholeDrumRows = opt.wholeDrumRows;
        for (const auto& u : chart::checkChart(chartText, *dialect, co).unplayed) out.unplayed.push_back(u.code + ": " + u.message());
    }
    out.changed = !had || old != bytes;
    if (out.changed) {
        fs::create_directories((d / fs::path(in.midi)).parent_path(), ec);
        if (auto st = midi::writeFileAtomic((d / fs::path(in.midi)).string(), smf); !st) return st.error();
    }
    EventInput e = in.event;
    e.kind = "rebuild";
    e.files = {in.chart, in.midi};
    e.data = Json::object();
    e.data["builder"] = in.builder;
    e.data["chart_sha256"] = sha256Hex(chartText);
    e.data["dialect"] = in.dialect;
    e.data["changed"] = out.changed;
    e.data["warnings"] = warnings;
    if (!out.filledRows.empty() || !out.unplayed.empty()) {  // MG-4253: the record keeps what was filled in; MG-4188 after it
        Json rows = Json::array();
        for (const auto& row : out.filledRows) rows.push(Json(row));
        for (const auto& u : out.unplayed) rows.push(Json(u));
        e.data["remarks"] = rows;
    }
    auto ev = appendEvent(dir, e);
    if (!ev) {
        if (out.changed) {  // keep the folder as the record describes it
            if (had) midi::writeFileAtomic((d / fs::path(in.midi)).string(), std::vector<std::uint8_t>(old.begin(), old.end()));
            else fs::remove(d / fs::path(in.midi), ec);
        }
        return ev.error();
    }
    out.event = ev.value();
    out.after = sha256Hex(bytes);
    return out;
}

}  // namespace mg::factory
