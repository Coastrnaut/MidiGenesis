// MG-3572: `studio chart parity <manifest.tsv> --out <table.tsv> [--overwrite]`: rebuild every song of a manifest from
// its effective MG Chart source and compare it with the delivered MIDI by the canonical listing mid-canon/1
// (include/midigenesis/mgl/chart_parity.h). The verdict is result.outcome (match | mismatch) with exit 0; an unreadable
// manifest is studio.io.chart (3), a malformed one studio.parse.chart (4), a holdout path
// studio.refused.chart.holdout_path (7), an existing --out without --overwrite studio.output.exists (7).
// Offline: no provider, no network; writes only the table. Contract: specs/3572-mg-3572-chart-parity/contracts/.
// MG-3574: `studio chart manifest <industrial|funk> <delivered-dir> <replies-dir> --out <manifest.tsv>` and
// `studio chart corpus <manifest.tsv>... --out <table.tsv>` (contracts in specs/3574-mg-3574-chart-corpus/contracts/).
// MG-3593 (design v2 F1): `studio chart check <chart.txt> --dialect <industrial|funk>` returns chart::checkJson, the same
// object as the MCP tool chart.check; `studio chart check-corpus <manifest.tsv>... --out <table.tsv>` checks the raw reply
// and the effective source of every manifest row apart (specs/3593-mg-3593-chart-check/).
// MG-3594 (design v2 F5): `studio chart format <file.mgchart> <industrial|funk>` returns chart::toJson of
// chart::previewFormat, the same object as the MCP tool chart.format_preview: a diff only, exit 0 for identical and
// refused; it has no option to write (specs/3594-mg-3594-chart-format-preview/).
// MG-3596 (design v2 F3 with F2): `studio chart patch --patch FILE --project DIR` stages one PAT or SECTION block patch
// of the song's kept MG Chart source as a kept candidate (mg.chart.patch/1, the same object as the MCP tool chart.patch);
// `studio chart repair --replies FILE --project DIR` runs the two-attempt repair loop over captured replies only (no
// provider, no network) and returns mg.chart.repair/1. Neither applies: only the person applies a kept candidate
// (specs/3596-mg-3596-chart-patch/).
// MG-3642: `studio chart headroom <current.mgchart> --original O --dialect D --weights W [--lead-lane L] [--parent P] [--witness
// FILE]... [--verdict FILE]...` returns chart::headroomReport, the same object as the MCP tool chart.headroom: per weighted CHART term
// the current value, the best passing witness value and the points still needed for 90, where the missing points sit,
// twelve guards with their numbers per witness and passing_witness | no_passing_witness | no_witness (heuristic; triage
// only, F19 decides credit). Read only (specs/3642-mg-3642-title-headroom-report/).
// Registered by addChartCommands (studio_core.h, studio_commands.cpp).
#include <algorithm>
#include <filesystem>
#include <map>
#include <optional>
#include <string>

#include "studio_core.h"

#include "midigenesis/analysis/corpus.h"
#include "midigenesis/core/daw_layout.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf_canon.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/analysis/chart_analysis.h"
#include "midigenesis/analysis/chart_headroom.h"
#include "midigenesis/analysis/profile_calibration.h"
#include "midigenesis/mgl/chart_corpus.h"
#include "midigenesis/mgl/chart_format.h"
#include "midigenesis/mgl/chart_parity.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/orchestration/chart_patch.h"
#include "midigenesis/workspace/chart_refresh.h"
#include "midigenesis/workspace/cli_driver.h"

