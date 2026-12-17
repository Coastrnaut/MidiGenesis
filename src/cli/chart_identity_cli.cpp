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

}  // namespace

int runChartCommand(const std::vector<std::string>& positional, const std::map<std::string, std::string>& opts) {
    const char* usage =
        "usage: midigenesis chart check --identity PARENT CANDIDATE --anchors ANCHORS.json [--dialect funk|industrial] [--json]";
    auto get = [&](const char* k) { const auto it = opts.find(k); return it == opts.end() ? std::string() : it->second; };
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
        auto smf = chart::identityMidiOfChart(bytes.value(), *dialect);
        if (!smf.ok()) return failWith(4, paths[i] + ": [" + smf.error().code + "] " + smf.error().message);
        inputs[i].smf = std::move(smf).take();
    }
    const Json report = chart::checkIdentity(inputs[0], inputs[1], anchors.value(), dialect);
    if (opts.count("json")) std::cout << report.dump() << "\n";
    else std::cout << report["text"].asString();
    return chart::identityExitCode(report);
}
