// MG-1092 US5 (R8F40-MAL): malformed SMF, MGL and JSON inputs - every truncation of a small valid sample, 256 seeded
// single-bit flips and hand-written cases (oversized declared lengths, deep nesting, invalid UTF-8, NUL bytes) - each
// end in a typed error or a valid result within 2 s, never a crash. A crash ends this process and fails the test; an
// endless loop is caught by the test's CTest timeout. Declared lengths far beyond the input must not allocate their
// declared size (process peak memory growth stays under 256 MiB).
#include <algorithm>
#include <cstdint>
#include <exception>
#include <chrono>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/random.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/midi/smf.h"
#include "rel_support.h"

namespace mgrel {
namespace {

constexpr double kBoundMs = 2000.0;
constexpr int kFlips = 256;

struct Tally {
    long long inputs = 0, typedErrors = 0, valid = 0, untyped = 0, slow = 0;
    double slowestMs = 0;
    std::string slowestName;
};

// Runs one parse; `fn` returns "" for a valid result or the typed error code (non-empty) of a refusal.
void runOne(Tally& t, const std::string& name, const std::function<std::string()>& fn) {
    ++t.inputs;
    const auto t0 = std::chrono::steady_clock::now();
    std::string code;
    try {
        code = fn();
    } catch (const std::exception& e) {
        expect(false, name + ": exception escaped the reader: " + e.what());
        return;
    } catch (...) {
        expect(false, name + ": unknown exception escaped the reader");
        return;
    }
    const double ms = msSince(t0);
    if (ms > t.slowestMs) {
        t.slowestMs = ms;
        t.slowestName = name;
    }
    if (ms > kBoundMs) {
        ++t.slow;
        expect(false, name + ": took " + std::to_string(ms) + " ms (bound 2000 ms)");
    }
    if (code.empty()) ++t.valid;
    else if (code == "<untyped>") {
        ++t.untyped;
        expect(false, name + ": refused without a typed code");
    } else ++t.typedErrors;
}

// `least`: the fewest inputs of this format. The three formats run as three tests; together their least numbers are the 1,000 of SC-005.
void report(const Tally& t, const char* format, int least) {
    expect(t.inputs >= least, std::string(format) + ": at least " + std::to_string(least) + " inputs, got " + std::to_string(t.inputs));
    note("format", format);
    note("seed", "1092");
    count("inputs", t.inputs);
    count("typed_errors", t.typedErrors);
    count("valid", t.valid);
    count("untyped", t.untyped);
    count("over_bound", t.slow);
    count("slowest_ms", static_cast<long long>(t.slowestMs));
    note("slowest_input", t.slowestName);
}

template <class Bytes>
std::vector<std::pair<std::string, Bytes>> derived(const Bytes& sample, std::uint64_t seed) {
    std::vector<std::pair<std::string, Bytes>> out;
    for (std::size_t n = 0; n < sample.size(); ++n) out.push_back({"truncate@" + std::to_string(n), Bytes(sample.begin(), sample.begin() + static_cast<std::ptrdiff_t>(n))});
    mg::RandomStream rng(seed);
    for (int i = 0; i < kFlips && !sample.empty(); ++i) {
        Bytes b = sample;
        const std::size_t pos = static_cast<std::size_t>(rng.below(b.size()));
        const int bit = static_cast<int>(rng.below(8));
        b[pos] = static_cast<typename Bytes::value_type>(static_cast<unsigned char>(b[pos]) ^ (1u << bit));
        out.push_back({"flip@" + std::to_string(pos) + "." + std::to_string(bit), b});
    }
    return out;
}

std::int64_t peakPrivate() {
    const auto m = mg::platform::processMemory();
    return m.ok ? m.peakPrivateBytes : 0;
}

// ---- SMF --------------------------------------------------------------------------------------------------------------
using Bytes = std::vector<std::uint8_t>;
void be32(Bytes& b, std::uint32_t v) { for (int s = 24; s >= 0; s -= 8) b.push_back(static_cast<std::uint8_t>(v >> s)); }
void be16(Bytes& b, std::uint16_t v) { b.push_back(static_cast<std::uint8_t>(v >> 8)); b.push_back(static_cast<std::uint8_t>(v)); }
Bytes header(std::uint32_t len, std::uint16_t fmt, std::uint16_t ntrks, std::uint16_t div) {
    Bytes b = {'M', 'T', 'h', 'd'};
    be32(b, len);
    be16(b, fmt);
    be16(b, ntrks);
    be16(b, div);
    return b;
}
Bytes withTrack(Bytes b, const Bytes& events, std::optional<std::uint32_t> declared = std::nullopt) {
    b.insert(b.end(), {'M', 'T', 'r', 'k'});
    be32(b, declared ? *declared : static_cast<std::uint32_t>(events.size()));
    b.insert(b.end(), events.begin(), events.end());
    return b;
}
const Bytes kEot = {0x00, 0xFF, 0x2F, 0x00};

std::string smfOutcome(const Bytes& b) {
    auto f = mg::midi::readSmf(b);
    if (!f.ok()) return f.error().code.empty() ? "<untyped>" : f.error().code;
    mg::midi::ImportReport rep;
    auto c = mg::midi::smfToComposition(f.value(), rep);
    if (!c.ok()) return c.error().code.empty() ? "<untyped>" : c.error().code;
    return "";
}

// ---- JSON / MGL -----------------------------------------------------------------------------------------------------
std::string jsonOutcome(const std::string& s, const mg::Json::Limits& limits) {
    auto j = mg::Json::parse(s, limits);
    if (!j.ok()) return j.error().code.empty() ? "<untyped>" : j.error().code;
    return "";
}

std::string mglOutcome(const std::string& s) {
    auto r = mg::mgl::parseText(s);
    if (r.ok()) return "";
    if (r.diagnostics.empty()) return "<untyped>";
    return r.diagnostics.front().code.empty() ? "<untyped>" : r.diagnostics.front().code;
}

}  // namespace

void malformedSmf() {
    Tally t;
    const Bytes sample = mg::midi::writeSmf(mg::midi::compositionToSmf(revisionSong(7)));
    count("sample_bytes", static_cast<long long>(sample.size()));
    runOne(t, "sample", [&] { return smfOutcome(sample); });
    expect(t.valid == 1, "the valid sample reads");
    for (const auto& [name, b] : derived(sample, 1092)) runOne(t, name, [&, bb = b] { return smfOutcome(bb); });
    const std::int64_t peak0 = peakPrivate();
    std::vector<std::pair<std::string, Bytes>> hand = {
        {"empty", {}},
        {"bad_magic", [] { Bytes b = header(6, 0, 1, 96); b[3] = 'x'; return withTrack(b, kEot); }()},
        {"header_len_0", withTrack(header(0, 0, 1, 96), kEot)},
        {"header_len_huge", withTrack(header(0xFFFFFFFFu, 0, 1, 96), kEot)},
        {"ntrks_0", withTrack(header(6, 1, 0, 96), kEot)},
        {"ntrks_65535", withTrack(header(6, 1, 65535, 96), kEot)},
        {"division_0", withTrack(header(6, 0, 1, 0), kEot)},
        {"track_len_4GiB", withTrack(header(6, 0, 1, 96), kEot, 0xFFFFFFFFu)},
        {"track_len_beyond_end", withTrack(header(6, 0, 1, 96), kEot, 4096)},
        {"vlq_5_bytes", withTrack(header(6, 0, 1, 96), {0xFF, 0xFF, 0xFF, 0xFF, 0x7F, 0x90, 60, 100, 0x00, 0xFF, 0x2F, 0x00})},
        {"running_status_without_status", withTrack(header(6, 0, 1, 96), {0x00, 60, 100, 0x00, 0xFF, 0x2F, 0x00})},
        {"meta_len_beyond_end", withTrack(header(6, 0, 1, 96), {0x00, 0xFF, 0x01, 0x8F, 0xFF, 0xFF, 0x7F, 'a'})},
        {"sysex_len_huge", withTrack(header(6, 0, 1, 96), {0x00, 0xF0, 0xFF, 0xFF, 0xFF, 0x7F, 0x01, 0xF7})},
        {"tempo_len_0", withTrack(header(6, 0, 1, 96), {0x00, 0xFF, 0x51, 0x00, 0x00, 0xFF, 0x2F, 0x00})},
        {"note_on_no_eot", withTrack(header(6, 0, 1, 96), {0x00, 0x90, 60, 100})},
        {"many_tracks_declared_one_present", withTrack(header(6, 1, 300, 96), kEot)},
        {"format_7", withTrack(header(6, 7, 1, 96), kEot)},
        {"smpte_division", withTrack(header(6, 0, 1, 0xE728), kEot)},
    };
    for (const auto& [name, b] : hand) runOne(t, "hand:" + name, [&, bb = b] { return smfOutcome(bb); });
    const std::int64_t growth = peakPrivate() - peak0;
    count("peak_private_growth_bytes", growth);
    expect(growth < 256ll * 1024 * 1024, "declared lengths did not allocate their declared size");
    report(t, "smf", 300);
}

void malformedMgl() {
    Tally t;
    const auto& ex = mg::mgl::modelExamples();
    expect(!ex.empty(), "an MGL example song exists");
    if (ex.empty()) return;
    const std::string sample = ex.front().text;
    count("sample_bytes", static_cast<long long>(sample.size()));
    runOne(t, "sample", [&] { return mglOutcome(sample); });
    expect(t.valid == 1, "the valid sample parses");
    for (const auto& [name, s] : derived(sample, 1092)) runOne(t, name, [&, ss = s] { return mglOutcome(ss); });
    std::string crOnly = sample;
    std::replace(crOnly.begin(), crOnly.end(), '\n', '\r');
    std::vector<std::pair<std::string, std::string>> hand = {
        {"empty", ""},
        {"unterminated_string", "song \"never closed\n"},
        {"nested_parens_10000", std::string(10000, '(') + std::string(10000, ')')},
        {"nested_brackets_10000", std::string(10000, '[')},
        {"nested_braces_10000", std::string(10000, '{')},
        {"huge_number", "tempo 999999999999999999999999999999\n"},
        {"negative_huge", "tempo -999999999999999999999999999999\n"},
        {"invalid_utf8", "song \"\xC3\x28\"\n"},
        {"invalid_utf8_ff", std::string("\xFF\xFE\xFD", 3) + sample},
        {"nul_bytes", std::string("song\0\0\0x", 8)},
        {"cr_only_lines", crOnly},
        {"bom_prefix", "\xEF\xBB\xBF" + sample},
        {"long_line_64k", std::string(64 * 1024, 'a')},
        {"many_lines_64k", [] { std::string s; for (int i = 0; i < 8000; ++i) s += "x y\n"; return s; }()},
        {"lone_surrogate_text", "song \"\xED\xA0\x80\"\n"},
    };
    for (const auto& [name, s] : hand) runOne(t, "hand:" + name, [&, ss = s] { return mglOutcome(ss); });
    // The JSON form of MGL through the same front door.
    for (const auto& s : {std::string("{"), std::string("{\"mgl\":") + std::string(5000, '['), std::string("{\"a\":1e999999}")})
        runOne(t, "hand:json_form", [&, ss = s] {
            auto r = mg::mgl::parseAny(ss);
            return r.ok() ? std::string() : (r.diagnostics.empty() || r.diagnostics.front().code.empty() ? std::string("<untyped>") : r.diagnostics.front().code);
        });
    report(t, "mgl", 300);
}

void malformedJson() {
    Tally t;
    const fs::path dir = workRoot("malformed_json");
    const std::string project = mg::projectText(revisionSong(5));
    const std::string body = project.substr(project.find('\n') + 1);
    const std::string small = "{\"name\":\"song\",\"tempo\":120,\"tracks\":[{\"id\":1,\"notes\":[60,62,64]}],\"ok\":true,\"x\":null}";
    const mg::Json::Limits limits = mg::projectJsonLimits();
    mg::Json::Limits strict = limits;
    strict.strictIntegers = true;
    strict.strictUtf8 = true;
    count("sample_bytes", static_cast<long long>(body.size() + small.size()));
    runOne(t, "sample_body", [&] { return jsonOutcome(body, limits); });
    runOne(t, "sample_small", [&] { return jsonOutcome(small, strict); });
    expect(t.valid == 2, "the valid samples parse");
    for (const auto& [name, s] : derived(body, 1092)) runOne(t, "body:" + name, [&, ss = s] { return jsonOutcome(ss, limits); });
    for (const auto& [name, s] : derived(small, 1093)) runOne(t, "small:" + name, [&, ss = s] { return jsonOutcome(ss, strict); });
    std::vector<std::pair<std::string, std::string>> hand = {
        {"empty", ""},
        {"depth_100000_arrays", std::string(100000, '[') + std::string(100000, ']')},
        {"depth_100000_objects", [] { std::string s; for (int i = 0; i < 100000; ++i) s += "{\"a\":"; return s; }()},
        {"number_20_digits", "{\"n\":12345678901234567890}"},
        {"number_exponent_huge", "[1e999999999]"},
        {"invalid_utf8", "[\"\xC3\x28\"]"},
        {"lone_surrogate_escape", "[\"\\ud800\"]"},
        {"duplicate_keys", "{\"a\":1,\"a\":2}"},
        {"bom", "\xEF\xBB\xBF{}"},
        {"nul_inside", std::string("[\"a\0b\"]", 7)},
        {"string_64k_unterminated", "[\"" + std::string(64 * 1024, 'a')},
        {"trailing_garbage", "{} {}"},
        {"control_char_in_string", "[\"\x01\"]"},
        {"nan_literal", "[NaN]"},
    };
    for (const auto& [name, s] : hand) {
        runOne(t, "hand:" + name, [&, ss = s] { return jsonOutcome(ss, limits); });
        runOne(t, "hand_strict:" + name, [&, ss = s] { return jsonOutcome(ss, strict); });
    }
    // The product song reader on files: every 16th truncation of a project file.
    int files = 0;
    for (std::size_t n = 0; n < project.size(); n += 16) {
        const fs::path p = dir / "cut.mgproj";
        writeFile(p, project.substr(0, n));
        ++files;
        runOne(t, "file:truncate@" + std::to_string(n), [&] {
            auto c = mg::loadProject(mg::pathToUtf8(p));
            return c.ok() ? std::string() : (c.error().code.empty() ? std::string("<untyped>") : c.error().code);
        });
    }
    count("project_files", files);
    report(t, "json", 400);
    cleanupOnSuccess(dir);
}

}  // namespace mgrel