namespace mg::studio {

namespace {

constexpr const char* kParitySchema = "mg.chart.parity/1";

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

std::optional<Error> holdout(const std::string& path) {
    if (path.empty()) return std::nullopt;
    auto g = analysis::corpus::holdoutGuard(path);
    if (!g.ok()) return Error{"studio.refused.chart.holdout_path", g.error().message};
    return std::nullopt;
}

Result<Json> cmdParity(Invocation& inv) {
    using R = Result<Json>;
    const Json& args = inv.params["args"];
    if (!args.isArray() || args.size() != 1 || !args.asArray()[0].isString())
        return R::fail("studio.usage.chart", "give exactly one manifest: studio chart parity <manifest.tsv> --out <table.tsv>");
    if (!inv.params["out"].isString() || inv.params["out"].asString().empty())
        return R::fail("studio.usage.chart", "--out <table.tsv> is required: the parity table is always written to a file");
    const std::string manifest = args.asArray()[0].asString();
    const std::string out = inv.params["out"].asString();
    for (const auto& p : {manifest, out})
        if (auto e = holdout(p)) return R(*e);
    auto rows = chart::readManifest(manifest);
    if (!rows.ok()) {
        if (rows.error().code == "chart.parity.manifest_io") return R::fail("studio.io.chart", rows.error().message);
        return R::fail("studio.parse.chart", rows.error().message);
    }
    for (const auto& r : rows.value())
        for (const auto& p : {r.rawReply, r.effectiveSource, r.deliveredMidi})
            if (auto e = holdout(p)) return R(*e);
    for (const auto& r : rows.value()) inv.alsoReads.insert(inv.alsoReads.end(), {r.rawReply, r.effectiveSource, r.deliveredMidi});
    if (auto kept = inv.keepInputs({out}); !kept.ok()) return R(kept.error());  // MG-4917
    const auto run = chart::runParity(rows.value());
    auto w = inv.writeOutput(out, chart::tableText(run), "tsv");
    if (!w.ok()) return R(w.error());
    Json j = Json::object();
    j["schema"] = kParitySchema;
    j["canon"] = midi::canon::kCanonRules;
    j["outcome"] = chart::parityAllMatched(run) ? "match" : "mismatch";
    j["rows"] = Json(static_cast<std::int64_t>(run.rows.size()));
    j["matched"] = Json(static_cast<std::int64_t>(run.matched));
    j["mismatched"] = Json(static_cast<std::int64_t>(run.mismatched));
    j["failed"] = Json(static_cast<std::int64_t>(run.failed));
    j["table"] = pathToUtf8(pathFromUtf8(out).filename());
    j["written"] = w.value();
    return j;
}

Json totalsJson(const chart::CorpusTotals& t) {
    Json j = Json::object();
    j["songs"] = Json(static_cast<std::int64_t>(t.songs));
    j["matched"] = Json(static_cast<std::int64_t>(t.matched));
    j["mismatched"] = Json(static_cast<std::int64_t>(t.mismatched));
    j["failed"] = Json(static_cast<std::int64_t>(t.failed));
    j["raw_first_pass_yes"] = Json(static_cast<std::int64_t>(t.rawFirstPassYes));
    Json d = Json::object();  // where each row's build date came from (FR-005)
    d["status"] = Json(static_cast<std::int64_t>(t.dateFromStatus));
    d["delivered"] = Json(static_cast<std::int64_t>(t.dateFromDelivered));
    d["none"] = Json(static_cast<std::int64_t>(t.dateFromNone));
    j["build_date_from"] = std::move(d);
    return j;
}

bool outGiven(Invocation& inv) { return inv.params["out"].isString() && !inv.params["out"].asString().empty(); }

Result<Json> cmdManifest(Invocation& inv) {
    using R = Result<Json>;
    const Json& args = inv.params["args"];
    if (!args.isArray() || args.size() != 3)
        return R::fail("studio.usage.chart", "studio chart manifest <industrial|funk> <delivered-dir> <replies-dir> --out <manifest.tsv> [--status <status.tsv>]");
    for (const auto& a : args.asArray())
        if (!a.isString() || a.asString().empty()) return R::fail("studio.usage.chart", "the three arguments are non-empty words");
    if (!outGiven(inv)) return R::fail("studio.usage.chart", "--out <manifest.tsv> is required");
    const std::string dialect = args.asArray()[0].asString(), delivered = args.asArray()[1].asString(),
                      replies = args.asArray()[2].asString(), out = inv.params["out"].asString();
    const std::string status = inv.params["status"].isString() ? inv.params["status"].asString() : std::string();
    for (const auto& p : {delivered, replies, out, status})
        if (auto e = holdout(p)) return R(*e);
    auto scan = chart::scanCorpus(dialect, delivered, replies);
    if (!scan.ok()) {
        if (scan.error().code == "chart.corpus.dialect") return R::fail("studio.usage.chart", scan.error().message);
        return R::fail("studio.io.chart", scan.error().message);
    }
    for (const auto& r : scan.value().rows)
        for (const auto& p : {r.row.rawReply, r.row.effectiveSource, r.row.deliveredMidi})
            if (auto e = holdout(p)) return R(*e);
    // Reads the status file and the delivered files only now (FR-005, FR-010).
    if (auto st = chart::fillBuildDates(scan.value(), status); !st.ok()) return R::fail("studio.io.chart", st.error().message);
    for (const auto& r : scan.value().rows)  // MG-4917
        inv.alsoReads.insert(inv.alsoReads.end(), {r.row.rawReply, r.row.effectiveSource, r.row.deliveredMidi});
    Json dateFrom = Json::object();
    for (const char* k : {"status", "delivered", "none"}) dateFrom[k] = Json(std::int64_t{0});
    for (const auto& r : scan.value().rows)
        dateFrom[r.buildDateFrom] = Json(dateFrom[r.buildDateFrom].asInt() + 1);
    auto w = inv.writeOutput(out, chart::manifestText(scan.value()), "tsv");
    if (!w.ok()) return R(w.error());
    Json skipped = Json::array();
    for (const auto& s : scan.value().skipped) {
        Json o = Json::object();
        o["folder"] = s.folder;
        o["reason"] = s.reason;
        skipped.push(std::move(o));
    }
    Json j = Json::object();
    j["schema"] = "mg.chart.manifest/1";
    j["dialect"] = dialect;
    j["rows"] = Json(static_cast<std::int64_t>(scan.value().rows.size()));
    j["skipped"] = std::move(skipped);
    j["build_date_from"] = std::move(dateFrom);
    j["manifest"] = pathToUtf8(pathFromUtf8(out).filename());
    j["written"] = w.value();
    return j;
}

Result<Json> cmdCorpus(Invocation& inv) {
    using R = Result<Json>;
    const Json& args = inv.params["args"];
    if (!args.isArray() || args.size() < 1)
        return R::fail("studio.usage.chart", "studio chart corpus <manifest.tsv> [<manifest.tsv> ...] --out <table.tsv>");
    for (const auto& a : args.asArray())
        if (!a.isString() || a.asString().empty()) return R::fail("studio.usage.chart", "each manifest is a non-empty path");
    if (!outGiven(inv)) return R::fail("studio.usage.chart", "--out <table.tsv> is required: the corpus table is always written to a file");
    const std::string out = inv.params["out"].asString();
    if (auto e = holdout(out)) return R(*e);
    for (const auto& a : args.asArray())
        if (auto e = holdout(a.asString())) return R(*e);
    std::vector<chart::CorpusManifestRow> rows;
    for (const auto& a : args.asArray()) {
        auto part = chart::readCorpusManifest(a.asString());
        if (!part.ok()) {
            if (part.error().code == "chart.parity.manifest_io") return R::fail("studio.io.chart", part.error().message);
            return R::fail("studio.parse.chart", part.error().message);
        }
        for (auto& r : part.value()) rows.push_back(std::move(r));
    }
    for (const auto& r : rows)  // every path of every row is checked before any song is read
        for (const auto& p : {r.row.rawReply, r.row.effectiveSource, r.row.deliveredMidi})
            if (auto e = holdout(p)) return R(*e);
    for (const auto& r : rows) inv.alsoReads.insert(inv.alsoReads.end(), {r.row.rawReply, r.row.effectiveSource, r.row.deliveredMidi});
    if (auto kept = inv.keepInputs({out}); !kept.ok()) return R(kept.error());  // MG-4917
    const auto run = chart::runCorpus(rows);
    auto w = inv.writeOutput(out, chart::corpusTableText(run), "tsv");
    if (!w.ok()) return R(w.error());
    Json totals = Json::object();
    totals["industrial"] = totalsJson(run.industrial);
    totals["funk"] = totalsJson(run.funk);
    totals["all"] = totalsJson(run.all);
    Json j = Json::object();
    j["schema"] = "mg.chart.corpus/1";
    j["canon"] = midi::canon::kCanonRules;
    j["outcome"] = chart::corpusAllMatched(run) ? "match" : "mismatch";
    j["totals"] = std::move(totals);
    j["table"] = pathToUtf8(pathFromUtf8(out).filename());
    j["written"] = w.value();
    return j;
}

Result<Json> cmdCheck(Invocation& inv) {
    using R = Result<Json>;
    const Json& args = inv.params["args"];
    if (!args.isArray() || args.size() != 1 || !args.asArray()[0].isString() || args.asArray()[0].asString().empty())
        return R::fail("studio.usage.chart", "give exactly one chart file: studio chart check <chart.txt> --dialect <industrial|funk>");
    const auto dialect = chart::dialectFromName(inv.params["dialect"].asString());
    if (!dialect) return R::fail("studio.usage.chart", "--dialect is industrial or funk");
    const std::string path = args.asArray()[0].asString();
    if (auto e = holdout(path)) return R(*e);
    auto text = readText(path, 64u * 1024u * 1024u);
    if (!text.ok()) return R::fail("studio.io.chart", "cannot read the chart: " + text.error().message);
    chart::CheckOptions opt;  // the lane hook (FR-004): --lanes (the MCP lanes shape) and --layout (a DAW lane layout)
    std::optional<chart::LaneManifest> manifest;
    std::optional<exporter::LaneLayout> layout;
    for (const char* key : {"lanes", "layout"}) {
        if (!inv.params[key].isString()) continue;
        const std::string file = inv.params[key].asString();
        if (auto e = holdout(file)) return R(*e);
        auto bytes = readText(file, 1u << 20);
        if (!bytes.ok()) return R::fail("studio.io.chart", std::string("cannot read --") + key + ": " + bytes.error().message);
        auto j = Json::parse(bytes.value());
        if (!j.ok()) return R::fail("studio.parse.chart", std::string("--") + key + " is not JSON");
        if (std::string(key) == "lanes") {
            auto m = chart::laneManifestFromJson(j.value());
            if (!m.ok()) return R::fail("studio.parse.chart", m.error().code + ": " + m.error().message);
            manifest = std::move(m).take();
            opt.lanes = &*manifest;
        } else {
            auto l = exporter::layoutFromJson(j.value());
            if (!l.ok()) return R::fail("studio.parse.chart", l.error().code + ": " + l.error().message);
            layout = std::move(l).take();
            opt.layout = &*layout;
        }
    }
    return chart::checkJson(chart::checkChart(text.value(), *dialect, opt));
}

Result<Json> cmdFormat(Invocation& inv) {
    using R = Result<Json>;
    const Json& args = inv.params["args"];
    const char* usage = "studio chart format <file.mgchart> <industrial|funk>";
    if (!args.isArray() || args.size() != 2 || !args.asArray()[0].isString() || args.asArray()[0].asString().empty() ||
        !args.asArray()[1].isString())
        return R::fail("studio.usage.chart", std::string("give one chart file and its dialect: ") + usage);
    const auto dialect = chart::dialectFromName(args.asArray()[1].asString());
    if (!dialect) return R::fail("studio.usage.chart", std::string("the dialect is industrial or funk: ") + usage);
    const std::string path = args.asArray()[0].asString();
    if (auto e = holdout(path)) return R(*e);
    auto text = readText(path, 64u * 1024u * 1024u);
    if (!text.ok()) return R::fail("studio.io.chart", "cannot read the chart: " + text.error().message);
    auto preview = chart::previewFormat(text.value(), *dialect);
    if (!preview.ok()) return R(preview.error());
    return chart::toJson(preview.value());
}

Result<Json> cmdAnalyzeChart(Invocation& inv) {
    using R = Result<Json>;
    const Json& args = inv.params["args"];
    const auto dialect = chart::dialectFromName(inv.params["dialect"].asString());
    const bool rangeReport = inv.params.contains("profile");  // MG-3706 FR-024: the dialect's weights default
    if (!dialect || !args.isArray() || args.size() != 1 || (!rangeReport && inv.params["weights"].asString().empty()))
        return R::fail("studio.usage.chart", "give a chart file, --dialect industrial|funk and --weights PROFILE (or --profile range-<genre>)");
    const auto file = args.asArray().front().asString();
    if (auto e = holdout(file)) return R(*e);
    auto source = readText(file, 262144);
    if (!source.ok()) return R::fail("studio.io.chart", source.error().message);
    Json options = Json::object();
    if (!inv.params["weights"].asString().empty()) options["weights"] = inv.params["weights"];
    if (rangeReport) options["profile"] = inv.params["profile"];
    if (inv.params.contains("industrial_reference")) {  // amendment 16: the MG-3705 statistics file; hidden unless given
        if (!rangeReport) return R::fail("studio.usage.chart", "--industrial-reference goes with --profile range-<genre>");
        auto t = readText(inv.params["industrial_reference"].asString(), 256u * 1024u * 1024u);
        if (!t.ok()) return R::fail("studio.io.chart", "cannot read the statistics file: " + t.error().message);
        options["industrial_reference_text"] = t.value();
    }
    if (inv.params.contains("lead_lane") && inv.params.contains("lead_title"))
        return R::fail("studio.usage.chart", "give --lead-title or --lead-lane, not both");
    if (inv.params.contains("lead_title") && *dialect != chart::Dialect::Industrial)
        return R::fail("studio.usage.chart", "--lead-title needs --dialect industrial (the MG-3684 map covers the industrial titles)");
    if (inv.params.contains("lead_title")) {
        const auto t = inv.params["lead_title"].asString();
        if (t.size() != 3 || !std::all_of(t.begin(), t.end(), [](char c) { return c >= '0' && c <= '9'; }))
            return R::fail("studio.usage.chart", "--lead-title must be a three-digit industrial title id, e.g. 001");
    }
    if (inv.params.contains("lead_lane")) options["lead_lane"] = inv.params["lead_lane"];
    if (inv.params.contains("lead_title")) options["lead_title"] = inv.params["lead_title"];  // MG-3684
    if (inv.params.contains("loop_bars")) options["loop_bars"] = inv.params["loop_bars"];
    if (inv.params.contains("original")) {  // MG-3637: the original (O) chart for CHART v2, read like the chart
        const auto originalFile = inv.params["original"].asString();
        if (auto e = holdout(originalFile)) return R(*e);
        auto originalText = readText(originalFile, 262144);
        if (!originalText.ok()) return R::fail("studio.io.chart", originalText.error().message);
        options["original"] = originalText.value();
    }
    if (inv.params.contains("references")) {
        const auto refs = inv.params["references"].asString();
        if (auto e = holdout(refs)) return R(*e);
        auto bytes = readText(refs, 3u << 20);
        if (!bytes.ok()) return R::fail("studio.io.chart", bytes.error().message);
        auto list = Json::parse(bytes.value());
        if (!list.ok() || !list.value().isArray()) return R::fail("studio.usage.chart", "references must be a JSON array");
        options["references"] = list.value();
    }
    return chart::analyzeChartReport(source.value(), *dialect, options);  // MG-3706: reporting only
}

// MG-3683: `studio chart calibrate <list.tsv> --out-dir DIR --split-seed N [--exclude T,T] [--format FORMAT.md]`: the industrial
// v2 profile from a list of title<TAB>chart rows (analysis::calibrateIndustrialProfile). Writes DIR/industrial-v2.json,
// DIR/split.tsv and DIR/report.json; the result is the report. Offline; reads only the listed files
// (specs/3683-mg-3683-industrial-profile-calibration/contracts/calibrate-cli.md).
Result<Json> cmdCalibrate(Invocation& inv) {
    namespace fs = std::filesystem;
    using R = Result<Json>;
    const char* usage = "studio chart calibrate <list.tsv> --out-dir DIR --split-seed N [--exclude T,T,...] [--format FORMAT.md]";
    const Json& args = inv.params["args"];
    if (!args.isArray() || args.size() != 1 || !inv.params["out_dir"].isString() || inv.params["out_dir"].asString().empty() ||
        !inv.params["split_seed"].isInt())
        return R::fail("studio.usage.chart", std::string("give the list, --out-dir and --split-seed: ") + usage);
    for (const char* k : {"dialect", "base"})
        if (inv.params.contains(k) && inv.params[k].asString() != "industrial")
            return R::fail("studio.usage.chart", std::string("--") + k + " must be industrial (the only calibrated profile)");
    const auto listPath = args.asArray().front().asString();
    if (auto e = holdout(listPath)) return R(*e);
    auto list = readText(listPath, 1u << 20);
    if (!list.ok()) return R::fail("studio.io.chart", "cannot read the list: " + list.error().message);
    analysis::CalibrationInput in;
    in.seed = inv.params["split_seed"].asInt();
    in.listSha256 = sha256Hex(list.value());
    const auto base = pathFromUtf8(listPath).parent_path();
    std::size_t lineNo = 0, start = 0;
    const std::string& text = list.value();
    while (start < text.size()) {
        std::size_t end = text.find('\n', start);
        if (end == std::string::npos) end = text.size();
        std::string line = text.substr(start, end - start);
        start = end + 1;
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        const auto tab = line.find('\t');
        if (tab == std::string::npos || tab + 1 >= line.size())
            return R::fail("studio.parse.chart", "list line " + std::to_string(lineNo) + ": expected title<TAB>chart path");
        const std::string title = line.substr(0, tab);
        fs::path chartPath = pathFromUtf8(line.substr(tab + 1));
        if (chartPath.is_relative()) chartPath = base / chartPath;
        const auto chartFile = pathToUtf8(chartPath);
        if (auto e = holdout(chartFile)) return R(*e);
        auto chartText = readText(chartFile, 262144);
        if (!chartText.ok()) return R::fail("studio.io.chart", "title " + title + ": " + chartText.error().message);
        in.titles.push_back({title, chartText.value()});
        inv.alsoReads.push_back(chartFile);  // MG-4917
    }
    if (inv.params["exclude"].isString()) {
        const std::string ex = inv.params["exclude"].asString();
        std::size_t s = 0;
        while (s <= ex.size()) {
            const auto c = std::min(ex.find(',', s), ex.size());
            if (c > s) in.excluded.push_back(ex.substr(s, c - s));
            s = c + 1;
        }
    }
    if (inv.params["format"].isString()) {
        const auto formatPath = inv.params["format"].asString();
        if (auto e = holdout(formatPath)) return R(*e);
        auto format = readText(formatPath, 1u << 20);
        if (!format.ok()) return R::fail("studio.io.chart", "cannot read the FORMAT document: " + format.error().message);
        in.formatSha256 = sha256Hex(format.value());
    }
    const fs::path dir = pathFromUtf8(inv.params["out_dir"].asString());
    const std::string names[] = {"industrial-v2.json", "split.tsv", "report.json"};
    std::error_code ec;
    for (const auto& n : names)
        if (auto kept = inv.keepInputs({pathToUtf8(dir / n)}); !kept.ok()) return R(kept.error());  // MG-4917
    for (const auto& n : names)
        if (fs::exists(dir / n, ec) && !inv.params["overwrite"].asBool())
            return R::fail("studio.output.exists", pathToUtf8(dir / n) + " already exists and was not changed; pass --overwrite to replace it");
    for (const auto& n : names)  // MG-4834: no file is replaced while another one cannot be written
        if (auto place = inv.checkOutputPlace(pathToUtf8(dir / n), true); !place.ok()) return R(place.error());
    auto out = analysis::calibrateIndustrialProfile(in);
    if (!out.ok()) {
        if (out.error().code == "profile_calibration.input") return R::fail("studio.parse.chart", out.error().message);
        return R(out.error());
    }
    const std::string profileText = out.value().profile.dump(2) + "\n";
    Json report = out.value().report;
    report["profile_sha256"] = sha256Hex(profileText);
    report["split_sha256"] = sha256Hex(out.value().split);
    const std::string texts[] = {profileText, out.value().split, report.dump(2) + "\n"};
    const std::string formats[] = {"json", "tsv", "json"};
    std::vector<OutputItem> files;
    for (int i = 0; i < 3; ++i) files.push_back({pathToUtf8(dir / names[i]), texts[i], formats[i]});
    auto wrote = inv.writeOutputs(files);
    if (!wrote.ok()) return R(wrote.error());
    Json written = Json::object();
    for (std::size_t i = 0; i < 3; ++i) written[names[i]] = wrote.value()[i];
    report["written"] = written;
    return report;
}

// MG-3642: files in, the core report out. Witness ids are the file names; each verdict file is attached to the witness whose
// text SHA-256 is its hashes.final.source (a verdict matching no witness or a witness already matched is refused).
Result<Json> cmdHeadroom(Invocation& inv) {
    using R = Result<Json>;
    const char* usage = "studio chart headroom <current.mgchart> --original O.mgchart --dialect industrial|funk --weights PROFILE "
                        "[--lead-lane CODE] [--parent FILE] [--witness FILE]... [--verdict FILE]...";
    const Json& args = inv.params["args"];
    if (!args.isArray() || args.size() != 1 || !chart::dialectFromName(inv.params["dialect"].asString()) ||
        inv.params["weights"].asString().empty() || !inv.params["original"].isString())
        return R::fail("studio.usage.chart", std::string("give the current chart, --original, --dialect and --weights: ") + usage);
    const auto read = [&](const std::string& file, std::size_t cap) -> Result<std::string> {
        if (auto e = holdout(file)) return *e;
        auto text = readText(file, cap);
        if (!text.ok()) return Error{"studio.io.chart", text.error().message};
        return text.value();
    };
    const auto list = [&](const char* key) {
        std::vector<std::string> out;
        const Json& v = inv.params[key];
        if (v.isString()) out.push_back(v.asString());
        if (v.isArray()) for (const auto& x : v.asArray()) out.push_back(x.asString());
        return out;
    };
    Json input = Json::object();
    input["dialect"] = inv.params["dialect"];
    input["weights"] = inv.params["weights"];
    if (inv.params.contains("lead_lane")) input["lead_lane"] = inv.params["lead_lane"];
    auto current = read(args.asArray().front().asString(), 262144);
    if (!current.ok()) return R(current.error());
    input["current"] = current.value();
    auto original = read(inv.params["original"].asString(), 262144);
    if (!original.ok()) return R(original.error());
    input["original"] = original.value();
    if (inv.params.contains("parent")) {
        auto parent = read(inv.params["parent"].asString(), 262144);
        if (!parent.ok()) return R(parent.error());
        input["parent"] = parent.value();
    }
    Json witnesses = Json::array();
    std::map<std::string, std::size_t> bySha;
    for (const auto& file : list("witness")) {
        auto text = read(file, 262144);
        if (!text.ok()) return R(text.error());
        const auto id = std::filesystem::path(file).filename().string();
        for (const auto& w : witnesses.asArray())
            if (w["id"].asString() == id) return R::fail("studio.usage.chart", "two witnesses have the file name " + id);
        bySha.emplace(sha256Hex(text.value()), witnesses.size());
        witnesses.push(JsonObject{{"id", id}, {"source", text.value()}});
    }
    if (witnesses.size() > 32) return R::fail("studio.usage.chart", "at most 32 witnesses");
    for (const auto& file : list("verdict")) {
        auto text = read(file, 3u << 20);
        if (!text.ok()) return R(text.error());
        auto verdict = Json::parse(text.value());
        if (!verdict.ok() || !verdict.value().isObject())
            return R::fail("studio.usage.chart", "verdict " + file + " is not a JSON object (mg.accept.verdict/1)");
        const auto it = bySha.find(verdict.value()["hashes"]["final"]["source"].asString());
        if (it == bySha.end()) return R::fail("studio.usage.chart", "verdict " + file + " matches no witness (hashes.final.source)");
        Json& w = witnesses.mutArray()[it->second];
        if (w.contains("verdict")) return R::fail("studio.usage.chart", "two verdicts match witness " + w["id"].asString());
        w["verdict"] = verdict.value();
    }
    input["witnesses"] = std::move(witnesses);
    return chart::headroomReport(input);
}

// MG-3595 (design v2 F8 minimum): the addressed version's kept chart text, unchanged or with an exact event delta, or a
// refusal naming the first mismatch. Every verdict exits 0; nothing is written.
Result<Json> cmdFromScore(Invocation& inv) {
    using R = Result<Json>;
    const Json& rev = inv.params["revision"];
    if (rev.isString() && inv.params["branch"].isString()) return R::fail("studio.usage.snapshot", "give either --branch or --revision, not both");
    auto snap = rev.isString() ? inv.service.snapshotAt(rev.asString()) : inv.service.snapshot(inv.branch());
    if (!snap.ok() && snap.error().code.rfind("ws.id.", 0) == 0)  // a malformed id is a usage error, not I/O
        return R::fail("studio.usage.revision", "--revision is not a revision id: " + snap.error().message);
    if (!snap.ok()) return R(snap.error());
    auto r = ws::chartproj::refreshFromScore(snap->envelope.score, snap->revision.id.str());
    if (!r.ok()) return R(r.error());
    return ws::chartproj::refreshJson(r.value());
}

std::optional<Error> branchOption(Invocation& inv, std::string& branch) {
    if (!inv.params.contains("branch")) return std::nullopt;
    if (!inv.params["branch"].isString() || inv.params["branch"].asString().empty()) return Error{"studio.usage.chart", "--branch needs a branch name"};
    branch = inv.params["branch"].asString();
    return std::nullopt;
}

Result<Json> readJsonFile(Invocation& inv, const char* key, const char* what) {
    using R = Result<Json>;
    if (!inv.params[key].isString() || inv.params[key].asString().empty())
        return R::fail("studio.usage.chart", std::string("--") + key + " <file> is required: " + what);
    const std::string path = inv.params[key].asString();
    if (auto e = holdout(path)) return R(*e);
    auto bytes = readText(path, 1u << 20);
    if (!bytes.ok()) return R::fail("studio.io.chart", std::string("cannot read --") + key + ": " + bytes.error().message);
    auto j = Json::parse(bytes.value());
    if (!j.ok()) return R::fail("studio.parse.chart", std::string("--") + key + " is not JSON");
    return j.value();
}

Result<Json> cmdPatch(Invocation& inv) {
    using R = Result<Json>;
    if (inv.params["args"].isArray() && inv.params["args"].size() != 0)
        return R::fail("studio.usage.chart", "studio chart patch takes no words: studio chart patch --patch FILE --project DIR [--branch B]");
    auto j = readJsonFile(inv, "patch", "the patch request");
    if (!j.ok()) return R(j.error());
    auto patch = orch::chartpatch::patchFromJson(j.value());
    if (!patch.ok()) return R::fail("studio.parse.chart", patch.error().code + ": " + patch.error().message);
    auto p = std::move(patch).take();
    if (auto e = branchOption(inv, p.branch)) return R(*e);
    auto flow = orch::CandidateFlow::open(inv.service, p.branch);
    if (!flow.ok()) return R::fail("studio.io.chart", "cannot open the kept candidates: " + flow.error().code + ": " + flow.error().message);
    auto f = std::move(flow).take();
    return orch::chartpatch::toJson(orch::chartpatch::stagePatch(inv.service, f, p, orch::CandidateSource::Tool));
}

Result<Json> cmdRepair(Invocation& inv) {
    using R = Result<Json>;
    namespace cpch = orch::chartpatch;
    const char* usage = "studio chart repair --replies FILE [--revise TEXT --block REF ...] [--max-request-bytes N] [--max-reply-bytes N] "
                        "--project DIR [--branch B], or studio chart repair --close-uncertain RUN --project DIR [--branch B]";
    if (inv.params["args"].isArray() && inv.params["args"].size() != 0) return R::fail("studio.usage.chart", std::string("studio chart repair takes no words: ") + usage);
    cpch::RepairOptions o;
    if (auto e = branchOption(inv, o.branch)) return R(*e);
    // MG-3597 FR-003: the person closes an open send; nothing is sent. The command line acts as the person (Actor::cli, the
    // studio convention of RP-179 C07-R3 and MG-1226), so the close is recorded with its driver.
    if (inv.params.contains("close_uncertain")) {
        for (const char* k : {"replies", "revise", "block", "max_request_bytes", "max_reply_bytes"})
            if (inv.params.contains(k)) return R::fail("studio.usage.chart", "--close-uncertain goes alone: it records the close and sends nothing");
        auto closed = cpch::closeOpenSend(inv.service, o.branch, inv.params["close_uncertain"].asString(), ws::Actor::cli(inv.allowLockOverride, ws::detectedCliDriver()));
        if (!closed.ok()) return R::fail("studio.refused.chart", closed.error().code + ": " + closed.error().message);
        return closed.value();
    }
    auto j = readJsonFile(inv, "replies", "the captured replies");
    if (!j.ok()) return R(j.error());
    const Json& list = j.value()["replies"];
    if (!list.isArray()) return R::fail("studio.parse.chart", "--replies holds {\"replies\": [{\"status\": ok|uncertain|failed|cancelled, \"text\": ...}]}");
    std::vector<cpch::Dispatch> replies;
    for (const auto& x : list.asArray()) {
        const std::string st = x["status"].asString();
        cpch::Dispatch d;
        if (st == "ok") d.status = cpch::DispatchStatus::Ok;
        else if (st == "uncertain") d.status = cpch::DispatchStatus::Uncertain;
        else if (st == "failed") d.status = cpch::DispatchStatus::Failed;
        else if (st == "cancelled") d.status = cpch::DispatchStatus::Cancelled;
        else return R::fail("studio.parse.chart", "a captured reply's status is ok, uncertain, failed or cancelled");
        if (d.status == cpch::DispatchStatus::Ok && !x["text"].isString()) return R::fail("studio.parse.chart", "an ok reply needs its text");
        d.reply = x["text"].asString();
        replies.push_back(std::move(d));
    }
    // MG-3597 FR-004: one byte budget per run.
    if (inv.params.contains("max_request_bytes")) o.maxRequestBytes = static_cast<std::size_t>(inv.params["max_request_bytes"].asInt());
    if (inv.params.contains("max_reply_bytes")) o.maxReplyBytes = static_cast<std::size_t>(inv.params["max_reply_bytes"].asInt());
    // MG-3597 FR-006: a revision names its blocks as "PAT name" or "SECTION name".
    if (inv.params.contains("revise") != inv.params.contains("block"))
        return R::fail("studio.usage.chart", "--revise TEXT and --block REF go together (one --block per named block)");
    if (inv.params.contains("revise")) {
        cpch::Revision rv;
        rv.instruction = inv.params["revise"].asString();
        for (const auto& b : inv.params["block"].asArray()) {
            const std::string ref = b.asString();
            const auto sp = ref.find(' ');
            if (sp == std::string::npos || (ref.substr(0, sp) != "PAT" && ref.substr(0, sp) != "SECTION"))
                return R::fail("studio.usage.chart", "--block names a block as \"PAT name\" or \"SECTION name\"");
            std::string name = ref.substr(sp + 1);
            if (name.size() >= 2 && name.front() == '"' && name.back() == '"') name = name.substr(1, name.size() - 2);
            rv.blocks.push_back({ref.substr(0, sp), name});
        }
        o.revision = std::move(rv);
    }
    auto flow = orch::CandidateFlow::open(inv.service, o.branch);
    if (!flow.ok()) return R::fail("studio.io.chart", "cannot open the kept candidates: " + flow.error().code + ": " + flow.error().message);
    auto f = std::move(flow).take();
    std::size_t next = 0;  // captured replies in order; with none left the attempt is a failed dispatch: nothing is ever sent
    const cpch::RepairTransport transport = [&](const std::string&) {
        if (next >= replies.size()) return cpch::Dispatch{cpch::DispatchStatus::Failed, {}};
        return replies[next++];
    };
    return cpch::repairChart(inv.service, f, transport, o);
}

Result<Json> cmdCheckCorpus(Invocation& inv) {
    using R = Result<Json>;
    const Json& args = inv.params["args"];
    if (!args.isArray() || args.size() < 1)
        return R::fail("studio.usage.chart", "studio chart check-corpus <manifest.tsv> [<manifest.tsv> ...] --out <table.tsv>");
    for (const auto& a : args.asArray())
        if (!a.isString() || a.asString().empty()) return R::fail("studio.usage.chart", "each manifest is a non-empty path");
    if (!outGiven(inv)) return R::fail("studio.usage.chart", "--out <table.tsv> is required: the check table is always written to a file");
    const std::string out = inv.params["out"].asString();
    if (auto e = holdout(out)) return R(*e);
    for (const auto& a : args.asArray())
        if (auto e = holdout(a.asString())) return R(*e);
    std::vector<chart::CorpusManifestRow> rows;
    for (const auto& a : args.asArray()) {
        auto part = chart::readCorpusManifest(a.asString());
        if (!part.ok()) {
            if (part.error().code == "chart.parity.manifest_io") return R::fail("studio.io.chart", part.error().message);
            return R::fail("studio.parse.chart", part.error().message);
        }
        for (auto& r : part.value()) rows.push_back(std::move(r));
    }
    for (const auto& r : rows)  // every path of every row is checked before any chart is read
        for (const auto& p : {r.row.rawReply, r.row.effectiveSource})
            if (auto e = holdout(p)) return R(*e);
    for (const auto& r : rows) inv.alsoReads.insert(inv.alsoReads.end(), {r.row.rawReply, r.row.effectiveSource});
    if (auto kept = inv.keepInputs({out}); !kept.ok()) return R(kept.error());  // MG-4917
    const auto run = chart::runCheckCorpus(rows);
    auto w = inv.writeOutput(out, chart::checkCorpusTableText(run), "tsv");
    if (!w.ok()) return R(w.error());
    Json j = Json::object();
    j["schema"] = "mg.chart.check-corpus/1";
    const chart::CheckCorpusRules rules = chart::checkCorpusRules(run);  // MG-4187 FR-014: the rules the rows were checked under
    j["rules"] = rules.rules;
    if (!rules.used.empty()) {
        Json used = Json::array();
        for (const auto& id : rules.used) used.push(id);
        j["rules_used"] = used;
    }
    j["timing"] = chart::kTimingRules;
    j["totals"] = chart::checkCorpusTotalsJson(run);
    // MG-4187 (lead, 23 December): the notes of MG-4187 and MG-4221 on CHART 1 charts, which the table's note columns leave out; only when
    // there are any, so the answer for a corpus without them stays as it was
    if (const auto all = run.totals.find("all"); all != run.totals.end() && all->second.rawMarksNotes + all->second.sourceMarksNotes > 0) {
        Json m = Json::object();
        m["raw"] = all->second.rawMarksNotes;
        m["source"] = all->second.sourceMarksNotes;
        j["marks_notes"] = m;
    }
    j["table"] = pathToUtf8(pathFromUtf8(out).filename());
    j["written"] = w.value();
    return j;
}

CatalogInfo checkCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "args": {"type": "array", "minItems": 1, "maxItems": 1, "items": {"type": "string", "minLength": 1, "maxLength": 4096}, "description": "the MG Chart text file"},
        "dialect": {"type": "string", "enum": ["industrial", "funk"], "description": "required: the chart dialect"},
        "lanes": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "a lane manifest JSON file: kit_revision and lanes (lane code, track name or id:<n>; low, high, articulations)"},
        "layout": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "a DAW lane layout file (mg.daw_layout); its lane ranges reach the chart's lanes through the lane export"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "rules", "timing", "dialect", "accepted", "counts", "range", "findings", "findings_total", "summary"], "properties": {
        "schema": {"type": "string", "enum": ["mg.chart.check/1"]}, "rules": {"type": "string"}, "timing": {"type": "string"},
        "dialect": {"type": "string", "enum": ["industrial", "funk"]}, "accepted": {"type": "boolean"}, "counts": {"type": "object"},
        "range": {"type": "string", "enum": ["assessed", "partial", "unassessed"]}, "lane_manifest": {"type": "object"},
        "findings": {"type": "array", "items": {"type": "object"}}, "findings_total": {"type": "integer", "minimum": 0}, "summary": {"type": "object"}}})json");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "chart", "check", "{outdir}/none.txt", "--json"}, 2, "without --dialect is studio.usage.chart"},
                  {{"studio", "chart", "check", "{outdir}/none.txt", "--dialect", "funk", "--json"}, 3, "a missing chart is studio.io.chart"}};
    return c;
}

