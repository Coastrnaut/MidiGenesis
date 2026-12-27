// MG-831 (plan item 255, RP-178 F4-01): `midigenesis mgl validate` and the MCP tool mgl.validate (midigenesis_mcp and, in Qt
// builds, midigenesis_ws_mcp) give one validation answer. Runs the shipped executables over the RP-178 area-4 corpus
// (tests/r6/mgl_parity/corpus), every `mgl` block of docs/mgl/grammar.md and tests/resources/generated/reference/mgl/model-reference.md that starts with
// `MGL 1`, examples/morning_canon.mgl and one generated oversize source. For every source the transport can carry,
// MCP ok equals (CLI exit == 0) and the sorted formatDiagnostic strings built from the MCP diagnostics (severity, code,
// message, path, line, column, hint) equal the sorted CLI diagnostic lines, which also quote the source text (MG-2238; the
// tools' answers have no quote, so the check puts it in from the same source) and end with the place in the song (MG-4024: put
// in from the answer's `place`, so a place that differs or is left out fails). Empty and oversize sources are refused by
// MCP, invalid-UTF-8 sources are refused or answered ok:false (never ok:true); the CLI exits non-zero on empty and invalid-UTF-8 files. Offline: no network, no provider.
//
// Usage: mg_core_tests r6_mcp_validate_parity CLI CORPUS_DIR REPO_ROOT WORK_DIR MCP_EXE [WS_MCP_EXE WS_EXE]
// (WS_EXE creates the song workspace the workspace host serves.)
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/warning_place.h"

