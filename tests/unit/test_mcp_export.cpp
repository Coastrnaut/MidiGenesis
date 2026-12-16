// MG-195 audio and export tools. Acceptance: no arbitrary file write; explicit confirmation for external export. Every export
// tool is refused unless the user granted export.render when starting the server; with the grant, exports come back as bounded
// content (base64 or text) that equals the library's export of the same score, and the workspace folder is byte-identical before
// and after (no destination argument exists, and no file-writing API is used anywhere in src/mcp). The MusicXML returned here is
// also validated against the MusicXML 4.0 XSD by the CTest mcp.export_musicxml_xsd.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/export/package.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/midi/smf.h"

using namespace mg;
namespace mcp = mg::mcp;
using mgtest::args;

namespace {

const char* kTrio = R"(MGL 1
COMPOSITION "Export trio"
TEMPO 96
KEY G_MAJOR
METER 4/4
SECTION A 4 BARS
HARMONY { G | C | D | G }
TRACK DRUMS { ROLE drums; ENGINE drums_rock }
TRACK BASS { ROLE bass; ENGINE bass_octave; FOLLOW HARMONY; REGISTER G1..G2 }
TRACK LEAD { ROLE lead; ENGINE contour_arch }
)";

const char* kTools[] = {"export.midi", "export.musicxml", "export.audio_preview"};

Json target(const mgtest::McpWorkspaceFixture::Opened& o) { return args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}}); }

Json with(Json j, std::initializer_list<std::pair<const char*, Json>> kv) {
    for (const auto& [k, v] : kv) j[k] = v;
    return j;
}

bool hasCode(const mgtest::ToolCall& r, const char* code) { return r.isError && r.text.find(code) != std::string::npos; }

// Independent RFC 4648 decoder (oracle for the server's encoder).
std::vector<std::uint8_t> b64decode(const std::string& s) {
    auto val = [](char c) -> int {
        if (c >= 'A' && c <= 'Z') return c - 'A';
        if (c >= 'a' && c <= 'z') return c - 'a' + 26;
        if (c >= '0' && c <= '9') return c - '0' + 52;
        if (c == '+') return 62;
        if (c == '/') return 63;
        return -1;
    };
    std::vector<std::uint8_t> out;
    int buf = 0, bits = 0;
    for (char c : s) {
        if (c == '=') break;
        const int v = val(c);
        if (v < 0) return {};
        buf = (buf << 6) | v;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out.push_back(static_cast<std::uint8_t>((buf >> bits) & 0xFF));
        }
    }
    return out;
}

// Every file under `dir` with size and write time.
std::map<std::string, std::string> snapshot(const std::filesystem::path& dir) {
    std::map<std::string, std::string> m;
    for (const auto& e : std::filesystem::recursive_directory_iterator(dir)) {
        std::error_code ec;
        const auto size = e.is_regular_file(ec) ? e.file_size(ec) : 0;
        m[e.path().generic_string()] = std::to_string(size) + "@" + std::to_string(static_cast<long long>(e.last_write_time(ec).time_since_epoch().count()));
    }
    return m;
}

// Oracle of the preview rule (contract rule 5).
audio::Buffer previewOracle(const Composition& c, int seconds) {
    Composition e = c;
    e.sections.clear();
    const Tick end = e.timeMap.secondsToTick(seconds);
    for (auto& t : e.tracks) {
        std::vector<Note> kept;
        for (auto n : t.notes) {
            if (n.start >= end) continue;
            if (n.start + n.duration > end) n.duration = std::max<Tick>(1, end - n.start);
            kept.push_back(n);
        }
        t.notes = kept;
    }
    audio::RenderOptions opt;
    opt.sampleRate = mcp::kPreviewSampleRate;
    opt.tailSeconds = 0.25;
    opt.maxSeconds = seconds + 2.0;
    auto b = audio::render(e, opt).take();
    audio::Buffer mono;
    mono.sampleRate = b.sampleRate;
    mono.channels = 1;
    const std::size_t frames = std::min<std::size_t>(b.frames(), static_cast<std::size_t>(seconds) * static_cast<std::size_t>(b.sampleRate));
    for (std::size_t i = 0; i < frames; ++i) {
        double s = 0;
        for (int ch = 0; ch < b.channels; ++ch) s += b.samples[i * static_cast<std::size_t>(b.channels) + static_cast<std::size_t>(ch)];
        mono.samples.push_back(static_cast<float>(s / b.channels));
    }
    return mono;
}

}  // namespace