CatalogInfo formatCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "args": {"type": "array", "minItems": 1, "maxItems": 2, "items": {"type": "string", "minLength": 1, "maxLength": 4096}, "description": "two words: the MG Chart text file, then its dialect (industrial or funk); the one-word form without the dialect is accepted by the schema and refused as studio.usage.chart (exit 2)"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "rules", "dialect", "verdict", "source_sha256", "formatted_sha256", "changes", "diff", "diagnostics", "refusals"], "properties": {
        "schema": {"type": "string", "enum": ["mg.chart.format/1"]}, "rules": {"type": "string"}, "dialect": {"type": "string", "enum": ["industrial", "funk"]},
        "verdict": {"type": "string", "enum": ["identical", "refused"]}, "source_sha256": {"type": "string"}, "formatted_sha256": {"type": "string"},
        "changes": {"type": "array", "items": {"type": "object"}}, "diff": {"type": "string"},
        "diagnostics": {"type": "array", "items": {"type": "object"}}, "refusals": {"type": "array", "items": {"type": "string"}}}})json");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "chart", "format", "{outdir}/none.txt", "--json"}, 2, "without the dialect is studio.usage.chart"},
                  {{"studio", "chart", "format", "{outdir}/none.txt", "funk", "--json"}, 3, "a missing chart is studio.io.chart"}};
    return c;
}

