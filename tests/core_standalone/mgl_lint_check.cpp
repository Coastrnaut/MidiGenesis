// MG-619 Qt-free plan lint check: links only mg_core and runs in every preset including the core-only one.
// Usage: mgl_lint_check <tests/fixtures/mgl> ; prints "mgl_lint_check: OK" on success.
#include "mg_test_main.h"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

namespace fs = std::filesystem;
using namespace mg::mgl;

namespace {

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

std::optional<Document> parseFile(const fs::path& p) {
    auto r = parseAny(readFile(p));
    if (!r.ok()) {
        for (const auto& d : r.diagnostics) std::fprintf(stderr, "%s: %s\n", p.string().c_str(), formatDiagnostic(d).c_str());
        return std::nullopt;
    }
    return *r.document;
}

std::string dump(const LintReport& r) {
    std::string s;
    for (const auto& f : r.findings) s += "  " + formatLintFinding(f) + "\n";
    for (const auto& [rule, why] : r.rulesSkipped) s += "  skipped " + rule + ": " + why + "\n";
    return s;
}

std::size_t countRule(const LintReport& r, const std::string& rule) {
    std::size_t n = 0;
    for (const auto& f : r.findings) n += f.rule == rule;
    return n;
}

bool hasFinding(const LintReport& r, const std::string& rule, const std::string& track, Severity sev) {
    for (const auto& f : r.findings)
        if (f.rule == rule && (track.empty() || f.track == track) && f.severity == sev && !f.hint.empty() && f.location.line > 0) return true;
    return false;
}

}  // namespace

