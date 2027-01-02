// MG-3607: `midigenesis chart check --identity PARENT CANDIDATE --anchors ANCHORS.json [--dialect funk|industrial] [--json]`.
// Reads the three files and prints chart::checkIdentity (include/midigenesis/mgl/chart_identity.h): the text summary, or
// the JSON object with --json. Exit 0 pass, 5 fail, 7 unknown; 2 usage, 3 unreadable file, 4 malformed anchors or a
// chart that does not compile. Read only and offline. Spec: specs/3607-mg-3607-identity-check/.
#include <cctype>
#include <iostream>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/corpus.h"
#include "midigenesis/analysis/lane_ranges.h"
#include "midigenesis/analysis/song_silence.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/mgl/chart_identity.h"
#include "json_lines.h"

using namespace mg;

int readKitInput(const std::map<std::string, std::string>& opts, analysis::ranges::KitInput& out);

namespace {

int failWith(int code, const std::string& msg) {
    std::cerr << "error: " << msg << "\n";
    return code;
}

bool isMidiPath(const std::string& path) {
    auto ends = [&](const char* ext) {
        const std::string e(ext);
        if (path.size() < e.size()) return false;
        for (std::size_t i = 0; i < e.size(); ++i)
            if (std::tolower(static_cast<unsigned char>(path[path.size() - e.size() + i])) != e[i]) return false;
        return true;
    };
    return ends(".mid") || ends(".midi");
}

// MG-3742: `midigenesis chart lint FILE.mgchart --dialect funk|industrial [--keymap MAP.json [--kit KITFILE]] [--json]`.
// Read only: the reader warnings for
// authored controls the MIDI never plays (chart::unplayedControls, the same list the chart export counts), by line.
// Exit 0 none, 5 some; 2 usage, 3 unreadable file, 4 a chart that cannot be read. Spec: specs/3742-mg-3742-export-control-warnings/.
// MG-4576: notes outside the instrument's range or on keys the kit does not sound are named on standard error (with --json in
// `warnings`). They change neither the exit code nor the count.
// MG-4575: each unplayed control names where its pattern plays; bends that fall back, mutes that silence more lanes and long
// silences are named in the same way as the range warnings.
int chartLint(const std::vector<std::string>& positional, const std::map<std::string, std::string>& opts) {
    const char* usage = "usage: midigenesis chart lint FILE.mgchart --dialect funk|industrial [--keymap MAP.json [--kit KITFILE]] [--json]";
    const auto it = opts.find("dialect");
    if (positional.size() != 2 || it == opts.end() || opts.count("identity") || opts.count("anchors") ||
        (opts.count("kit") && !opts.count("keymap")) || opts.size() != 1 + opts.count("json") + opts.count("keymap") + opts.count("kit"))
        return failWith(2, usage);
    const auto dialect = chart::dialectFromName(it->second);
    if (!dialect) return failWith(2, "--dialect is funk or industrial");
    const std::string& path = positional[1];
    if (auto g = analysis::corpus::holdoutGuard(path); !g.ok()) return failWith(7, g.error().message);
    auto text = readText(path, 16u * 1024u * 1024u);
    if (!text.ok()) return failWith(3, "cannot read " + path + ": " + text.error().message);
    auto built = chart::compileChart(text.value(), *dialect);
    if (!built.ok()) return failWith(4, built.error().message);
    if (!built.value().doc.fatal.empty()) return failWith(4, "the chart cannot be read: " + built.value().doc.fatal);
    for (const auto& p : built.value().doc.problems)
        if (p.severity == chart::Severity::Error) return failWith(4, p.text());
    for (const auto& row : chart::filledRowWarnings(built.value().doc)) std::cerr << "warning " << row << "\n";  // MG-4253
    analysis::ranges::KitInput kit;
    if (const int bad = readKitInput(opts, kit); bad != 0) return bad;
    const auto ranges = analysis::ranges::checkRanges(built.value().song, built.value().doc, kit);
    const auto found = chart::unplayedControls(chart::readerDiagnostics(built.value().doc));
    const auto placeOf = [&](const chart::Diagnostic& d) { return chart::patternPlace(built.value().song, built.value().doc, d.span.line); };
    const auto more = analysis::songWarnings(built.value().song, built.value().doc);  // MG-4575
    if (opts.count("json")) {
        Json list = Json::array();
        for (const auto& d : found)
            list.push(JsonObject{{"code", d.code}, {"line", static_cast<std::int64_t>(d.span.line)}, {"message", d.message}, {"place", chart::placeJson(placeOf(d))}});
        Json report = JsonObject{{"schema", "mg.chart.lint/1"},
                                 {"source_sha256", sha256Hex(text.value())},
                                 {"unplayed_controls", static_cast<std::int64_t>(found.size())},
                                 {"findings", std::move(list)}};
        const Json rangeReport = analysis::ranges::rangeJson(ranges);  // named: the loop reads it to its end
        for (const auto& [key, value] : rangeReport.asObject()) report[key] = value;
        for (const auto& w : more) report["warnings"].push(chart::warningJson(w));
        std::cout << cli::jsonLines(report);  // MG-4144
    } else {
        for (const auto& d : found) {
            std::string message = d.message;  // reader messages start with "line N: "; the line is printed once
            if (message.rfind("line ", 0) == 0)
                if (const auto colon = message.find(": "); colon != std::string::npos) message = message.substr(colon + 2);
            std::cout << d.code << " line " << d.span.line << ": " << chart::patternPlaceText(placeOf(d)) << ": " << message << "\n";
        }
        for (const auto& w : more) std::cerr << chart::warningLine(w) << "\n";
        for (const auto& row : analysis::ranges::rangeLines(ranges)) std::cerr << row << "\n";
        std::cout << "lint: unplayed_controls=" << found.size() << "\n";
    }
    return found.empty() ? 0 : 5;
}

}  // namespace