CatalogInfo analysisCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type":"object","additionalProperties":false,"properties":{
        "args":{"type":"array","minItems":1,"maxItems":1,"items":{"type":"string","minLength":1,"maxLength":4096},"description":"MG Chart text file"},
        "dialect":{"type":"string","enum":["industrial","funk"],"description":"required chart dialect"},
        "weights":{"type":"string","minLength":1,"maxLength":128,"description":"required explicit composite profile"},
        "lead_lane":{"type":"string","minLength":1,"maxLength":32,"description":"use this sounding pitched lane alone for melody metrics, e.g. EP"},
        "lead_title":{"type":"string","pattern":"^[0-9]{3}$","description":"industrial title id: take the lead lane from the pinned MG-3684 map (unknown titles score no lead); not with lead_lane"},
        "loop_bars":{"type":"integer","minimum":1,"maximum":4096,"description":"declared harmony loop in bars"},
        "industrial_reference":{"type":"string","minLength":1,"description":"MG-3705 statistics file: add its industrial reference block (descriptive, never scored; hidden unless given)"},
        "profile":{"type":"string","pattern":"^range-[a-z0-9-]+$","description":"MG-3706: add the reporting-only range report of this profile (every term, the terms out of bounds, labels); never a target"},
        "references":{"type":"string","minLength":1,"maxLength":4096,"description":"JSON array of approved inline comparison charts"},
        "original":{"type":"string","minLength":1,"maxLength":4096,"description":"original (O) chart file; adds the CHART v2 candidate beside v1 (MG-3637); required with a banded profile (industrial-v2), whose composite is anchored to O (MG-3683)"}}})json");
    c.output = chart::analysisOutputSchema();
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "chart", "analyze", "{outdir}/none.txt", "--json"}, 2, "missing dialect and weights"},
                  {{"studio", "chart", "analyze", "{outdir}/none.txt", "--dialect", "funk", "--weights", "rock", "--json"}, 3, "missing input"}};
    return c;
}

