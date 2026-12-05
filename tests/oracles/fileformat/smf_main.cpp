// mg_oracle_smf: independent SMF reader and production-export oracle (MG-861, R6-286; C++ port of the MG-295 oracle).
//   mg_oracle_smf EXPORT_DIR [--project FILE.mgproj] [--lanes LANES.json]
//       "production ok: files=.. notes=.. keyswitches=.. lane_events=.. mismatches=0" (exit 0), or one MISMATCH line per
//       defect and "production FAILED: ..." (exit 1)
//   mg_oracle_smf --dump FILE.mid         reader dump as JSON (same form as the reference oracle's --dump)
//   mg_oracle_smf --self-test             reader self-test on hand-built bytes (folded-in MG-295 harness)
//   mg_oracle_smf --flip-byte FILE N      XOR 0x01 into byte -N of FILE (helper of the negative-control driver)
// Exit codes: 0 agreement, 1 mismatch or failure, 2 usage. Independence rule: standard library only; no product
// library, include directory, header or copied code (governance.oracle_independence).
#include <cstdio>
#include <exception>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "../metric_family/json.h"
#include "production.h"
#include "smf.h"

using namespace oracle;

namespace {

const char* USAGE =
    "usage: mg_oracle_smf EXPORT_DIR [--project FILE.mgproj] [--lanes LANES.json]\n"
    "       mg_oracle_smf --dump FILE.mid | --self-test | --flip-byte FILE OFFSET_FROM_END\n";

std::string hexBytes(const std::string& d) {
    static const char* hex = "0123456789abcdef";
    std::string out;
    for (unsigned char c : d) { out += hex[c >> 4]; out += hex[c & 0xF]; }
    return out;
}

// json.dumps(..., indent=1) of the reference oracle's event dicts.
std::string dumpJson(const SmfFile& f) {
    std::string o = "{\n \"format\": " + std::to_string(f.format) + ",\n \"division\": " + std::to_string(f.division) +
                    ",\n \"tracks\": ";
    if (f.tracks.empty()) return o + "[]\n}";
    o += "[\n";
    for (std::size_t t = 0; t < f.tracks.size(); ++t) {
        const auto& tr = f.tracks[t];
        if (tr.empty()) o += "  []";
        else {
            o += "  [\n";
            for (std::size_t k = 0; k < tr.size(); ++k) {
                const Event& e = tr[k];
                std::vector<std::pair<std::string, std::string>> kv;
                kv.emplace_back("tick", std::to_string(e.tick));
                kv.emplace_back("kind", std::string("\"") + kindName(e.kind) + "\"");
                switch (e.kind) {
                    case EvKind::NoteOn:
                        kv.emplace_back("ch", std::to_string(e.ch)); kv.emplace_back("key", std::to_string(e.key));
                        kv.emplace_back("vel", std::to_string(e.vel)); break;
                    case EvKind::NoteOff:
                        kv.emplace_back("ch", std::to_string(e.ch)); kv.emplace_back("key", std::to_string(e.key)); break;
                    case EvKind::Cc:
                        kv.emplace_back("ch", std::to_string(e.ch)); kv.emplace_back("num", std::to_string(e.num));
                        kv.emplace_back("value", std::to_string(e.value)); break;
                    case EvKind::Poly:
                        kv.emplace_back("ch", std::to_string(e.ch)); kv.emplace_back("key", std::to_string(e.key));
                        kv.emplace_back("value", std::to_string(e.value)); break;
                    case EvKind::Program: case EvKind::Pressure: case EvKind::Bend:
                        kv.emplace_back("ch", std::to_string(e.ch)); kv.emplace_back("value", std::to_string(e.value)); break;
                    case EvKind::Meta:
                        kv.emplace_back("type", std::to_string(e.type));
                        kv.emplace_back("data", "\"" + hexBytes(e.data) + "\""); break;
                    case EvKind::Sysex:
                        kv.emplace_back("data", "\"" + hexBytes(e.data) + "\""); break;
                }
                o += "   {\n";
                for (std::size_t n = 0; n < kv.size(); ++n)
                    o += "    \"" + kv[n].first + "\": " + kv[n].second + (n + 1 < kv.size() ? ",\n" : "\n");
                o += std::string("   }") + (k + 1 < tr.size() ? ",\n" : "\n");
            }
            o += "  ]";
        }
        o += t + 1 < f.tracks.size() ? ",\n" : "\n";
    }
    return o + " ]\n}";
}

// ---------------------------------------------------------------- self-test (folded-in MG-295 harness)
std::string be(std::uint64_t v, int n) {
    std::string s;
    for (int k = n - 1; k >= 0; --k) s += static_cast<char>((v >> (8 * k)) & 0xFF);
    return s;
}
std::string chunk(const std::string& id, const std::string& body) { return id + be(body.size(), 4) + body; }
std::string smf(const std::vector<std::string>& tracks, int fmt = 1, int division = 480) {
    std::string out = chunk("MThd", be(fmt, 2) + be(tracks.size(), 2) + be(division, 2));
    for (const auto& t : tracks) out += chunk("MTrk", t);
    return out;
}
std::string B(std::initializer_list<int> bytes) {
    std::string s;
    for (int b : bytes) s += static_cast<char>(b);
    return s;
}

int selfTest() {
    std::vector<std::string> failures;
    auto check = [&](const std::string& name, bool ok) { if (!ok) failures.push_back(name); };
    const std::string EOT = B({0x00, 0xff, 0x2f, 0x00});
    std::string track = B({0x00, 0x90, 0x3c, 0x64}) + B({0x83, 0x60, 0x3c, 0x00}) + B({0x00, 0xb0, 0x07, 0x64}) +
                        B({0x00, 0xe0, 0x00, 0x40}) + B({0x00, 0xd0, 0x10}) + B({0x00, 0xf0, 0x03, 0x7e, 0x00, 0x09}) +
                        B({0x00, 0xff, 0x03, 0x04}) + "Lead" + B({0x00, 0xc0, 0x05}) + B({0x81, 0x00, 0x80, 0x3c, 0x40}) + EOT;
    std::string data = smf({B({0x00, 0xff, 0x51, 0x03, 0x07, 0xa1, 0x20}) + EOT, track});
    try {
        SmfFile f = parseSmf(data);
        check("division", f.division == 480);
        check("two tracks", f.tracks.size() == 2);
        const auto& ev = f.tracks.at(1);
        Event on;
        on.tick = 0; on.kind = EvKind::NoteOn; on.ch = 0; on.key = 60; on.vel = 100;
        check("note on", ev.size() > 8 && ev[0] == on);
        if (ev.size() > 8) {
            check("running status vel0 is note off at 480", ev[1].kind == EvKind::NoteOff && ev[1].tick == 480);
            check("cc", ev[2].kind == EvKind::Cc && ev[2].num == 7 && ev[2].value == 100);
            check("bend centre", ev[3].kind == EvKind::Bend && ev[3].value == 0);
            check("pressure", ev[4].kind == EvKind::Pressure && ev[4].value == 16);
            check("sysex", ev[5].kind == EvKind::Sysex && ev[5].data == B({0x7e, 0x00, 0x09}));
            check("name", ev[6].kind == EvKind::Meta && ev[6].data == "Lead");
            check("program", ev[7].kind == EvKind::Program && ev[7].value == 5);
            check("two-byte delta", ev[8].tick == 480 + 128);
        }
        auto tl = tempoList(f.tracks.at(0));
        check("tempo", tl.size() == 1 && tl[0] == std::make_pair<std::int64_t, std::int64_t>(0, 500000));
        bool rejected = false;
        try { noteSpans(ev); } catch (const SmfError&) { rejected = true; }
        check("unmatched note-off rejected", rejected);
        std::vector<Event> two(ev.begin(), ev.begin() + 2);
        auto sp = noteSpans(two);
        check("spans", sp.size() == 1 && sp[0] == Span{0, 480, 60, 100});
    } catch (const std::exception& e) {
        failures.push_back(std::string("valid file rejected: ") + e.what());
    }
    std::string bad = "MThx" + data.substr(4);
    std::vector<std::pair<std::string, std::string>> corrupt = {
        {"bad magic", bad},
        {"truncated chunk", data.substr(0, data.size() - 3)},
        {"five-byte vlq", smf({B({0x81, 0x81, 0x81, 0x81, 0x01, 0x90, 0x3c, 0x64}) + EOT})},
        {"missing data byte", smf({B({0x00, 0x90, 0x3c})})},
        {"no running status", smf({B({0x00, 0x3c, 0x64}) + EOT})},
        {"no end of track", smf({B({0x00, 0x90, 0x3c, 0x64})})},
        {"data after eot", smf({EOT + B({0x00, 0x90, 0x3c, 0x64})})},
        {"track count", chunk("MThd", B({0x00, 0x01, 0x00, 0x03, 0x01, 0xe0})) + chunk("MTrk", EOT)},
        {"smpte", smf({EOT}, 1, 0xE728)},
    };
    for (const auto& [name, raw] : corrupt) {
        try {
            parseSmf(raw);
            failures.push_back("corrupt accepted: " + name);
        } catch (const SmfError&) {
        }
    }
    check("round half away +", roundHalfAway(5, 2) == 3);
    check("round half away -", roundHalfAway(-5, 2) == -3);
    check("round down", roundHalfAway(4, 3) == 1);
    JValue lane = parseJson(
        R"({"points": [{"tick": 0, "value": 0}, {"tick": 4, "value": 3}], "interpolation": "linear", "resolution_ticks": 1})");
    auto le = laneEvents(lane, 480, {{0, 4, 4}});
    check("linear lane", le == std::vector<std::pair<std::int64_t, std::int64_t>>{{0, 0}, {1, 1}, {2, 2}, {4, 3}});
    check("bar ticks 3/4", barToTick(2, {{0, 3, 4}}, 480) == 2880);
    JValue amap = parseJson(
        R"({"lead_ticks": 30, "length_ticks": 30, "velocity": 100, "entries": {"normal": {"mode": "keyswitch", "pitch": 24}, "staccato": {"mode": "keyswitch", "pitch": 25}}})");
    auto ex = expectedArticulation({{0, 60, 1}, {480, 62, 1}, {960, 64, 0}, {960, 70, 1}}, amap);
    using KS = std::tuple<std::int64_t, std::int64_t, std::int64_t, std::int64_t>;
    check("keyswitch expectation", ex.keyswitches == std::vector<KS>{{0, 30, 25, 100}, {930, 960, 24, 100}} &&
                                       ex.clamped == 1 && ex.mixed == 1 && ex.ccs.empty());
    if (!failures.empty()) {
        for (const auto& f : failures) std::cout << "FAIL " << f << "\n";
        return 1;
    }
    std::cout << "smf_reader_selftest: OK (" << corrupt.size() << " corrupt inputs rejected)\n";
    return 0;
}

int flipByte(const std::string& path, const std::string& offset) {
    std::string b = readFileBytes(path);
    long long n = std::stoll(offset);
    if (n <= 0 || n > static_cast<long long>(b.size())) {
        std::cerr << "flip-byte: offset " << offset << " outside " << path << "\n";
        return 1;
    }
    b[b.size() - static_cast<std::size_t>(n)] ^= 0x01;
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(b.data(), static_cast<std::streamsize>(b.size()));
    if (!out) {
        std::cerr << "flip-byte: cannot write " << path << "\n";
        return 1;
    }
    std::cout << "flipped byte -" << n << " of " << path << "\n";
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    if (args.size() == 1 && args[0] == "--self-test") return selfTest();
    if (args.size() == 2 && args[0] == "--dump") {
        try {
            std::cout << dumpJson(parseSmf(readFileBytes(args[1]))) << "\n";
            return 0;
        } catch (const std::exception& e) {
            std::cout << "smf dump FAILED: " << e.what() << "\n";
            return 1;
        }
    }
    if (args.size() == 3 && args[0] == "--flip-byte") {
        try {
            return flipByte(args[1], args[2]);
        } catch (const std::exception& e) {
            std::cerr << "flip-byte: " << e.what() << "\n";
            return 1;
        }
    }
    if (args.empty() || args[0].rfind("--", 0) == 0) {
        std::cout << USAGE;
        return 2;
    }
    std::string folder = args[0];
    std::string projectPath, lanesPath;
    for (std::size_t k = 1; k < args.size(); k += 2) {
        if (k + 1 >= args.size()) {
            std::cout << "missing value for " << args[k] << "\n";
            return 2;
        }
        if (args[k] == "--project") projectPath = args[k + 1];
        else if (args[k] == "--lanes") lanesPath = args[k + 1];
        else {
            std::cout << "unknown flag " << args[k] << "\n";
            return 2;
        }
    }
    try {
        JValue project, lanes;
        if (!projectPath.empty()) project = loadProject(projectPath);
        if (!lanesPath.empty()) lanes = parseJson(readFileBytes(lanesPath));
        ProductionResult r = checkExport(folder, projectPath.empty() ? nullptr : &project, lanesPath.empty() ? nullptr : &lanes);
        for (const auto& b : r.bad) std::cout << "MISMATCH " << b << "\n";
        std::cout << "production " << (r.bad.empty() ? "ok" : "FAILED") << ": files=" << (r.files + 1) << " notes=" << r.notes
                  << " keyswitches=" << r.keyswitches << " lane_events=" << r.laneEvents << " mismatches=" << r.bad.size()
                  << "\n";
        return r.bad.empty() ? 0 : 1;
    } catch (const std::exception& e) {
        std::cout << "production FAILED: " << e.what() << "\n";
        return 1;
    }
}
