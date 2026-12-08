// MG-201 mcp.end_to_end, converted to C++ by MG-968 (Round 7 HA; was mcp_end_to_end.py).
// MCP end-to-end check: drives the real midigenesis_mcp process the way an MCP host does (stdin kept open, one request
// at a time, each reply read as it arrives, 30 s per reply) through a realistic composing session in both protocol
// eras, offline. This is a scripted protocol client, not a model: it proves the server side of a session.
// Session (legacy 2025-11-25 after initialize): initialize, tools/list, resources/read (MGL guide),
// workspace.open_session, list_projects, open_project, score.summary, evaluate.metrics, harmony.progression (compose an
// idea), generator.apply (regenerate the lead into a candidate), evaluate.compare (analyze the revision), edit.apply on
// the candidate (revise: transpose the bass), score.summary of the revision, export.midi of the revision (MThd header,
// SHA-256 checked with the test-only sha256), workspace.quota, permissions.status, workspace.close_session. Then on the
// same process with per-request metadata (modern 2026-07-28): server/discover, workspace.open_session, list/open,
// export.musicxml, close. Finally stdin is closed and the server must exit 0 within 10 s; the workspace root must be
// unchanged (no file written) and stdout must have carried only JSON-RPC responses.
// Prints 'mcp_end_to_end: OK (...)' only when every step succeeds; 'FAIL: ...' and exit 1 otherwise. The server is a
// process over stdio (no product header or library, T1); it is killed on every exit path and the temporary workspace
// root is removed.
// Usage: mg_core_tests mcp_end_to_end EXE [TRANSCRIPT_JSON] [--program NAME]
//   --program NAME (test-only, mutation cases): NAME is passed as the child's first argument, so a runner program
//   (the planted mcp_buffering_standin) can stand in for the server.
// Assertion map: specs/968-mg-968-convert-pianoroll-journey-mcp/evidence/mcp_end_to_end.assertion-map.md
#include "files.h"
#include "json_canon.h"
#include "mg_test_main.h"
#include "subprocess.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <map>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace fs = std::filesystem;
using mgh::JsonValue;

