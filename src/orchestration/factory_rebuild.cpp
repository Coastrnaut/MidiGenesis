// MG-3672: rebuild a song's MIDI from its recorded chart with the product's chart builder, as a recorded event.
// See include/midigenesis/orchestration/factory_record.h (rebuildMidi) and specs/3672-mg-3672-factory-rebuild.
#include <filesystem>
#include <fstream>
#include <sstream>

#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/chart.h"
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

}  // namespace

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
    auto built = chart::compileChart(chartText, *dialect, opt);
    if (!built) return R::fail("factory.rebuild_chart", in.chart + ": " + built.error().message);
    int warnings = 0;
    for (const auto& p : built.value().doc.problems) {
        if (p.severity == chart::Severity::Error) return R::fail("factory.rebuild_chart", in.chart + ": " + p.text());
        ++warnings;
    }
    const auto& smf = built.value().smf;
    if (smf.empty()) return R::fail("factory.rebuild_chart", in.chart + ": the chart has no sounding notes");

    std::string old;
    const bool had = readFile(d / fs::path(in.midi), old);
    const std::string bytes(smf.begin(), smf.end());
    RebuildResult out;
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
