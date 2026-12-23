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
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/mgl/chart_identity.h"

using namespace mg;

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

// MG-3742: `midigenesis chart lint FILE.mgchart --dialect funk|industrial [--json]`. Read only: the reader warnings for
// authored controls the MIDI never plays (chart::unplayedControls, the same list the chart export counts), by line.
// Exit 0 none, 5 some; 2 usage, 3 unreadable file, 4 a chart that cannot be read. Spec: specs/3742-mg-3742-export-control-warnings/.
int chartLint(const std::vector<std::string>& positional, const std::map<std::string, std::string>& opts) {
    const char* usage = "usage: midigenesis chart lint FILE.mgchart --dialect funk|industrial [--json]";
    const auto it = opts.find("dialect");
    if (positional.size() != 2 || it == opts.end() || opts.count("identity") || opts.count("anchors") ||
        opts.size() != (opts.count("json") ? 2u : 1u))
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
    const auto found = chart::unplayedControls(chart::readerDiagnostics(built.value().doc));
    if (opts.count("json")) {
        Json list = Json::array();
        for (const auto& d : found)
            list.push(JsonObject{{"code", d.code}, {"line", static_cast<std::int64_t>(d.span.line)}, {"message", d.message}});
        Json report = JsonObject{{"schema", "mg.chart.lint/1"},
                                 {"source_sha256", sha256Hex(text.value())},
                                 {"unplayed_controls", static_cast<std::int64_t>(found.size())},
                                 {"findings", std::move(list)}};
        std::cout << report.dump() << "\n";
    } else {
        for (const auto& d : found) {
            std::string message = d.message;  // reader messages start with "line N: "; the line is printed once
            if (message.rfind("line ", 0) == 0)
                if (const auto colon = message.find(": "); colon != std::string::npos) message = message.substr(colon + 2);
            std::cout << d.code << " line " << d.span.line << ": " << message << "\n";
        }
        std::cout << "lint: unplayed_controls=" << found.size() << "\n";
    }
    return found.empty() ? 0 : 5;
}

}  // namespace

int runChartCommand(const std::vector<std::string>& positional, const std::map<std::string, std::string>& opts) {
    const char* usage =
        "usage: midigenesis chart check --identity PARENT CANDIDATE --anchors ANCHORS.json [--dialect funk|industrial] [--json]\n"
        "       midigenesis chart lint FILE.mgchart --dialect funk|industrial [--json]";
    auto get = [&](const char* k) { const auto it = opts.find(k); return it == opts.end() ? std::string() : it->second; };
    if (!positional.empty() && positional[0] == "lint") return chartLint(positional, opts);  // MG-3742
    if (positional.size() != 2 || positional[0] != "check" || get("identity").empty() || get("anchors").empty())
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
    if (opts.count("json")) std::cout << report.dump() << "\n";
    else std::cout << report["text"].asString();
    return chart::identityExitCode(report);
}