namespace {

constexpr double kReplySeconds = 30.0;
constexpr double kExitSeconds = 10.0;
const char* const kModernMeta =
    "{\"io.modelcontextprotocol/protocolVersion\": \"2026-07-28\", \"io.modelcontextprotocol/clientCapabilities\": {}}";

// json.dump(PLAN) of the old test: an original two-track study (C major, I-vi-IV-V, 8 bars), default separators.
const char* const kPlanText =
    "{\"mgl_version\": 1, \"title\": \"End-to-end study\", \"tempos\": [{\"bpm\": 108}], \"key\": {\"tonic\": \"C\", "
    "\"mode\": \"major\"}, \"meters\": [{\"numerator\": 4, \"denominator\": 4}], \"sections\": [{\"name\": \"A\", "
    "\"bars\": 4}, {\"name\": \"B\", \"bars\": 4}], \"harmonies\": [{\"name\": \"h\", \"bars\": [[\"C\"], [\"Am\"], "
    "[\"F\"], [\"G\"], [\"C\"], [\"Am\"], [\"F\"], [\"G\"]]}], \"tracks\": [{\"name\": \"BASS\", \"engine\": "
    "\"bass_octave\", \"follow\": {\"kind\": \"harmony\", \"target\": \"h\"}, \"register\": {\"low\": \"C2\", "
    "\"high\": \"C3\"}}, {\"name\": \"LEAD\", \"engine\": \"contour_arch\", \"follow\": {\"kind\": \"harmony\", "
    "\"target\": \"h\"}, \"register\": {\"low\": \"C4\", \"high\": \"C6\"}}]}";

struct Fail {
    std::string id;
    std::string message;
};

void need(bool cond, const char* id, const std::string& message) {
    if (!cond) {
        throw Fail{id, message};
    }
}

// A reply value the session needs is missing or of the wrong type (a subscript, len() or comparison that raised in
// the old client).
[[noreturn]] void missing(const std::string& what, const JsonValue& in) {
    throw Fail{"E2E-027", "missing or unusable " + what + " in " + mgh::canonical(in).substr(0, 300)};
}

const JsonValue& member(const JsonValue& v, const std::string& key) {
    const JsonValue* m = v.kind == JsonValue::Kind::Object ? v.find(key) : nullptr;
    if (!m) {
        missing("member '" + key + "'", v);
    }
    return *m;
}

const JsonValue& item(const JsonValue& v, std::size_t i) {
    if (v.kind != JsonValue::Kind::Array || i >= v.items.size()) {
        missing("item [" + std::to_string(i) + "]", v);
    }
    return v.items[i];
}

double number(const JsonValue& v) {
    if (v.kind == JsonValue::Kind::Number) {
        return std::strtod(v.text.c_str(), nullptr);
    }
    if (v.kind == JsonValue::Kind::Bool) {
        return v.boolean ? 1.0 : 0.0;
    }
    missing("number", v);
}

bool truthy(const JsonValue* v) {
    if (!v) {
        return false;
    }
    switch (v->kind) {
        case JsonValue::Kind::Null: return false;
        case JsonValue::Kind::Bool: return v->boolean;
        case JsonValue::Kind::Number: return std::strtod(v->text.c_str(), nullptr) != 0.0;
        case JsonValue::Kind::String: return !v->text.empty();
        case JsonValue::Kind::Array: return !v->items.empty();
        case JsonValue::Kind::Object: return !v->members.empty();
    }
    return false;
}

std::size_t length(const JsonValue& v) {
    if (v.kind == JsonValue::Kind::Array) {
        return v.items.size();
    }
    if (v.kind == JsonValue::Kind::Object) {
        return v.members.size();
    }
    if (v.kind == JsonValue::Kind::String) {
        return v.text.size();
    }
    missing("sized value", v);
}

// Python `x in container` for a list (membership) or a str (substring).
bool contains(const JsonValue& container, const std::string& s) {
    if (container.kind == JsonValue::Kind::String) {
        return container.text.find(s) != std::string::npos;
    }
    if (container.kind == JsonValue::Kind::Object) {
        return container.find(s) != nullptr;
    }
    for (const auto& x : container.items) {
        if (x.kind == JsonValue::Kind::String && x.text == s) {
            return true;
        }
    }
    return false;
}

std::string quote(const std::string& s) {
    std::string out = "\"";
    for (const unsigned char c : s) {
        if (c == '"' || c == '\\') {
            out += '\\';
            out += static_cast<char>(c);
        } else if (c < 0x20) {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\u%04x", c);
            out += buf;
        } else {
            out += static_cast<char>(c);
        }
    }
    return out + "\"";
}

std::string lower(std::string s) {
    for (char& c : s) {
        if (c >= 'A' && c <= 'Z') {
            c = static_cast<char>(c - 'A' + 'a');
        }
    }
    return s;
}

// base64.b64decode (non-alphabet characters skipped, as validate=False does).
std::string base64Decode(const std::string& in) {
    auto val = [](char c) -> int {
        if (c >= 'A' && c <= 'Z') return c - 'A';
        if (c >= 'a' && c <= 'z') return c - 'a' + 26;
        if (c >= '0' && c <= '9') return c - '0' + 52;
        if (c == '+') return 62;
        if (c == '/') return 63;
        return -1;
    };
    std::string out;
    unsigned buffer = 0;
    int bits = 0;
    for (const char c : in) {
        if (c == '=') {
            break;
        }
        const int v = val(c);
        if (v < 0) {
            continue;
        }
        buffer = (buffer << 6) | static_cast<unsigned>(v);
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out.push_back(static_cast<char>((buffer >> bits) & 0xFFu));
        }
    }
    return out;
}

fs::path u8path(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }

std::map<std::string, std::string> snapshot(const fs::path& root) {
    std::map<std::string, std::string> out;
    std::error_code ec;
    for (auto it = fs::recursive_directory_iterator(root, ec); !ec && it != fs::recursive_directory_iterator();
         it.increment(ec)) {
        if (it->is_regular_file(ec)) {
            const std::u8string rel = fs::relative(it->path(), root, ec).generic_u8string();
            out[std::string(rel.begin(), rel.end())] = mgh::sha256File(it->path());
        }
    }
    return out;
}