class TestMcpExport : public QObject {
    Q_OBJECT
private slots:
    void toolsRegistered();
    void registryClassRules();
    void confirmationRequired();
    void serverGrantPath();
    void tooLargeRefused();
    void noFileWritten();
    void noFileWriteInSource();
    void midiEqualsLibrary();
    void musicXmlEqualsLibrary();
    void previewEqualsLibrary();
    void base64Encoding();
};

void TestMcpExport::toolsRegistered() {
    const auto reg = mcp::builtinRegistry();
    for (const char* name : kTools) {
        const auto* t = reg.find(name);
        QVERIFY2(t, name);
        QCOMPARE(t->sideEffect, mcp::SideEffect::Export);
        QCOMPARE(t->capabilities, (std::vector<std::string>{"export.render", "score.read"}));
        for (unsigned char c : t->title + t->description) QVERIFY2(c < 0x80, name);
        for (const auto& [k, v] : t->inputSchema["properties"].asObject()) {
            (void)v;
            // MG-3591: export.midi's ports and keep_source_routes choose the channel plan; still no destination or path
            QVERIFY2(k == "session_id" || k == "project_id" || k == "candidate_id" || k == "seconds" || k == "include_wav" ||
                         (std::string(name) == "export.midi" && (k == "ports" || k == "keep_source_routes")),
                     k.c_str());
        }
        QVERIFY(!t->inputSchema["additionalProperties"].asBool(true));
        const Json entry = mcp::ToolRegistry::toolListEntry(*t);
        QVERIFY(entry["annotations"]["readOnlyHint"].asBool());
        QVERIFY(entry["annotations"]["idempotentHint"].asBool());
        QVERIFY(!entry["annotations"]["destructiveHint"].asBool(true));
        QVERIFY(!entry["annotations"]["openWorldHint"].asBool(true));
        QCOMPARE(entry["_meta"]["io.midigenesis/sideEffect"].asString(), std::string("export"));
    }
}

void TestMcpExport::registryClassRules() {
    const auto reg = mcp::builtinRegistry();
    mcp::ToolSpec s = *reg.find("export.midi");
    mcp::ToolRegistry r;
    s.name = "x.read_only_export";
    s.sideEffect = mcp::SideEffect::ReadOnly;
    auto a = r.add(s);
    QVERIFY(!a.ok() && a.error().code == "mcp.registry.side_effect_mismatch");
    s.sideEffect = mcp::SideEffect::Export;
    s.capabilities = {"score.read"};
    auto b = r.add(s);
    QVERIFY(!b.ok() && b.error().code == "mcp.registry.side_effect_mismatch");
    s.capabilities = {"export.render", "candidate.write"};
    auto c = r.add(s);
    QVERIFY(!c.ok() && c.error().code == "mcp.registry.side_effect_mismatch");
    QCOMPARE(r.size(), std::size_t{0});
    QVERIFY(std::find(mcp::capabilitySet().begin(), mcp::capabilitySet().end(), "export.render") != mcp::capabilitySet().end());
}

void TestMcpExport::confirmationRequired() {
    mgtest::McpWorkspaceFixture f({{"trio.mgl", kTrio}});
    const auto o = f.open("trio.mgl");
    // default: the user has not granted export
    for (const char* name : kTools) {
        auto r = f.call(name, target(o));
        QVERIFY2(hasCode(r, "mcp.export.not_confirmed"), name);
        QVERIFY(r.text.find("--grant export.render") != std::string::npos);
        // refused before anything else: even an unknown session gets the confirmation refusal
        auto u = f.call(name, args({{"session_id", Json("s_" + std::string(32, '0'))}, {"project_id", Json(o.project)}}));
        QVERIFY2(hasCode(u, "mcp.export.not_confirmed"), name);
    }
    QVERIFY(hasCode(f.call("export.lanes", with(target(o), {{"layout", Json("general-14")}})), "mcp.export.not_confirmed"));
    f.setExportAllowed(true);
    for (const char* name : kTools) {
        auto r = f.call(name, target(o));
        QVERIFY2(!r.isError, r.text.c_str());
        QVERIFY(!r.structured["provenance"]["written_to_disk"].asBool(true));
    }
}