namespace {

namespace fs = std::filesystem;
using mg::Json;

constexpr std::size_t kMcpMaxChars = 262144;
constexpr std::size_t kBatch = 40;  // calls per MCP process: below the default session burst of 60

int failures = 0;
void fail(const std::string& what) {
    ++failures;
    std::fprintf(stderr, "FAIL: %s\n", what.c_str());
}

std::string readBytes(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

void writeBytes(const fs::path& p, const std::string& s) {
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    f << s;
}

std::vector<std::string> lines(const std::string& text) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : text) {
        if (c == '\n') { out.push_back(cur); cur.clear(); }
        else if (c != '\r') cur += c;
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

// Runs `exe args < in > out 2> err` through the platform seam (C46a-1: cmd and sh quoting); returns the exit code.
int run(const std::string& exe, const std::vector<std::string>& args, const fs::path& in, const fs::path& out, const fs::path& err) {
    mg::platform::CommandOptions opt;
    if (!in.empty()) opt.stdinText = readBytes(in);
    std::fflush(nullptr);
    const auto r = mg::platform::runCommand(exe, args, opt);
    writeBytes(out, r.out);
    writeBytes(err, r.err);
    return r.exitCode;
}

// JSON string literal for raw bytes: escapes quote, backslash and C0 controls; other bytes pass unchanged, so invalid
// UTF-8 reaches the server as it would from a careless client.
std::string jsonString(const std::string& s) {
    std::string o = "\"";
    for (unsigned char c : s) {
        if (c == '"') o += "\\\"";
        else if (c == '\\') o += "\\\\";
        else if (c < 0x20) {
            char b[8];
            std::snprintf(b, sizeof b, "\\u%04x", c);
            o += b;
        } else o += static_cast<char>(c);
    }
    return o + "\"";
}

struct Source {
    std::string name;
    fs::path file;
    std::string bytes;
    bool carriable = true;  // non-empty, valid UTF-8, within the MCP bound
};

struct CliResult {
    int exit = -1;
    std::vector<std::string> diags;  // formatDiagnostic strings, "<file>: " removed
};

CliResult runCli(const std::string& cli, const Source& s, const fs::path& work, std::size_t i) {
    const fs::path out = work / ("cli_" + std::to_string(i) + ".out"), err = work / ("cli_" + std::to_string(i) + ".err");
    CliResult r;
    r.exit = run(cli, {"mgl", "validate", s.file.string()}, {}, out, err);
    const std::string prefix = s.file.string() + ": ";
    for (const auto& l : lines(readBytes(err)))
        if (l.rfind(prefix, 0) == 0) r.diags.push_back(l.substr(prefix.size()));
        else if (!l.empty()) r.diags.push_back("<unprefixed> " + l);
    return r;
}

std::string initLines() {
    return "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{\"protocolVersion\":\"2025-06-18\","
           "\"capabilities\":{},\"clientInfo\":{\"name\":\"r6_mcp_validate_parity\",\"version\":\"1\"}}}\n"
           "{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}\n";
}

// Sends `calls` (raw JSON-RPC lines) to one server process; returns responses by id (null-id responses under -1).
std::map<std::int64_t, Json> session(const std::string& exe, const std::vector<std::string>& args, const std::string& calls, const fs::path& work,
                                     const std::string& tag) {
    const fs::path in = work / (tag + ".in"), out = work / (tag + ".out"), err = work / (tag + ".err");
    writeBytes(in, initLines() + calls);
    run(exe, args, in, out, err);
    std::map<std::int64_t, Json> byId;
    for (const auto& l : lines(readBytes(out))) {
        auto j = Json::parse(l);
        if (!j.ok() || !j.value().isObject()) continue;
        const Json& v = j.value();
        byId[v["id"].isNull() ? -1 : v["id"].asInt()] = v;
    }
    return byId;
}

std::string callLine(std::int64_t id, const std::string& tool, const std::string& argsJson) {
    return "{\"jsonrpc\":\"2.0\",\"id\":" + std::to_string(id) + ",\"method\":\"tools/call\",\"params\":{\"name\":\"" + tool +
           "\",\"arguments\":" + argsJson + "}}\n";
}

mg::mgl::Severity severityOf(const std::string& s) {
    if (s == "warning") return mg::mgl::Severity::Warning;
    if (s == "note") return mg::mgl::Severity::Note;
    return mg::mgl::Severity::Error;
}

// The byte at a line and column; the lexer counts characters (UTF-8), the tools' answers have no byte position.
std::size_t byteOffset(const std::string& s, int line, int column) {
    std::size_t at = 0;
    for (; line > 1 && at < s.size(); ++at) line -= s[at] == '\n' || (s[at] == '\r' && s.substr(at + 1, 1) != "\n");
    for (; column > 1 && at < s.size(); --column)
        do ++at;
        while (at < s.size() && (static_cast<unsigned char>(s[at]) & 0xC0) == 0x80);
    return at;
}

// MG-4024: the place in the song as the tool's answer gives it.
mg::mgl::WarningPlace placeOf(const Json& j) {
    mg::mgl::WarningPlace p;
    p.lane = j["lane"].asString();
    p.section = j["section"].asString();
    p.sectionBar = static_cast<int>(j["section_bar"].asInt());
    if (j.contains("song_bar")) p.songBar = static_cast<int>(j["song_bar"].asInt());
    if (j.contains("tick")) p.tick = j["tick"].asInt();
    p.places = static_cast<std::size_t>(j["places"].asInt());
    p.scope = j["scope"].asString();
    p.barReason = j["bar_reason"].asString();
    p.lineReason = j["line_reason"].asString();
    p.namesKind = j["names"]["kind"].asString();
    p.namesName = j["names"]["name"].asString();
    p.namesBar = static_cast<int>(j["names"]["own_bar"].asInt());
    return p;
}

std::vector<std::string> mcpDiags(const Json& structured, const std::string& source) {
    std::vector<std::string> out;
    for (const auto& d : structured["diagnostics"].isArray() ? structured["diagnostics"].asArray() : mg::JsonArray{}) {
        mg::mgl::Diagnostic x;
        x.severity = severityOf(d["severity"].asString());
        x.code = d["code"].asString();
        x.message = d["message"].asString();
        x.path = d["path"].asString();
        x.location.line = static_cast<int>(d["line"].asInt());
        x.location.column = static_cast<int>(d["column"].asInt());
        x.hint = d["hint"].asString();
        std::string line = mg::mgl::formatDiagnostic(x);
        x.location.offset = byteOffset(source, x.location.line, x.location.column);
        const std::string at = x.location.known() ? std::to_string(x.location.line) + ":" + std::to_string(x.location.column) : mg::mgl::sanitizeText(x.path);
        if (const std::string q = mg::mgl::diagnosticQuote(x, source); !q.empty() && !at.empty() && line.rfind(at + ": ", 0) == 0)
            line.insert(at.size(), " \"" + q + "\"");
        if (d.contains("place"))
            if (const auto place = placeOf(d["place"]); mg::mgl::printsPlace(x.severity, place)) line += " " + mg::mgl::placeText(place);
        out.push_back(std::move(line));
    }
    return out;
}

std::string joined(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& x : v) s += "\n    " + x;
    return s;
}

// `mgl` fenced blocks of a markdown file that start with "MGL 1".
std::vector<std::string> mglBlocks(const std::string& md) {
    std::vector<std::string> out;
    std::string cur;
    bool in = false;
    for (const auto& l : lines(md)) {
        if (!in && l == "```mgl") { in = true; cur.clear(); continue; }
        if (in && l == "```") {
            in = false;
            if (cur.rfind("MGL 1", 0) == 0) out.push_back(cur);
            continue;
        }
        if (in) cur += l + "\n";
    }
    return out;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_mcp_validate_parity, int argc, char** argv) {
    if (argc != 6 && argc != 8) {
        std::fprintf(stderr, "usage: r6_mcp_validate_parity CLI CORPUS_DIR REPO_ROOT WORK_DIR MCP_EXE [WS_MCP_EXE WS_EXE]\n");
        return 2;
    }
    const std::string cli = argv[1];
    const fs::path corpus = argv[2], root = argv[3], work = argv[4];
    std::vector<std::pair<std::string, std::string>> hosts = {{"midigenesis_mcp", argv[5]}};
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work / "src");
    std::vector<std::vector<std::string>> hostArgs = {{}};
    if (argc == 8) {
        const fs::path ws = work / "parity.mgworkspace";
        const int created = run(argv[7], {"create", ws.string(), "--title", "MGL parity"}, {}, work / "ws_create.out", work / "ws_create.err");
        if (created != 0) fail("midigenesis_ws create exit " + std::to_string(created) + ": " + readBytes(work / "ws_create.err"));
        hosts.push_back({"midigenesis_ws_mcp", argv[6]});
        hostArgs.push_back({"--workspace", ws.string()});
    }