void removeTree(const fs::path& root) {
    std::error_code ec;
    for (auto it = fs::recursive_directory_iterator(root, ec); !ec && it != fs::recursive_directory_iterator();
         it.increment(ec)) {
        fs::permissions(it->path(), fs::perms::owner_write, fs::perm_options::add, ec);
    }
    fs::remove_all(root, ec);
}

struct Step {
    std::string era;
    std::string method;
    std::optional<std::string> tool;
    long long ms = 0;
    bool ok = false;
};

class Client {
public:
    explicit Client(const mgh::RunSpec& spec) : session_(spec) {}
    bool started() const { return session_.started(); }
    mgh::Session& session() { return session_; }
    std::vector<std::string>& lines() { return lines_; }
    const std::vector<Step>& transcript() const { return transcript_; }

    void send(const std::string& text) { session_.writeLine(text); }

    // One request; params is JSON object text (without _meta). Returns the parsed reply.
    JsonValue request(const std::string& method, const std::string& params, bool modern,
                      const std::optional<std::string>& tool = std::nullopt) {
        const int rid = nextId_++;
        std::string p = params;
        if (modern) {
            p = p == "{}" ? std::string("{\"_meta\": ") + kModernMeta + "}"
                          : p.substr(0, p.size() - 1) + ", \"_meta\": " + kModernMeta + "}";
        }
        const auto t0 = std::chrono::steady_clock::now();
        send("{\"jsonrpc\": \"2.0\", \"id\": " + std::to_string(rid) + ", \"method\": " + quote(method) +
             ", \"params\": " + p + "}");
        const auto line = session_.readLine(kReplySeconds);
        need(line.has_value(), "E2E-001", "no reply to " + method + " within 30.0 s while stdin is open");
        lines_.push_back(*line);
        JsonValue reply;
        try {
            reply = mgh::parseJson(*line);
        } catch (const mgh::JsonError& e) {
            throw Fail{"E2E-003", "reply to " + method + " is not JSON: " + e.what()};
        }
        const JsonValue* id = reply.kind == JsonValue::Kind::Object ? reply.find("id") : nullptr;
        need(id && mgh::canonical(*id) == std::to_string(rid), "E2E-002",
             "reply id " + (id ? mgh::canonical(*id) : std::string("None")) + " != " + std::to_string(rid));
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0);
        const JsonValue* result = reply.find("result");
        const bool ok = result && !(result->kind == JsonValue::Kind::Object && truthy(result->find("isError")));
        transcript_.push_back({modern ? "2026-07-28" : "2025-11-25", method, tool, ms.count(), ok});
        return reply;
    }

    JsonValue tool(const std::string& name, const std::string& args, bool modern = false) {
        const JsonValue reply =
            request("tools/call", "{\"name\": " + quote(name) + ", \"arguments\": " + args + "}", modern, name);
        if (const JsonValue* err = reply.find("error")) {
            throw Fail{"E2E-004", name + ": protocol error " + mgh::canonical(*err)};
        }
        const JsonValue& res = member(reply, "result");
        if (res.kind == JsonValue::Kind::Object && truthy(res.find("isError"))) {
            const JsonValue& text = member(item(member(res, "content"), 0), "text");
            throw Fail{"E2E-005", name + ": " + text.text.substr(0, 300)};
        }
        return member(res, "structuredContent");
    }

private:
    mgh::Session session_;
    std::vector<std::string> lines_;
    std::vector<Step> transcript_;
    int nextId_ = 1;
};

std::string findProject(const JsonValue& projects, const char* id) {
    if (projects.kind == JsonValue::Kind::Array) {
        for (const auto& p : projects.items) {
            if (p.kind == JsonValue::Kind::Object && p.find("name") && p.find("name")->text == "study.mgl") {
                return member(p, "project_id").text;
            }
        }
    }
    throw Fail{id, "study.mgl not listed among the projects"};
}