void TestMcpExport::serverGrantPath() {
    mgtest::McpWorkspaceFixture f({{"trio.mgl", kTrio}});
    const auto o = f.open("trio.mgl");
    auto callThrough = [&](bool grant) {
        mcp::ServerOptions opts;
        opts.workspace = f.ws();
        if (grant) (void)opts.permissions.grantFromLaunch("export.render");
        mcp::McpServer server(mcp::builtinRegistry(), opts);
        Json meta = Json::object();
        meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
        meta[mcp::kMetaClientCapabilities] = Json::object();
        Json params = args({{"name", Json("export.midi")}, {"arguments", target(o)}, {"_meta", meta}});
        Json req = args({{"jsonrpc", Json("2.0")}, {"id", Json(1)}, {"method", Json("tools/call")}, {"params", params}});
        return *server.handle(req);
    };
    const Json denied = callThrough(false);
    QVERIFY(denied["result"]["isError"].asBool());
    QVERIFY(denied["result"]["content"].asArray()[0]["text"].asString().find("mcp.permission.denied: export.midi needs export.render") != std::string::npos);
    QVERIFY(!denied["result"].contains("structuredContent"));
    const Json allowed = callThrough(true);
    QVERIFY2(!allowed["result"]["isError"].asBool(true), allowed.dump().substr(0, 400).c_str());
    QVERIFY(allowed["result"]["structuredContent"]["bytes"].asInt() > 0);
}