CatalogInfo calibrateCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type":"object","additionalProperties":false,"properties":{
        "args":{"type":"array","minItems":1,"maxItems":1,"items":{"type":"string","minLength":1,"maxLength":4096},"description":"the list file: one title<TAB>chart path per line (three-digit titles; # lines ignored; relative paths from the list's folder)"},
        "out_dir":{"type":"string","minLength":1,"maxLength":4096,"description":"required: existing folder for industrial-v2.json, split.tsv and report.json"},
        "split_seed":{"type":"integer","description":"required: the split seed (predeclared 3683)"},
        "exclude":{"type":"string","maxLength":4096,"description":"comma-separated titles kept out of both halves (pilot and R2 titles)"},
        "format":{"type":"string","minLength":1,"maxLength":4096,"description":"the industrial FORMAT document; its sha256 is recorded"},
        "dialect":{"type":"string","enum":["industrial"],"description":"the only calibrated dialect"},
        "base":{"type":"string","enum":["industrial"],"description":"the v1 profile whose terms are calibrated"},
        "overwrite":{"type":"boolean","description":"replace existing outputs"}}})json");
    c.output = schemaOf(R"json({"type":"object","required":["schema","profile_version","profile_sha256","split_sha256","seed","counts","terms","check","convention"],"properties":{
        "schema":{"type":"string","enum":["mg.profile_calibration/1"]},"profile_version":{"type":"string","enum":["industrial-v2"]},
        "profile_sha256":{"type":"string"},"split_sha256":{"type":"string"},"seed":{"type":"integer"},"counts":{"type":"object"},
        "terms":{"type":"object","description":"per v1 term: known, unknown, q1, median, q3, iqr, kept"},
        "check":{"type":"object","description":"v1 and v2 composite distributions (n, min, q1, median, q3, max) and per-title rows on the check split"},
        "convention":{"type":"string"},"gate":{"type":"string"},"written":{"type":"object"}}})json");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "chart", "calibrate", "{outdir}/none.tsv", "--json"}, 2, "without --out-dir and --split-seed is studio.usage.chart"},
                  {{"studio", "chart", "calibrate", "{outdir}/none.tsv", "--out-dir", "{outdir}", "--split-seed", "3683", "--json"}, 3, "a missing list is studio.io.chart"}};
    return c;
}

