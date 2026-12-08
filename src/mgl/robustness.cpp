// MGL robustness harness (MG-166): seeded mutation fuzzing and adversarial plans with bounded-failure checks.
#include "midigenesis/mgl/robustness.h"

#include <algorithm>
#include <chrono>
#include <exception>
#include <functional>

#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/decompiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/lexer.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/preview.h"
#include "midigenesis/mgl/schema.h"
#include "midigenesis/mgl/transaction.h"

namespace mg::mgl {

namespace {

using Clock = std::chrono::steady_clock;

const std::vector<std::string>& dictionary() {
    static const std::vector<std::string> d = [] {
        std::vector<std::string> v = keywords();
        for (const char* s : {"{", "}", "[", "]", "|", ";", ",", "=", "..", "/", "\"", "-", " x65536", " x2", "2147483647", "-2147483648",
                              "9223372036854775807", "65536", "0", "1/65536t65535:1", "1/3", "\n", "\x01", "\x1b[31m", "\xff", "\xc0\xaf",
                              "\xe2\x80\xae", "//", "/*", "AT BAR 2147483647", "BEAT 9999999/1", "C-1", "G9", "B#9", "Cbb-1", "V7/V",
                              "\"\\u{202E}\"", "{\"mgl_version\":1}", "[[[[[[[[[[", "]]]]]]]]]]", "TRANSFORM AUGMENT 65536",
                              "TRANSFORM TRANSPOSE 2147483647", "PICKUP 65536/1", "METER 1/65536", "PPQ 2147483647", "TEMPO 0.0001"})
            v.emplace_back(s);
        return v;
    }();
    return d;
}

bool isDigit(char c) { return c >= '0' && c <= '9'; }

std::string clipInput(std::string_view s) { return std::string(s.substr(0, 4096)); }

}  // namespace

std::string mutateInput(std::string_view input, RandomStream& rng, std::size_t maxBytes) {
    std::string s(input);
    const std::size_t n = s.size();
    auto pos = [&](std::size_t limit) { return limit == 0 ? std::size_t(0) : static_cast<std::size_t>(rng.below(limit + 1)); };
    switch (rng.below(9)) {
        case 0:  // flip one byte
            if (n) s[pos(n - 1)] = static_cast<char>(rng.below(256));
            break;
        case 1: {  // delete a span
            if (!n) break;
            const std::size_t a = pos(n - 1), len = 1 + static_cast<std::size_t>(rng.below(16));
            s.erase(a, len);
            break;
        }
        case 2: {  // duplicate a span
            if (!n) break;
            const std::size_t a = pos(n - 1), len = 1 + static_cast<std::size_t>(rng.below(64));
            const std::string piece = s.substr(a, len);
            s.insert(pos(s.size()), piece);
            break;
        }
        case 3: {  // insert a dictionary token
            const auto& d = dictionary();
            // Two draws in one call have no defined order in C++; MSVC drew the token before the position, so it
            // is drawn first here on every compiler (C53, see MAC-DET-001).
            const std::string token = " " + d[static_cast<std::size_t>(rng.below(d.size()))] + " ";
            s.insert(pos(n), token);
            break;
        }
        case 4: {  // replace a number with an extreme one
            static const char* extremes[] = {"0", "-1", "2147483647", "4294967296", "999999999999999999", "65536", "1/65536", "0.0000001"};
            std::size_t a = pos(n);
            while (a < s.size() && !isDigit(s[a])) ++a;
            std::size_t b = a;
            while (b < s.size() && (isDigit(s[b]) || s[b] == '.' || s[b] == '/')) ++b;
            if (a < s.size()) s.replace(a, b - a, extremes[rng.below(8)]);
            break;
        }
        case 5: {  // wrap a span in nesting
            if (!n) break;
            const std::size_t a = pos(n - 1), b = std::min(n, a + 1 + static_cast<std::size_t>(rng.below(32)));
            s.insert(b, " ] x65536 ");
            s.insert(a, " [ ");
            break;
        }
        case 6:  // truncate
            s.resize(pos(n));
            break;
        case 7: {  // swap two spans
            if (n < 4) break;
            const std::size_t a = pos(n / 2 - 1), b = n / 2 + pos(n - n / 2 - 1), len = 1 + static_cast<std::size_t>(rng.below(8));
            if (a + len <= n / 2 && b + len <= n) for (std::size_t k = 0; k < len; ++k) std::swap(s[a + k], s[b + k]);
            break;
        }
        default: {  // repeat a line many times (size pressure)
            const std::size_t a = s.rfind('\n', pos(n));
            const std::size_t start = a == std::string::npos ? 0 : a + 1;
            const std::size_t end = s.find('\n', start);
            const std::string line = s.substr(start, end == std::string::npos ? std::string::npos : end - start + 1);
            const std::size_t times = 1 + static_cast<std::size_t>(rng.below(200));
            std::string rep;
            for (std::size_t k = 0; k < times && rep.size() < maxBytes; ++k) rep += line;
            s.insert(start, rep);
            break;
        }
    }
    if (s.size() > maxBytes) s.resize(maxBytes);
    return s;
}

bool isSanitized(const Diagnostic& d, std::size_t maxBytes) {
    for (const std::string* t : {&d.message, &d.hint, &d.path, &d.code}) {
        if (t->size() > maxBytes) return false;
        if (!isValidUtf8(*t)) return false;
        for (unsigned char c : *t)
            if (c < 0x20 || c == 0x7F) return false;
        // bidirectional overrides and isolates (U+202A..U+202E, U+2066..U+2069) would reorder terminal output
        for (std::size_t i = 0; i + 2 < t->size(); ++i) {
            const auto b0 = static_cast<unsigned char>((*t)[i]), b1 = static_cast<unsigned char>((*t)[i + 1]), b2 = static_cast<unsigned char>((*t)[i + 2]);
            if (b0 == 0xE2 && b1 == 0x80 && b2 >= 0xAA && b2 <= 0xAE) return false;
            if (b0 == 0xE2 && b1 == 0x81 && b2 >= 0xA6 && b2 <= 0xA9) return false;
        }
    }
    return true;
}

void checkInput(std::string_view input, const FuzzOptions& options, std::size_t index, FuzzReport& report) {
    ++report.cases;
    const auto t0 = Clock::now();
    auto add = [&](const char* kind, const char* stage, std::string detail) {
        report.findings.push_back(FuzzFinding{kind, stage, index, std::move(detail), clipInput(input)});
    };
    auto diags = [&](const char* stage, const std::vector<Diagnostic>& ds) {
        if (ds.size() > 101) add("unbounded", stage, std::to_string(ds.size()) + " diagnostics");
        for (const auto& d : ds)
            if (!isSanitized(d, options.maxDiagnosticBytes)) { add("unsanitized", stage, d.code); break; }
    };
    auto guarded = [&](const char* stage, const std::function<void()>& fn) {
        try {
            fn();
        } catch (const std::exception& e) {
            add("exception", stage, e.what());
        } catch (...) {
            add("exception", stage, "non-standard exception");
        }
    };
    guarded("lex", [&] {
        auto l = lex(input);
        diags("lex", l.diagnostics);
        if (l.tokens.size() > input.size() + 1) add("unbounded", "lex", "more tokens than bytes");
    });
    PlanLoad loaded;
    guarded("parse", [&] {
        loaded = loadPlanSource(input);
        diags("parse", loaded.diagnostics);
    });
    if (loaded.document) {
        ++report.parsed;
        const Document& doc = *loaded.document;
        guarded("format", [&] {
            auto f = formatText(doc);
            diags("format", f.diagnostics);
            if (f.ok()) {
                for (unsigned char c : *f.text)
                    if ((c < 0x20 && c != '\n') || c == 0x7F) { add("unsanitized", "format", "raw control character in canonical text"); break; }
                auto again = parseText(*f.text);
                if (!again.ok() || !sameAst(*again.document, doc)) add("roundtrip", "format", "canonical text does not parse back to the same plan");
            }
        });
        guarded("schema", [&] {
            auto ds = validateJsonSchema(mglJsonSchema(), toJson(doc));
            if (!ds.empty()) add("roundtrip", "schema", "a loadable plan violates the schema: " + ds.front().code + " at " + ds.front().path);
        });
        PreviewReport pv;
        guarded("preview", [&] {
            PreviewOptions po;
            po.limits.maxNotes = options.maxNotes;
            pv = previewCompile(doc, po);
            diags("preview", pv.diagnostics);
        });
        if (options.compile && pv.ok && pv.estimate.noteUpperBound <= options.maxNotes * 4) {
            guarded("compile", [&] {
                CompileOptions co;
                co.seed = 1;
                co.limits.maxNotes = options.maxNotes;
                auto c = compile(doc, co);
                diags("compile", c.diagnostics);
                if (c.ok()) ++report.compiled;
                else ++report.refused;
            });
        } else {
            ++report.refused;
        }
    }
    guarded("transaction", [&] { diags("transaction", loadTransactionJson(input).diagnostics); });
    const double secs = std::chrono::duration<double>(Clock::now() - t0).count();
    report.maxCaseSeconds = std::max(report.maxCaseSeconds, secs);
    if (secs > options.caseSeconds) add("timeout", "all", std::to_string(secs) + " s");
}

FuzzReport fuzzInputs(const std::vector<std::string>& seeds, const FuzzOptions& options) {
    FuzzReport report;
    if (seeds.empty()) return report;
    RandomStream rng = RandomStream(options.seed).substream("mgl/fuzz");
    for (std::size_t i = 0; i < options.iterations; ++i) {
        std::string m = seeds[i % seeds.size()];
        const std::size_t steps = 1 + static_cast<std::size_t>(rng.below(std::max<std::size_t>(1, options.maxMutations)));
        for (std::size_t k = 0; k < steps; ++k) m = mutateInput(m, rng, options.maxInputBytes);
        checkInput(m, options, i, report);
    }
    return report;
}

FuzzReport fuzzSmf(const std::vector<std::vector<std::uint8_t>>& seeds, const FuzzOptions& options) {
    FuzzReport report;
    if (seeds.empty()) return report;
    RandomStream rng = RandomStream(options.seed).substream("mgl/fuzz-smf");
    for (std::size_t i = 0; i < options.iterations; ++i) {
        const auto& src = seeds[i % seeds.size()];
        std::string s(src.begin(), src.end());
        const std::size_t steps = 1 + static_cast<std::size_t>(rng.below(std::max<std::size_t>(1, options.maxMutations)));
        for (std::size_t k = 0; k < steps; ++k) {
            // binary mutation: byte flips and span edits only (no text dictionary)
            if (rng.chance(0.7) && !s.empty()) s[static_cast<std::size_t>(rng.below(s.size()))] = static_cast<char>(rng.below(256));
            else s = mutateInput(s, rng, options.maxInputBytes * 4);
        }
        const std::vector<std::uint8_t> bytes(s.begin(), s.end());
        ++report.cases;
        const auto t0 = Clock::now();
        try {
            (void)midi::readSmf(bytes);
            auto d = decompileMidi(bytes);
            if (d.diagnostics.size() > 101) report.findings.push_back({"unbounded", "smf", i, std::to_string(d.diagnostics.size()) + " diagnostics", {}});
            for (const auto& x : d.diagnostics)
                if (!isSanitized(x, options.maxDiagnosticBytes)) { report.findings.push_back({"unsanitized", "smf", i, x.code, {}}); break; }
            if (d.ok()) ++report.parsed;
            else ++report.refused;
        } catch (const std::exception& e) {
            report.findings.push_back({"exception", "smf", i, e.what(), {}});
        } catch (...) {
            report.findings.push_back({"exception", "smf", i, "non-standard exception", {}});
        }
        const double secs = std::chrono::duration<double>(Clock::now() - t0).count();
        report.maxCaseSeconds = std::max(report.maxCaseSeconds, secs);
        if (secs > options.caseSeconds) report.findings.push_back({"timeout", "smf", i, std::to_string(secs) + " s", {}});
    }
    return report;
}

const std::vector<AdversarialCase>& adversarialCases() {
    static const std::vector<AdversarialCase> cases = [] {
        std::vector<AdversarialCase> v;
        const std::string head = "MGL 1\nSECTION S 2 BARS\n";
        {  // 100-deep theme FROM chain
            std::string t = head + "THEME T0 { MOTIF C4 }\n";
            for (int i = 1; i <= 100; ++i) t += "THEME T" + std::to_string(i) + " FROM T" + std::to_string(i - 1) + " { TRANSFORM TRANSPOSE 1 }\n";
            t += "TRACK X { ROLE LEAD; THEME T100 }\n";
            v.push_back({"deep_theme_chain", t, "mgl."});
        }
        {  // 100-deep phrase nesting
            std::string t = head + "THEME T { MOTIF C4 }\nPHRASE P0 { T }\n";
            for (int i = 1; i <= 100; ++i) t += "PHRASE P" + std::to_string(i) + " { P" + std::to_string(i - 1) + " }\n";
            t += "TRACK X { ROLE LEAD; THEME P100 }\n";
            v.push_back({"deep_phrase_chain", t, ""});  // 100 levels resolve within limits
        }
        for (const int depth : {3000}) {  // very deep chains must not exhaust the stack
            const std::string nl = "\n";
            std::string t = head + "THEME A0 { MOTIF C4 }" + nl;
            for (int i = 1; i <= depth; ++i) t += "THEME A" + std::to_string(i) + " FROM A" + std::to_string(i - 1) + " { TRANSFORM TRANSPOSE 0 }" + nl;
            t += "PHRASE Q0 { A0 }" + nl;
            for (int i = 1; i <= depth; ++i) t += "PHRASE Q" + std::to_string(i) + " { Q" + std::to_string(i - 1) + " }" + nl;
            t += "TRACK X { ROLE LEAD; THEME Q" + std::to_string(depth) + " }" + nl + "TRACK Y { ROLE LEAD; THEME A" + std::to_string(depth) + " }" + nl;
            v.push_back({"very_deep_chains", t, "mgl.motif.too_deep"});  // MG-166 fix: in-order chains are depth-checked too
        }
        {  // one 10,000-item phrase referenced by 5,000 phrases: total material budget (MG-166 fix)
            const std::string nl = "\n";
            std::string t = head + "THEME T { MOTIF";
            for (int i = 0; i < 100; ++i) t += " C4";
            t += " }" + nl + "PHRASE BIG { T";
            for (int i = 1; i < 100; ++i) t += "; T";
            t += " }" + nl;
            for (int i = 0; i < 5000; ++i) t += "PHRASE P" + std::to_string(i) + " { BIG }" + nl;
            v.push_back({"phrase_fanout", t, "mgl.motif.too_long"});
        }
        {  // follow cycle across 50 tracks
            std::string t = head;
            for (int i = 0; i < 50; ++i) t += "TRACK K" + std::to_string(i) + " { ENGINE bass_octave; ROLE BASS; FOLLOW TRACK K" + std::to_string((i + 1) % 50) + " }\n";
            v.push_back({"follow_cycle", t, "mgl.sem.cycle"});
        }
        {
            std::string g = "C";
            for (int i = 0; i < 12; ++i) g = "[ " + g + " ] x2";
            v.push_back({"nested_groups_12", head + "HARMONY { " + g + " }\n", "mgl.parse."});
        }
        {
            std::string g = "C";
            for (int i = 0; i < 6; ++i) g = "[ " + g + " ] x65536";
            v.push_back({"repeat_explosion", head + "HARMONY { " + g + " }\n", "mgl."});
        }
        v.push_back({"huge_section", "MGL 1\nSECTION S 2147483647 BARS\nTRACK X { ENGINE bass_octave; ROLE BASS }\n", "mgl."});
        v.push_back({"huge_bar_number", head + "TEMPO 120 AT BAR 2147483647 BEAT 9999999/1\n", "mgl."});
        v.push_back({"huge_meter_bar", head + "METER 3/4 AT BAR 2147483647\n", "mgl."});
        v.push_back({"tiny_tempo", "MGL 1\nTEMPO 0.0001\nSECTION S 2 BARS\n", "mgl."});
        v.push_back({"huge_tempo", "MGL 1\nTEMPO 99999999\nSECTION S 2 BARS\n", "mgl."});
        v.push_back({"huge_ppq", "MGL 1\nPPQ 2147483647\nSECTION S 2 BARS\n", "mgl."});
        v.push_back({"meter_tiny_denominator", "MGL 1\nMETER 1/65536\nSECTION S 2 BARS\n", "mgl."});
        v.push_back({"meter_huge_numerator", "MGL 1\nMETER 65536/1\nSECTION S 2 BARS\n", "mgl."});
        v.push_back({"pickup_huge", "MGL 1\nPICKUP 65536/1\nSECTION S 2 BARS\n", "mgl."});
        v.push_back({"inexact_tuplet", head + "TRACK L { ROLE LEAD }\nPATCH TRACK L BARS 1..1 { NOTE C4 AT BAR 1 LENGTH 1/65536t65535:1 }\n", "mgl."});
        v.push_back({"note_far_away", head + "TRACK L { ROLE LEAD }\nPATCH TRACK L BARS 1..2147483647 { NOTE C4 AT BAR 2147483647 LENGTH 1/4 }\n", "mgl."});
        v.push_back({"transpose_overflow", head + "THEME T { MOTIF C4; TRANSFORM TRANSPOSE 2147483647 }\nTRACK L { ROLE LEAD; THEME T }\n", "mgl."});
        {
            std::string t = head + "THEME T { MOTIF C4; RHYTHM 1/4";
            for (int i = 0; i < 10; ++i) t += "; TRANSFORM AUGMENT 65536";
            v.push_back({"augment_overflow", t + " }\nTRACK L { ROLE LEAD; THEME T }\n", "mgl."});
        }
        {
            std::string t = head + "THEME T { MOTIF C4; RHYTHM 1/4";
            for (int i = 0; i < 10; ++i) t += "; TRANSFORM DIMINISH 65536";
            v.push_back({"diminish_overflow", t + " }\nTRACK L { ROLE LEAD; THEME T }\n", "mgl."});
        }
        v.push_back({"fragment_overflow", head + "THEME T { MOTIF C4 D4; TRANSFORM FRAGMENT 1..2147483647 }\nTRACK L { ROLE LEAD; THEME T }\n", "mgl."});
        v.push_back({"interval_overflow", head + "THEME T { INTERVALS C4 127 127 127 }\nTRACK L { ROLE LEAD; THEME T }\n", "mgl."});
        v.push_back({"cc_extreme", head + "TRACK L { ROLE LEAD }\nPATCH TRACK L BARS 1..1 { CC 2147483647 = 2147483647 AT BAR 1 }\n", "mgl."});
        v.push_back({"bend_extreme", head + "TRACK L { ROLE LEAD }\nPATCH TRACK L BARS 1..1 { BEND -2147483648 AT BAR 1 }\n", "mgl."});
        v.push_back({"velocity_extreme", head + "TRACK L { ROLE LEAD }\nPATCH TRACK L BARS 1..1 { NOTE C4 AT BAR 1 LENGTH 1/4 VELOCITY 2147483647 }\n", "mgl."});
        v.push_back({"channel_program_extreme", head + "TRACK L { ROLE LEAD; CHANNEL 2147483647; PROGRAM -2147483648 }\n", "mgl."});
        v.push_back({"hostile_title", "MGL 1\nCOMPOSITION \"\\u{202E}gnp.exe\\u{7}\\u{1B}[31m\\n../../x\"\nSECTION S 1 BARS\n", ""});
        {
            std::string key(5000, 'k');
            v.push_back({"hostile_json_key", "{\"mgl_version\":1,\"\\u001b[31m" + key + "\\u202e\":1}", "mgl.schema.unknown_field"});
        }
        {
            std::string deep = "{\"mgl_version\":1,\"tracks\":";
            for (int i = 0; i < 200; ++i) deep += "[";
            for (int i = 0; i < 200; ++i) deep += "]";
            v.push_back({"json_deep", deep + "}", "mgl.schema."});
        }
        {
            std::string bar;
            for (int i = 0; i < 5000; ++i) bar += i ? " C" : "C";
            v.push_back({"long_harmony_bar", head + "HARMONY { " + bar + " }\n", ""});
        }
        {
            std::string t = "MGL 1\n";
            for (int i = 0; i < 3000; ++i) t += "SECTION S" + std::to_string(i) + " 1 BARS\n";
            t += "TRACK X { ENGINE arp_up; ROLE ARPEGGIO }\n";
            v.push_back({"many_sections", t, ""});
        }
        v.push_back({"bad_utf8_everywhere", "MGL 1\nCOMPOSITION \"\xff\xfe\"\nSECTION \xc0\xaf 1 BARS\n", "mgl.lex."});
        v.push_back({"empty_input", "", "mgl."});
        v.push_back({"comments_only", "// nothing but a comment\n/* and a block */\n", "mgl."});
        v.push_back({"over_size_limit", "MGL 1\n" + std::string((1u << 20) + 1, ' '), "mgl."});  // lexer limit is 1 MiB
        v.push_back({"control_characters", "MGL 1\nSECTION S\x01 1 BARS\x1b[31m\nTRACK \x7f { }\n", "mgl.lex."});
        return v;
    }();
    return cases;
}

}  // namespace mg::mgl