MG_TEST_MAIN_ARGS(mgl_lint_check, int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: mgl_lint_check <tests/fixtures/mgl>\n"); return 2; }
    if (std::string(argv[1]) == "--probe") {  // evidence helper: engine hold times and register minimums used by the rules
        const auto& reg = mg::gen::GeneratorRegistry::builtin();
        for (int i = 2; i + 3 < argc + 1 && i + 3 <= argc; i += 4) {
            auto role = mg::roleFromName(argv[i + 1]);
            if (!role.ok()) return 2;
            const auto p = probeEngine(argv[i], role.value(), std::stoi(argv[i + 2]), std::stoi(argv[i + 3]), reg);
            std::printf("%s role=%s register=%s..%s known=%d feasible=%d minSpan=%d meanHoldQuarters=%.3f meanPolyphony=%.3f %s\n", argv[i], argv[i + 1], argv[i + 2],
                        argv[i + 3], p.known, p.registerFeasible, p.minimumSpan.value_or(-1), p.meanHoldQuarters, p.meanPolyphony, p.failure.c_str());
        }
        return 0;
    }
    const fs::path root = argv[1];
    const fs::path lint = root / "lint";

    // Stable rule list.
    const auto& rules = lintRules();
    CHECK(rules.size() == 12);  // MG-637: lint.directive.no_effect
    CHECK(std::set<std::string>(rules.begin(), rules.end()).size() == 12);

    // Every rule: the positive fixture is flagged, the negative fixture reports nothing; lint never changes the plan.
    const std::map<std::string, std::string> fixtureOf = {
        {"lint.names.duplicate", "names_duplicate"},
        {"lint.channels.budget", "channels_budget"},
        {"lint.range.role_gate", "range_role_gate"},
        {"lint.register.engine_minimum", "register_engine_minimum"},
        {"lint.register.missing", "register_missing"},
        {"lint.band.sustained_overlap", "band_sustained_overlap"},
        {"lint.theme.bar_sum", "theme_bar_sum"},
        {"lint.theme.barline_crossing", "theme_barline_crossing"},
        {"lint.theme.loop_length", "theme_loop_length"},
        {"lint.theme.section_length", "theme_section_length"},
        {"lint.theme.strong_beat_chord", "theme_strong_beat_chord"},
        {"lint.directive.no_effect", "directive_no_effect"},  // MG-637
    };
    CHECK(fixtureOf.size() == rules.size());
    for (const auto& rule : rules) {
        CHECK_MSG(fixtureOf.count(rule), rule);
        for (const char* kind : {"pos", "neg"}) {
            const fs::path p = lint / "rules" / (fixtureOf.at(rule) + "_" + kind + ".mgl");
            auto doc = parseFile(p);
            CHECK_MSG(doc.has_value(), p.string());
            const std::string before = dumpCanonical(*doc);
            const auto r = lintPlan(*doc);
            CHECK_MSG(dumpCanonical(*doc) == before, "lint changed " + p.string());
            if (std::string(kind) == "pos") {
                CHECK_MSG(countRule(r, rule) > 0, p.string() + " not flagged:\n" + dump(r));
                for (const auto& f : r.findings)
                    if (f.rule == rule) {
                        CHECK_MSG(!f.hint.empty() && !f.message.empty() && f.location.line > 0, p.string());
                    }
            } else {
                CHECK_MSG(r.findings.empty() && r.rulesSkipped.empty(), p.string() + " should be clean:\n" + dump(r));
            }
        }
    }

    // Pilot P0 round-0/round-1 failures (reconstructed plans) are flagged before compile.
    {
        auto d = parseFile(lint / "p0" / "r0_01_ignition.mgl");
        CHECK(d.has_value());
        const auto r = lintPlan(*d);
        CHECK_MSG(hasFinding(r, "lint.range.role_gate", "BASS", Severity::Error), dump(r));
        CHECK_MSG(hasFinding(r, "lint.range.role_gate", "ARP", Severity::Error), dump(r));
        CHECK(!r.ok());
    }
    {
        auto d = parseFile(lint / "p0" / "r0_02_long_watch.mgl");
        CHECK(d.has_value());
        const auto r = lintPlan(*d);
        CHECK_MSG(hasFinding(r, "lint.register.engine_minimum", "KEYS", Severity::Error), dump(r));
        bool says24 = false;
        for (const auto& f : r.findings)
            if (f.rule == "lint.register.engine_minimum" && f.hint.find("at least 24 semitones") != std::string::npos) says24 = true;
        CHECK_MSG(says24, dump(r));
    }
    for (const char* name : {"r1_02_long_watch.mgl", "r1_04_first_light.mgl"}) {
        auto d = parseFile(lint / "p0" / name);
        CHECK(d.has_value());
        const auto r = lintPlan(*d);
        CHECK_MSG(hasFinding(r, "lint.band.sustained_overlap", "", Severity::Warning), std::string(name) + "\n" + dump(r));
        bool namesKeys = false;
        for (const auto& f : r.findings)
            if (f.rule == "lint.band.sustained_overlap" && f.message.find("'KEYS'") != std::string::npos) namesKeys = true;
        CHECK_MSG(namesKeys, dump(r));
    }

    // Pilot P1a classes.
    {
        auto d = parseFile(lint / "p1a" / "duplicate_names.mgl");
        CHECK(d.has_value());
        const auto r = lintPlan(*d);
        CHECK_MSG(countRule(r, "lint.names.duplicate") == 3, dump(r));  // VERSE, CHORUS, LEAD
        CHECK(!r.rulesSkipped.empty());                                   // plan has validation errors: harmony rules skipped
        bool firstLine = false;
        for (const auto& f : r.findings)
            if (f.rule == "lint.names.duplicate" && f.message.find("on line ") != std::string::npos) firstLine = true;
        CHECK(firstLine);
    }
    {
        auto d = parseFile(lint / "p1a" / "too_many_tracks.mgl");
        CHECK(d.has_value());
        const auto r = lintPlan(*d);
        CHECK_MSG(hasFinding(r, "lint.channels.budget", "", Severity::Error), dump(r));
        CHECK(countRule(r, "lint.channels.budget") == 1);
    }
    {
        auto d = parseFile(lint / "p1a" / "no_register_leads.mgl");
        CHECK(d.has_value());
        const auto r = lintPlan(*d);
        CHECK_MSG(hasFinding(r, "lint.register.missing", "FLUTE", Severity::Warning), dump(r));
        CHECK_MSG(hasFinding(r, "lint.register.missing", "SAW", Severity::Warning), dump(r));
        CHECK(r.ok());  // warnings only
    }

    // Final pilot P0 and lab songs2 plans report nothing.
    std::size_t clean = 0;
    for (const auto* dir : {"p0", "songs2"})
        for (const auto& e : fs::directory_iterator(lint / dir)) {
            const auto name = e.path().filename().string();
            if (std::string(dir) == "p0" && name.rfind("final_", 0) != 0) continue;
            auto d = parseFile(e.path());
            CHECK_MSG(d.has_value(), name);
            const auto t0 = std::chrono::steady_clock::now();
            const auto r = lintPlan(*d);
            const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
            if (name == "cinematic_first_light_H.mgl") {
                // MG-618: the gate now honours PROGRAM. HORNS declares PROGRAM 60 (french_horn, 34..77) and its HERO theme
                // peaks at A5 (81), so gate and lint both report it; before MG-618 the role default (brass_section 34..84) hid it.
                CHECK_MSG(r.findings.size() == 1 && hasFinding(r, "lint.range.role_gate", "HORNS", Severity::Error) && r.rulesSkipped.empty(),
                          name + " should report only the HORNS range:\n" + dump(r));
            } else if (name == "cinematic_first_light_E.mgl") {
                // MG-4139 T025: the lint reads the hard gate's range check (version 2). LEAD is ROLE LEAD with PROGRAM 60
                // (french_horn, 34..77, catalogued as brass) and REGISTER D4..D6; the gate fails its notes above F5, and the
                // lint now reports it too; before T025 the lint used the lead role default and hid it.
                CHECK_MSG(r.findings.size() == 1 && hasFinding(r, "lint.range.role_gate", "LEAD", Severity::Error) && r.rulesSkipped.empty(),
                          name + " should report only the LEAD range:\n" + dump(r));
            } else {
                CHECK_MSG(r.findings.empty() && r.rulesSkipped.empty(), name + " should be clean:\n" + dump(r));
            }
            CHECK_MSG(ms < 1000, name + " took " + std::to_string(ms) + " ms");  // SC-006
            ++clean;
        }
    CHECK(clean == 12);

    // Determinism and the JSON shape.
    {
        auto d = parseFile(lint / "p0" / "r1_02_long_watch.mgl");
        CHECK(d.has_value());
        const auto a = lintPlan(*d), b = lintPlan(*d);
        CHECK(a.findings == b.findings);
        const auto j = lintReportJson(a);
        const mg::Json& jj = j;
        CHECK(jj["ok"].asBool() == a.ok());
        CHECK(jj["findings"].size() == a.findings.size());
        CHECK(jj["rulesRun"].size() == 12);
        const mg::Json& f0 = jj["findings"].asArray().front();
        for (const char* k : {"rule", "severity", "line", "column", "path", "message", "hint", "track", "section", "theme"}) CHECK_MSG(f0.contains(k), k);
        CHECK(formatLintFinding(a.findings[0]).find(a.findings[0].rule) != std::string::npos);
        CHECK(formatLintFinding(a.findings[0]).find("(fix: ") != std::string::npos);
    }

    // Engine probe facts used by the rules.
    {
        const auto& reg = mg::gen::GeneratorRegistry::builtin();
        const auto narrow = probeEngine("gv_ghost_variation", mg::TrackRole::Piano, 47, 64, reg);
        CHECK(narrow.known && !narrow.registerFeasible && narrow.minimumSpan && *narrow.minimumSpan == 24);
        const auto wide = probeEngine("gv_ghost_variation", mg::TrackRole::Piano, 40, 64, reg);
        CHECK(wide.known && wide.registerFeasible);
        CHECK(!probeEngine("no_such_engine", mg::TrackRole::Pad, 48, 72, reg).known);
    }

    // Several meters: a theme played only in a 3/4 section is measured in 3/4 (T019), so a 2-bar 3/4 theme is clean there.
    {
        const char* text =
            "MGL 1\n"
            "COMPOSITION \"Meters\"\n"
            "KEY C_MAJOR\n"
            "TEMPO 100\n"
            "METER 4/4\n"
            "METER 3/4 AT BAR 5\n"
            "SECTION A 4 BARS { TYPE VERSE; HARMONY four }\n"
            "SECTION B 4 BARS { TYPE CHORUS; HARMONY three }\n"
            "HARMONY four { C | F | G | C }\n"
            "HARMONY three { C | G }\n"
            "THEME WALTZ { MOTIF E5 G5 C5 D5 B4 G4; RHYTHM 1/4 1/4 1/4 1/4 1/4 1/4 }\n"
            "TRACK LEAD { ROLE LEAD; THEME WALTZ; SECTIONS B; PROGRAM 81 }\n";
        auto p = parseAny(text);
        CHECK_MSG(p.ok(), p.diagnostics.empty() ? std::string() : formatDiagnostic(p.diagnostics.front()));
        const auto r = lintPlan(*p.document);
        CHECK_MSG(countRule(r, "lint.theme.bar_sum") == 0 && countRule(r, "lint.theme.barline_crossing") == 0, dump(r));
    }

    // Bounded output (T020): more than 100 findings gives 100 plus lint.too_many_findings.
    {
        std::string text = "MGL 1\n" "COMPOSITION \"Many\"\n" "KEY C_MAJOR\n" "TEMPO 100\n";
        for (int i = 0; i < 130; ++i) text += "SECTION S 4 BARS { TYPE VERSE }\n";
        auto p = parseAny(text);
        CHECK(p.ok());
        const auto r = lintPlan(*p.document);
        CHECK_MSG(r.findings.size() == kMaxLintFindings + 1, std::to_string(r.findings.size()));
        CHECK(r.findings.back().rule == "lint.too_many_findings");
    }

    // Example corpus after the MG-616 repair. Lint never changes a plan. The nine repaired songs and exercise ex11 report
    // no register, band, range or channel finding; what remains is theme material that MG-616 keeps as written (the
    // melodies are not rewritten; harmony-following themes are MG-620): exactly these lint.theme.* warnings per song.
    // The other exercises are technique plans outside the repair and are reported, not asserted.
    {
        const std::map<std::string, std::size_t> repairedThemeFindings = {
            // MG-620: lint.theme.loop_length now also checks themes that are not whole bars (one predicate with the validator's
            // mgl.compile.theme_loop): cinematic CALL (7/4 bars) against march and calm +2, folk TUNE (9/8 bars) against
            // chorus +1, pop HOOK (3/2 bars) against chorus +1; lofi LINE (3 bars over 4) was already reported.
            // MG-2796: repeats of such a theme are fitted to the chords, so fewer strong beats clash: cinematic 9 to 4, folk 5 to 4,
            // lofi 5 to 4 (all lint.theme.strong_beat_chord).
            {"songs/ambient_tidal_glass.mgl", 0}, {"songs/cinematic_northern_gate.mgl", 4}, {"songs/folk_hill_country.mgl", 4},
            {"songs/house_night_signal.mgl", 0},  {"songs/jazz_late_set.mgl", 0},           {"songs/latin_salt_harbor.mgl", 0},
            {"songs/lofi_rain_study.mgl", 4},     {"songs/pop_bright_window.mgl", 4},        {"songs/rock_iron_road.mgl", 0},
            {"exercises/ex11_walking_bass.mgl", 0}};
        std::size_t plans = 0, repaired = 0, exerciseFindings = 0;
        for (const auto* dir : {"songs", "exercises"})
            for (const auto& e : fs::directory_iterator(root / "corpus" / dir)) {
                auto d = parseFile(e.path());
                CHECK_MSG(d.has_value(), e.path().string());
                const std::string before = dumpCanonical(*d);
                const auto r = lintPlan(*d);
                CHECK(dumpCanonical(*d) == before);
                ++plans;
                const std::string rel = std::string(dir) + "/" + e.path().filename().string();
                std::printf("corpus %s: %zu errors, %zu warnings\n", rel.c_str(), r.errors(), r.warnings());
                for (const auto& f : r.findings) std::printf("  %s\n", formatLintFinding(f).c_str());
                const auto it = repairedThemeFindings.find(rel);
                if (it == repairedThemeFindings.end()) {
                    exerciseFindings += r.findings.size();
                    continue;
                }
                ++repaired;
                CHECK_MSG(r.errors() == 0, rel + "\n" + dump(r));
                std::size_t theme = 0, cadence = 0;
                for (const auto& f : r.findings) {
                    // MG-637: a HARMONY with CADENCE goals no ENGINE track plays is reported as having no effect on the notes; since
                    // CADENCE is realized (research mismatch item 14) the repaired songs (folk and pop) play theirs, so none is left
                    if (f.rule == "lint.directive.no_effect" && f.path.size() > 9 && f.path.compare(f.path.size() - 9, 9, "/cadences") == 0) {
                        ++cadence;
                        continue;
                    }
                    CHECK_MSG(f.rule.rfind("lint.theme.", 0) == 0, rel + ": unexpected " + formatLintFinding(f));
                    theme += f.rule.rfind("lint.theme.", 0) == 0 ? 1 : 0;
                }
                CHECK_MSG(theme == it->second, rel + ": " + std::to_string(theme) + " theme findings, expected " + std::to_string(it->second) + "\n" + dump(r));
                const std::size_t wantCadence = 0;
                CHECK_MSG(cadence == wantCadence, rel + ": " + std::to_string(cadence) + " cadence no-effect findings\n" + dump(r));
            }
        CHECK(plans == 21);
        CHECK(repaired == repairedThemeFindings.size());
        std::printf("corpus after MG-616: %zu plans, %zu repaired plans asserted, %zu findings on the other exercises\n", plans, repaired,
                    exerciseFindings);
    }

    std::puts("mgl_lint_check: OK");
    return 0;
}
