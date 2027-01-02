// `midigenesis mgl ...` (MG-161): validate, format, compile, inspect, revision, patch and decompile MGL plans with the shared
// core library. Never links Qt or opens the network (architecture rule cli-core-only, ADR 0006).
// Exit codes: 0 ok, 2 usage, 3 I/O, 4 parse, 5 validation/refusal, 6 generation/export (mg::mgl::cliExitCode).
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/output_files.h"
#include "midigenesis/core/paths.h"
#include "midigenesis/core/plan_project_pair.h"
#include "midigenesis/core/plan_size.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/package.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/midi/lyric_marks.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/contrast.h"
#include "midigenesis/mgl/direction_effects.h"
#include "midigenesis/orchestration/song_spec.h"
#include "midigenesis/mgl/decompiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/coverage.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/exit_codes.h"
#include "midigenesis/mgl/fill.h"
#include "midigenesis/mgl/fixits.h"
#include "midigenesis/mgl/grammar_export.h"
#include "midigenesis/mgl/schema.h"
#include "midigenesis/mgl/semantic.h"
#include "brief_options.h"
#include "midigenesis/mgl/brief_progression.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/transition_report.h"
#include "midigenesis/mgl/value_ranges.h"
#include "midigenesis/mgl/note_import.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/preview.h"
#include "midigenesis/mgl/register_plan.h"
#include "midigenesis/mgl/renamed_parts.h"
#include "midigenesis/mgl/phrase_ends.h"
#include "midigenesis/mgl/robustness.h"
#include "midigenesis/mgl/scaffold.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/mgl/warning_place.h"
#include "midigenesis/orchestration/fix_preview.h"
#include "midigenesis/orchestration/lock_check.h"
#include "option_table.h"
#include "command_usage.h"

using namespace mg;
using mg::mgl::CliExit;

void writeMglUsage(std::ostream& os) {
    os << "usage:\n"
                 "  midigenesis mgl validate PLAN [--lint] [--json] [--value-ranges] [--brief BRIEF.json]\n"
                 "      --value-ranges lists numbers of the plan that can be changed without changing a note\n"
                 "      validate and compile print 'flag:' lines for a song without notes and the like; no flag is no proof of a good song\n"
                 "  midigenesis mgl format PLAN [--json] [--out FILE] [--check]\n"
                 "  midigenesis mgl diff A B\n"
                 "      compares the canonical forms of two plans: 'same' (0) or the changed lines (5); layout and comments do not count\n"
                 "  midigenesis mgl compile PLAN --out FILE.mid [--seed N] [--project FILE.mgproj] [--base FILE.mgproj] [--source-map FILE.json]\n"
                 "      [--engine-mode default|boundary-aware] [--follow-chords] [--drum-feel PERCENT] [--song-theme] [--sound-rules 1|2|3]\n"
                 "      [--guard-pad-bass | --no-guard-pad-bass] [--one-note-riff ROLE[,ROLE]]\n"
                 "      --out names the MIDI file to write. --project also saves the song as a project; --base compiles over a saved song and\n"
                 "      keeps its locks\n"
                 "      --seed chooses one of the possible results (default 1); the same plan, options and seed give the same notes\n"
                 "      --source-map writes which line of the plan each note came from\n"
                 "      --engine-mode boundary-aware ends each section of a lead track on a held closing tone; default leaves the line as the\n"
                 "      engine wrote it\n"
                 "      --follow-chords moves the strong-beat notes of a lead engine to the chord; without it the engine plays as before\n"
                 "      --guard-pad-bass repairs a pad or bass line that stays on one pitch or one held note. It is on for a new song;\n"
                 "      with --base the setting of the base holds. --one-note-riff names the roles whose one-note line is intended\n"
                 "      --no-guard-pad-bass keeps the notes as the engine wrote them\n"
                 "      [--seed-keys name|position] --seed-keys position keeps the notes when a part is renamed, not when parts are added\n"
                 "      in front, removed or moved (default name)\n"
                 "      --sound-rules 1 gives the notes of earlier builds: an arpeggio without a chord plays a major third in a minor key too;\n"
                 "      --sound-rules 3 lets TENSION change no loudness in a section with an ENERGY (default 2)\n"
                 "      --song-theme draws every section of a lead track from one stream for the song and prints its phrase structure\n"
                 "      --drum-feel (0..100, default 0) moves each drum a little and changes its loudness, by its place in the bar;\n"
                 "      the same seed gives the same feel. Its values are a convention, not measured\n"
                 "  midigenesis mgl inspect PLAN [--base FILE.mgproj]\n"
                 "  midigenesis mgl revision PLAN PROJECT.mgproj\n"
                 "  midigenesis mgl patch PLAN PROJECT.mgproj PATCH.json (--dry-run | --out-plan FILE --out-project FILE.mgproj)\n"
                 "  midigenesis mgl decompile FILE.mid|FILE.mgproj [--notes] [--overlap-lanes] [--out FILE] [--json]\n"
                 "      same-pitch overlaps stay on their track (the earlier note is shortened, counted); --overlap-lanes moves\n"
                 "      them to <track>_overlap tracks instead (MG-665)\n"
                 "  midigenesis mgl import FILE.abc|FILE.json [--format abc|json] [--out PLAN] [--project FILE.mgproj]\n"
                 "  midigenesis mgl schema [--out FILE]\n"
                 "  midigenesis mgl examples [--out FILE]\n"
                 "  midigenesis mgl coverage [--out FILE]\n"
                 "  midigenesis mgl grammar [--json | --schema] [--out FILE]\n"
                 "  midigenesis mgl fuzz [--seed N] [--iterations N] PLAN...\n"
                 "  midigenesis mgl registers PLAN [--seeds N[,N[,N]]] [--json] [--out FILE]\n"
                 "  midigenesis mgl contrast PLAN [--seed N] [--json]\n"
                 "      lists, for each pair of neighbouring sections, what each track plays; a report, never a score\n"
                 "  midigenesis mgl effects PLAN [--seed N] [--sound-rules 1|2|3] [--json]\n"
                 "      compiles PLAN without each ENERGY, TENSION, VOICING, CADENCE, PARAM and so on, and says what it changes in the notes\n"
                 "  midigenesis mgl spec SPEC.json [--plan PLAN] [--prompt plan] [--prompt-version 1|2] [--json]\n"
                 "  midigenesis mgl spec --prompt spec --brief TEXT [--json]\n"
                 "      checks a song spec (form, harmony, parts, engine limits) and a plan against it, or prints the prompt texts; sends nothing\n"
                 "      --prompt-version 2: the prompt and the check allow FOLLOW HARMONY, VARIATION, DEVELOPMENT and ENERGY a TO b (default 1)\n"
                 "  midigenesis mgl phrase-ends PLAN [--json]\n"
                 "      says for each planned phrase end whether a long note and a harmonic arrival meet it; a report, never a score\n"
                 "  midigenesis mgl transitions PLAN|FOLDER... [--json] [--out FILE]\n"
                 "      says which section changes of each plan carry a transition; information only\n"
                 "  midigenesis mgl fill PLAN PROJECT.mgproj --track T --before SECTION --seed N [--bars 1..4] [--strategy S]\n"
                 "      (--dry-run | --out-plan FILE --out-project FILE.mgproj)\n"
                 "      the fill goes into the project only; the plan file stays the plan without it\n"
                 "  midigenesis mgl fix-preview PLAN [--problem N] [--bars A..B] [--base FILE.mgproj] [--seed N] [--json]\n"
                 "      shows what an offered fix would change (lines, metre, locked music, notes) and writes nothing;\n"
                 "      N counts the problems as validate lists them (default: the first with a fix); 0 = safe to apply, 5 = not\n"
                 "  midigenesis mgl scaffold --template ID [--key KEY] [--out FILE]\n";
}