    // ---- sources ----
    std::vector<Source> sources;
    std::size_t corpusCount = 0, guideCount = 0;
    std::vector<fs::path> corpusFiles;
    for (const auto& e : fs::directory_iterator(corpus))
        if (e.path().extension() == ".mgl") corpusFiles.push_back(e.path());
    std::sort(corpusFiles.begin(), corpusFiles.end());
    for (const auto& p : corpusFiles) {
        sources.push_back({"corpus/" + p.filename().string(), p, readBytes(p)});
        ++corpusCount;
    }
    for (const char* doc : {"docs/mgl/grammar.md", "tests/resources/generated/reference/mgl/model-reference.md"}) {
        const auto blocks = mglBlocks(readBytes(root / doc));
        for (std::size_t i = 0; i < blocks.size(); ++i) {
            const fs::path f = work / "src" / (fs::path(doc).stem().string() + "_" + std::to_string(i + 1) + ".mgl");
            writeBytes(f, blocks[i]);
            sources.push_back({std::string(doc) + "#" + std::to_string(i + 1), f, blocks[i]});
            ++guideCount;
        }
    }
    {
        const fs::path canon = root / "examples/morning_canon.mgl";
        sources.push_back({"examples/morning_canon.mgl", canon, readBytes(canon)});
        ++guideCount;
    }
    {
        const fs::path big = work / "src" / "oversize.mgl";
        std::string text = "MGL 1\n// " + std::string(kMcpMaxChars, 'x') + "\nSECTION A 1 BARS\n";
        writeBytes(big, text);
        sources.push_back({"generated/oversize.mgl", big, text});
    }
    if (corpusCount < 53) fail("corpus has " + std::to_string(corpusCount) + " plans, expected at least 53");
    if (guideCount < 10) fail("only " + std::to_string(guideCount) + " guide examples found");
    for (auto& s : sources)
        s.carriable = !s.bytes.empty() && mg::mgl::isValidUtf8(s.bytes) && s.bytes.size() <= kMcpMaxChars;

    // ---- CLI ----
    std::vector<CliResult> cliResults;
    for (std::size_t i = 0; i < sources.size(); ++i) cliResults.push_back(runCli(cli, sources[i], work, i));