CatalogInfo headroomCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type":"object","additionalProperties":false,"properties":{
        "args":{"type":"array","minItems":1,"maxItems":1,"items":{"type":"string","minLength":1,"maxLength":4096},"description":"the title's current MG Chart text file"},
        "original":{"type":"string","minLength":1,"maxLength":4096,"description":"required: the original (O) chart file"},
        "dialect":{"type":"string","enum":["industrial","funk"],"description":"required chart dialect"},
        "weights":{"type":"string","minLength":1,"maxLength":128,"description":"required explicit composite profile"},
        "lead_lane":{"type":"string","minLength":1,"maxLength":32,"description":"use this sounding pitched lane alone for melody metrics, e.g. EP"},
        "parent":{"type":"string","minLength":1,"maxLength":4096,"description":"optional parent chart file (gains and E1)"},
        "witness":{"type":"array","maxItems":32,"items":{"type":"string","minLength":1,"maxLength":4096},"description":"witness chart files (repeat the option); the id is the file name"},
        "verdict":{"type":"array","maxItems":32,"items":{"type":"string","minLength":1,"maxLength":4096},"description":"accept.py mg.accept.verdict/1 files (repeat the option), matched to witnesses by hashes.final.source"}}})json");
    c.output = chart::headroomOutputSchema();
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "chart", "headroom", "{outdir}/none.txt", "--json"}, 2, "missing original, dialect and weights"},
                  {{"studio", "chart", "headroom", "{outdir}/none.txt", "--original", "{outdir}/none.txt", "--dialect", "funk", "--weights", "funk", "--json"}, 3, "missing input"}};
    return c;
}

