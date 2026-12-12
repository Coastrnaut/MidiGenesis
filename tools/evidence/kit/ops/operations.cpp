// MG-1043: the first kit operations.
//   generate_strategy/1  the existing strategy registry (GeneratorRegistry::builtin()), seed substream named by the
//                        attempt id, catalog fixture context; params strategy (required), role, bars (1-64, default
//                        4), param.<name> integer strategy parameters. Output song.mid (SMF export V3).
//   null_base/1 (M4)     the brief's base song unchanged: brief.base_notes [[pitch, start, duration], ...] as base.mid.
//   cli_export/1         a child process: --studio EXE (command line only) with params.args then `--out <work dir>`,
//                        through the bounded process helper (runTimed, mg_evidence_poll); timeout params.timeout_s
//                        (default 300, at most 900). Output: the one file the child wrote in its work folder.
//   mock_reply/1         one request through the transport seam; the spy's canned reply in mode mock (labelled mock).
#include "registry.h"

#include "../kit.h"
#include "files.h"
#include "proc.h"
#include "secret.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/midi/smf.h"

#include <cstdlib>
#include <filesystem>
#include <sstream>

namespace mgevidence::kit {

namespace {

OpOutcome fail(const std::string& code, const std::string& message) {
    OpOutcome o;
    o.status = "failed";
    o.code = code;
    o.message = message;
    return o;
}

std::string smfBytes(const mg::Composition& c) {
    const auto bytes = mg::midi::writeSmf(mg::midi::compositionToSmf(c));
    return std::string(bytes.begin(), bytes.end());
}

std::string envValue(const char* name) {
    const char* v = std::getenv(name);  // used for redaction only, never for modes, paths or executables
    return v ? std::string(v) : std::string();
}

void replaceAll(std::string& s, const std::string& from, const std::string& to) {
    if (from.empty()) return;
    for (std::size_t p = s.find(from); p != std::string::npos; p = s.find(from, p + to.size())) s.replace(p, from.size(), to);
}

}  // namespace

// The evidence redaction of a child's stderr line: secret-like words, the user's home folder and the host name are
// replaced; the line is cut to 300 characters.
std::string redactLine(std::string line) {
    for (const char* home : {"USERPROFILE", "HOME"}) {
        std::string h = envValue(home);
        replaceAll(line, h, "~");
        for (auto& c : h)
            if (c == '\\') c = '/';
        replaceAll(line, h, "~");
    }
    for (const char* host : {"COMPUTERNAME", "HOSTNAME"}) replaceAll(line, envValue(host), "[host]");
    std::istringstream words(line);
    std::string w, out;
    while (words >> w) {
        if (secretLike({w})) w = "[redacted]";
        out += (out.empty() ? "" : " ") + w;
    }
    if (out.size() > 300) out.resize(300);
    return out;
}

OpOutcome opGenerateStrategy(const OpContext& c) {
    const auto& reg = mg::gen::GeneratorRegistry::builtin();
    const std::string id = c.params["strategy"].asString();
    if (id.empty()) return fail("evidence.kit.param", "generate_strategy needs params.strategy");
    if (!reg.contains(id)) return fail("registry.unknown", "unknown strategy " + id);
    mg::gen::StrategyInput in;
    in.ctx = mg::gen::catalogFixtureContext();
    in.bars = 4;
    for (const auto& [k, v] : c.params.asObject()) {
        if (k == "strategy") continue;
        if (k == "role") {
            auto r = mg::roleFromName(v.asString());
            if (!r.ok()) return fail(r.error().code, r.error().message);
            in.role = r.value();
        } else if (k == "bars") {
            if (!v.isInt() || v.asInt() < 1 || v.asInt() > 64) return fail("evidence.kit.param", "bars must be an integer 1-64");
            in.bars = static_cast<int>(v.asInt());
        } else if (k.rfind("param.", 0) == 0) {
            if (!v.isInt()) return fail("evidence.kit.param", k + " must be an integer");
            in.params[k.substr(6)] = static_cast<double>(v.asInt());
        } else {
            return fail("evidence.kit.param", "generate_strategy has no parameter " + k);
        }
    }
    const mg::RandomStream stream = mg::RandomStream(c.seed).substream(c.attemptId);
    auto notes = reg.run(id, in, stream);
    if (!notes.ok()) return fail(notes.error().code, notes.error().message);
    mg::Composition song;
    song.title = c.attemptId;
    song.timeMap = in.ctx.timeMap;
    song.key = in.ctx.key;
    song.chords = in.ctx.chords;
    mg::Track t;
    t.id = song.allocateId();
    t.name = id;
    t.role = in.role;
    t.engine = id;
    t.notes = notes.value();
    for (auto& n : t.notes) n.id = song.allocateId();
    song.tracks.push_back(t);
    OpOutcome o;
    o.artifactName = "song.mid";
    o.artifact = smfBytes(song);
    return o;
}

OpOutcome opNullBase(const OpContext& c) {
    mg::Composition song;
    song.title = c.attemptId;
    mg::Track t;
    t.id = song.allocateId();
    t.name = "base";
    const mg::Json& base = c.brief["base_notes"];
    if (!base.isNull() && !base.isArray()) return fail("evidence.kit.param", "brief.base_notes must be a list");
    if (base.isArray()) {
        for (const auto& n : base.asArray()) {
            if (!n.isArray() || n.size() != 3 || !n.asArray()[0].isInt() || !n.asArray()[1].isInt() || !n.asArray()[2].isInt())
                return fail("evidence.kit.param", "each base note is [pitch, start, duration]");
            mg::Note note;
            note.id = song.allocateId();
            note.pitch = static_cast<int>(n.asArray()[0].asInt());
            note.start = n.asArray()[1].asInt();
            note.duration = n.asArray()[2].asInt();
            if (note.pitch < 0 || note.pitch > 127 || note.start < 0 || note.duration < 1)
                return fail("evidence.kit.param", "a base note is out of range");
            t.notes.push_back(note);
        }
    }
    song.tracks.push_back(t);
    OpOutcome o;
    o.artifactName = "base.mid";
    o.artifact = smfBytes(song);
    return o;
}

OpOutcome opCliExport(const OpContext& c) {
    if (c.studio.empty()) return fail("evidence.kit.studio_missing", "cli_export needs --studio EXE on the command line");
    std::int64_t timeout = 300;
    std::vector<std::string> argv = {c.studio};
    for (const auto& [k, v] : c.params.asObject()) {
        if (k == "timeout_s") {
            if (!v.isInt() || v.asInt() < 1 || v.asInt() > 900) return fail("evidence.kit.param", "timeout_s must be 1-900");
            timeout = v.asInt();
        } else if (k == "args") {
            if (!v.isArray()) return fail("evidence.kit.param", "args must be a list of strings");
            for (const auto& a : v.asArray()) {
                if (!a.isString()) return fail("evidence.kit.param", "args must be a list of strings");
                argv.push_back(a.asString());
            }
        } else {
            return fail("evidence.kit.param", "cli_export has no parameter " + k);
        }
    }
    argv.push_back("--out");
    argv.push_back(pathToUtf8(c.workDir));
    const TimedResult r = runTimed(argv, c.workDir, static_cast<double>(timeout));
    OpOutcome o;
    o.layer = "child";
    o.processesStarted = 1;
    std::error_code ec;
    if (!r.started) {
        o.status = "failed";
        o.code = "evidence.kit.child_start";
        o.message = redactLine(r.startError);
        return o;
    }
    if (!r.exit) {
        for (const auto& e : std::filesystem::directory_iterator(c.workDir, ec)) std::filesystem::remove_all(e.path(), ec);
        o.status = "timeout";
        o.code = "evidence.kit.timeout";
        o.message = "the child ran past " + std::to_string(timeout) + " s and was stopped; partial output removed";
        return o;
    }
    if (*r.exit != 0) {
        std::string last;
        std::istringstream lines(r.err);
        for (std::string l; std::getline(lines, l);) {
            if (!l.empty() && l.back() == '\r') l.pop_back();
            if (!l.empty()) last = l;
        }
        o.status = "child_failed";
        o.code = "evidence.kit.child_failed";
        o.exitCode = *r.exit;
        o.message = "exit " + std::to_string(*r.exit) + ": " + redactLine(last);
        return o;
    }
    std::vector<std::filesystem::path> files;
    for (const auto& e : std::filesystem::recursive_directory_iterator(c.workDir, ec))
        if (e.is_regular_file()) files.push_back(e.path());
    if (files.size() != 1) return fail("evidence.kit.export_count", "the child wrote " + std::to_string(files.size()) + " files, expected 1");
    const auto bytes = readBytes(files[0]);
    if (!bytes) return fail("evidence.io.read", "cannot read the exported file");
    o.artifactName = pathToUtf8(files[0].filename());
    o.artifact = *bytes;
    std::filesystem::remove(files[0], ec);
    return o;
}

OpOutcome opMockReply(const OpContext& c) {
    const auto reply = c.transport->send(c.attemptId);
    if (!reply) return fail("evidence.kit.transport_refused", "the transport spy answers only in mode mock (mode " + c.mode + ")");
    OpOutcome o;
    o.artifactName = "reply.txt";
    o.artifact = *reply;
    o.mock = true;
    return o;
}

}  // namespace mgevidence::kit