namespace {

constexpr std::size_t kMaxInputBytes = 16u * 1024u * 1024u;

int code(CliExit e) { return static_cast<int>(e); }

int usage(const std::string& why = {}) {
    if (!why.empty()) std::cerr << "error: " << why << "\n";
    writeMglUsage(std::cerr);
    return code(CliExit::Usage);
}

struct Args {
    std::vector<std::string> positional;
    std::map<std::string, std::string> values;
    std::set<std::string> flags;
    std::string error;
    bool has(const std::string& k) const { return values.count(k) > 0 || flags.count(k) > 0; }
    std::string get(const std::string& k) const { auto it = values.find(k); return it == values.end() ? std::string() : it->second; }
};

Args parseArgs(int argc, char** argv, int from, const std::set<std::string>& valued, const std::set<std::string>& boolean) {
    Args a;
    for (int i = from; i < argc; ++i) {
        const std::string s = argv[i];
        if (s.rfind("--", 0) != 0) { a.positional.push_back(s); continue; }
        const std::string k = s.substr(2);
        if (boolean.count(k)) { a.flags.insert(k); continue; }
        if (!valued.count(k)) { a.error = "unknown option --" + cli::optionNameOnly(k) + cli::spaceHint(k); return a; }
        if (i + 1 >= argc) { a.error = "option --" + k + " needs a value"; return a; }
        a.values[k] = argv[++i];
    }
    return a;
}

// MG-3558: after a change and before the first file is written. Prints which lock is touched and returns 5, or returns 0.
int refuseLocked(const Composition& before, const Composition& after, orch::ControllerSource controllers = orch::ControllerSource::Song) {
    const auto st = orch::checkLocksBeforeSaving(before, after, controllers);
    if (st.ok()) return 0;
    std::cerr << "error: [" << st.error().code << "] " << st.error().message << "\n";
    return code(CliExit::Validation);
}

// MG-2238: formatDiagnostic with the offending text quoted after its location ("7:15 \"pianno\": error ..."), only when
// the source text is given and the quote is not empty; without a text the line is formatDiagnostic's.
std::string quotedDiagnostic(const mgl::Diagnostic& d, std::string_view text) {
    std::string line = mgl::formatDiagnostic(d);
    if (text.empty()) return line;
    const std::string q = mgl::diagnosticQuote(d, text);
    if (q.empty()) return line;
    const std::string at = d.location.known() ? std::to_string(d.location.line) + ":" + std::to_string(d.location.column)
                                              : (d.path.empty() ? std::string() : mgl::sanitizeText(d.path));
    if (at.empty() || line.rfind(at + ": ", 0) != 0) return line;
    return at + " \"" + q + "\"" + line.substr(at.size());
}

// The same for a lint finding with a source location.
std::string quotedLintFinding(const mgl::LintFinding& f, std::string_view text) {
    std::string line = mgl::formatLintFinding(f);
    if (!f.location.known()) return line;
    mgl::Diagnostic d;
    d.location = f.location;
    const std::string q = mgl::diagnosticQuote(d, text);
    const std::string at = std::to_string(f.location.line) + ":" + std::to_string(f.location.column);
    if (q.empty() || line.rfind(at + ": ", 0) != 0) return line;
    return at + " \"" + q + "\"" + line.substr(at.size());
}

// MG-4024: the place in brackets at the very end, so that a line still begins with file and line. Only the messages of
// `mgl validate` carry one.
std::string withPlace(std::string line, mgl::Severity severity, const std::optional<mgl::WarningPlace>& place) {
    if (place && place->complete() && mgl::printsPlace(severity, *place)) line += " " + mgl::placeText(*place);
    return line;
}

void printDiagnostics(const std::string& file, const std::vector<mgl::Diagnostic>& ds, std::string_view text = {}) {
    for (const auto& d : ds) std::cerr << file << ": " << withPlace(quotedDiagnostic(d, text), d.severity, d.place) << "\n";
}

Json diagnosticsJson(const std::vector<mgl::Diagnostic>& ds, std::string_view text = {}) {
    Json a = Json::array();
    for (const auto& d : ds) {
        Json e = Json::object();
        e["severity"] = mgl::severityName(d.severity);
        e["code"] = d.code;
        e["message"] = d.message;
        if (!d.path.empty()) e["path"] = d.path;
        if (d.location.known()) { e["line"] = d.location.line; e["column"] = d.location.column; }
        if (!d.hint.empty()) e["hint"] = d.hint;
        if (!d.fixes.empty()) e["fixes"] = mgl::fixesToJson(d);  // MG-750: additive, the shared serialiser
        if (!text.empty())
            if (const std::string q = mgl::diagnosticQuote(d, text); !q.empty()) e["quote"] = q;  // MG-2238: additive
        if (d.place && d.place->complete()) e["place"] = mgl::placeJson(*d.place);  // MG-4024: only `mgl validate` fills it
        a.push(e);
    }
    return a;
}

// MG-2369: `mgl validate --json` writes the MCP mgl.validate shape: path, line and column always (empty / 0 when unknown),
// hint and fixes when present, and at most 100 diagnostics (the cap MCP uses). Other commands keep diagnosticsJson.
Json validateDiagnosticsJson(std::vector<mgl::Diagnostic> ds) {
    mgl::boundDiagnostics(ds, 100);
    mgl::placeClosingLine(ds);
    Json a = Json::array();
    for (const auto& d : ds) {
        Json e = Json::object();
        e["severity"] = mgl::severityName(d.severity);
        e["code"] = d.code;
        e["message"] = d.message;
        e["path"] = d.path;
        e["line"] = d.location.line;
        e["column"] = d.location.column;
        if (!d.hint.empty()) e["hint"] = d.hint;
        if (!d.fixes.empty()) e["fixes"] = mgl::fixesToJson(d);
        if (d.place && d.place->complete()) e["place"] = mgl::placeJson(*d.place);  // MG-4024
        a.push(e);
    }
    return a;
}

std::optional<std::string> readInput(const std::string& path, int& exitCode) {
    std::error_code ec;
    if (!std::filesystem::is_regular_file(pathFromUtf8(path), ec)) {
        std::cerr << "error: cannot read '" << path << "' (no such file)\n";
        exitCode = code(CliExit::Io);
        return std::nullopt;
    }
    auto text = readText(path, kMaxInputBytes);
    if (!text) {
        std::cerr << "error: cannot read '" << path << "': " << text.error().message << "\n";
        exitCode = code(CliExit::Io);
        return std::nullopt;
    }
    return text.value();
}

// MG-1709: validate and format apply the plan size limit shared with MCP mgl.validate|format, before reading the plan.
// A file that is missing or unreadable is left to readInput. Returns false (exit code set) when the plan is refused.
bool planSizeOk(const std::string& path, int& exitCode) {
    std::error_code ec;
    const auto size = std::filesystem::file_size(pathFromUtf8(path), ec);
    if (ec) return true;
    if (const auto refusal = mg::core::planSizeRefusal(size)) {
        std::cerr << "error: " << *refusal << "\n";
        exitCode = code(CliExit::Validation);
        return false;
    }
    return true;
}

bool looksLikeJson(const std::string& s) {
    std::size_t i = s.rfind("\xEF\xBB\xBF", 0) == 0 ? 3 : 0;
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\r' || s[i] == '\n')) ++i;
    return i < s.size() && s[i] == '{';
}

// MG-1717: a text PLAN that fails to lex (an mgl.lex.* error) is refused with the parse exit code 4 and its
// diagnostics, as loadPlan does, by the commands that pass raw plan text on (fix-preview, spec --plan, fuzz). 0 otherwise.
int refuseLexFailure(const std::string& path, const std::string& text) {
    if (looksLikeJson(text)) return 0;
    const auto r = mgl::parseText(text);
    std::vector<mgl::Diagnostic> lex;
    for (const auto& d : r.diagnostics)
        if (d.severity == mgl::Severity::Error && d.code.rfind("mgl.lex.", 0) == 0) lex.push_back(d);
    if (lex.empty()) return 0;
    printDiagnostics(path, lex);
    return code(CliExit::Parse);
}

// MGL text, or JSON migrated to the current version (MG-156).
// MG-2238: with `textOut` the read text is handed back and the load diagnostics quote it.
std::optional<mgl::Document> loadPlan(const std::string& path, int& exitCode, std::string* textOut = nullptr) {
    auto text = readInput(path, exitCode);
    if (!text) return std::nullopt;
    if (textOut) *textOut = *text;
    mgl::PlanLoad loaded = mgl::loadPlanSource(*text);  // MG-4674: the one loading, with its limits
    const std::vector<mgl::Diagnostic>& ds = loaded.diagnostics;
    std::optional<mgl::Document>& doc = loaded.document;
    printDiagnostics(path, ds, textOut ? std::string_view(*text) : std::string_view());
    if (!doc) {
        CliExit e = mgl::cliExitCode(ds);
        if (e == CliExit::Ok) e = CliExit::Parse;
        exitCode = code(e);
    }
    return doc;
}

// With `text`, that is taken for the content of the file (MG-5271).
std::optional<Composition> loadComposition(const std::string& path, int& exitCode, const std::string* text = nullptr) {
    std::error_code ec;
    if (!text && !std::filesystem::is_regular_file(pathFromUtf8(path), ec)) {
        std::cerr << "error: cannot read '" << path << "' (no such file)\n";
        exitCode = code(CliExit::Io);
        return std::nullopt;
    }
    auto c = text ? loadProjectText(*text) : loadProject(path);
    if (!c) {
        std::cerr << path << ": error [" << c.error().code << "] " << c.error().message << "\n";
        exitCode = code(c.error().code.rfind("io.", 0) == 0 ? CliExit::Io : CliExit::Parse);
        return std::nullopt;
    }
    return c.value();
}

std::optional<std::uint64_t> parseSeed(const std::string& s) {
    std::uint64_t v = 0;
    auto [p, ec] = std::from_chars(s.data(), s.data() + s.size(), v);
    if (ec != std::errc() || p != s.data() + s.size() || s.empty()) return std::nullopt;
    return v;
}

bool endsWith(const std::string& s, const std::string& suffix) { return s.size() >= suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0; }

int writeText(const std::string& path, const std::string& text) {
    auto st = writeTextAtomic(path, text, false);
    if (!st) {
        std::cerr << "error: cannot write '" << path << "': " << st.error().message << "\n";
        return code(CliExit::Io);
    }
    return 0;
}

// MG-4755: refuses, before anything is read or written, an output that is a file the command reads or its other output.
int refuseClash(const std::vector<NamedFile>& outputs, const std::vector<NamedFile>& inputs) {
    const auto clash = outputClash(outputs, inputs);
    if (clash.empty()) return 0;
    std::cerr << "error: " << clash << "\n";
    return code(CliExit::Usage);
}

// The .bak an existing project or plan leaves when it is replaced; without a path when there will be none.
NamedFile backupOf(const NamedFile& output) {
    std::error_code ec;
    if (output.path.empty() || !std::filesystem::exists(pathFromUtf8(output.path), ec)) return {};
    return {"the backup of " + output.what, output.path + ".bak"};
}

// MG-4755, MG-4759: a project that is read and replaced is said, with the place of its earlier content.
void sayReplacedInput(const std::string& what, const std::string& input, const std::string& inputWhat, const std::string& output) {
    if (input.empty() || output.empty() || !isSameFile(pathFromUtf8(input), pathFromUtf8(output))) return;
    std::cerr << "note: " << what << " replaced " << inputWhat << " " << output << "; its earlier content is in " << output << ".bak\n";
}

// Writes the files of one command together or not at all; the message names the file that failed and the state of all.
int writeTogether(const std::vector<FileToWrite>& files, const std::function<void()>& whenInPlace = {}) {
    const auto st = writeFilesTogether(files);
    if (whenInPlace && filesInPlace(st)) whenInPlace();  // also when the disk did not confirm the last step
    if (st) return 0;
    std::cerr << "error: " << st.error().message << "\n";
    return code(CliExit::Io);
}

// MG-4922: a project file that couldn't be read back stops the whole command; 0 when it can.
int refuseTooLarge(const std::string& project) {
    const auto st = checkProjectText(project);
    if (st.ok()) return 0;
    std::cerr << "error: " << st.error().message << "\n";
    return code(CliExit::Io);
}

// Canonical plan text, or canonical JSON when `json`; formatting failures are generation errors (6).
std::optional<std::string> planText(const mgl::Document& d, bool json, const std::string& label, int& exitCode) {
    if (json && d.privateText) {  // MG-4340
        std::cerr << "error: private.no_json: this plan comes from a song with private parts, and the JSON form can't say so; write it as .mgl text\n";
        exitCode = code(CliExit::Generation);
        return std::nullopt;
    }
    if (json) return mgl::dumpCanonical(d);
    auto f = mgl::formatText(d);
    if (!f.ok()) {
        printDiagnostics(label, f.diagnostics);
        exitCode = code(CliExit::Generation);
        return std::nullopt;
    }
    return *f.text;
}

// MG-1982: one line for each flag of the song; the exit code does not change.
void printFlags(const std::vector<mgl::SongFlag>& flags) {
    for (const auto& f : flags) std::cout << "flag: " << f.code << ": " << f.message << "\n";
    if (mgl::countsApart(flags)) std::cout << "this song is valid, but it is not counted as a success\n";
}

// MG-1982: `validate --value-ranges`.
int printValueRanges(const mgl::Document& plan) {
    const auto report = mgl::identicalOutputRanges(plan);
    if (!report.compiled) {
        std::cerr << "error: the plan does not compile, so no value was tried\n";
        return code(CliExit::Generation);
    }
    for (const auto& r : report.ranges) std::cout << mgl::formatValueRange(r) << "\n";
    std::cout << "value ranges: " << report.ranges.size() << " of " << report.valuesTried << " numbers have neighbours with the same notes";
    if (report.valuesLeft > 0) std::cout << "; " << report.valuesLeft << " numbers were not tried";
    std::cout << "\n";
    std::string notTried;  // MG-4184: the settings the command never tries, so "no range" is not read as "it matters"
    for (const auto& s : mgl::settingsNotTried(plan)) notTried += (notTried.empty() ? "" : ", ") + s;
    std::cout << "not tried: " << notTried << "\n";
    return 0;
}

int cmdValidate(const Args& a) {
    if (a.positional.size() != 1) return usage("validate takes exactly one PLAN");
    if (a.has("json") && a.has("value-ranges")) return usage("--value-ranges prints text; leave --json out");
    int ec = 0;
    if (!planSizeOk(a.positional[0], ec)) return ec;
    auto text = readInput(a.positional[0], ec);
    if (!text) return ec;
    // MG-831 (RP-178 F4-01): the one validation shared with MCP mgl.validate and the studio check: load (text or JSON)
    // plus the generator-free compile stages, bounded once.
    auto check = mgl::checkPlan(*text);
    // MG-1959: --brief compares GENRE and STYLE with the brief's genre (the reader of `analyze --brief`); its diagnostics
    // join the validation diagnostics, so every output form shows and counts them and a contradiction exits 5.
    if (a.has("brief")) {
        // MG-1966: and KEY, TEMPO and METER with the values the brief states.
        auto values = mg::cli::briefValues(a.get("brief"));
        if (!values) {
            std::cerr << a.positional[0] << ": cannot read brief " << a.get("brief") << ": " << values.error().message << "\n";
            return code(CliExit::Io);
        }
        if (check.document && check.preview) {
            for (auto& d : mgl::checkPlanAgainstBrief(*check.document, values.value())) {
                if (d.severity == mgl::Severity::Error) check.preview->ok = false;
                check.preview->diagnostics.push_back(d);
                check.diagnostics.push_back(std::move(d));
            }
        }
        // MG-1978: and the plan's length with the brief's duration_seconds (a warning; the exit code is unchanged).
        auto seconds = mg::cli::briefDurationSeconds(a.get("brief"));
        if (!seconds) {
            std::cerr << a.positional[0] << ": cannot read brief " << a.get("brief") << ": " << seconds.error().message << "\n";
            return code(CliExit::Io);
        }
        if (check.document && check.preview)
            for (auto& d : mgl::checkPlanDurationAgainstBrief(*check.document, seconds.value())) {
                check.preview->diagnostics.push_back(d);
                check.diagnostics.push_back(std::move(d));
            }
        // MG-2269: and the plan's chords, bar by bar, with the ones the brief asks for (notes; the exit code is unchanged).
        auto chords = mg::cli::briefProgression(a.get("brief"));
        if (!chords) {
            std::cerr << a.positional[0] << ": cannot read brief " << a.get("brief") << ": " << chords.error().message << "\n";
            return code(CliExit::Io);
        }
        if (check.document && check.preview)
            for (auto& d : mgl::checkProgressionAgainstBrief(*check.document, values.value().key, chords.value())) {
                check.preview->diagnostics.push_back(d);
                check.diagnostics.push_back(std::move(d));
            }
        if (check.document && check.preview) {  // MG-4024: the messages about the brief get their place too
            mgl::PlanPlaces places(&*check.document, *text);
            places.apply(check.preview->diagnostics);
            places.apply(check.diagnostics);
        }
    }
    // MG-1723: `--lint` in text mode prints each problem once and one summary line (printed below, after the lint ran).
    const bool lintText = a.has("lint") && !a.has("json") && check.document.has_value();
    if (!lintText) printDiagnostics(a.positional[0], check.diagnostics, *text);  // MG-2238: quoted
    if (a.has("json") && !a.has("lint")) {
        // MG-750: plain `validate --json` prints {ok, diagnostics} (the MCP mgl_validate shape, with offered fixes) on
        // stdout; the stderr text and the exit code are unchanged. Before MG-750 --json was ignored here.
        Json out = Json::object();
        out["ok"] = Json(check.ok());
        out["diagnostics"] = validateDiagnosticsJson(check.diagnostics);  // MG-2369: equal to MCP, so without MG-2238's quote
        if (!check.flags.empty()) out["flags"] = mgl::songFlagsJson(check.flags);  // MG-1982
        std::cout << out.dump(2) << "\n";
        if (!check.document) {
            CliExit e = mgl::cliExitCode(check.diagnostics);
            return code(e == CliExit::Ok ? CliExit::Parse : e);
        }
        return check.preview->ok ? 0 : code(mgl::cliExitCode(check.preview->diagnostics));
    }
    if (!check.document) {
        CliExit e = mgl::cliExitCode(check.diagnostics);
        if (e == CliExit::Ok) e = CliExit::Parse;
        return code(e);
    }
    const mgl::Document* doc = &*check.document;
    const mgl::PreviewReport& r = *check.preview;
    if (a.has("lint")) {  // MG-619: plan lint after validation (also when validation failed, so structural findings still show)
        mgl::LintOptions lo;
        lo.engineCells = true;  // MG-3793: every refusing engine cell, not only the first
        auto lint = mgl::lintPlan(*doc, lo);
        mgl::PlanPlaces(doc, *text).apply(lint.findings);  // MG-4024
        if (a.has("json")) {
            Json out = mgl::lintReportJson(lint);
            mgl::addCheckErrors(out, mgl::checkErrorsNotInLint(lint, check.diagnostics));  // MG-5331: a refused plan never answers ok
            out["validation"] = diagnosticsJson(r.diagnostics, *text);
            out["validationOk"] = Json(r.ok);
            if (!check.flags.empty()) out["flags"] = mgl::songFlagsJson(check.flags);  // MG-1982
            std::cout << out.dump(2) << "\n";
        } else {
            // MG-1723: one line per problem. Identical validation diagnostics once; a validation diagnostic that a paired
            // lint rule repeats on the same line is left to the lint line (it carries the fix). One summary, last.
            static const std::map<std::string, std::string> kPairs = {{"mgl.compile.no_effect", "lint.directive.no_effect"},
                                                                       {"mgl.compile.theme_loop", "lint.theme.loop_length"},
                                                                       {"mgl.compile.engine_failed", "lint.engine.precondition"},  // MG-3793
                                                                       {"mgl.sem.duplicate_name", "lint.names.duplicate"},  // MG-3001
                                                                       {"mgl.motif.duplicate_name", "lint.names.duplicate"}};
            std::size_t counts[3] = {0, 0, 0};  // errors, warnings, notes
            auto tally = [&](mgl::Severity sv) {
                if (sv == mgl::Severity::Error) ++counts[0];
                else if (sv == mgl::Severity::Warning) ++counts[1];
                else ++counts[2];
            };
            std::set<std::tuple<int, std::string, int, int, std::string>> seen;
            for (const auto& d : check.diagnostics) {
                if (!seen.insert({static_cast<int>(d.severity), d.code, d.location.line, d.location.column, d.message}).second) continue;
                if (auto pair = kPairs.find(d.code); pair != kPairs.end() && d.location.known()) {
                    const bool repeated = std::any_of(lint.findings.begin(), lint.findings.end(), [&](const mgl::LintFinding& f) {
                        return f.rule == pair->second && f.location.known() && f.location.line == d.location.line;
                    });
                    if (repeated) continue;
                }
                std::cerr << a.positional[0] << ": " << withPlace(quotedDiagnostic(d, *text), d.severity, d.place) << "\n";
                tally(d.severity);
            }
            for (const auto& f : lint.findings) {
                std::cout << a.positional[0] << ": " << withPlace(quotedLintFinding(f, *text), f.severity, f.place) << "\n";
                tally(f.severity);
            }
            // MG-3001: rules skipped for one reason share one line, reasons in the order they first appear.
            std::vector<std::pair<std::string, std::vector<std::string>>> skipped;
            for (const auto& [rule, why] : lint.rulesSkipped) {
                auto at = std::find_if(skipped.begin(), skipped.end(), [&](const auto& g) { return g.first == why; });
                if (at == skipped.end()) skipped.push_back({why, {rule}});
                else at->second.push_back(rule);
            }
            for (const auto& [why, rules] : skipped) {
                std::cout << a.positional[0] << ": skipped ";
                if (rules.size() > 1) std::cout << rules.size() << " rules: ";
                for (std::size_t k = 0; k < rules.size(); ++k) std::cout << (k ? ", " : "") << rules[k];
                std::cout << ": " << why << "\n";
            }
            printFlags(check.flags);
            std::cout << "lint " << a.positional[0] << " errors=" << counts[0] << " warnings=" << counts[1] << " notes=" << counts[2] << "\n";
        }
        if (!r.ok) return code(mgl::cliExitCode(r.diagnostics));
        if (!lint.ok()) return code(CliExit::Validation);
        if (a.has("json")) return 0;
        return a.has("value-ranges") ? printValueRanges(*doc) : 0;  // MG-1723: the summary above was the last line
    }
    if (!r.ok) return code(mgl::cliExitCode(r.diagnostics));
    std::size_t warnings = 0, notes = 0;
    for (const auto& d : r.diagnostics) {
        warnings += d.severity == mgl::Severity::Warning;
        notes += d.severity == mgl::Severity::Note;
    }
    std::cout << "ok " << a.positional[0] << " warnings=" << warnings << " notes=" << notes << "\n";
    printFlags(check.flags);
    return a.has("value-ranges") ? printValueRanges(*doc) : 0;
}

// MG-2341: `mgl diff A B` compares the canonical text forms of two plans (layout, spacing, comments and line endings
// do not count). Equal: "same: A B", exit 0. Different: a line diff ("- " only in A, "+ " only in B; removed lines
// before added ones at each change) and "differ: N removed, M added", exit 5.
std::vector<std::string> canonicalLines(const std::string& text) {
    std::vector<std::string> lines;
    std::size_t at = 0;
    while (at < text.size()) {
        const std::size_t nl = text.find('\n', at);
        if (nl == std::string::npos) {
            lines.push_back(text.substr(at));
            break;
        }
        lines.push_back(text.substr(at, nl - at));
        at = nl + 1;
    }
    return lines;
}

int cmdDiff(const Args& a) {
    if (a.positional.size() != 2) return usage("diff takes exactly two plans, A and B");
    std::string canon[2];
    for (int i = 0; i < 2; ++i) {
        int ec = 0;
        if (!planSizeOk(a.positional[i], ec)) return ec;
        auto text = readInput(a.positional[i], ec);
        if (!text) return ec;
        auto f = mgl::formatSource(*text, mgl::OutputForm::Text);
        if (!f.ok()) {
            printDiagnostics(a.positional[i], f.diagnostics);
            return code(mgl::cliExitCode(f.diagnostics));
        }
        canon[i] = *f.text;
    }
    if (canon[0] == canon[1]) {
        std::cout << "same: " << a.positional[0] << " " << a.positional[1] << "\n";
        return 0;
    }
    const auto x = canonicalLines(canon[0]), y = canonicalLines(canon[1]);
    std::size_t pre = 0;
    while (pre < x.size() && pre < y.size() && x[pre] == y[pre]) ++pre;
    std::size_t suf = 0;
    while (suf < x.size() - pre && suf < y.size() - pre && x[x.size() - 1 - suf] == y[y.size() - 1 - suf]) ++suf;
    const std::size_t n = x.size() - pre - suf, m = y.size() - pre - suf;
    std::vector<std::string> out;  // "- " / "+ " lines in document order
    std::size_t removed = 0, added = 0;
    auto rem = [&](std::size_t i) { out.push_back("- " + x[pre + i]); ++removed; };
    auto add = [&](std::size_t j) { out.push_back("+ " + y[pre + j]); ++added; };
    constexpr std::size_t kMaxCells = 16'000'000;
    if (n == 0 || m == 0 || (n + 1) * (m + 1) > kMaxCells) {
        for (std::size_t i = 0; i < n; ++i) rem(i);
        for (std::size_t j = 0; j < m; ++j) add(j);
    } else {
        // L[i][j] = LCS length of x-middle[i..] and y-middle[j..]
        std::vector<std::uint32_t> L((n + 1) * (m + 1), 0);
        auto at = [&](std::size_t i, std::size_t j) -> std::uint32_t& { return L[i * (m + 1) + j]; };
        for (std::size_t i = n; i-- > 0;)
            for (std::size_t j = m; j-- > 0;)
                at(i, j) = x[pre + i] == y[pre + j] ? at(i + 1, j + 1) + 1 : std::max(at(i + 1, j), at(i, j + 1));
        std::size_t i = 0, j = 0;
        while (i < n || j < m) {
            if (i < n && j < m && x[pre + i] == y[pre + j]) {
                ++i;
                ++j;
            } else if (i < n && (j == m || at(i + 1, j) >= at(i, j + 1))) {
                rem(i++);
            } else {
                add(j++);
            }
        }
    }
    for (const auto& line : out) std::cout << line << "\n";
    std::cout << "differ: " << removed << " removed, " << added << " added\n";
    return code(CliExit::Validation);
}

int cmdFormat(const Args& a) {
    if (a.positional.size() != 1) return usage("format takes exactly one PLAN");
    if (a.has("check") && a.has("out")) return usage("--check and --out cannot be combined");
    if (a.has("out"))  // MG-1716, MG-4870
        if (const auto why = fileClash(a.get("out"), {a.positional[0]}, "--out is the input file '" + a.positional[0] + "'; format never overwrites the plan it reads"); !why.empty()) {
            std::cerr << "error: " << why << "\n";
            return code(CliExit::Usage);
        }
    int ec = 0;
    if (!planSizeOk(a.positional[0], ec)) return ec;  // every form (print, --check, --out), before any write
    auto text = readInput(a.positional[0], ec);
    if (!text) return ec;
    auto f = mgl::formatSource(*text, a.has("json") ? mgl::OutputForm::Json : mgl::OutputForm::Text);
    printDiagnostics(a.positional[0], f.diagnostics);
    if (!f.ok()) return code(mgl::cliExitCode(f.diagnostics));
    if (a.has("check")) {
        std::string normalized = *text;
        std::erase(normalized, '\r');
        if (normalized != *f.text) {
            std::cerr << a.positional[0] << ": not canonical (run: midigenesis mgl format " << a.positional[0] << " --out FILE)\n";
            return code(CliExit::Validation);
        }
        std::cout << "canonical " << a.positional[0] << "\n";
        return 0;
    }
    if (a.has("out")) return writeText(a.get("out"), *f.text);
    std::cout << *f.text;
    return 0;
}

Json sourceMapJson(const mgl::SourceMap& m) {
    Json a = Json::array();
    for (const auto& e : m.entries) {
        Json j = Json::object();
        j["kind"] = mgl::sourceKindName(e.kind);
        j["scorePath"] = e.scorePath;
        j["astPath"] = e.astPath;
        j["origin"] = e.origin;
        if (!e.section.empty()) j["section"] = e.section;
        if (e.location.known()) { j["line"] = e.location.line; j["column"] = e.location.column; }
        if (e.kind == mgl::SourceKind::Notes) {
            Json ids = Json::array();
            for (auto id : e.noteIds) ids.push(Json(static_cast<std::int64_t>(id)));
            j["noteIds"] = ids;
        }
        a.push(j);
    }
    Json root = Json::object();
    root["schema"] = "midigenesis.mgl.sourcemap";
    root["version"] = 1;
    root["entries"] = a;
    return root;
}

std::optional<int> soundRulesOf(const std::string& text) {
    if (text == "1" || text == "2" || text == "3") return text[0] - '0';
    return std::nullopt;
}

// `filesNamed`: the write step failed and its message has named the state of every file.
int compileToFiles(const Args& a, bool& filesNamed) {
    if (a.positional.size() != 1) return usage("compile takes exactly one PLAN");
    if (!a.has("out")) return usage("compile needs --out FILE.mid");
    {   // MG-4755: --project may name the --base project (editing in place; its .bak keeps the earlier one), nothing else may
        const NamedFile out{"--out", a.get("out")}, project{"--project", a.get("project"), true}, map{"--source-map", a.get("source-map")};
        const NamedFile plan{"the plan", a.positional[0]}, base{"the --base file", a.get("base")};
        if (int rc = refuseClash({out, project, map}, {plan})) return rc;
        if (int rc = refuseClash({out, map, backupOf(project)}, {base})) return rc;
        if (const auto why = midiOverSong(out, "; --project FILE.mgproj also saves a project"); !why.empty()) {  // MG-5327
            std::cerr << "error: " << why << "\n";
            return code(CliExit::Usage);
        }
    }
    mgl::CompileOptions o;
    if (a.has("seed")) {
        auto s = parseSeed(a.get("seed"));
        if (!s) return usage("--seed must be a decimal integer 0..18446744073709551615");
        o.seed = *s;
    }
    if (a.has("engine-mode")) {  // MG-760 (R6-200)
        auto m = gen::engineModeFromName(a.get("engine-mode"));
        if (!m) return usage(std::string("--engine-mode must be one of ") + gen::kEngineModeValues);
        o.engineMode = *m;
    }
    o.followChords = a.has("follow-chords");  // MG-1539: lead engines follow the chords (off by default)
    // MG-1544: on for a new song (owner 2026-12-21); with --base the setting stored in the base holds.
    if (a.has("guard-pad-bass") && a.has("no-guard-pad-bass")) return usage("give --guard-pad-bass or --no-guard-pad-bass, not both");
    if (a.has("guard-pad-bass") || !a.has("base")) o.guardPadBass = true;
    if (a.has("no-guard-pad-bass")) o.guardPadBass = false;
    if (a.has("one-note-riff")) {
        if (!o.guardPadBass.value_or(false)) return usage("--one-note-riff needs the pad and bass guard (--guard-pad-bass)");
        std::stringstream roles(a.get("one-note-riff"));
        for (std::string name; std::getline(roles, name, ',');) {
            auto role = roleFromName(name);
            if (!role.ok()) return usage("--one-note-riff names an unknown role '" + name + "'");
            o.oneNoteRiff.push_back(role.value());
        }
    }
    o.songTheme = a.has("song-theme");  // MG-1474: one song-level stream per lead track (off by default)
    if (a.has("seed-keys")) {  // MG-4160: MG-1271's stable mode, reachable by choice (name is the default and unchanged)
        const std::string k = a.get("seed-keys");
        if (k == "name") o.cellSeedKeys = mgl::CellSeedKeys::Name;
        else if (k == "position") o.cellSeedKeys = mgl::CellSeedKeys::Position;
        else return usage("--seed-keys must be one of name|position");
    }
    if (a.has("sound-rules")) {  // MG-3487
        const auto rules = soundRulesOf(a.get("sound-rules"));
        if (!rules) return usage("--sound-rules must be one of 1|2|3");
        o.soundRules = *rules;
    }
    if (a.has("drum-feel")) {  // MG-2072
        const auto percent = parseSeed(a.get("drum-feel"));
        if (!percent || *percent > 100) return usage("--drum-feel must be a whole percentage, 0..100");
        o.drumFeelPercent = static_cast<int>(*percent);
    }
    int ec = 0;
    std::optional<Composition> base;
    if (a.has("base")) {
        base = loadComposition(a.get("base"), ec);
        if (!base) return ec;
        o.base = &*base;
    }
    std::string planText;  // MG-2238: the diagnostics quote it
    auto doc = loadPlan(a.positional[0], ec, &planText);
    if (!doc) return ec;
    auto r = mgl::compile(*doc, o);
    printDiagnostics(a.positional[0], r.diagnostics, planText);
    for (const auto& e : r.phraseStructure) {  // MG-1474: only with --song-theme
        std::cerr << "phrase structure: " << e.track << " " << e.section << ":";
        for (const auto& l : e.labels) std::cerr << " " << l;
        std::cerr << "\n";
    }
    if (!r.ok()) return code(mgl::cliExitCode(r.diagnostics));
    for (const auto& repair : r.padBassRepairs) std::cout << gen::padBassRepairText(repair) << "\n";  // MG-1544
    const Composition& c = *r.composition;
    if (base)
        if (int rc = refuseLocked(*base, c, orch::ControllerSource::PlanOnly); rc != 0) return rc;  // MG-3558: before the first file
    if (base) {  // MG-4820: a plan has no place for fitted words; the base file keeps them unless --project writes over it
        std::error_code ec2;
        const bool over = a.has("project") && std::filesystem::equivalent(pathFromUtf8(a.get("project")), pathFromUtf8(a.get("base")), ec2);
        const std::string lost = midi::droppedWordsText(midi::fittedWordsText(*base), over ? "" : "the base song");
        if (!lost.empty()) std::cerr << "note: " << lost << "\n";
    }
    if (base && o.cellSeedKeys == mgl::CellSeedKeys::Name) {  // MG-4160, MG-5373: a renamed part draws its engine notes again; say so first
        if (const auto parts = mgl::renamedParts(*base, *doc); !parts.empty()) {
            const std::string added = mgl::joinedNames(parts.added);
            std::cerr << "warning: [mgl.compile.part_renamed] renamed or replaced: the base song has " << mgl::joinedNames(parts.missing)
                      << ", this plan has " << added << " instead; the engine notes of " << added
                      << " are drawn again. --seed-keys position, used from the first compile on, keeps the notes when a part is renamed, not when"
                         " parts are added in front, removed or moved.\n";
        }
    }
    midi::SmfExportReport midiReport;  // MG-830: the same export report as every MIDI export path (stderr)
    const auto smf = midi::writeSmf(midi::compositionToSmf(c, midi::SmfExportVersion::V3, &midiReport));
    std::vector<FileToWrite> files{{a.get("out"), std::string(smf.begin(), smf.end())}};
    if (a.has("project")) {
        // MG-1398: the project keeps the plan it comes from, so `mgl decompile` can return it.
        const auto plan = mgl::formatText(*doc);
        files.push_back({a.get("project"), projectText(c, plan.ok() ? *plan.text : std::string()), true});
        if (int w = refuseTooLarge(files.back().bytes)) return w;
    }
    if (a.has("source-map")) files.push_back({a.get("source-map"), sourceMapJson(r.sourceMap).dump(1) + "\n"});
    if (int w = writeTogether(files, [&a] { sayReplacedInput("--project", a.get("base"), "the --base file", a.get("project")); })) {  // MG-4759
        filesNamed = true;
        return w;
    }
    exporter::printMidiExportReport(std::cerr, pathToUtf8(pathFromUtf8(a.get("out")).filename()), midiReport);
    std::size_t notes = 0;
    for (const auto& t : c.tracks) notes += t.notes.size();
    // MG-4292: a locked muted part of --base is kept as it is and written with sound (no --exclude-muted here).
    for (const auto& line : exporter::mutedPartLines(c, false, false)) std::cout << "muted_part: " << line << "\n";
    std::cout << "wrote " << a.get("out") << " tracks=" << c.tracks.size() << " notes=" << notes << " bars=" << c.totalBars() << " seed=" << o.seed << "\n";
    printFlags(mgl::songFlags(c));
    // MG-618: run the hard gate with the plan's REGISTERs and list every reason when it fails (the compile still succeeded).
    analysis::GateConfig gc;
    for (const auto& ts : doc->tracks)
        if (ts.registerLow && ts.registerHigh) {
            auto lo = mgl::pitchToMidi(*ts.registerLow), hi = mgl::pitchToMidi(*ts.registerHigh);
            if (lo.ok() && hi.ok()) gc.declaredRegisters[ts.name] = {lo.value(), hi.value(), *ts.registerLow + ".." + *ts.registerHigh};
        }
    const auto gate = analysis::hardGate(c, gc);
    if (!gate.passed) {
        std::size_t n = 0;
        for (const auto& d : gate.diagnostics) n += d.severity == Severity::Error ? 1 : 0;
        std::cout << "gate: fail (" << n << (n == 1 ? " reason" : " reasons") << ", range check " << gate.rangeCheckVersion << ")\n";  // MG-4139
        for (const auto& d : gate.diagnostics)
            if (d.severity == Severity::Error) std::cout << "  [" << d.code << "] " << d.message << "\n";
    }
    return 0;
}

// MG-4570: a compile that ends without writing says so, and that a file under the --out name is the older one.
void sayNoFileWritten(const std::string& out) {
    std::error_code ec;
    std::cerr << "no file was written";
    if (!out.empty() && std::filesystem::is_regular_file(pathFromUtf8(out), ec)) std::cerr << "; " << out << " is the older file, unchanged";
    std::cerr << "\n";
}

int cmdCompile(const Args& a) {
    bool filesNamed = false;
    const int rc = compileToFiles(a, filesNamed);
    if (rc != 0 && !filesNamed) sayNoFileWritten(a.get("out"));
    return rc;
}

Json previewJson(const mgl::PreviewReport& r, std::string_view text = {}) {  // MG-2238: with the plan's text the diagnostics quote it
    Json root = Json::object();
    root["ok"] = r.ok;
    const auto& e = r.estimate;
    Json est = Json::object();
    est["bars"] = e.bars;
    est["ticks"] = static_cast<std::int64_t>(e.ticks);
    est["seconds"] = e.seconds;
    est["tracks"] = static_cast<std::int64_t>(e.tracks);
    est["sections"] = static_cast<std::int64_t>(e.sections);
    est["activeCells"] = static_cast<std::int64_t>(e.activeCells);
    est["engineCells"] = static_cast<std::int64_t>(e.engineCells);
    est["themeCells"] = static_cast<std::int64_t>(e.themeCells);
    est["mutedCells"] = static_cast<std::int64_t>(e.mutedCells);
    est["chords"] = static_cast<std::int64_t>(e.chords);
    est["patchOps"] = static_cast<std::int64_t>(e.patchOps);
    est["themeNotes"] = static_cast<std::int64_t>(e.themeNotes);
    est["engineNoteUpperBound"] = static_cast<std::int64_t>(e.engineNoteUpperBound);
    est["noteUpperBound"] = static_cast<std::int64_t>(e.noteUpperBound);
    est["withinLimits"] = e.withinLimits;
    root["estimate"] = est;
    Json ch = Json::array();
    for (const auto& c : r.changes) {
        Json j = Json::object();
        j["kind"] = c.kind;
        if (!c.detail.empty()) j["detail"] = c.detail;
        if (!c.track.empty()) j["track"] = c.track;
        if (!c.section.empty()) j["section"] = c.section;
        if (!c.engine.empty()) j["engine"] = c.engine;
        if (c.end > c.start) { j["start"] = static_cast<std::int64_t>(c.start); j["end"] = static_cast<std::int64_t>(c.end); }
        if (c.count) j["count"] = static_cast<std::int64_t>(c.count);
        if (!c.path.empty()) j["path"] = c.path;
        ch.push(j);
    }
    root["changes"] = ch;
    if (!r.planPaths.empty()) {
        Json p = Json::array();
        for (const auto& s : r.planPaths) p.push(Json(s));
        root["planPaths"] = p;
    }
    if (!r.revision.empty()) root["revision"] = r.revision;
    if (r.cue) {  // MG-2339: plans with CUE only
        auto r3 = [](double v) { return std::round(v * 1000.0) / 1000.0; };
        Json secs = Json::array();
        for (const auto& t : r.sectionTimes) {
            Json o = Json::object();
            o["name"] = t.name;
            o["start_seconds"] = r3(t.startSeconds);
            o["end_seconds"] = r3(t.endSeconds);
            secs.push(o);
        }
        root["sections"] = secs;
        Json c = Json::object();
        c["seconds"] = r3(r.cue->seconds);
        c["end_seconds"] = r3(r.cue->endSeconds);
        c["tempo_bpm"] = r3(r.cue->tempoBpm);
        c["bar"] = r.cue->bar;
        root["cue"] = c;
    }
    root["diagnostics"] = diagnosticsJson(r.diagnostics, text);
    return root;
}

int cmdInspect(const Args& a) {
    if (a.positional.size() != 1) return usage("inspect takes exactly one PLAN");
    int ec = 0;
    std::optional<Composition> base;
    mgl::PreviewOptions o;
    if (a.has("base")) {
        base = loadComposition(a.get("base"), ec);
        if (!base) return ec;
        o.base = &*base;
    }
    std::string planText;
    auto doc = loadPlan(a.positional[0], ec, &planText);
    if (!doc) return ec;
    auto r = mgl::previewCompile(*doc, o);
    printDiagnostics(a.positional[0], r.diagnostics, planText);
    std::cout << previewJson(r, planText).dump(2) << "\n";
    return code(mgl::cliExitCode(r.diagnostics));
}

void printPairNews(const PairNews& news) {
    static std::string last;  // reading and saving can both meet the same damaged note
    if (news.message == last) return;
    last = news.message;
    if (!news.message.empty()) std::cerr << "note: [" << news.code << "] " << news.message << "\n";
}

// MG-5271: a save of these two files that was stopped between them is finished first by a command that writes (`writes`: its
// lock, held until it has saved); one that only reads works with the finished project and leaves the files alone.
std::optional<mgl::Project> loadProjectPair(const std::string& plan, const std::string& project, PairLock* writes, int& ec) {
    std::optional<std::string> finished;
    const auto refused = [&ec](const Error& e) {
        std::cerr << "error: " << e.message << "\n";
        ec = code(CliExit::Io);
        return std::nullopt;
    };
    if (writes) {
        PairOptions options;
        options.lock = writes;
        const auto news = finishUnfinishedSave(pathFromUtf8(plan), pathFromUtf8(project), options);
        if (!news.ok()) return refused(news.error());
        printPairNews(news.value());
    } else {
        auto unfinished = unfinishedSave(pathFromUtf8(plan), pathFromUtf8(project));
        if (!unfinished.ok()) return refused(unfinished.error());
        printPairNews(unfinished.value().news);
        finished = std::move(unfinished.value().projectText);
    }
    auto doc = loadPlan(plan, ec);
    if (!doc) return std::nullopt;
    auto score = loadComposition(project, ec, finished ? &*finished : nullptr);
    if (!score) return std::nullopt;
    return mgl::Project{std::move(*doc), std::move(*score)};
}

// MG-5271: both files are new or both are as before.
int savePair(const Args& a, PairLock& lock, const std::string& plan, const Composition& song) {
    PairOptions options;
    options.lock = &lock;
    options.say = printPairNews;
    bool planCopied = false;
    options.planCopied = &planCopied;
    const auto saved = savePlanAndProject({pathFromUtf8(a.get("out-plan")), pathFromUtf8(a.get("out-project")), plan, projectText(song)}, options);
    // MG-4759, MG-5326: a person who edits in place is told where the earlier files are, also when the disk did not confirm the save.
    if (saved.ok() || saved.error().message.ends_with("both files are new")) {
        sayReplacedInput("--out-project", a.positional[1], "the project", a.get("out-project"));
        if (planCopied) sayReplacedInput("--out-plan", a.positional[0], "the plan", a.get("out-plan"));
    }
    if (saved.ok()) return 0;
    if (saved.error().code == "pair.same_file") return usage(saved.error().message);
    std::cerr << "error: " << saved.error().message << "\n";
    return code(CliExit::Io);
}

int cmdRevision(const Args& a) {
    if (a.positional.size() != 2) return usage("revision takes PLAN and PROJECT");
    int ec = 0;
    auto p = loadProjectPair(a.positional[0], a.positional[1], nullptr, ec);
    if (!p) return ec;
    std::cout << mgl::revisionOf(*p) << "\n";
    return 0;
}

// MG-4759: `patch` and `fill` may write over the plan and the project they read, because people edit in place; every other
// pairing of an output with a file of the command is refused. `patchFile` is empty for `fill`.
int refusePairNames(const Args& a, const std::string& patchFile) {
    const NamedFile outPlan{"--out-plan", a.get("out-plan"), true}, outProject{"--out-project", a.get("out-project"), true};
    if (int rc = refuseClash({outPlan, outProject}, {{"the patch file", patchFile}})) return rc;
    if (int rc = refuseClash({outPlan}, {{"the project", a.positional[1]}})) return rc;
    if (int rc = refuseClash({outProject}, {{"the plan", a.positional[0]}})) return rc;
    if (int rc = refuseClash({backupOf(outProject)}, {{"the project", a.positional[1]}})) return rc;
    if (int rc = refuseClash({backupOf(outPlan)}, {{"the plan", a.positional[0]}})) return rc;  // MG-5326
    if (!a.has("out-plan")) return 0;
    const auto names = checkPairNames(pathFromUtf8(a.get("out-plan")), pathFromUtf8(a.get("out-project")));  // MG-5271: also its own files
    return names.ok() ? 0 : usage(names.error().message);
}

int cmdPatch(const Args& a) {
    if (a.positional.size() != 3) return usage("patch takes PLAN, PROJECT and PATCH");
    const bool dry = a.has("dry-run");
    const bool outs = a.has("out-plan") && a.has("out-project");
    if (dry == outs || (dry && (a.has("out-plan") || a.has("out-project"))))
        return usage("patch needs either --dry-run or both --out-plan and --out-project");
    if (int rc = refusePairNames(a, a.positional[2])) return rc;
    int ec = 0;
    PairLock lock;
    auto p = loadProjectPair(a.positional[0], a.positional[1], dry ? nullptr : &lock, ec);
    if (!p) return ec;
    auto text = readInput(a.positional[2], ec);
    if (!text) return ec;
    auto tx = mgl::loadTransactionJson(*text);
    printDiagnostics(a.positional[2], tx.diagnostics);
    if (!tx.ok()) return code(CliExit::Parse);
    if (dry) {
        auto r = mgl::previewTransaction(*p, *tx.transaction);
        printDiagnostics(a.positional[2], r.diagnostics);
        if (r.ok) {  // MG-3558: the dry run refuses what the real run refuses
            mgl::Project changed = *p;
            if (mgl::applyTransaction(changed, *tx.transaction).ok)
                if (int rc = refuseLocked(p->score, changed.score); rc != 0) return rc;
        }
        std::cout << previewJson(r).dump(2) << "\n";
        return code(mgl::cliExitCode(r.diagnostics));
    }
    const Composition before = p->score;
    auto r = mgl::applyTransaction(*p, *tx.transaction);
    printDiagnostics(a.positional[2], r.diagnostics);
    if (!r.ok) return code(mgl::cliExitCode(r.diagnostics));
    if (int rc = refuseLocked(before, p->score); rc != 0) return rc;  // MG-3558: before the plan and the song are written
    auto planOut = planText(p->plan, endsWith(a.get("out-plan"), ".json"), a.get("out-plan"), ec);
    if (!planOut) return ec;
    if (int w = savePair(a, lock, *planOut, p->score)) return w;
    Json receipt = Json::object();
    receipt["ok"] = true;
    receipt["beforeRevision"] = r.beforeRevision;
    receipt["afterRevision"] = r.afterRevision;
    receipt["notesAdded"] = static_cast<std::int64_t>(r.diff.notesAdded.size());
    receipt["notesRemoved"] = static_cast<std::int64_t>(r.diff.notesRemoved.size());
    receipt["notesModified"] = static_cast<std::int64_t>(r.diff.notesModified.size());
    receipt["chordsChanged"] = static_cast<std::int64_t>(r.diff.chordsChanged.size());
    Json tracks = Json::array();
    for (const auto& t : r.diff.tracksChanged) tracks.push(Json(t));
    receipt["tracksChanged"] = tracks;
    Json paths = Json::array();
    for (const auto& s : r.diff.planPaths) paths.push(Json(s));
    receipt["planPaths"] = paths;
    if (gen::padBassGuardOf(p->score).on) receipt["padBassRepairs"] = gen::padBassRepairsJson(r.padBassRepairs);  // MG-1544
    gen::addEngineSwaps(receipt, r.engineSwaps);  // MG-4278
    if (!r.droppedOverlaps.empty()) {  // MG-1643: new notes left out for a same-pitch overlap (absent when none)
        Json dropped = Json::array();
        for (const auto& d : r.droppedOverlaps) {
            Json e = Json::object();
            e["track"] = d.track;
            e["bar"] = d.bar;
            e["beat"] = d.beat;
            e["pitch"] = d.pitch;
            e["reason"] = d.reason;
            dropped.push(e);
        }
        receipt["droppedOverlaps"] = dropped;
    }
    std::cout << receipt.dump(2) << "\n";
    return 0;
}

// MG-3756: the section-to-section contrast readout (report only).
int cmdContrast(const Args& a) {
    if (a.positional.size() != 1) return usage("contrast takes exactly one PLAN");
    std::uint64_t seed = 1;
    if (a.has("seed")) {
        auto s = parseSeed(a.get("seed"));
        if (!s) return usage("--seed must be a whole number 0..2^64-1");
        seed = *s;
    }
    int ec = 0;
    auto doc = loadPlan(a.positional[0], ec);
    if (!doc) return ec;
    auto r = mgl::sectionContrast(*doc, seed);
    if (!r.ok) {
        printDiagnostics(a.positional[0], r.diagnostics);
        return code(mgl::cliExitCode(r.diagnostics));
    }
    if (a.has("json")) std::cout << mgl::contrastJson(r).dump(2) << "\n";
    else std::cout << mgl::contrastText(r);
    return 0;
}

// MG-3833: what each direction of the plan changes in the notes (report only).
int cmdEffects(const Args& a) {
    if (a.positional.size() != 1) return usage("effects takes exactly one PLAN");
    mgl::CompileOptions o;
    if (a.has("seed")) {
        const auto s = parseSeed(a.get("seed"));
        if (!s) return usage("--seed must be a whole number 0..2^64-1");
        o.seed = *s;
    }
    if (a.has("sound-rules")) {
        const auto rules = soundRulesOf(a.get("sound-rules"));
        if (!rules) return usage("--sound-rules must be one of 1|2|3");
        o.soundRules = *rules;
    }
    int ec = 0;
    const auto doc = loadPlan(a.positional[0], ec);
    if (!doc) return ec;
    const auto r = mgl::directionEffects(*doc, o);
    if (!r.ok) {
        printDiagnostics(a.positional[0], r.diagnostics);
        return code(mgl::cliExitCode(r.diagnostics));
    }
    if (a.has("json")) std::cout << mgl::directionJson(r).dump(2) << "\n";
    else std::cout << mgl::directionText(r);
    return 0;
}

// MG-1966: the phrase-end report (contract specs/1966-*/contracts/phrase-ends.md). Read-only; compiles with seed 1.
int cmdPhraseEnds(const Args& a) {
    if (a.positional.size() != 1) return usage("phrase-ends takes exactly one PLAN");
    int ec = 0;
    const auto doc = loadPlan(a.positional[0], ec);
    if (!doc) return ec;
    const auto r = mgl::compile(*doc, mgl::CompileOptions{});
    if (!r.ok()) {
        printDiagnostics(a.positional[0], r.diagnostics);
        return code(mgl::cliExitCode(r.diagnostics));
    }
    std::cerr << gen::engineSwapLines(mgl::engineSwaps(r));  // the ends are read from these notes
    const auto ends = mgl::phraseEnds(*doc, *r.composition);
    if (a.has("json")) std::cout << mgl::phraseEndsJson(ends).dump(2) << "\n";
    else std::cout << mgl::phraseEndsText(ends);
    return 0;
}

// MG-1973: which section changes of a set of plans carry a transition (contract specs/1973-*/contracts/transitions-cli.md).
// Information only: exit 0 whatever it finds; exit 2 for a usage error. Writes nothing except --out.
int cmdTransitions(const Args& a) {
    namespace fs = std::filesystem;
    if (a.positional.empty()) return usage("transitions takes one or more PLAN files or folders");
    std::vector<fs::path> files;
    for (const auto& p : a.positional) {
        const fs::path in = pathFromUtf8(p);
        std::error_code ec;
        if (fs::is_regular_file(in, ec)) {
            files.push_back(in);
        } else if (fs::is_directory(in, ec)) {
            std::vector<fs::path> found;
            for (fs::recursive_directory_iterator it(in, ec), end; !ec && it != end; it.increment(ec)) {
                if (!it->is_regular_file(ec)) continue;
                const auto ext = it->path().extension().generic_string();
                if (ext == ".mgl" || ext == ".json") found.push_back(it->path());
            }
            if (ec) {
                std::cerr << "error: cannot read folder '" << p << "': " << ec.message() << "\n";
                return code(CliExit::Usage);
            }
            std::sort(found.begin(), found.end(), [](const fs::path& x, const fs::path& y) { return x.generic_string() < y.generic_string(); });
            files.insert(files.end(), found.begin(), found.end());
        } else {
            std::cerr << "error: cannot read '" << p << "' (no such file or folder)\n";
            return code(CliExit::Usage);
        }
    }
    if (a.has("out")) {
        for (const auto& f : files)
            if (const auto why = fileClash(a.get("out"), {pathToUtf8(f)}, "--out is the input file '" + pathToUtf8(f) + "'; transitions never writes over a plan it reads"); !why.empty()) {
                std::cerr << "error: " << why << "\n";
                return code(CliExit::Usage);
            }
    }
    std::vector<mgl::TransitionEntry> entries;
    for (const auto& f : files) {
        auto text = readText(pathToUtf8(f), kMaxInputBytes);
        if (!text) {
            std::cerr << "error: cannot read '" << pathToUtf8(f) << "': " << text.error().message << "\n";
            return code(CliExit::Usage);
        }
        std::string name = pathToUtf8(f);
        std::replace(name.begin(), name.end(), '\\', '/');  // the same names on every platform
        entries.push_back(mgl::transitionEntry(name, text.value(), gen::GeneratorRegistry::builtin()));
    }
    const std::string report = a.has("json") ? mgl::transitionReportJson(entries).dump(2) + "\n" : mgl::transitionReportText(entries);
    if (a.has("out")) return writeText(a.get("out"), report);
    std::cout << report;
    return 0;
}

// MG-3790: a song spec checked before the plan, the plan checked against it, and the two prompt texts. Nothing is sent.
int cmdSpec(const Args& a) {
    const auto show = [&](const orch::PromptTexts& p) {
        if (a.has("json")) {
            Json j = Json::object();
            j["system"] = p.system;
            j["user"] = p.user;
            std::cout << j.dump(2) << "\n";
        } else {
            std::cout << "== system ==\n" << p.system << "\n== user ==\n" << p.user << "\n";
        }
        return 0;
    };
    const std::string prompt = a.get("prompt");
    if (a.has("prompt") && prompt != "spec" && prompt != "plan") return usage("--prompt must be one of spec|plan");
    // MG-3950: the version of the prompt for the plan; with --plan also the rules that its answer is checked by.
    int promptVersion = 1;
    if (a.has("prompt-version")) {
        if (prompt != "plan" && !a.has("plan")) return usage("--prompt-version goes with --prompt plan or --plan PLAN");
        const auto v = parseSeed(a.get("prompt-version"));
        if (!v || *v < 1 || *v > orch::kPlanFromSpecVersionLast) return usage("--prompt-version must be 1 or 2");
        promptVersion = static_cast<int>(*v);
    }
    if (prompt == "spec") {
        if (!a.positional.empty() || a.get("brief").empty()) return usage("spec --prompt spec needs --brief TEXT and no SPEC");
        return show(orch::songSpecPrompt(a.get("brief")));
    }
    if (a.positional.size() != 1 || a.has("brief")) return usage("spec takes exactly one SPEC; --brief goes with --prompt spec");
    int ec = 0;
    const auto text = readInput(a.positional[0], ec);
    if (!text) return ec;
    const orch::SongSpecReading read = orch::readSongSpec(*text);
    std::vector<orch::SpecFinding> findings = read.spec ? orch::checkSongSpec(*read.spec) : read.findings;
    if (prompt == "plan" && findings.empty()) return show(orch::planFromSpecPrompt(*read.spec, promptVersion));
    if (a.has("plan") && read.spec) {
        const auto plan = readInput(a.get("plan"), ec);
        if (!plan) return ec;
        if (const int lexExit = refuseLexFailure(a.get("plan"), *plan)) return lexExit;
        const auto more = orch::checkPlanAgainstSpec(*read.spec, *plan, promptVersion);
        findings.insert(findings.end(), more.begin(), more.end());
    }
    const std::string limits = read.spec ? orch::specEngineLimits(*read.spec) : "";
    if (a.has("json")) {
        Json j = Json::object();
        j["ok"] = Json(findings.empty());
        j["findings"] = orch::specFindingsJson(findings);
        j["engine_limits"] = limits;
        std::cout << j.dump(2) << "\n";
    } else {
        for (const auto& f : findings) std::cout << orch::formatSpecFinding(f) << "\n";
        if (!limits.empty()) std::cout << "engine limits:\n" << limits << "\n";
        std::cout << "spec findings=" << findings.size() << "\n";
    }
    return findings.empty() ? 0 : code(CliExit::Validation);
}

// "3..4" -> {3, 4}; one number is one bar.
std::optional<std::pair<int, int>> parseBarRange(const std::string& s) {
    const auto dots = s.find("..");
    const auto first = parseSeed(s.substr(0, dots));
    const auto last = dots == std::string::npos ? first : parseSeed(s.substr(dots + 2));
    if (!first || !last || *first < 1 || *last < 1 || *first > 100000 || *last > 100000) return std::nullopt;
    return std::pair<int, int>{static_cast<int>(*first), static_cast<int>(*last)};
}

// MG-2708: what an offered fix would do. Reads the plan and the song; writes nothing.
int cmdFixPreview(const Args& a) {
    if (a.positional.size() != 1) return usage("fix-preview takes exactly one PLAN");
    orch::FixPreviewOptions options;
    std::size_t number = 0;
    if (a.has("problem")) {
        const auto n = parseSeed(a.get("problem"));
        if (!n || *n < 1 || *n > 100000) return usage("--problem must be a whole number from 1, as validate lists the problems");
        number = static_cast<std::size_t>(*n);
    }
    if (a.has("seed")) {
        const auto n = parseSeed(a.get("seed"));
        if (!n) return usage("--seed must be a whole number 0..2^64-1");
        options.seed = *n;
    }
    if (a.has("bars")) {
        const auto bars = parseBarRange(a.get("bars"));
        if (!bars) return usage("--bars must be A..B, bars counted from 1");
        options.firstBar = bars->first;
        options.lastBar = bars->second;
    }
    int ec = 0;
    const auto plan = readInput(a.positional[0], ec);
    if (!plan) return ec;
    if (const int lexExit = refuseLexFailure(a.positional[0], *plan)) return lexExit;
    std::optional<Composition> base;
    if (a.has("base")) {
        base = loadComposition(a.get("base"), ec);
        if (!base) return ec;
        options.base = &*base;
    }
    const auto preview = orch::previewFix(*plan, number, options);
    if (!preview.ok()) {
        const std::string& why = preview.error().code;
        std::cerr << "error: [" << why << "] " << preview.error().message << "\n";
        return code(why == "mgl.fix.no_such_problem" || why == "mgl.fix.bad_passage" ? CliExit::Usage : CliExit::Validation);
    }
    if (a.has("json")) std::cout << orch::fixPreviewJson(preview.value()).dump(2) << "\n";
    else std::cout << orch::fixPreviewText(preview.value());
    return preview.value().safe() ? 0 : code(CliExit::Validation);
}

// MG-3758: a fill into the next section as one transaction (the patch command's rules: dry run or both outputs, locks refused).
int cmdFill(const Args& a) {
    if (a.positional.size() != 2) return usage("fill takes PLAN and PROJECT");
    if (!a.has("track") || !a.has("before") || !a.has("seed")) return usage("fill needs --track, --before and --seed");
    const bool dry = a.has("dry-run");
    const bool outs = a.has("out-plan") && a.has("out-project");
    if (dry == outs || (dry && (a.has("out-plan") || a.has("out-project"))))
        return usage("fill needs either --dry-run or both --out-plan and --out-project");
    if (int rc = refusePairNames(a, {})) return rc;
    mgl::FillRequest req;
    req.track = a.get("track");
    req.beforeSection = a.get("before");
    auto seed = parseSeed(a.get("seed"));
    if (!seed) return usage("--seed must be a whole number 0..2^64-1");
    req.seed = *seed;
    if (a.has("bars")) {
        auto b = parseSeed(a.get("bars"));
        if (!b || *b > 1000) return usage("--bars must be a whole number 1..4");
        req.bars = static_cast<int>(*b);
    }
    if (a.has("strategy")) req.strategy = a.get("strategy");
    int ec = 0;
    PairLock lock;
    auto p = loadProjectPair(a.positional[0], a.positional[1], dry ? nullptr : &lock, ec);
    if (!p) return ec;
    auto plan = mgl::planFill(*p, req);
    if (!plan.ok()) {
        std::cerr << "error: [" << plan.error().code << "] " << plan.error().message << "\n";
        return code(CliExit::Validation);
    }
    const Composition before = p->score;
    auto r = mgl::applyTransaction(*p, plan.value().transaction);
    printDiagnostics(a.positional[0], r.diagnostics);
    if (!r.ok) return code(mgl::cliExitCode(r.diagnostics));
    if (int rc = refuseLocked(before, p->score); rc != 0) return rc;
    const auto& leftOut = plan.value().paramsLeftOut;  // MG-4160: told, never silent
    if (!leftOut.empty()) {
        std::string names;
        for (const auto& n : leftOut) names += (names.empty() ? "" : ", ") + n;
        std::cerr << "note: [mgl.fill.params_left_out] the fill engine '" << req.strategy << "' does not take " << names
                  << "; the fill bars were made without " << (leftOut.size() == 1 ? "it" : "them") << " and the part keeps "
                  << (leftOut.size() == 1 ? "it" : "them") << "\n";
    }
    if (!dry) {
        auto planOut = planText(p->plan, endsWith(a.get("out-plan"), ".json"), a.get("out-plan"), ec);
        if (!planOut) return ec;
        if (int w = savePair(a, lock, *planOut, p->score)) return w;
    }
    Json receipt = Json::object();
    receipt["ok"] = true;
    receipt["dryRun"] = dry;
    receipt["beforeRevision"] = r.beforeRevision;
    receipt["afterRevision"] = r.afterRevision;
    receipt["fromBar"] = plan.value().fromBar;
    receipt["toBar"] = plan.value().toBar;
    if (!leftOut.empty()) {
        Json names = Json::array();
        for (const auto& n : leftOut) names.push(Json(n));
        receipt["paramsLeftOut"] = names;
    }
    receipt["notesAdded"] = static_cast<std::int64_t>(r.diff.notesAdded.size());
    receipt["notesRemoved"] = static_cast<std::int64_t>(r.diff.notesRemoved.size());
    receipt["notesModified"] = static_cast<std::int64_t>(r.diff.notesModified.size());
    if (!dry && r.diff.notesAdded.size() + r.diff.notesRemoved.size() + r.diff.notesModified.size() > 0)  // MG-4264
        receipt["note"] = "the fill is only in the project file; the plan file is the plan without it, so compiling that plan gives the song without the fill";
    gen::addEngineSwaps(receipt, r.engineSwaps);  // MG-4278
    std::cout << receipt.dump(2) << "\n";
    return 0;
}

// MG-3761: an MGL skeleton from an arrangement template.
int cmdScaffold(const Args& a) {
    if (!a.positional.empty()) return usage("scaffold takes no positional arguments");
    if (!a.has("template")) return usage("scaffold needs --template ID");
    mgl::ScaffoldOptions o;
    o.templateId = a.get("template");
    if (a.has("key")) o.key = a.get("key");
    auto text = mgl::scaffoldText(o);
    if (!text.ok()) return usage("[" + text.error().code + "] " + text.error().message);
    if (a.has("out")) return writeText(a.get("out"), text.value());
    std::cout << text.value();
    return 0;
}

int cmdDecompile(const Args& a) {
    if (a.positional.size() != 1) return usage("decompile takes exactly one FILE.mid or FILE.mgproj");
    const std::string& in = a.positional[0];
    if (int rc = refuseClash({{"--out", a.get("out")}}, {{"the song", in}})) return rc;  // MG-4755
    int ec = 0;
    mgl::DecompileResult r;
    mgl::DecompileOptions options;  // MG-3764: one track per lane unless --overlap-lanes
    options.overlapLanes = a.has("overlap-lanes");
    if (endsWith(in, ".mgproj")) {
        auto c = loadComposition(in, ec);
        if (!c) return ec;
        auto plan = projectPlan(in);  // MG-1398: the plan a compiled project comes from; --notes asks for the notes
        r = !a.has("notes") && plan && !plan.value().empty() ? mgl::decompile(*c, plan.value(), options) : mgl::decompile(*c, options);
    } else {
        std::error_code fec;
        if (!std::filesystem::is_regular_file(pathFromUtf8(in), fec)) {
            std::cerr << "error: cannot read '" << in << "' (no such file)\n";
            return code(CliExit::Io);
        }
        auto bytes = midi::readFileBytes(in);
        if (!bytes) {
            std::cerr << "error: cannot read '" << in << "': " << bytes.error().message << "\n";
            return code(CliExit::Io);
        }
        r = mgl::decompileMidi(bytes.value(), options);
    }
    printDiagnostics(in, r.diagnostics);
    if (!r.ok()) return code(mgl::cliExitCode(r.diagnostics));
    auto text = planText(*r.document, a.has("json"), in, ec);
    if (!text) return ec;
    if (a.has("out")) return writeText(a.get("out"), *text);
    std::cout << *text;
    return 0;
}

// MG-1600: an ABC tune or a JSON note list as a checked MGL plan and, with --project, the compiled song. A refused import
// writes nothing: both outputs are produced before the first file is written.
int cmdImport(const Args& a) {
    if (a.positional.size() != 1) return usage("import takes exactly one FILE.abc or FILE.json");
    const std::string& in = a.positional[0];
    const std::string format = a.has("format") ? a.get("format") : endsWith(in, ".abc") ? "abc" : endsWith(in, ".json") ? "json" : "";
    if (format != "abc" && format != "json") return usage("import needs a .abc or .json file, or --format abc|json");
    if (int rc = refuseClash({{"--out", a.get("out")}, {"--project", a.get("project"), true}}, {{"the file it reads", in}})) return rc;  // MG-4755
    // MG-4064: a file above the import limit is refused from its size, before its text is read (same code and message
    // as the import's own size check). A missing or unreadable file is left to readInput.
    {
        std::error_code sizeError;
        const auto size = std::filesystem::file_size(pathFromUtf8(in), sizeError);
        if (const mgl::LoadLimits limits; !sizeError && size > limits.maxBytes) {
            mgl::Diagnostic d;
            d.code = "mgl.schema.too_large";
            d.message = "the input is " + std::to_string(size) + " bytes; limit is " + std::to_string(limits.maxBytes);
            printDiagnostics(in, {d});
            return code(mgl::cliExitCode({d}));
        }
    }
    int ec = 0;
    auto text = readInput(in, ec);
    if (!text) return ec;
    const auto r = mgl::importSong(*text, format == "abc" ? mgl::ImportFormat::Abc : mgl::ImportFormat::NoteList);
    printDiagnostics(in, r.diagnostics);
    if (!r.ok()) return code(mgl::cliExitCode(r.diagnostics));
    auto plan = planText(*r.plan, endsWith(a.get("out"), ".json"), in, ec);
    if (!plan) return ec;
    std::vector<FileToWrite> files;  // MG-4759: written together or not at all
    if (a.has("project")) {
        files.push_back({a.get("project"), projectText(*r.song, mgl::formatText(*r.plan).text.value_or(std::string())), true});
        if (int w = refuseTooLarge(files.back().bytes)) return w;
    }
    if (a.has("out")) files.push_back({a.get("out"), *plan});
    if (int w = writeTogether(files)) return w;
    if (!a.has("out")) std::cout << *plan;
    return 0;
}

// MG-163: generated artifacts (pinned JSON schema, model-facing reference); no inputs, no options besides --out.
int cmdGenerated(const Args& a, const std::string& name, const std::string& text) {
    if (!a.positional.empty()) return usage(name + " takes no positional arguments");
    if (!a.flags.empty() || a.values.size() > (a.has("out") ? 1u : 0u)) return usage(name + " accepts only --out FILE");
    if (a.has("out")) return writeText(a.get("out"), text);
    std::cout << text;
    return 0;
}

// MG-724: the generated MGL 1 text grammar: EBNF (default), JSON grammar (--json) or its JSON Schema (--schema).
int cmdGrammar(const Args& a) {
    if (!a.positional.empty()) return usage("grammar takes no positional arguments");
    if (a.has("json") && a.has("schema")) return usage("grammar takes --json or --schema, not both");
    const std::string text = a.has("json") ? mgl::mglGrammarJsonText() : a.has("schema") ? mgl::mglGrammarSchemaText() : mgl::mglGrammarEbnf();
    if (a.has("out")) return writeText(a.get("out"), text);
    // The printed bytes equal the --out file bytes (LF): no CRLF translation of stdout on Windows for this command.
    std::cout.flush();
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    std::fwrite(text.data(), 1, text.size(), stdout);
    std::fflush(stdout);
    return 0;
}

// MG-166: seeded robustness campaign over the given plans (text or JSON); exit 5 when any finding is reported.
int cmdFuzz(const Args& a) {
    if (a.positional.empty()) return usage("fuzz needs at least one PLAN");
    if (!a.flags.empty()) return usage("fuzz accepts only --seed, --iterations and PLAN files");
    for (const auto& [k, v] : a.values)
        if (k != "seed" && k != "iterations") return usage("fuzz does not accept --" + k);
    mgl::FuzzOptions o;
    if (a.has("seed")) {
        auto s = parseSeed(a.get("seed"));
        if (!s) return usage("--seed must be a decimal integer 0..18446744073709551615");
        o.seed = *s;
    }
    if (a.has("iterations")) {
        auto n = parseSeed(a.get("iterations"));
        if (!n || *n == 0 || *n > 1000000) return usage("--iterations must be 1..1000000");
        o.iterations = static_cast<std::size_t>(*n);
    }
    std::vector<std::string> seeds;
    for (const auto& path : a.positional) {
        int ec = 0;
        auto text = readInput(path, ec);
        if (!text) return ec;
        if (const int lexExit = refuseLexFailure(path, *text)) return lexExit;
        seeds.push_back(std::move(*text));
    }
    const auto r = mgl::fuzzInputs(seeds, o);
    Json out = Json::object();
    out["seed"] = Json(o.seed);
    out["iterations"] = Json(static_cast<std::uint64_t>(o.iterations));
    out["cases"] = Json(static_cast<std::uint64_t>(r.cases));
    out["parsed"] = Json(static_cast<std::uint64_t>(r.parsed));
    out["compiled"] = Json(static_cast<std::uint64_t>(r.compiled));
    out["refused"] = Json(static_cast<std::uint64_t>(r.refused));
    out["max_case_seconds"] = Json(r.maxCaseSeconds);
    out["findings"] = Json(static_cast<std::uint64_t>(r.findings.size()));
    std::cout << out.dump(2) << "\n";
    for (const auto& f : r.findings)
        std::cerr << "finding " << f.kind << " in " << f.stage << " #" << f.index << ": " << mgl::sanitizeText(f.detail) << "\n";
    return r.ok() ? 0 : code(CliExit::Validation);
}


// MG-638: whole-mix register planner. Reports suggested REGISTER bands, overlaps and measured collisions; with --out it
// writes the proposed plan to a NEW file (never the input). The input plan is never modified.
int cmdRegisters(const Args& a) {
    if (a.positional.size() != 1) return usage("registers takes exactly one PLAN");
    mgl::RegisterPlanOptions o;
    if (a.has("seeds")) {
        o.seeds.clear();
        std::string list = a.get("seeds");
        std::size_t start = 0;
        while (start <= list.size()) {
            const std::size_t comma = list.find(',', start);
            const std::string item = list.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
            auto s = parseSeed(item);
            if (!s) return usage("--seeds must be 1 to 3 comma-separated decimal integers");
            o.seeds.push_back(*s);
            if (comma == std::string::npos) break;
            start = comma + 1;
        }
        if (o.seeds.empty() || o.seeds.size() > mgl::kMaxRegisterSeeds) return usage("--seeds must be 1 to 3 comma-separated decimal integers");
    }
    const std::string& plan = a.positional[0];
    if (const auto same = a.has("out") ? compareFiles(pathFromUtf8(plan), pathFromUtf8(a.get("out"))) : SameFile::No; same != SameFile::No) {
        // MG-4755, MG-4870: links and network paths count too, and "not known" is never taken for another file
        std::cerr << "error registers.same_path: "
                  << (same == SameFile::Yes ? "--out must name a new file; the planner never overwrites the plan '" + plan + "'"
                                            : "cannot tell whether --out and the plan are one file: " + a.get("out") + "; choose another name for --out; nothing was written")
                  << "\n";
        return code(CliExit::Validation);
    }
    int ec = 0;
    auto doc = loadPlan(plan, ec);
    if (!doc) return ec;
    const auto r = mgl::planRegisters(*doc, o);
    if (a.has("json")) std::cout << mgl::registerPlanJson(r).dump(2) << "\n";
    else if (r.ok()) std::cout << mgl::formatRegisterPlan(r, plan);
    if (!r.ok()) {
        if (!a.has("json")) std::cerr << mgl::formatRegisterPlan(r, plan);
        return code(r.errorCode == "registers.compile" ? CliExit::Generation : CliExit::Validation);
    }
    if (a.has("out")) return writeText(a.get("out"), r.proposedText);
    return 0;
}

// MG-5008: every subcommand with the options that it reads. An option that it does not read is refused, so no line that asks
// for a practice run or a check replaces a file.
struct Verb {
    const char* name;
    std::set<std::string> valued, flags;
    std::function<int(const Args&)> run;
};
const std::vector<Verb>& verbs() {
    static const std::vector<Verb> all = {
        {"validate", {"brief"}, {"json", "lint", "value-ranges"}, cmdValidate},
        {"format", {"out"}, {"json", "check"}, cmdFormat},
        {"diff", {}, {}, cmdDiff},
        {"compile",
         {"out", "seed", "project", "base", "source-map", "engine-mode", "drum-feel", "sound-rules", "one-note-riff", "seed-keys"},
         {"follow-chords", "song-theme", "guard-pad-bass", "no-guard-pad-bass"},
         cmdCompile},
        {"inspect", {"base"}, {}, cmdInspect},
        {"revision", {}, {}, cmdRevision},
        {"patch", {"out-plan", "out-project"}, {"dry-run"}, cmdPatch},
        {"decompile", {"out"}, {"json", "notes", "overlap-lanes"}, cmdDecompile},
        {"import", {"out", "format", "project"}, {}, cmdImport},
        {"schema", {"out"}, {}, [](const Args& a) { return cmdGenerated(a, "schema", mgl::mglSchemaText()); }},
        {"examples", {"out"}, {}, [](const Args& a) { return cmdGenerated(a, "examples", mgl::modelReferenceLintClean()); }},  // MG-3809
        {"coverage", {"out"}, {}, [](const Args& a) { return cmdGenerated(a, "coverage", mgl::coverageMatrix()); }},
        {"grammar", {"out"}, {"json", "schema"}, cmdGrammar},
        {"fuzz", {"seed", "iterations"}, {}, cmdFuzz},
        {"registers", {"out", "seeds"}, {"json"}, cmdRegisters},
        {"contrast", {"seed"}, {"json"}, cmdContrast},
        {"effects", {"seed", "sound-rules"}, {"json"}, cmdEffects},
        {"spec", {"plan", "prompt", "brief", "prompt-version"}, {"json"}, cmdSpec},
        {"phrase-ends", {}, {"json"}, cmdPhraseEnds},
        {"transitions", {"out"}, {"json"}, cmdTransitions},
        {"fill", {"track", "before", "seed", "bars", "strategy", "out-plan", "out-project"}, {"dry-run"}, cmdFill},
        {"fix-preview", {"problem", "bars", "base", "seed"}, {"json"}, cmdFixPreview},
        {"scaffold", {"template", "key", "out"}, {}, cmdScaffold},
    };
    return all;
}

}  // namespace

// Entry for `midigenesis mgl ...`; argv[1] is "mgl".
int runMglCommand(int argc, char** argv) {
    if (argc < 3) return usage("missing subcommand");
    const std::string sub = argv[2];
    for (const auto& v : verbs()) {
        if (sub != v.name) continue;
        const Args a = parseArgs(argc, argv, 3, v.valued, v.flags);
        if (a.error.empty()) return v.run(a);
        const bool unknown = a.error.rfind("unknown option", 0) == 0;
        const int rc = usage(unknown ? a.error + " for mgl " + sub + "; nothing was written" : a.error);
        if (sub == "compile") {  // MG-4570: a wrong option ends the reading of the options, so --out may stand behind it
            std::string out = a.get("out");
            for (int i = 3; out.empty() && i + 1 < argc; ++i)
                if (std::string(argv[i]) == "--out") out = argv[i + 1];
            sayNoFileWritten(out);
        }
        return rc;
    }
    return usage("unknown subcommand '" + sub + "'");
}