void TestMcpExport::tooLargeRefused() {
    mgtest::McpWorkspaceFixture f({{"long.mgl", R"(MGL 1
COMPOSITION "Long export"
TEMPO 120
KEY C_MAJOR
METER 4/4
SECTION A 160 BARS
HARMONY { C | F | G | C }
TRACK ARP { ROLE arpeggio; ENGINE arp_up }
TRACK LEAD { ROLE lead; ENGINE contour_arch }
)"}});
    f.setExportAllowed(true);
    const auto o = f.open("long.mgl");
    const auto lib = exporter::toMusicXml(f.ws()->session(o.session)->open.at(o.project).project.score).take();
    QVERIFY2(lib.xml.size() > mcp::kMaxExportBytes, std::to_string(lib.xml.size()).c_str());
    auto r = f.call("export.musicxml", target(o));
    QVERIFY(hasCode(r, "mcp.export.too_large"));
    QVERIFY(!r.structured.contains("xml"));
}

void TestMcpExport::noFileWritten() {
    mgtest::McpWorkspaceFixture f({{"trio.mgl", kTrio}, {"sub/small.mgl", mgtest::kSmallPlan}});
    f.setExportAllowed(true);
    const auto o = f.open("trio.mgl");
    const auto before = snapshot(f.base());
    for (const char* name : kTools) {
        QVERIFY(!f.call(name, target(o)).isError);
        // no destination of any kind can be passed
        QVERIFY(f.call(name, with(target(o), {{"path", Json("C:/Windows/x.mid")}})).isError);
        QVERIFY(f.call(name, with(target(o), {{"destination", Json("out.mid")}})).isError);
        QVERIFY(f.call(name, with(target(o), {{"file", Json("../escape.mid")}})).isError);
    }
    QVERIFY(!f.call("export.audio_preview", with(target(o), {{"seconds", Json(2)}, {"include_wav", Json(true)}})).isError);
    // MG-3540: the lane export gives content too, and takes no destination.
    const Json onLanes = with(target(o), {{"layout", Json("industrial-26")}});
    const auto lanes = f.call("export.lanes", onLanes);
    QVERIFY2(!lanes.isError, lanes.text.c_str());
    const auto file = midi::readSmf(b64decode(lanes.structured["base64"].asString()));
    QVERIFY(file.ok());
    QCOMPARE(static_cast<int>(file.value().tracks.size()), static_cast<int>(lanes.structured["tracks"].asInt()) + 1);
    QVERIFY(f.call("export.lanes", with(onLanes, {{"path", Json("C:/Windows/x.mid")}})).isError);
    QVERIFY(hasCode(f.call("export.lanes", with(onLanes, {{"layout", Json("no-such-layout")}})), "layout.unknown"));
    QCOMPARE(snapshot(f.base()), before);
    // names and capabilities carry no file or path wording
    for (const auto* t : f.registry().tools()) {
        QVERIFY(!mcp::containsForbiddenToken(t->name));
        for (const auto& c : t->capabilities) QVERIFY(!mcp::containsForbiddenToken(c));
    }
}

void TestMcpExport::noFileWriteInSource() {
    namespace fs = std::filesystem;
    const fs::path dir = fs::path(MG_DOCS_DIR).parent_path() / "src" / "mcp";
    const char* banned[] = {"ofstream", "fopen", "_wfopen", "CreateFile", "writeFileAtomic", "renderWav", "exportBundle", "fs::create_director",
                            "fs::rename", "fs::remove", "fs::copy", "filesystem::remove", "filesystem::rename", "std::fstream", "fwrite"};
    int scanned = 0;
    // MG-1030: the mg_mcp sources sit in src/mcp, src/mcp/tools and src/mcp/protocol (src/mcp/studio is mg_studio_cli).
    std::vector<fs::path> files;
    for (const fs::path& d : {dir, dir / "tools", dir / "protocol"})
        for (const auto& e : fs::directory_iterator(d)) files.push_back(e.path());
    for (const auto& path : files) {
        if (path.extension() != ".cpp" && path.extension() != ".h") continue;
        std::ifstream in(path, std::ios::binary);
        std::stringstream ss;
        ss << in.rdbuf();
        const std::string text = ss.str();
        ++scanned;
        for (const char* b : banned) {
            // main.cpp writes protocol lines to stdout (fwrite on stdout), never to a file
            if (path.filename() == "main.cpp" && std::string(b) == "fwrite") continue;
            QVERIFY2(text.find(b) == std::string::npos, (path.filename().string() + " uses " + b).c_str());
        }
    }
    QVERIFY(scanned >= 20);
}

void TestMcpExport::midiEqualsLibrary() {
    mgtest::McpWorkspaceFixture f({{"trio.mgl", kTrio}});
    f.setExportAllowed(true);
    const auto o = f.open("trio.mgl");
    auto r = f.call("export.midi", target(o));
    QVERIFY2(!r.isError, r.text.c_str());
    const auto& score = f.ws()->session(o.session)->open.at(o.project).project.score;
    const auto expected = midi::writeSmf(midi::compositionToSmf(score));
    const auto got = b64decode(r.structured["base64"].asString());
    QVERIFY(got == expected);
    QCOMPARE(r.structured["bytes"].asInt(), static_cast<std::int64_t>(expected.size()));
    QCOMPARE(r.structured["sha256"].asString(), sha256Hex(expected));
    QCOMPARE(r.structured["provenance"]["revision"].asString(), o.revision);
    QCOMPARE(r.structured["provenance"]["source"].asString(), std::string("project"));
    QVERIFY(midi::readSmf(got).ok());
    // a candidate exports its own score
    const std::string p = R"({"mgl_patch":1,"base_revision":")" + o.revision + R"(","ops":[{"op":"adjust_track","track":"BASS","transpose":3}]})";
    auto c = f.call("edit.apply", with(target(o), {{"patch", Json(p)}}));
    QVERIFY(!c.isError);
    auto rc = f.call("export.midi", with(target(o), {{"candidate_id", c.structured["candidate_id"]}}));
    QVERIFY(!rc.isError);
    const auto& cs = f.ws()->session(o.session)->candidates.at(c.structured["candidate_id"].asString()).project.score;
    QVERIFY(b64decode(rc.structured["base64"].asString()) == midi::writeSmf(midi::compositionToSmf(cs)));
    QVERIFY(rc.structured["sha256"].asString() != r.structured["sha256"].asString());
    QCOMPARE(rc.structured["provenance"]["source"].asString(), std::string("candidate"));
    QVERIFY(hasCode(f.call("export.midi", with(target(o), {{"candidate_id", Json("c_" + std::string(32, 'b'))}})), "mcp.workspace.unknown_candidate"));
}

void TestMcpExport::musicXmlEqualsLibrary() {
    mgtest::McpWorkspaceFixture f({{"trio.mgl", kTrio}});
    f.setExportAllowed(true);
    const auto o = f.open("trio.mgl");
    auto r = f.call("export.musicxml", target(o));
    QVERIFY2(!r.isError, r.text.c_str());
    const auto lib = exporter::toMusicXml(f.ws()->session(o.session)->open.at(o.project).project.score).take();
    QCOMPARE(r.structured["xml"].asString(), lib.xml);
    QCOMPARE(r.structured["parts"].asInt(), static_cast<std::int64_t>(lib.parts));
    QCOMPARE(r.structured["measures"].asInt(), static_cast<std::int64_t>(lib.measures));
    QCOMPARE(r.structured["sha256"].asString(), sha256Hex(lib.xml));
    QVERIFY(r.structured["unsupported"].size() >= 1);  // the drum part
    QCOMPARE(r.structured["structure_issues"].size(), std::size_t{0});
    QVERIFY(r.structured["xml"].asString().find("<score-partwise version=\"4.0\">") != std::string::npos);
}

void TestMcpExport::previewEqualsLibrary() {
    mgtest::McpWorkspaceFixture f({{"trio.mgl", kTrio}});
    f.setExportAllowed(true);
    const auto o = f.open("trio.mgl");
    auto r = f.call("export.audio_preview", with(target(o), {{"seconds", Json(4)}}));
    QVERIFY2(!r.isError, r.text.c_str());
    const auto mono = previewOracle(f.ws()->session(o.session)->open.at(o.project).project.score, 4);
    audio::Buffer dual;  // describe() reads interleaved stereo frames
    dual.sampleRate = mono.sampleRate;
    for (float s : mono.samples) { dual.samples.push_back(s); dual.samples.push_back(s); }
    const auto d = audio::describe(dual);
    QCOMPARE(r.structured["renderer"].asString(), std::string(audio::kInstrumentSetId));
    QCOMPARE(r.structured["sample_rate"].asInt(), std::int64_t{16000});
    QCOMPARE(r.structured["channels"].asInt(), std::int64_t{1});
    QCOMPARE(r.structured["frames"].asInt(), static_cast<std::int64_t>(mono.frames()));
    QVERIFY(std::abs(r.structured["peak_dbfs"].asDouble() - d.peakDbfs) < 1e-9);
    QVERIFY(std::abs(r.structured["rms_dbfs"].asDouble() - d.rmsDbfs) < 1e-9);
    QCOMPARE(r.structured["onsets"].asInt(), static_cast<std::int64_t>(d.onsetsSeconds.size()));
    QVERIFY(r.structured["peak_dbfs"].asDouble() > -60.0);
    QVERIFY(!r.structured.contains("wav"));
    // short WAV clip decodes to the reported frames
    auto w = f.call("export.audio_preview", with(target(o), {{"seconds", Json(3)}, {"include_wav", Json(true)}}));
    QVERIFY2(!w.isError, w.text.c_str());
    const auto wav = b64decode(w.structured["wav"]["base64"].asString());
    QCOMPARE(w.structured["wav"]["sha256"].asString(), sha256Hex(wav));
    auto info = audio::parseWav(wav);
    QVERIFY(info.ok());
    QCOMPARE(info.value().sampleRate, 16000);
    QCOMPARE(info.value().channels, 1);
    QCOMPARE(static_cast<std::int64_t>(info.value().frames), w.structured["frames"].asInt());
    QVERIFY(hasCode(f.call("export.audio_preview", with(target(o), {{"seconds", Json(4)}, {"include_wav", Json(true)}})), "mcp.export.too_large"));
    QVERIFY(f.call("export.audio_preview", with(target(o), {{"seconds", Json(0)}})).isError);
    QVERIFY(f.call("export.audio_preview", with(target(o), {{"seconds", Json(31)}})).isError);
    // silent window: rest-only plan
    mgtest::McpWorkspaceFixture g({{"rest.mgl", R"(MGL 1
COMPOSITION "Silence"
TEMPO 120
KEY C_MAJOR
METER 4/4
SECTION A 2 BARS
SECTION B 2 BARS
TRACK LEAD { ROLE lead; ENGINE contour_arch; SECTIONS B }
)"}});
    g.setExportAllowed(true);
    const auto q = g.open("rest.mgl");
    auto s = g.call("export.audio_preview", with(target(q), {{"seconds", Json(1)}}));
    QVERIFY2(!s.isError, s.text.c_str());
    QVERIFY(s.structured["peak_dbfs"].asDouble() <= -119.0);
    QCOMPARE(s.structured["onsets"].asInt(), std::int64_t{0});
}

void TestMcpExport::base64Encoding() {
    // RFC 4648 section 10 test vectors
    const std::pair<const char*, const char*> v[] = {{"", ""}, {"f", "Zg=="}, {"fo", "Zm8="}, {"foo", "Zm9v"}, {"foob", "Zm9vYg=="},
                                                     {"fooba", "Zm9vYmE="}, {"foobar", "Zm9vYmFy"}};
    for (const auto& [in, out] : v) {
        const std::string s(in);
        QCOMPARE(mcp::base64Encode(std::vector<std::uint8_t>(s.begin(), s.end())), std::string(out));
    }
}

MG_QTEST_GUILESS_MAIN(test_mcp_export, TestMcpExport)
#include "test_mcp_export.moc"