CatalogInfo fromScoreCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head is refreshed, default main"},
        "revision": {"type": "string", "minLength": 1, "maxLength": 256, "description": "revision id instead of a branch head"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "verdict", "dialect", "timing", "writer", "source_sha256", "text", "reproduces", "refusals", "diagnostics", "locks", "other_changes", "counts"], "properties": {
        "schema": {"type": "string", "enum": ["mg.chart.refresh/1"]}, "verdict": {"type": "string", "enum": ["unchanged", "delta", "refused"]},
        "revision": {"type": "string", "description": "the version read"}, "dialect": {"type": "string"}, "timing": {"type": "string"}, "writer": {"type": "string"},
        "source_sha256": {"type": "string"}, "text": {"type": "string", "description": "the kept MG Chart source, byte for byte"},
        "delta": {"type": "object", "description": "present only when verdict is delta; mg.chart.delta/1: source_sha256, timing, notes (insert | delete | replace with old, new, trace, fan_out) and controls (with at, old, new)"},
        "reproduces": {"type": "boolean"}, "refusals": {"type": "array", "items": {"type": "object"}}, "mismatch": {"type": "string", "description": "refused only: the first difference a delta cannot carry"},
        "diagnostics": {"type": "array", "items": {"type": "object"}}, "locks": {"type": "object"},
        "other_changes": {"type": "array", "items": {"type": "string"}}, "counts": {"type": "object"}}})json");
    c.sideEffect = "read";
    c.baseRevision = "optional";
    c.examples = {{{"studio", "chart", "from-score", "--input", "{song}", "--json"}, 0, "a song without an MG Chart source is refused (chart.project.no_source) with exit 0"},
                  {{"studio", "chart", "from-score", "--input", "{song}", "--branch", "main", "--revision", "r_x", "--json"}, 2,
                   "--branch with --revision is studio.usage.snapshot"}};
    return c;
}

CatalogInfo patchCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "patch": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "required: the patch JSON file: branch?, base_revision, source_sha256, block {kind PAT|SECTION, name}, old_block_sha256, new_block, scope {lanes, begin, end, placement?, iteration?}, fields"},
        "branch": {"type": "string", "minLength": 1, "maxLength": 200, "description": "the branch (default: the patch's branch, else main)"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "verdict", "refusals", "candidate", "block", "scope", "check", "changes", "preview"], "properties": {
        "schema": {"type": "string", "enum": ["mg.chart.patch/1"]}, "verdict": {"type": "string", "enum": ["staged", "refused"]},
        "refusals": {"type": "array", "items": {"type": "object"}}, "candidate": {"type": "string", "description": "the kept candidate id; empty when none is kept"}, "block": {"type": "array", "items": {"type": "object"}},
        "scope": {"type": "object"}, "check": {"type": "object"}, "changes": {"type": "object"}, "preview": {"type": "object"}}})json");
    c.sideEffect = "propose";
    c.baseRevision = "required";
    c.examples = {{{"studio", "chart", "patch", "--project", "{project}", "--json"}, 2, "without --patch is studio.usage.chart"},
                  {{"studio", "chart", "patch", "--patch", "{outdir}/none.json", "--project", "{project}", "--json"}, 3, "a missing patch file is studio.io.chart"}};
    return c;
}

CatalogInfo repairCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "replies": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "required: captured replies {\"replies\": [{\"status\": ok|uncertain|failed|cancelled, \"text\"}]}, used in order; no provider is called"},
        "branch": {"type": "string", "minLength": 1, "maxLength": 200, "description": "the branch (default main)"},
        "revise": {"type": "string", "minLength": 1, "maxLength": 16000, "description": "a revision: the person's instruction (1 to 4000 characters) for the blocks named by --block"},
        "block": {"type": "array", "minItems": 1, "maxItems": 4, "items": {"type": "string", "minLength": 5, "maxLength": 200}, "description": "with --revise: one named block per option, PAT name or SECTION name"},
        "max_request_bytes": {"type": "integer", "minimum": 1, "maximum": 4000000, "description": "the run's request byte budget (default 400000)"},
        "max_reply_bytes": {"type": "integer", "minimum": 1, "maximum": 4000000, "description": "the run's reply byte budget (default 2 x 64 KiB)"},
        "close_uncertain": {"type": "string", "minLength": 1, "maxLength": 64, "description": "the person closes run RUN's open send (no outcome, or an uncertain or cancelled one); nothing is sent"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "outcome"], "properties": {
        "schema": {"type": "string", "enum": ["mg.chart.repair/1"]}, "run": {"type": "string"}, "kind": {"type": "string", "enum": ["repair", "revision"]},
        "outcome": {"type": "string", "enum": ["repaired", "revised", "attempts_used", "no_progress", "cancelled", "uncertain", "failed", "budget", "nothing_to_repair", "refused", "uncertain_closed"]},
        "attempts": {"type": "array", "items": {"type": "object"}}, "candidate": {"type": "string", "description": "the kept candidate id; empty when none is kept"},
        "refusals": {"type": "array", "items": {"type": "object"}}, "errors": {"type": "object"},
        "budget": {"type": "object", "description": "max, reserved and actual request and reply bytes of the run"},
        "closed": {"type": "array", "items": {"type": "string"}, "description": "with --close-uncertain: the run/attempt sends closed"}}})json");
    c.outcomes = {"repaired", "revised", "attempts_used", "no_progress", "cancelled", "uncertain", "failed", "budget", "nothing_to_repair", "refused", "uncertain_closed"};
    c.sideEffect = "propose";
    c.baseRevision = "optional";
    c.examples = {{{"studio", "chart", "repair", "--project", "{project}", "--json"}, 2, "without --replies is studio.usage.chart"},
                  {{"studio", "chart", "repair", "--replies", "{outdir}/none.json", "--project", "{project}", "--json"}, 3, "a missing replies file is studio.io.chart"}};
    return c;
}

CatalogInfo checkCorpusCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "args": {"type": "array", "minItems": 1, "maxItems": 16, "items": {"type": "string", "minLength": 1, "maxLength": 4096}, "description": "one or more manifests written by studio chart manifest"},
        "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "required: the check table to write"},
        "overwrite": {"type": "boolean", "description": "replace an existing --out file"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "rules", "timing", "totals", "table"], "properties": {
        "schema": {"type": "string", "enum": ["mg.chart.check-corpus/1"]}, "rules": {"type": "string", "description": "the one check rules id every row used; rows of one chart version with different ids: its filled id; rows of several chart versions: mixed"},
        "rules_used": {"type": "array", "items": {"type": "string"}, "description": "only when the rows are of several chart versions: every id that occurs, oldest first"}, "timing": {"type": "string"},
        "totals": {"type": "object", "description": "industrial, industrial-001-014, industrial-015-200, funk, raw_from=source, all: songs, raw and source checked and accepted, raw_equals_source, error codes by songs"},
        "marks_notes": {"type": "object", "description": "MG-4187, only when there are any: raw and source, the notes of MG-4187 and MG-4221 on CHART 1 charts, which raw_notes and source_notes of the table leave out"},
        "table": {"type": "string"}, "written": {"type": "object"}}})json");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "chart", "check-corpus", "{outdir}/manifest.tsv", "--json"}, 2, "without --out is studio.usage.chart"},
                  {{"studio", "chart", "check-corpus", "{outdir}/none.tsv", "--out", "{outdir}/check.tsv", "--json"}, 3, "a missing manifest is studio.io.chart"}};
    return c;
}

CatalogInfo manifestCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "args": {"type": "array", "minItems": 3, "maxItems": 3, "items": {"type": "string", "minLength": 1, "maxLength": 4096}, "description": "dialect (industrial | funk), the delivered songs folder, the factory's replies folder"},
        "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "required: the manifest to write"},
        "status": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "funk: the factory's status.tsv, read for each song's build date"},
        "overwrite": {"type": "boolean", "description": "replace an existing --out file"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "dialect", "rows", "skipped", "manifest"], "properties": {
        "schema": {"type": "string", "enum": ["mg.chart.manifest/1"]}, "dialect": {"type": "string", "enum": ["industrial", "funk"]},
        "rows": {"type": "integer", "minimum": 0},
        "skipped": {"type": "array", "items": {"type": "object", "required": ["folder", "reason"], "properties": {"folder": {"type": "string"}, "reason": {"type": "string"}}}},
        "build_date_from": {"type": "object"}, "manifest": {"type": "string"}, "written": {"type": "object"}}})json");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "chart", "manifest", "industrial", "{outdir}", "{outdir}", "--json"}, 2, "without --out is studio.usage.chart"},
                  {{"studio", "chart", "manifest", "industrial", "{outdir}/none", "{outdir}", "--out", "{outdir}/m.tsv", "--json"}, 3, "a missing delivered folder is studio.io.chart"}};
    return c;
}