std::string args2(const std::string& sid, const std::string& pid, const std::string& extra = std::string()) {
    return "{\"session_id\": " + quote(sid) + ", \"project_id\": " + quote(pid) + extra + "}";
}

void writeTranscript(const std::string& path, const std::vector<Step>& steps, int calls, int code) {
    std::string t = "{\n \"kind\": \"automated scripted MCP client (not a model)\",\n \"server_args\": [\n  \"--root\",\n"
                    "  \"<temp>\",\n  \"--grant\",\n  \"candidate.write\",\n  \"--grant\",\n  \"export.render\"\n ],\n"
                    " \"steps\": [";
    for (std::size_t i = 0; i < steps.size(); ++i) {
        const Step& s = steps[i];
        t += (i ? ",\n" : "\n");
        t += "  {\n   \"era\": " + quote(s.era) + ",\n   \"method\": " + quote(s.method) +
             ",\n   \"tool\": " + (s.tool ? quote(*s.tool) : std::string("null")) +
             ",\n   \"ms\": " + std::to_string(s.ms) + ",\n   \"ok\": " + (s.ok ? "true" : "false") + "\n  }";
    }
    t += steps.empty() ? "],\n" : "\n ],\n";
    t += " \"tool_calls\": " + std::to_string(calls) + ",\n \"server_exit_code\": " + std::to_string(code) +
         ",\n \"workspace_unchanged\": true\n}\n";
    mgh::writeBytes(u8path(path), t);
}