    // ---- MCP hosts ----
    std::size_t compared = 0;
    for (std::size_t h = 0; h < hosts.size(); ++h) {
        const std::string& host = hosts[h].first;
        const std::string exe = hosts[h].second;
        const std::vector<std::string> args = hostArgs[h];
        // US1-6: the tool description states that it runs the CLI's checks, compile stages included.
        {
            auto r = session(exe, args, "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"tools/list\",\"params\":{}}\n", work, host + "_list");
            std::string desc;
            for (const auto& t : r[2]["result"]["tools"].isArray() ? r[2]["result"]["tools"].asArray() : mg::JsonArray{})
                if (t["name"].asString() == "mgl.validate") desc = t["description"].asString();
            if (desc.find("midigenesis mgl validate") == std::string::npos || desc.find("compile") == std::string::npos)
                fail(host + ": mgl.validate description does not name the CLI checks and compile stages: '" + desc + "'");
        }
        std::map<std::size_t, Json> answers;  // source index -> response
        std::vector<std::size_t> batch;
        auto flush = [&](const std::string& tag) {
            if (batch.empty()) return;
            std::string calls;
            for (auto i : batch) calls += callLine(static_cast<std::int64_t>(100 + i), "mgl.validate", "{\"source\":" + jsonString(sources[i].bytes) + "}");
            auto r = session(exe, args, calls, work, tag);
            for (auto i : batch) {
                auto it = r.find(static_cast<std::int64_t>(100 + i));
                if (it != r.end()) answers[i] = it->second;
                else if (batch.size() == 1 && r.count(-1)) answers[i] = r[-1];  // protocol-level refusal (null id)
            }
            batch.clear();
        };
        std::size_t n = 0;
        for (std::size_t i = 0; i < sources.size(); ++i) {
            if (!sources[i].carriable) {  // own process, so a null-id protocol error is attributable
                flush(host + "_b" + std::to_string(n++));
                batch.push_back(i);
                flush(host + "_r" + std::to_string(i));
                continue;
            }
            batch.push_back(i);
            if (batch.size() == kBatch) flush(host + "_b" + std::to_string(n++));
        }
        flush(host + "_b" + std::to_string(n++));

        for (std::size_t i = 0; i < sources.size(); ++i) {
            const Source& s = sources[i];
            const CliResult& c = cliResults[i];
            const std::string where = host + " " + s.name;
            auto it = answers.find(i);
            if (it == answers.end()) {
                if (s.carriable) fail(where + ": no response");
                continue;  // refused before any tool result: never ok:true
            }
            const Json& resp = it->second;
            const Json& result = resp["result"];
            const bool refused = resp.contains("error") || result["isError"].asBool(false);
            if (!s.carriable) {
                // Never ok:true. Empty and oversize sources break the input schema and must be refused; invalid UTF-8 may
                // be refused or validated, but never accepted.
                const bool schemaBound = s.bytes.empty() || s.bytes.size() > kMcpMaxChars;
                if (schemaBound && !refused) fail(where + ": empty or oversize source was not refused");
                if (!refused && result["structuredContent"]["ok"].asBool(true)) fail(where + ": MCP said ok for a source it cannot carry");
                if ((s.bytes.empty() || !mg::mgl::isValidUtf8(s.bytes)) && c.exit == 0) fail(where + ": CLI exit 0 on an empty or invalid-UTF-8 file");
                continue;
            }
            if (refused) {
                fail(where + ": refused: " + resp.dump().substr(0, 300));
                continue;
            }
            const Json& sc = result["structuredContent"];
            const bool ok = sc["ok"].asBool(false);
            if (ok != (c.exit == 0)) fail(where + ": MCP ok=" + (ok ? "true" : "false") + " but CLI exit " + std::to_string(c.exit));
            auto m = mcpDiags(sc, s.bytes);
            auto k = c.diags;
            std::sort(m.begin(), m.end());
            std::sort(k.begin(), k.end());
            if (m != k) fail(where + ": diagnostics differ\n  CLI:" + joined(k) + "\n  MCP:" + joined(m));
            if (s.name == "corpus/huge_sections.mgl") {  // the F4-01 reproduction
                const bool hasErr = std::any_of(m.begin(), m.end(), [](const std::string& d) { return d.find("error mgl.arr.too_many_tracks") != std::string::npos; });
                if (ok || !hasErr || c.exit != 5) fail(where + ": F4-01 case: expected ok:false, CLI exit 5 and error mgl.arr.too_many_tracks");
            }
            ++compared;
        }
    }
    if (failures) {
        std::fprintf(stderr, "r6_mcp_validate_parity: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_mcp_validate_parity: OK sources=%zu corpus=%zu guide=%zu hosts=%zu compared=%zu\n", sources.size(), corpusCount, guideCount,
                hosts.size(), compared);
    return 0;
}