CatalogInfo corpusCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "args": {"type": "array", "minItems": 1, "maxItems": 16, "items": {"type": "string", "minLength": 1, "maxLength": 4096}, "description": "one or more manifests written by studio chart manifest"},
        "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "required: the corpus table to write"},
        "overwrite": {"type": "boolean", "description": "replace an existing --out file"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "canon", "outcome", "totals", "table"], "properties": {
        "schema": {"type": "string", "enum": ["mg.chart.corpus/1"]}, "canon": {"type": "string", "enum": ["mid-canon/1"]},
        "outcome": {"type": "string", "enum": ["match", "mismatch"]},
        "totals": {"type": "object", "required": ["industrial", "funk", "all"], "description": "each: songs, matched, mismatched, failed, raw_first_pass_yes and build_date_from counts",
            "properties": {"industrial": {"type": "object"}, "funk": {"type": "object"}, "all": {"type": "object"}}}, "table": {"type": "string"}, "written": {"type": "object"}}})json");
    c.outcomes = {"match", "mismatch"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "chart", "corpus", "{outdir}/manifest.tsv", "--json"}, 2, "without --out is studio.usage.chart"},
                  {{"studio", "chart", "corpus", "{outdir}/none.tsv", "--out", "{outdir}/corpus.tsv", "--json"}, 3, "a missing manifest is studio.io.chart"}};
    return c;
}

CatalogInfo parityCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "args": {"type": "array", "minItems": 1, "maxItems": 1, "items": {"type": "string", "minLength": 1, "maxLength": 4096}, "description": "the manifest (tab-separated: id, dialect, raw_reply, effective_source, delivered_midi[, build_date])"},
        "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "required: the parity table to write (tab-separated, one row per song)"},
        "overwrite": {"type": "boolean", "description": "replace an existing --out file"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "canon", "outcome", "rows", "matched", "mismatched", "failed", "table"], "properties": {
        "schema": {"type": "string", "enum": ["mg.chart.parity/1"]}, "canon": {"type": "string", "enum": ["mid-canon/1"]},
        "outcome": {"type": "string", "enum": ["match", "mismatch"]},
        "rows": {"type": "integer", "minimum": 0}, "matched": {"type": "integer", "minimum": 0}, "mismatched": {"type": "integer", "minimum": 0},
        "failed": {"type": "integer", "minimum": 0}, "table": {"type": "string"}, "written": {"type": "object"}}})json");
    c.outcomes = {"match", "mismatch"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "chart", "parity", "{outdir}/manifest.tsv", "--json"}, 2, "without --out is studio.usage.chart"},
                  {{"studio", "chart", "parity", "{outdir}/none.tsv", "--out", "{outdir}/parity.tsv", "--json"}, 3, "a missing manifest is studio.io.chart"}};
    return c;
}

}  // namespace

void addChartCommands(Registry& r) {
    CommandRow parity{"chart parity",
                      "rebuild each song of a manifest from its effective MG Chart source and compare it with the delivered MIDI (canonical listing mid-canon/1); outcome match | mismatch",
                      nullptr, false, {0, 1, 2, 3, 4, 7}, cmdParity};
    parity.catalog = parityCatalog();
    parity.songOptional = true;
    r.add(std::move(parity));
    CommandRow manifest{"chart manifest",
                        "write the MG Chart corpus manifest of one dialect from its delivered song folders and the factory's reply folders",
                        nullptr, false, {0, 1, 2, 3, 7}, cmdManifest};
    manifest.catalog = manifestCatalog();
    manifest.songOptional = true;
    r.add(std::move(manifest));
    CommandRow corpus{"chart corpus",
                      "run MG Chart parity over one or more corpus manifests and report the raw first pass separately; outcome match | mismatch",
                      nullptr, false, {0, 1, 2, 3, 4, 7}, cmdCorpus};
    corpus.catalog = corpusCatalog();
    corpus.songOptional = true;
    r.add(std::move(corpus));
    CommandRow check{"chart check",
                     "check one MG Chart text: every located problem with a stable code, severity and phase, and accepted (no error); the same result as the MCP tool chart.check",
                     nullptr, false, {0, 1, 2, 3, 7}, cmdCheck};
    check.catalog = checkCatalog();
    check.songOptional = true;
    r.add(std::move(check));
    CommandRow format{"chart format",
                      "preview the canonical form of one MG Chart text as a diff only: named variants and whitespace normalisations proved to expand to the same score, changes to the music as proposals; the same result as the MCP tool chart.format_preview",
                      nullptr, false, {0, 1, 2, 3, 7}, cmdFormat};
    format.catalog = formatCatalog();
    format.songOptional = true;
    r.add(std::move(format));
    CommandRow analyze{"chart analyze", "inspect an MG Chart score with explicit weights and optional comparison charts",
                       nullptr, false, {0, 1, 2, 3, 7}, cmdAnalyzeChart};
    analyze.catalog = analysisCatalog();
    analyze.songOptional = true;
    r.add(std::move(analyze));
    CommandRow headroom{"chart headroom",
                        "per-title headroom under the current guards: per weighted CHART term the current value, the best value of a passing witness and the points still needed for 90, the lanes, lane pairs and bars where the missing points sit, twelve guards with their numbers per witness, conditional ceilings, and passing_witness | no_passing_witness | no_witness (heuristic; triage only, F19 decides credit); read only; the same result as the MCP tool chart.headroom",
                        nullptr, false, {0, 1, 2, 3, 7}, cmdHeadroom};
    headroom.catalog = headroomCatalog();
    headroom.songOptional = true;
    r.add(std::move(headroom));
    CommandRow calibrate{"chart calibrate",
                         "calibrate the industrial weight profile v2 beside v1 (MG-3683): a seeded title split, per-term median and IQR bands on the calibration half, v1 and v2 distributions on the check half; writes the profile, split and report; offline",
                         nullptr, false, {0, 1, 2, 3, 4, 7}, cmdCalibrate};
    calibrate.catalog = calibrateCatalog();
    calibrate.songOptional = true;
    r.add(std::move(calibrate));
    CommandRow fromScore{"chart from-score",
                         "the addressed version's kept MG Chart text, unchanged or with an exact note and control delta proved against the score, or a refusal naming the first mismatch; read only; the same result as the MCP tool chart.from_score",
                         nullptr, false, {0, 1, 2, 3, 4, 5, 7}, cmdFromScore};
    fromScore.catalog = fromScoreCatalog();
    r.add(std::move(fromScore));
    CommandRow patch{"chart patch",
                     "stage one pattern or section block patch of the song's kept MG Chart source as a kept candidate, checked against its base, block, scope and fields; never applies; the same result as the MCP tool chart.patch",
                     [](const Json&) { return true; }, true, {0, 1, 2, 3, 4, 7}, cmdPatch};
    patch.catalog = patchCatalog();
    r.add(std::move(patch));
    CommandRow repair{"chart repair",
                      "repair the chart check errors of the song's kept MG Chart source, or revise named blocks (--revise, --block), over captured replies only (no provider): at most 2 attempts, one byte budget per run, every send recorded before it goes and an open send closed only by --close-uncertain; the last valid candidate kept; never applies",
                      [](const Json&) { return true; }, true, {0, 1, 2, 3, 4, 7}, cmdRepair};
    repair.catalog = repairCatalog();
    r.add(std::move(repair));
    CommandRow checkCorpus{"chart check-corpus",
                           "run chart check over one or more corpus manifests, raw reply and effective source apart, with totals per dialect, industrial 001-014 and raw_from=source apart",
                           nullptr, false, {0, 1, 2, 3, 4, 7}, cmdCheckCorpus};
    checkCorpus.catalog = checkCorpusCatalog();
    checkCorpus.songOptional = true;
    r.add(std::move(checkCorpus));
}

}  // namespace mg::studio