int session(const std::string& exe, const std::vector<std::string>& program, const std::string& transcriptPath,
            const fs::path& root) {
    mgh::writeBytes(root / "study.mgl", kPlanText);
    const auto before = snapshot(root);
    mgh::RunSpec spec;
    spec.program = exe;
    spec.args = program;
    const std::u8string rootText = root.u8string();
    spec.args.push_back("--root");
    spec.args.push_back(std::string(rootText.begin(), rootText.end()));
    spec.args.insert(spec.args.end(), {"--grant", "candidate.write", "--grant", "export.render"});
    spec.timeoutSeconds = 300;
    Client c(spec);
    try {
        need(c.started(), "E2E-028", "the server did not start: " + exe);

        // --- legacy era (2025-11-25) ---
        const JsonValue init = c.request("initialize",
                                         "{\"protocolVersion\": \"2025-11-25\", \"capabilities\": {}, \"clientInfo\": "
                                         "{\"name\": \"mg-e2e\", \"version\": \"1\"}}",
                                         false);
        const JsonValue& initVersion = member(member(init, "result"), "protocolVersion");
        need(initVersion.text == "2025-11-25", "E2E-006", "initialize answered " + mgh::canonical(init));
        c.send("{\"jsonrpc\": \"2.0\", \"method\": \"notifications/initialized\"}");
        std::set<std::string> tools;
        const JsonValue listed = c.request("tools/list", "{}", false);  // kept alive for the loop (C++20 range-for)
        for (const auto& t : member(member(listed, "result"), "tools").items) {
            tools.insert(member(t, "name").text);
        }
        bool all = true;
        for (const char* n : {"workspace.open_session", "generator.apply", "edit.apply", "export.midi", "workspace.quota"}) {
            all = all && tools.count(n) == 1;
        }
        need(all, "E2E-007", "required tools missing from tools/list");
        const JsonValue guideReply = c.request("resources/read", "{\"uri\": \"midigenesis://guide/mgl/v1\"}", false);
        const std::string guide = member(item(member(member(guideReply, "result"), "contents"), 0), "text").text;
        need(lower(guide).find("mgl") != std::string::npos, "E2E-008", "the MGL guide does not mention mgl");
        const std::string sid = member(c.tool("workspace.open_session", "{}"), "session_id").text;
        const std::string pid =
            findProject(member(c.tool("workspace.list_projects", "{\"session_id\": " + quote(sid) + "}"), "projects"),
                        "E2E-009");
        const JsonValue opened = c.tool("workspace.open_project", args2(sid, pid));
        const std::string rev = mgh::canonical(member(opened, "revision"));
        const JsonValue summary = c.tool("score.summary", args2(sid, pid));
        std::set<std::string> names;
        for (const auto& tr : member(summary, "tracks").items) {
            names.insert(member(tr, "name").text);
        }
        need(names == std::set<std::string>{"BASS", "LEAD"}, "E2E-010",
             "summary tracks " + mgh::canonical(member(summary, "tracks")));
        const JsonValue metrics = c.tool("evaluate.metrics", args2(sid, pid, ", \"limit\": 10"));
        need(number(member(metrics, "total")) >= 100 && length(member(metrics, "items")) == 10, "E2E-011",
             "evaluate.metrics total/items");
        const JsonValue idea = c.tool("harmony.progression",
                                      "{\"seed\": 11, \"bars\": 8, \"style\": \"pop\", \"cadence\": \"authentic\"}");
        need(length(member(idea, "steps")) > 0, "E2E-012", "harmony.progression returned no steps");
        const JsonValue comp = c.tool(
            "generator.apply",
            args2(sid, pid, ", \"base_revision\": " + rev +
                                ", \"track\": \"LEAD\", \"strategy\": \"contour_arch\", \"seed\": 7, \"from_bar\": 1, "
                                "\"to_bar\": 4"));
        const std::string cand1 = member(comp, "candidate_id").text;
        const std::string compRevision = mgh::canonical(member(comp, "revision"));
        const JsonValue cmp = c.tool("evaluate.compare", args2(sid, pid, ", \"candidate_b\": " + quote(cand1)));
        need(cmp.kind == JsonValue::Kind::Object && cmp.find("rows") != nullptr, "E2E-013",
             "evaluate.compare has no rows");
        const std::string patch = "{\"mgl_patch\": 1, \"base_revision\": " + compRevision +
                                  ", \"ops\": [{\"op\": \"adjust_track\", \"track\": \"BASS\", \"transpose\": 2}]}";
        const JsonValue revised =
            c.tool("edit.apply", args2(sid, pid, ", \"candidate_id\": " + quote(cand1) + ", \"patch\": " + quote(patch)));
        const std::string cand2 = member(revised, "candidate_id").text;
        need(mgh::canonical(member(revised, "base_revision")) == compRevision && !truthy(revised.find("project_changed")),
             "E2E-014", "edit.apply base revision or project_changed");
        const JsonValue rsum = c.tool("score.summary", args2(sid, pid, ", \"candidate_id\": " + quote(cand2)));
        need(mgh::canonical(member(rsum, "revision")) == mgh::canonical(member(revised, "revision")), "E2E-015",
             "revision summary names another revision");
        const JsonValue midi = c.tool("export.midi", args2(sid, pid, ", \"candidate_id\": " + quote(cand2)));
        const std::string data = base64Decode(member(midi, "base64").text);
        need(data.substr(0, 4) == "MThd" && mgh::sha256Hex(data) == member(midi, "sha256").text &&
                 static_cast<double>(data.size()) == number(member(midi, "bytes")),
             "E2E-016", "export.midi header, sha256 or size");
        const JsonValue& written = member(member(midi, "provenance"), "written_to_disk");
        need(written.kind == JsonValue::Kind::Bool && !written.boolean, "E2E-017", "export.midi wrote to disk");
        const JsonValue quota = c.tool("workspace.quota", "{\"session_id\": " + quote(sid) + "}");
        need(number(member(member(quota, "session"), "calls_used")) >= 10, "E2E-018", "workspace.quota calls_used");
        const JsonValue audit = c.tool("permissions.status", "{}");
        need(contains(member(audit, "granted"), "candidate.write") && contains(member(audit, "granted"), "export.render") &&
                 number(member(audit, "audit_total")) >= 12,
             "E2E-019", "permissions.status grants or audit_total");
        c.tool("workspace.close_session", "{\"session_id\": " + quote(sid) + "}");

        // --- modern era (2026-07-28) on the same process ---
        const JsonValue disc = c.request("server/discover", "{}", true);
        const JsonValue& dres = member(disc, "result");
        need(contains(member(dres, "supportedVersions"), "2026-07-28") && member(dres, "resultType").text == "complete",
             "E2E-020", "server/discover " + mgh::canonical(dres).substr(0, 300));
        const std::string sid2 = member(c.tool("workspace.open_session", "{}", true), "session_id").text;
        const std::string pid2 = findProject(
            member(c.tool("workspace.list_projects", "{\"session_id\": " + quote(sid2) + "}", true), "projects"),
            "E2E-021");
        c.tool("workspace.open_project", args2(sid2, pid2), true);
        const JsonValue xml = c.tool("export.musicxml", args2(sid2, pid2), true);
        need(member(xml, "xml").text.find("score-partwise") != std::string::npos, "E2E-022",
             "export.musicxml is not score-partwise");
        c.tool("workspace.close_session", "{\"session_id\": " + quote(sid2) + "}", true);

        // --- end of input: the server exits promptly, wrote nothing, kept stdout pure ---
        c.session().closeStdin();
        const int code = c.session().wait(kExitSeconds);
        need(!c.session().timedOut(), "E2E-023", "the server did not exit within 10 s after stdin closed");
        need(code == 0, "E2E-024", "exit " + std::to_string(code));
        std::string rest = c.session().stdoutRest();
        std::size_t start = 0;
        while (start < rest.size()) {
            std::size_t nl = rest.find('\n', start);
            if (nl == std::string::npos) {
                nl = rest.size();
            }
            std::string line = rest.substr(start, nl - start);
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            c.lines().push_back(line);
            start = nl + 1;
        }
        for (const auto& line : c.lines()) {
            bool pure = false;
            try {
                const JsonValue msg = mgh::parseJson(line);
                const JsonValue* v = msg.find("jsonrpc");
                pure = v && v->kind == JsonValue::Kind::String && v->text == "2.0" && msg.find("id") &&
                       ((msg.find("result") != nullptr) != (msg.find("error") != nullptr));
            } catch (const mgh::JsonError&) {
                pure = false;
            }
            need(pure, "E2E-025", line.substr(0, 120));
        }
        need(snapshot(root) == before, "E2E-026", "the workspace root changed");
        int calls = 0;
        for (const auto& s : c.transcript()) {
            calls += s.method == "tools/call" ? 1 : 0;
        }
        if (!transcriptPath.empty()) {
            writeTranscript(transcriptPath, c.transcript(), calls, code);
        }
        std::printf("mcp_end_to_end: OK (%d tool calls in 2 eras, %zu requests, exit 0, workspace unchanged)\n", calls,
                    c.transcript().size());
        std::fflush(stdout);
        return 0;
    } catch (const std::exception& e) {
        std::printf("FAIL: %s\n", e.what());
        std::fflush(stdout);
        return 1;
    } catch (const Fail& f) {
        std::printf("FAIL: %s [%s]\n", f.message.c_str(), f.id.c_str());
        std::fflush(stdout);
        // The server's last 20 stderr lines, as the old client printed them.
        const std::string err = c.session().stderrText();
        std::size_t from = err.size();
        int newlines = 0;
        while (from > 0 && newlines <= 20) {
            --from;
            newlines += err[from] == '\n' ? 1 : 0;
        }
        std::fprintf(stderr, "%s", err.substr(newlines > 20 ? from + 1 : from).c_str());
        return 1;
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(mcp_end_to_end, int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    std::vector<std::string> program;
    if (const auto it = std::find(args.begin(), args.end(), "--program"); it != args.end()) {
        if (it + 1 != args.end()) {
            program.push_back(*(it + 1));
            args.erase(it, it + 2);
        } else {
            args.erase(it);
        }
    }
    if (args.empty()) {
        std::printf("usage: mcp_end_to_end EXE [TRANSCRIPT_JSON] [--program NAME]\n");
        return 2;
    }
    std::random_device rd;
    char suffix[32];
    std::snprintf(suffix, sizeof suffix, "%08x%08x", rd(), rd());
    const fs::path root = fs::temp_directory_path() / (std::string("mg_mcp_e2e_") + suffix);
    std::error_code ec;
    fs::create_directories(root, ec);
    const int rc = session(args[0], program, args.size() > 1 ? args[1] : std::string(), root);
    removeTree(root);
    return rc;
}