// MG-4576: --keymap and --kit of `chart lint` and `midi-export`. 0, or the exit code after the reason was printed: 3 for a file
// that cannot be read, 4 for a map that is no mg.kit.keymap/1, 7 for a protected path.
int readKitInput(const std::map<std::string, std::string>& opts, analysis::ranges::KitInput& out) {
    const auto map = opts.find("keymap");
    if (map == opts.end()) return 0;
    if (auto g = analysis::corpus::holdoutGuard(map->second); !g.ok()) return failWith(7, g.error().message);
    auto text = readText(map->second, 16u * 1024u * 1024u);
    if (!text.ok()) return failWith(3, "cannot read the key map " + map->second + ": " + text.error().message);
    auto keymap = analysis::sound::readKeymap(text.value());
    if (!keymap.ok()) return failWith(4, map->second + ": " + keymap.error().message);
    out.keymap = std::move(keymap).take();
    const auto slash = map->second.find_last_of("/\\");
    out.name = slash == std::string::npos ? map->second : map->second.substr(slash + 1);
    if (const auto kit = opts.find("kit"); kit != opts.end()) {
        if (auto g = analysis::corpus::holdoutGuard(kit->second); !g.ok()) return failWith(7, g.error().message);
        auto bytes = readText(kit->second);
        if (!bytes.ok()) return failWith(3, "cannot read the kit file " + kit->second + ": " + bytes.error().message);
        out.kitSha256 = sha256Hex(bytes.value());
    }
    return 0;
}

int runChartCommand(const std::vector<std::string>& positional, const std::map<std::string, std::string>& opts) {
    const char* usage =
        "usage: midigenesis chart check --identity PARENT CANDIDATE --anchors ANCHORS.json [--dialect funk|industrial] [--json]\n"
        "       midigenesis chart lint FILE.mgchart --dialect funk|industrial [--keymap MAP.json [--kit KITFILE]] [--json]";
    auto get = [&](const char* k) { const auto it = opts.find(k); return it == opts.end() ? std::string() : it->second; };
    if (!positional.empty() && positional[0] == "lint") return chartLint(positional, opts);  // MG-3742
    if (positional.size() != 2 || positional[0] != "check" || get("identity").empty() || get("anchors").empty() || opts.count("keymap") ||
        opts.count("kit"))
        return failWith(2, usage);
    std::optional<chart::Dialect> dialect;
    if (opts.count("dialect")) {
        dialect = chart::dialectFromName(get("dialect"));
        if (!dialect) return failWith(2, "--dialect is funk or industrial");
    }
    const std::string parentPath = get("identity"), candidatePath = positional[1], anchorsPath = get("anchors");
    for (const auto& p : {parentPath, candidatePath, anchorsPath})
        if (auto g = analysis::corpus::holdoutGuard(p); !g.ok()) return failWith(7, g.error().message);

    auto anchorsText = readText(anchorsPath, 4u * 1024u * 1024u);
    if (!anchorsText.ok()) return failWith(3, "cannot read the anchors file: " + anchorsText.error().message);
    auto anchorsJson = Json::parseStrict(anchorsText.value());
    if (!anchorsJson.ok()) return failWith(4, "the anchors file is not JSON: " + anchorsJson.error().message);
    auto anchors = chart::identityAnchorsFromJson(anchorsJson.value());
    if (!anchors.ok()) return failWith(4, "[" + anchors.error().code + "] " + anchors.error().message);
    if (dialect && anchors.value().dialect && *dialect != *anchors.value().dialect)
        return failWith(2, "--dialect and the anchors file's dialect differ");
    if (!dialect) dialect = anchors.value().dialect;

    chart::IdentityInput inputs[2];
    const std::string paths[2] = {parentPath, candidatePath};
    for (int i = 0; i < 2; ++i) {
        auto bytes = readText(paths[i], 64u * 1024u * 1024u);
        if (!bytes.ok()) return failWith(3, "cannot read " + paths[i] + ": " + bytes.error().message);
        inputs[i].sourceSha256 = sha256Hex(bytes.value());
        if (isMidiPath(paths[i])) {
            inputs[i].kind = "midi";
            inputs[i].smf.assign(bytes.value().begin(), bytes.value().end());
            continue;
        }
        if (!dialect) return failWith(2, paths[i] + " is chart text: give --dialect or a dialect in the anchors file");
        inputs[i].kind = "chart";
        auto smf = chart::identityMidiOfChart(bytes.value(), *dialect, &inputs[i].warnings);
        if (!smf.ok()) return failWith(4, paths[i] + ": [" + smf.error().code + "] " + smf.error().message);
        for (const auto& row : inputs[i].warnings)  // MG-4253: which of the two charts, then the row
            std::cerr << "warning " << (i == 0 ? "parent: " : "candidate: ") << row << "\n";
        inputs[i].smf = std::move(smf).take();
    }
    const Json report = chart::checkIdentity(inputs[0], inputs[1], anchors.value(), dialect);
    if (opts.count("json")) std::cout << cli::jsonLines(report);  // MG-4144
    else std::cout << report["text"].asString();
    return chart::identityExitCode(report);
}
