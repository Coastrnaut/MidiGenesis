// midigenesis command line (MG-121). Uses the same mg_core as the studio; never links Qt or opens the network.
// Exit codes (MG-3749, MG-4283): the line "exit codes:" of usageText() below.
#include <cctype>
#include <cstdio>
#include <fstream>
#include <iterator>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#undef near
#undef far
#else
#include <unistd.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif
#endif
#include <cstdlib>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <variant>
#include <map>
#include <optional>
#include <limits>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "midigenesis/core/private_marks.h"
#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/brief_readback.h"
#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/corpus.h"
#include "midigenesis/analysis/lane_ranges.h"
#include "midigenesis/analysis/song_silence.h"
#include "midigenesis/theory/low_tuning.h"
#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/analysis/key_estimate.h"
#include "midigenesis/analysis/expression_report.h"
#include "midigenesis/analysis/markov_compare.h"
#include "midigenesis/analysis/playing_report.h"
#include "midigenesis/analysis/coverage_report.h"
#include "midigenesis/analysis/density_report.h"
#include "midigenesis/analysis/dynamics_report.h"
#include "midigenesis/analysis/song_context.h"
#include "midigenesis/analysis/phrase_boundaries.h"
#include "midigenesis/analysis/motif_reference.h"
#include "midigenesis/analysis/role_metrics.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/metrics_batch.h"
#include "midigenesis/analysis/range_profile.h"
#include "midigenesis/analysis/registry_report.h"
#include "midigenesis/analysis/seam_metrics.h"
#include "midigenesis/arrange/song_from_source.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/composer/song_text.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/help_request.h"
#include "midigenesis/core/loop_region.h"
#include "midigenesis/core/option_number.h"
#include "midigenesis/core/output_files.h"
#include "midigenesis/core/paths.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/core/stop_request.h"
#include "midigenesis/core/text.h"
#include "midigenesis/core/validate.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/evolution/campaign.h"
#include "midigenesis/export/ai_provenance.h"
#include "midigenesis/export/ab_loudness.h"
#include "midigenesis/export/delivery_audit.h"
#include "midigenesis/export/export_planned.h"
#include "midigenesis/export/routing.h"
#include "midigenesis/export/loop_audition.h"
#include "midigenesis/export/musicxml_import.h"
#include "midigenesis/export/export_assistant.h"
#include "midigenesis/export/package.h"
#include "midigenesis/export/part_clip.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/generators/catalog_metadata.h"
#include "midigenesis/generators/harmonize.h"
#include "midigenesis/generators/family_strategies.h"
#include "midigenesis/generators/restyle.h"
#include "midigenesis/generators/rhythm_guide.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/generators/preset_alias.h"

#include "midigenesis/export/visual.h"
#include "midigenesis/export/visual_feed.h"
#include "midigenesis/generators/engine_limits.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/generators/control_response.h"
#include "midigenesis/generators/expression_generation.h"
#include "midigenesis/generators/pipeline.h"
#include "midigenesis/generators/strategy_browser.h"
#include "midigenesis/generators/chord_fit.h"
#include "midigenesis/midi/note_events.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/song_open.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/mgl/chart_import.h"
#include "midigenesis/mgl/chart_writer.h"
#include "midigenesis/mgl/occurrences.h"
#include "midigenesis/mgl/occurrence_lock.h"
#include "midigenesis/mgl/patch_profile.h"
#include "midigenesis/orchestration/percussion_specialist.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/theory/opened_song.h"
#include "midigenesis/workspace/experiment_monitor.h"
#include "brief_options.h"
#include "command_usage.h"
#include "envelope_cli.h"
namespace mg::cli {
int runReviewStdioCommand(const std::vector<std::string>& args);  // MG-3698, review_stdio_cli.cpp
}
#include "factory_batch_cli.h"
#include "json_lines.h"
#include "option_table.h"
#include "param_parse.h"

using namespace mg;

int runSuggest(const std::string&, const std::map<std::string, std::string>&);
namespace mg::cli { int runEvents(const std::vector<std::string>&, const std::map<std::string, std::string>&); }
int runChartCommand(const std::vector<std::string>&, const std::map<std::string, std::string>&);  // src/cli/chart_identity_cli.cpp (MG-3607)
int readKitInput(const std::map<std::string, std::string>&, mg::analysis::ranges::KitInput&);  // the same file (MG-4576)
int runMglCommand(int argc, char** argv);  // src/cli/mgl_cli.cpp (MG-161)
int runJudgeCommand(int argc, char** argv);  // src/cli/judge_cli.cpp (MG-631)
int runFactoryCommand(int argc, char** argv);  // src/cli/factory_cli.cpp (MG-3653)
int runNollmCommand(int argc, char** argv);    // src/cli/nollm_cli.cpp (MG-3674)
int runListenCommand(int argc, char** argv);  // src/cli/listen_cli.cpp (MG-632)
int runTargetCommand(int argc, char** argv);  // src/cli/target_cli.cpp (MG-3715)
Json reviewReader(const chart::ChartDocument& doc);
int runAdherenceCommand(int argc, char** argv);  // src/cli/adherence_cli.cpp (research mismatch item 11a)
int runRepliesCommand(int argc, char** argv);  // src/cli/replies_cli.cpp (MG-4907)
int runTensionRankCommand(int argc, char** argv);  // src/cli/tension_rank_cli.cpp (MG-1439)
int runSeamPreviewCommand(int argc, char** argv);  // src/cli/seam_preview_cli.cpp (MG-3021)
int runVersionCommand(int argc, char** argv);  // src/cli/version_cli.cpp (MG-645: --version [--json])
int runRecipesCommand(int argc, char** argv);  // src/cli/recipes_cli.cpp (MG-1068)
int runLanesCommand(int argc, char** argv);  // src/cli/lanes_cli.cpp (MG-3539, MG-3540)
int runMemoryCommand(int argc, char** argv);  // src/cli/memory_cli.cpp (MG-3609)
int runLifecycleCommand(int argc, char** argv);  // src/cli/lifecycle_cli.cpp (MG-3629..3633)
int runRevisionsCommand(int argc, char** argv);  // src/cli/revision_cli.cpp (MG-3632 store, MG-3634 CLI)
int runFactoryPostCommand(int argc, char** argv);  // src/cli/factory_post_cli.cpp (MG-3657 post-step, events, checker)

namespace {
struct Args {
    std::vector<std::string> positional;
    std::map<std::string, std::string> opts;
    bool has(const std::string& k) const { return opts.count(k) > 0; }
    std::string get(const std::string& k, const std::string& d = {}) const { auto it = opts.find(k); return it == opts.end() ? d : it->second; }
};
// RP-178 F6-01/F6-02: one option table per command; an unknown option or a value option without a value is a usage
// error (exit 2) naming the option, never read as "true" or ignored.
const std::map<std::string, cli::OptionTable>& commandOptions() {
    static const std::map<std::string, cli::OptionTable> t = {
        {"generate", {{"preset", "prompt", "seed", "tempo", "key", "form", "bars", "meter", "strategy", "out", "project", "title", "one-note-riff", "drum-rules",
                       "bass-budget", "duration", "mood", "instruments", "constraints", "layers", "tuning", "lyrics", "beats",
                       "chords", "fit-parent", "dialect", "section", "lane", "fit-report", "velocity-arc"},
                      {"strict", "reuse-theme", "independent-bass", "guard-pad-bass", "no-guard-pad-bass", "drums-follow-bass", "drums-follow-parts", "kick-bass", "boundary-melody",
                       "read-back", "json"}}},
        {"beat-feel", {{"track", "delay-beats", "delay-ms", "swing", "regions", "out"}, {}}},
        {"bass-lag", {{"bass", "drums", "window"}, {}}},
        {"part-clip", {{"part", "section", "start-bar", "lead-in", "tail", "dir"}, {"overwrite"}}},  // MG-3482
        {"kick-lock", {{"bass", "drums", "window", "kick-pitches", "dialect", "out"}, {"json"}}},
        {"harmonize", {{"melody", "grammar", "name", "out"}, {"no-split"}}},
        {"restyle", {{"track", "bars", "seed", "ornament", "passing", "neighbor", "syncopation", "octave", "out"}, {}}},
        {"validate", {{}, {"lenient"}}},
        {"analyze", {{"weights", "brief", "melody-track", "range-profile-file", "role-reading"}, {"all", "weight-details", "drums", "gate-ranges", "markov-compare", "by-role"}}},
        {"suggest", {{"reference-midi","dialect","weights","lead","require-above","limit","source-sha256","midi-sha256","plan","prior","bar","lane","batch","score-batch","midi-dir","out","proof"}, {"json"}}},
        {"events", {{"tolerance", "match", "map", "o-sha256"}, {"json"}}},
        {"chart-morph", {{"base", "out", "policy", "input-policy", "strength", "strategy", "indices", "seed", "params", "approve-sha256", "lane", "section", "dialect", "source-sha256"}, {"catalog"}}},
        {"chart-write", {{"base", "out", "notes-from-midi", "track", "transpose", "transpose-degrees", "pitch-range", "note-indices"}, {"empty", "legacy-reader"}}},
        {"chart-extract", {{"dialect", "lane", "track", "section", "source-sha256", "boundary-policy", "out"}, {"legacy-reader"}}},
        {"chart-replace", {{"base", "out"}, {"legacy-reader"}}},
        {"chart-import", {{"out", "dialect", "report"}, {}}},
        {"occurrences", {{"trace", "before", "after", "out", "sidecar", "lead", "hook", "anchors", "phrase", "lock", "join", "lane", "midi", "before-midi", "after-midi"}, {"by-position"}}},
        {"delivery-audit", {{"manifest"}, {"json"}}},  // MG-3754
        {"chart", {{"identity", "anchors", "dialect", "keymap", "kit"}, {"json"}}},
        {"chart-patch-profile", {{"dialect", "lane"}, {}}},
        {"render", {{"out", "ab", "out-b", "loop-bars", "lead-in", "lead-out", "passes", "transpose"}, {"match-loudness"}}},
        {"export", {{"dir", "name", "out", "ports", "routing"}, {"no-audio", "replace", "format-0", "chord-symbols", "exclude-muted", "song-marks", "no-source-routes", "text-notation", "roundtrip-report", "length-report", "ai-disclosure", "plan-marks"}}},
        {"export-guided", {{"dir"}, {}}},  // MG-1528
        {"av", {{"dir", "name", "fps"}, {}}},
        {"midi-export", {{"dir", "name", "articulations", "lanes", "clips", "dialect", "out", "credit", "occurrences", "lineage-sidecar", "lineage-trace", "keymap", "kit"}, {"exclude-muted", "preview", "no-program-changes", "song-marks", "plan-marks", "reader-check", "legacy-reader", "strict-warnings", "sound-programs"}}},
        {"shape", {{"track", "strategy", "seed", "out"}, {"tempo-map", "pedal", "expression"}}},
        {"score-check", {{}, {"json"}}},
        {"song-from-source", {{"plan", "preset", "seed", "out", "one-note-riff"}, {"no-transitions", "guard-pad-bass", "no-guard-pad-bass"}}},
        {"batch", {{"dir"}, {}}},
        {"campaign", {{"dir", "max-jobs", "resume", "guard"}, {}}},
        {"reproduce", {{}, {}}},
        {"catalog", {{"control", "values", "declares", "chord-shift"}, {"chord-response", "metadata"}}},
        {"presets", {{"search", "meter"}, {}}},
        {"aliases", {{"resolve", "check-page"}, {"scope", "profiles", "page"}}},
        {"strategies", {{"search", "category", "role", "seed-policy", "pins"}, {"include-disabled", "shape-notes"}}},
        {"preview", {{"param", "seed", "pins", "role", "start-bar", "bars", "manifest", "out", "key", "chords", "fit-parent",
                      "dialect", "section", "lane", "fit-report", "response-role"}, {"strict", "response"}}},
        {"additive-compare", {{"groups", "with", "hats-per-unit", "bars", "out"}, {}}},
        {"pipeline", {{"seed", "project", "out", "one-note-riff"}, {"json", "guard-pad-bass", "no-guard-pad-bass"}}},
    };
    return t;
}
Args toArgs(const cli::ParsedOptions& p) {
    Args a;
    a.positional = p.positional;
    a.opts = p.values;
    return a;
}
int fail(int code, const std::string& msg) { std::cerr << "error: " << msg << "\n"; return code; }

// MG-4755: the files each command writes and reads, checked once before any command runs. An output that is an input or the
// command's other output is refused with exit 2. Not here: `suggest` (its inputs are named in its list), `--routing` (read
// or written, checked by the export), the port files of `export` and the two files of `part-clip` (known once the song is read; they ask there) and commands that refuse
// every existing output.
struct CommandFiles {
    std::vector<std::string> outputs;
    std::vector<std::string> inputs;  // options; the file given without an option always counts
};
std::string commandClash(const std::string& cmd, const Args& a) {
    static const std::map<std::string, CommandFiles> t = {
        {"generate", {{"out", "project", "fit-report"}, {"fit-parent"}}},
        {"preview", {{"out", "manifest", "fit-report"}, {"pins", "fit-parent"}}},
        {"pipeline", {{"out"}, {"project"}}},
        {"occurrences", {{"out"}, {"trace", "before", "after"}}},
        {"midi-export", {{"out", "occurrences"}, {"lineage-sidecar", "lineage-trace", "keymap", "kit"}}},
        {"export", {{"out"}, {}}},
        {"render", {{"out", "out-b"}, {"ab"}}},
        {"shape", {{"out"}, {}}},
        {"beat-feel", {{"out"}, {}}},
        {"kick-lock", {{"out"}, {}}},
        {"harmonize", {{"out"}, {}}},
        {"restyle", {{"out"}, {}}},
        {"song-from-source", {{"out"}, {"plan"}}},
        {"chart-extract", {{"out"}, {}}},
        {"chart-replace", {{"out"}, {"base"}}},
        {"chart-write", {{"out"}, {"base", "notes-from-midi"}}},
        {"chart-morph", {{"out"}, {"base"}}},
        {"chart-import", {{"out", "report"}, {}}},
        {"campaign", {{}, {}}},
    };
    const auto row = t.find(cmd);
    if (row == t.end() || (cmd == "occurrences" && !a.has("trace"))) return {};  // the other occurrences forms refuse an existing output
    std::vector<NamedFile> outputs, inputs;
    for (const auto& o : row->second.outputs) outputs.push_back({"--" + o, a.get(o), o == "project" || a.get(o).ends_with(".mgproj")});
    if (cmd == "campaign" && a.has("dir"))  // a name that the command makes itself
        outputs.push_back({"the report of --dir", pathToUtf8(pathFromUtf8(a.get("dir")) / "campaign_report.json")});
    if (cmd != "preview" && cmd != "occurrences")  // there it is an engine id and the word join
        for (const auto& p : a.positional) inputs.push_back({"the input file", p});
    for (const auto& i : row->second.inputs) inputs.push_back({"the --" + i + " file", a.get(i)});
    return outputClash(outputs, inputs);
}

// MG-5327: a command that would write MIDI to --out refuses a name of a project, plan or chart, and an older project under any name.
// Not here: `export`, which asks for each file it writes, and `recipes compose` and `mgl compile`, which ask themselves.
std::string midiOverSongFile(const std::string& cmd, const Args& a) {
    static const std::map<std::string, std::string> projectWay = {
        {"generate", "; --project FILE.mgproj also saves a project"}, {"preview", ""}, {"pipeline", ""}, {"midi-export", ""}};
    static const std::set<std::string> projectByName{"shape", "beat-feel", "kick-lock", "harmonize", "restyle", "song-from-source"};
    const std::string out = a.get("out");
    if (projectByName.count(cmd)) {
        if (out.size() > 7 && out.ends_with(".mgproj")) return {};  // saved as a project
        if (cmd == "kick-lock" && mg::text::asciiLower(out).ends_with(".mgchart")) return {};  // written as a chart
        return midiOverSong({"--out", out}, "; a name that ends in .mgproj (small letters) saves a project");
    }
    const auto row = projectWay.find(cmd);
    if (row == projectWay.end() || a.has("read-back")) return {};  // `generate --read-back` writes no file
    return midiOverSong({"--out", out}, row->second);
}

// MG-3749: a chart refusal whose code says a named thing does not exist or an option value has the wrong form is a bad
// argument (2); every other refusal is a rule's (5). The message keeps the bracketed code either way.
int chartRefusalCode(const std::string& code) {
    static const std::set<std::string> badArgument{"chart.extract.request", "chart.extract.lane", "chart.extract.policy",
                                                   "chart.extract.section", "chart.replace.lane", "chart.lock.lane",
                                                   "chart.lock.selector"};
    return badArgument.count(code) ? 2 : 5;
}
// MG-3749: the valid lane codes of a dialect, for unknown-lane messages.
std::string laneCodes(const std::string& dialectName) {
    const auto d = chart::dialectFromName(dialectName);
    if (!d) return "funk or industrial (dialect)";
    std::string out;
    for (const auto& l : chart::dialectInfo(*d).lanes) out += (out.empty() ? "" : ", ") + l.code;
    return out;
}
int chartRefusal(const Error& e, const std::string& dialect = {}) {
    std::string m = "[" + e.code + "] " + e.message;
    if (e.code == "chart.extract.lane" && !dialect.empty()) m += "; lane codes: " + laneCodes(dialect);
    return fail(chartRefusalCode(e.code), m);
}

// MG-3558: call this after a change and before the first file is written. Prints which lock is touched and returns 5, or
// returns 0. Use: `if (int rc = refuseLocked(before, comp); rc != 0) return rc;` with `before` a copy of the song as read.
// MG-3937: a command with a code of its own for this refusal passes it; the text is the same for all. A new command that
// writes a song also needs a line in tests/cli/song_writers.tsv (MG-3936).
int refuseLocked(const Composition& before, const Composition& after, const std::string& code = {}) {
    const auto st = orch::checkLocksBeforeSaving(before, after);
    return st.ok() ? 0 : fail(5, "[" + (code.empty() ? st.error().code : code) + "] " + st.error().message);
}

// MG-3750: the one general usage text; usage() prints it, commandUsage() cuts one command's block out of it.
const char* usageText() {
    return "midigenesis " MIDIGENESIS_VERSION " - local-first algorithmic MIDI composition (offline)\n"
                 "usage:   (a song file may also be a MusicXML score: .musicxml or .xml)\n"
                 "exit codes: 0 ok, 2 bad argument (unknown option or value, unknown lane or weights profile), 3 file not readable or writable, 4 input not understood, 5 refused by a rule (also an unknown preset, strategy, role, key or instrument), 6 export or write failed, 7 unknown (chart check) or refused, 1 nothing written (export-guided), not as stated (additive-compare) or wrong use (review-stdio)\n"
                 "  midigenesis --version [--json]   (--json: build provenance as one JSON object)\n"
                 "  midigenesis generate [--preset ID | --prompt TEXT] [--seed N] [--tempo BPM] [--key NOTE:scale] [--form F] [--bars N | --duration SECONDS|M:SS] [--meter N/D] [--beats dotted] [--instruments A,B] [--mood TEXT] [--constraints A;B] [--layers N] [--tuning ID] [--lyrics TEXT] [--strategy ROLE=ID[,ROLE=ID]] [--strict] [--reuse-theme] [--independent-bass] [--drums-follow-bass | --drums-follow-parts | --kick-bass [--bass-budget N]] [--drum-rules 1|2] [--no-guard-pad-bass | --one-note-riff ROLE[,ROLE]] [--boundary-melody] [--velocity-arc phrase|section] --out FILE.mid [--project FILE.mgproj] [--chords PLAN | --fit-parent CHART --dialect D --section N|NAME|KIND[N]|KIND[last] [--lane CODE]] [--fit-report FILE.json]\n"
                 "  midigenesis generate --prompt TEXT --read-back [--json] [--tempo BPM] [--key NOTE:scale] [--meter N/D] [--bars N] [--seed N]   (MG-3329: how the brief was read; writes no file)\n"
                 "  midigenesis validate FILE.mid|FILE.musicxml [--lenient]   (does not list mistakes in the notation of a score; score-check does)\n"
                 "  midigenesis analyze FILE.mid|FILE.mgproj [--weights GENRE] [--weight-details] [--all] [--brief BRIEF.json] [--melody-track NAME] [--drums] [--gate-ranges] [--markov-compare] [--by-role] [--role-reading program_v1|program_v2]   (--role-reading: how a MIDI part's program is read, program_v1 by default; --by-role: add byRole, every catalogue metric for each role's parts alone, not read by the CHART, ranges or scores; --markov-compare: add markovMotifComparison, each motif under the baseline and the song's own Markov model; --gate-ranges: add hardGateRangeCheck, the range each pitched track was judged by and the range check version, also written when a range check fails; --drums: add drumReview, the percussion review with fill intents apart from playability findings; --all: every catalogue metric, not only the 39 baseline ones; --brief: compare the genre the plan states with the brief; --melody-track: exact name of one pitched track)\n"
                 "  midigenesis render FILE.mid|FILE.mgproj --out FILE.wav\n"
                 "  midigenesis render A.mgproj --ab B.mgproj --out A.wav --out-b B.wav [--match-loudness]   (two versions to compare; matching turns the louder one down)\n"
                 "  midigenesis render FILE.mid|FILE.mgproj --out FILE.wav --loop-bars A-B [--lead-in N] [--lead-out N] [--passes N] [--transpose N]   (a loop; the lead-in plays once, the file is not changed)\n"
                 "  midigenesis export FILE.mgproj --dir DIR [--name NAME] [--no-audio] [--replace] [--format-0] [--chord-symbols] [--exclude-muted] [--song-marks] [--text-notation] [--roundtrip-report] [--length-report] [--ai-disclosure] [--plan-marks]\n"
                 "  midigenesis export FILE.mid|FILE.mgproj --out OUT.mid [--ports N] [--no-source-routes] [--routing R.json]   (MIDI only; lanes placed by the channel plan, OUT-portN.mid per port; R.json maps each role to an instrument, channel and program, written from the song when missing)\n"
                 "  midigenesis export-guided FILE.mid|FILE.mgproj --dir DIR   (MG-1528: asks the studio's guided export questions on standard input, then writes DIR/NAME/ as the studio does)\n"
                 "  midigenesis av FILE.mid|FILE.mgproj --dir DIR [--name NAME] [--fps N]   (audiovisual package + visual feed)\n"
                 "  midigenesis midi-export FILE.mgchart --dialect funk|industrial --out FILE.mid [--credit TEXT] [--legacy-reader] [--strict-warnings] [--sound-programs]   (stdout: midi-export: warnings=W unplayed_controls=U programs=N; --strict-warnings: any warning exits 5, nothing written, MG-3742; --sound-programs writes the SOUND programs, one per track, MG-3747)\n"
                 "      [--occurrences FILE.json [--lineage-sidecar PREV.json --lineage-trace TRACE.json]]   (MG-3677 occurrence sidecar)\n"
                 "      [--keymap MAP.json [--kit KITFILE]]   (MG-4576: names the notes that the kit does not sound; without it only notes outside the instrument's range; warnings only)\n"
                 "       No range line from midi-export doesn't mean that every note sounds. chart lint names what wasn't checked.\n"
                 "  midigenesis occurrences join --trace TRACE.json --before SIDECAR.json --after SIDECAR.json [--out FILE.json]\n"
                 "  midigenesis occurrences join --by-position --before SIDECAR.json --after SIDECAR.json --before-midi A.mid --after-midi B.mid [--out FILE.json]   (MG-3718: no trace; rows matched by lane, onset and duration)\n"
                 "  midigenesis occurrences lock --sidecar SIDECAR.json --lead LANE --hook ITEM[,ITEM...] [--midi EXPORT.mid] [--anchors FILE.json --phrase ID[,ID...]] --out LOCK.json\n"
                 "      (LANE: a lane code such as BASS or an exact track name; ITEM: a logical id, a pattern NAME, NAME[K], NAME[last], or bars A..B with --midi)\n"
                 "  midigenesis occurrences list --sidecar SIDECAR.json [--lane LANE] [--midi EXPORT.mid]   (one line per note: logical id, lane, NAME[K] selector, bar)\n"
                 "  midigenesis occurrences lock-check --lock LOCK.json --join JOIN.json [--out FILE.json]   (JOIN: a join or an array of joins in step order)\n"
                 "  midigenesis experiment PLAN.json --workspace NEW_DIR [--workers 1..2] [--observations DIR]   (an mg.experiment.controller/1 plan runs as `lifecycle run`)\n"
                 "  midigenesis experiment resume PLAN.json --workspace DIR [--workers 1..2]   (continue an interrupted run; finished steps are reused)\n"
                 "  midigenesis experiment status|cancel WORKSPACE   (the run record as JSON; cancel asks a queued or running run to stop at its next step)\n"
                 "  midigenesis events FILE.mid [--json] | events pair A.mid B.mid [--match identity|edit-2tick] [--tolerance 2] [--json]   (note ids: sha256 of track name, onset, pitch, occurrence; pairs exact, pitch-change and onset-move matches, the rest unresolved, ties listed as groups; mg.match/1, MG-3676)\n"
                 "  midigenesis events hook MIDI --map MAP.json --o-sha256 HEX [--json] | events compare STEPS.tsv [--json]   (hook-legacy-ppq8 survival; edit-2tick v1 and identity v1 side by side)\n"
                 "  midigenesis suggest FILE.mgchart --reference-midi FILE.mid --dialect ID --weights PROFILE --lead CODE [--require-above 0.9] [--limit 3] [--json]\n"
                 "  midigenesis suggest --batch TITLES.csv|TITLES.json --out REPORT.json [--require-above 0.9] [--dialect funk] [--weights funk] [--json]   (read-only fixed-timing ceilings per title)\n"
                 "  midigenesis suggest --score-batch BATCH.json --out REPORT.json [--midi-dir DIR] [--json]   (MG-3641: O and N candidate pairs in one start; per pair the suggest object, the chart analysis with O and the E1 delta)\n"
                 "  midigenesis chart-morph --catalog | REQUEST.json [--base OLD.mgchart] [--out NEW.mgchart]\n"
                 "      (or CHART --dialect D --section N|NAME|KIND[N]|KIND[last] --lane CODE: morph that lane's section; a section selector such as refrain[last] or verse[2] counts sections of one kind, the name up to its number)\n"
                 "  midigenesis chart-write REQUEST.json [--base OLD.mgchart] [--transpose N|--transpose-degrees N|--pitch-range LOW,HIGH] [--note-indices I,J] [--notes-from-midi FILE.mid [--track NAME]|--empty] [--legacy-reader] [--out NEW.mgchart]\n"
                 "  midigenesis chart lint FILE.mgchart --dialect funk|industrial [--keymap MAP.json [--kit KITFILE]] [--json]   (read only: authored controls the MIDI never plays, by line; exit 0 none, 5 some; MG-3742; notes out of range and keys the kit does not sound are named too, MG-4576, and bends that fall back, lanes that a mute takes along and long silences, MG-4575, without changing the exit code)\n"
                 "  midigenesis chart check --identity PARENT CANDIDATE --anchors ANCHORS.json [--dialect funk|industrial] [--json]   (read only: does CANDIDATE keep PARENT's attacks, timing and anchors? .mid or .mgchart; exit 0 pass, 5 fail, 7 unknown)\n"
                 "  midigenesis chart-replace REQUEST.json --base PARENT.mgchart [--legacy-reader] [--out NEW.mgchart]   (mg.chart.replace/1: full notes of whole lanes or sections; one final-state check; --out only on success)\n"
                 "      request: {\"schema\":\"mg.chart.replace/1\",\"dialect\":\"funk\",\"source_sha256\":\"SHA\",\"scopes\":[{\"lane\":\"BASS\",\"section\":3,\"notes\":NOTES}]}\n"
                 "      (SHA and NOTES: request.source_sha256 and request.notes of chart-extract PARENT --dialect funk --section 3 --lane BASS --boundary-policy preserve;\n"
                 "      a note is {start, duration, pitch, velocity} in ticks; scopes: start from the section start, notes end by the section end;\n"
                 "      lanes: [{\"lane\":CODE,\"notes\":[...]}] with absolute starts, keeping the parent's crossing notes unchanged; no source field)\n"
                 "  midigenesis chart-extract OLD.mgchart --dialect funk|industrial --section N|NAME|KIND[N]|KIND[last] (--lane CODE|--track NAME) [--source-sha256 HASH] [--boundary-policy preserve] [--legacy-reader] [--out REQUEST.json]\n"
                 "  midigenesis chart-import FILE.mid --out SONG.mgchart [--dialect funk|industrial] [--report REPORT.json]   (MG-3714: whole MIDI song -> one CHART 3 chart; report mg.chart.import/1 on stdout; refusal exit 4, nothing written)\n"
                 "  midigenesis chart-patch-profile PROFILE.json --dialect funk|industrial --lane CODE   (checks a patch profile; prints its SHA-256)\n"
                 "  midigenesis midi-export FILE.mid|FILE.mgproj --dir DIR [--name NAME] [--articulations none|keyswitch-basic|cc-basic|MAP.json] [--lanes LANES.json] [--exclude-muted] [--no-program-changes] [--song-marks] [--plan-marks] [--clips all|NAME,NAME=FIRST-LAST,...]\n"
                 "  midigenesis midi-export FILE.mid|FILE.mgproj --preview [--articulations ...] [--lanes LANES.json] [--exclude-muted] [--no-program-changes] [--clips ...]   (lists what would be added; writes nothing)\n"
                 "  midigenesis score-check FILE.mid|FILE.mgproj|FILE.musicxml [--json]   (what the song's MusicXML score would not say, and mistakes in its notation; writes nothing)\n"
                 "  midigenesis lanes list|show|check|copy|set|remove|export ...   (one named track per lane of a DAW set; run: midigenesis lanes)\n"
                 "  midigenesis lifecycle run|status|cancel|inspect|credit|report ...   (experiment lifecycle, replay cache and report; run: midigenesis lifecycle)\n"
                 "  midigenesis revisions STORE scan|show|pointer|trusted|journal|recover|lease|release|promote|rollback ...   (the revision store; run: midigenesis revisions)\n"
                 "  midigenesis delivery-audit DIR --manifest MANIFEST.tsv [--json]   (the folder holds exactly the listed files, hashes,\n"
                 "      MIDI track names and programs; lines FILE<TAB>SHA256[<TAB>TRACKS[<TAB>PROGRAMS]]; writes nothing; exit 5 on findings)\n"
                 "  midigenesis factory post|state|takes|deliver|binding-check|parity ...   (song factory post-step, state, take history, delivery, binding check; run: midigenesis factory)\n"
                 "  midigenesis memory check|open|complete|close|original|step|revoke|show|rebuild|import-steps ...   (per-title controller memory and 9A rotation; run: midigenesis memory)\n"
                 "  midigenesis recipes list|show|validate|compose|status ...   (ready-made combinations of strategies; run: midigenesis recipes)\n"
                 "  midigenesis nollm generate|run ...   (songs made without a model, for comparisons; run: midigenesis nollm)\n"
                 "  midigenesis batch CONFIG.json --dir DIR\n"
                 "  midigenesis campaign CAMPAIGN.json --dir DIR [--max-jobs N] [--guard on|off]\n"
                 "  midigenesis campaign --resume DIR [--max-jobs N]\n"
                 "  midigenesis reproduce generation_settings.json\n"
                 "  midigenesis catalog --metadata   (versioned catalogue capability metadata, schema midigenesis.catalog-metadata v1)\n"
                 "  midigenesis catalog [ID [--control PARAM [--values A,B,...] [--declares pitch,onset,duration,velocity,count]] [--chord-response [--chord-shift N]]]\n"
                 "  midigenesis presets [--search TEXT] [--meter N/D]   (genre profiles accepted by generate --preset; last line is the total)\n"
                 "  midigenesis aliases [--resolve TEXT | --scope | --profiles | --page | --check-page FILE]   (prompt words that select a preset; last line is the total)\n"
                 "  midigenesis strategies [--search TEXT] [--category C] [--role R] [--seed-policy P] [--shape-notes] [--include-disabled] [--pins FILE]\n"
                 "  midigenesis additive-compare --groups A+B+C --with D+E+F [--hats-per-unit 1..4] [--bars N] [--out FOLDER]\n"
                 "  midigenesis preview ID [--param K=V[,K=V]] [--seed N] [--pins FILE] [--role R] [--start-bar N] [--bars N] [--strict] [--manifest FILE.json] [--out FILE.mid] [--key NOTE:scale [--chords PLAN] | --fit-parent CHART --dialect D --section N|NAME|KIND[N]|KIND[last] [--lane CODE]] [--fit-report FILE.json]\n"
                 "  midigenesis preview ID --response [--bars N] | preview --response-role ROLE [--bars N]\n"
                 "  midigenesis pipeline PIPELINE.json [--seed N] [--project FILE.mgproj] [--out FILE.mid] [--json]\n"
                 "  midigenesis mgl validate|format|compile|inspect|revision|patch|decompile|registers ...   (run: midigenesis mgl)\n"
                 "  midigenesis judge flip --set SET.json (--mock KIND[,KIND] | --verdicts FILE.jsonl) [--policy tie|escalate] [--text]   (run: midigenesis judge)\n"
                 "  midigenesis envelope write|check|pool ...   (arm evidence envelope, MG-3679)\n"
                 "  midigenesis review-stdio tools|check TOOL [--handoff]   (review stdio adapter listing and argument checks, JSON on stdin; MG-3698)\n"
                 "  midigenesis factory brief|pool|check-pool ...   (song factory briefs and pools; run: midigenesis factory)\n"
                 "  midigenesis listen package|rank ...   (blind A/B listening loop; run: midigenesis listen)\n"
                 "  midigenesis target check V1 V4 --rules RULES.json | target score FILE --rules RULES.json   (graded CHART and v4 pass check; run: midigenesis target)\n"
                 "  midigenesis shape FILE.mgproj|FILE.mid --track NAME --strategy ex_ID [--seed N] [--tempo-map] [--pedal] [--expression] --out FILE.mgproj|FILE.mid\n"
                 "  midigenesis beat-feel FILE.mgproj|FILE.mid --track NAME [--delay-beats B[,B]] [--delay-ms MS] [--swing R | --regions A-B:R[,...]] --out FILE.mgproj|FILE.mid\n"
                 "  midigenesis bass-lag FILE.mgproj|FILE.mid --bass NAME --drums NAME [--window TICKS]\n"
                 "  midigenesis part-clip FILE.mgproj|FILE.mid --part NAME|ID (--section LABEL | --start-bar N) [--lead-in SECONDS] [--tail SECONDS] --dir DIR [--overwrite]   (MG-3482: one part of one section as a named clip, NAME.mid and an audition NAME.wav with that part alone; --overwrite replaces an earlier clip of that name)\n"
                 "  midigenesis kick-lock SONG.mid|SONG.mgproj|SONG.mgchart --bass NAME --drums NAME [--window TICKS] [--kick-pitches A,B] [--dialect funk|industrial] [--json] --out OUT.mid|OUT.mgproj|OUT.mgchart\n"
                 "  midigenesis harmonize FILE.mgproj|FILE.mid --melody NAME [--grammar pop|classical|jazz|trance|ambient|modal] [--name TRACK] [--no-split] --out FILE.mgproj|FILE.mid\n"
                 "  midigenesis restyle FILE.mgproj|FILE.mid --track NAME --bars A-B [--seed N] [--ornament X] [--passing X] [--neighbor X] [--syncopation X] [--octave X] --out FILE.mgproj|FILE.mid\n"
                 "  midigenesis song-from-source SOURCE.mgproj|SOURCE.mid --plan PLAN.json [--preset ID] [--seed N] [--no-transitions] [--no-guard-pad-bass | --one-note-riff ROLE,ROLE] --out FILE.mgproj|FILE.mid\n"
                 "  midigenesis adherence FILE.mid|FILE.mgproj (--brief BRIEF.json|BRIEF.mgl | --prompt TEXT)   (brief adherence JSON)\n"
                 "  midigenesis replies RUN_DIR [RUN_DIR ...] [--json]   (MG-4907: what each stored reply of a run delivered, whether it was cut off and why; reads only)\n"
                 "  midigenesis tension-rank --curve V1,V2,... FILE.mid|FILE.mgproj [FILE...]   (rank candidates toward a drawn tension curve, JSON)\n"
                 "  midigenesis seam-preview --seam N [--bars B] --out DIR FILE.mid|FILE.mgproj   (untouched, tension, texture and combined takes of one seam)\n";
}

// MG-3750: "usage:", every line of CMD (with the six-space continuation lines after it), then the exit-code line.
std::string commandUsage(const std::string& cmd) {
    std::istringstream in(usageText());
    std::string line, body, codes;
    const std::string head = "  midigenesis " + cmd;
    bool inBlock = false;
    while (std::getline(in, line)) {
        if (line.rfind("exit codes:", 0) == 0) codes = line;
        if (line.rfind(head, 0) == 0 && (line.size() == head.size() || line[head.size()] == ' ')) inBlock = true;
        else if (!(inBlock && line.rfind("      ", 0) == 0)) inBlock = false;
        if (inBlock) body += line + "\n";
    }
    return "usage:\n" + body + codes + "\n";
}

// MG-3750: the command whose wrong call prints its own block on stderr (the listed chart, export and analyze commands).
std::string& usageCommand() {
    static std::string cmd;
    return cmd;
}

std::string generalHelp();  // MG-4144: usageText() and every command that has no line there

int usage() {
    if (!usageCommand().empty()) {
        std::cerr << "error: wrong or missing arguments for " << usageCommand() << "\n" << commandUsage(usageCommand());
        return 2;
    }
    std::cout << generalHelp();
    return 2;
}

// One line per finding, at most 20, then how many more there are.
void printFindings(std::ostream& out, const std::string& what, const std::vector<exporter::ScoreFinding>& findings) {
    constexpr std::size_t kShown = 20;
    for (std::size_t i = 0; i < findings.size() && i < kShown; ++i) out << what << ": " << findings[i].text() << "\n";
    if (findings.size() > kShown) out << what << ": " << findings.size() - kShown << " more\n";
}

// The first findings of every kind in every part, then how many more there are; --json lists all.
void printByKind(std::ostream& out, const std::string& what, const std::vector<exporter::ScoreFinding>& findings) {
    constexpr std::size_t kShown = 5;
    struct Group {
        std::size_t count = 0;
        std::string partName;
    };
    std::map<std::pair<int, std::string>, Group> groups;  // part and kind
    for (const auto& f : findings) {
        Group& group = groups[{f.part, f.kind}];
        group.partName = f.partName;
        if (++group.count <= kShown) out << what << " " << f.text() << "\n";
    }
    for (const auto& [key, group] : groups) {
        if (group.count <= kShown) continue;
        out << what << " ";
        if (key.first > 0) out << "part " << key.first << " \"" << group.partName << "\": ";
        out << group.count - kShown << " more of the kind " << key.second << " (--json lists all)\n";
    }
}

// MG-3703: the loader lives in core so `studio metrics batch` loads every file exactly as analyze does.
Result<Composition> loadAny(const std::string& path) { return analysis::openSongForAnalysis(path, std::cerr, &std::cerr); }  // MG-2742: import warnings too
// MG-4868: `export` keeps the instruments that other tracks of a MIDI file set; analysis reads as before.
Result<Composition> loadToWrite(const std::string& path) { return analysis::openSongForAnalysis(path, std::cerr, &std::cerr, midi::RoleReading::ProgramV1, true); }

// "3/4" -> {3, 4}; nullopt when the text is not N/D with whole numbers of 1 to 4 digits.
std::optional<std::pair<int, int>> parseMeter(const std::string& text) {
    const auto slash = text.find('/');
    if (slash == std::string::npos) return std::nullopt;
    const auto whole = [](const std::string& s) {
        const bool digits = !s.empty() && s.size() <= 4 && s.find_first_not_of("0123456789") == std::string::npos;
        return digits ? std::stoi(s) : -1;
    };
    const int numerator = whole(text.substr(0, slash)), denominator = whole(text.substr(slash + 1));
    if (numerator < 0 || denominator < 0) return std::nullopt;
    return std::pair{numerator, denominator};
}

// MG-1645: the parts of --instruments and the whole number of bars nearest to --duration.
Status applyBriefOptions(gen::ComposeRequest& r, const cli::BriefOptions& b) {
    auto preset = gen::findPreset(r.preset);
    if (!preset) return preset.error();
    if (!b.parts.empty()) {
        r.roles.clear();
        for (const auto& part : ai::partsForInstruments(preset.value(), b.parts)) {
            r.roles.push_back(part.role);
            const auto& own = preset.value().roles;
            const bool inPreset = std::any_of(own.begin(), own.end(), [&](const gen::RoleSpec& rs) { return rs.role == part.role; });
            if (!inPreset) r.strategyOverride.emplace(part.role, part.engine);  // the engine of a prompt stays
        }
    }
    if (b.brief.durationSeconds && r.meterNumerator > 0 && r.meterDenominator > 0) {  // a bad metre is refused by the song engine
        const double barSeconds = r.meterNumerator * 4.0 / r.meterDenominator * 60.0 / r.tempo.value_or(preset.value().tempoDefault);
        r.totalBars = static_cast<int>(std::clamp(std::round(*b.brief.durationSeconds / barSeconds), 1.0, 1e6));
    }
    if (b.brief.lyrics) r.lyrics = *b.brief.lyrics;  // MG-1613
    return okStatus();
}

// "parts: piano, winds (asked for); drums, bass, lead (kept from the profile house)": MG-1645, with --instruments only.
std::string partsLine(const gen::ComposeRequest& r, const std::vector<TrackRole>& asked) {
    const auto preset = gen::findPreset(r.preset);
    std::string named, kept, added;
    for (const TrackRole role : r.roles) {
        const bool own = preset.ok() && std::any_of(preset.value().roles.begin(), preset.value().roles.end(), [&](const gen::RoleSpec& rs) { return rs.role == role; });
        std::string& list = std::find(asked.begin(), asked.end(), role) != asked.end() ? named : own ? kept : added;
        list += (list.empty() ? "" : ", ") + roleName(role);
    }
    return "parts: " + named + " (asked for)" + (kept.empty() ? "" : "; " + kept + " (kept from the profile " + r.preset + ")") +
           (added.empty() ? "" : "; " + added + " (from --strategy)");
}

// MG-1544: --guard-pad-bass and --no-guard-pad-bass set the pad and bass guard; without either `on` keeps what the caller
// gave (on for a new song, amendment 005). --one-note-riff names the roles whose one-note line is intended.
Status readPadBassGuard(const Args& a, bool& on, std::vector<TrackRole>& riff) {
    if (a.has("guard-pad-bass") && a.has("no-guard-pad-bass")) return Status::fail("cli.guard_pad_bass", "give --guard-pad-bass or --no-guard-pad-bass, not both");
    if (a.has("guard-pad-bass")) on = true;
    if (a.has("no-guard-pad-bass")) on = false;
    if (!a.has("one-note-riff")) return okStatus();
    if (!on) return Status::fail("cli.one_note_riff", "--one-note-riff needs the pad and bass guard, which is off here");
    std::stringstream ss(a.get("one-note-riff"));
    std::string item;
    while (std::getline(ss, item, ',')) {
        auto role = roleFromName(item);
        if (!role) return Status::fail("cli.one_note_riff", "unknown role '" + item + "'");
        if (std::find(riff.begin(), riff.end(), role.value()) == riff.end()) riff.push_back(role.value());
    }
    return okStatus();
}

Result<gen::ComposeRequest> requestFrom(const Args& a, const cli::BriefOptions& brief) {
    using R = Result<gen::ComposeRequest>;
    gen::ComposeRequest r;
    // MG-653: cmdGenerate has already checked --seed and --tempo with the shared parser (cli/param_parse.h).
    std::uint64_t seed = 1;
    if (a.has("seed")) {
        auto v = cli::parseNumber(a.get("seed"));
        if (!v || *v < 0) return R::fail("cli.seed", "--seed needs a whole number >= 0");
        seed = static_cast<std::uint64_t>(std::floor(*v));
    }
    std::optional<ai::ConstraintSet> brief3385;  // MG-3385: the prompt as read, so a hand-chosen preset keeps its stated values
    int planBars = 0;
    if (a.has("prompt")) {
        // CLI never contacts a model: the algorithmic planner of planWithFallback(nullptr, ...), plus the MG-2603 tempo
        // words, read before the plan so a stated length is counted in bars at that tempo.
        auto pc = ai::compileNewPrompt(a.get("prompt"));
        ai::readAsNewBrief(pc);  // MG-3321/MG-3385: a new brief (nothing stored is replayed here)
        ai::applyTempoWords(pc, a.get("prompt"), ai::TempoWordRoute::Ranges);  // MG-1405: a new brief
        auto plan = ai::planFromConstraints(pc, seed);
        if (!plan) return plan.error();
        brief3385 = pc;
        planBars = plan.value().totalBars();
        r = ai::requestFromPlan(plan.value(), seed);
    }
    if (a.has("preset")) { if (!gen::findPreset(a.get("preset"))) return R::fail("cli.preset", "unknown preset '" + a.get("preset") + "'"); r.preset = a.get("preset"); r.sections.clear(); r.roles.clear(); r.strategyOverride.clear();
        // A genre profile carries its own metre (e.g. 3/4 waltz, 6/8 jig); historical presets stay 4/4.
        // MG-3385: a metre written as digits in the prompt wins over the profile's.
        const bool statedMeter = brief3385 && brief3385->meter && brief3385->meterSource == "explicit";
        if (auto gp = gen::findGenreProfile(r.preset); gp && !statedMeter) {
            const auto pr = gen::profileRequest(gp.value(), seed);
            r.meterNumerator = pr.meterNumerator;
            r.meterDenominator = pr.meterDenominator;
        }
        if (brief3385 && brief3385->durationSeconds && planBars > 0) r.totalBars = planBars;  // MG-3385: the stated length stays
    }
    if (a.has("tempo")) r.tempo = *cli::parseNumber(a.get("tempo"));
    if (a.has("key")) {
        std::string k = a.get("key");
        auto colon = k.find(':');
        auto tonic = theory::pitchClassFromName(k.substr(0, colon));
        if (!tonic) return tonic.error();
        r.key = KeySignature{tonic.value(), colon == std::string::npos ? "major" : k.substr(colon + 1)};
    }
    if (a.has("form")) { r.form = a.get("form"); r.sections.clear(); }
    // MG-1395: cmdGenerate has already checked the text of both options; the song engine checks their range.
    if (a.has("bars")) r.totalBars = static_cast<int>(std::clamp(std::floor(*cli::parseNumber(a.get("bars"))), -1.0, 1e6));
    if (a.has("meter")) {
        std::tie(r.meterNumerator, r.meterDenominator) = *parseMeter(a.get("meter"));
    }
    if (a.has("beats")) {  // MG-1645: opt-in; the metre may come from --meter, the profile or the prompt
        r.compoundBeats = r.meterDenominator == 8 && (r.meterNumerator == 6 || r.meterNumerator == 9 || r.meterNumerator == 12);
        if (!r.compoundBeats)
            return R::fail("cli.beats", "--beats dotted needs a metre of 6/8, 9/8 or 12/8; this song is in " + std::to_string(r.meterNumerator) + "/" +
                                            std::to_string(r.meterDenominator));
    }
    if (auto st = applyBriefOptions(r, brief); !st.ok()) return st.error();
    if (a.has("title")) r.title = a.get("title");
    if (a.has("strategy")) {  // MG-252: select catalog strategies per role
        auto preset = gen::findPreset(r.preset);
        if (!preset) return preset.error();
        const auto& reg = gen::GeneratorRegistry::builtin();
        std::stringstream ss(a.get("strategy"));
        std::string item;
        bool any = false;
        while (std::getline(ss, item, ',')) {
            auto eq = item.find('=');
            if (eq == std::string::npos || eq == 0 || eq + 1 == item.size()) return R::fail("cli.strategy", "--strategy item '" + item + "' must be ROLE=ID");
            auto role = roleFromName(item.substr(0, eq));
            if (!role) return R::fail("cli.strategy", "unknown role '" + item.substr(0, eq) + "'");
            std::string id = item.substr(eq + 1);
            if (id == "own") {  // MG-1546: the first strategy written for this instrument family
                const auto* family = gen::fam::familyProfile(role.value());
                if (!family) return R::fail("cli.strategy", "role '" + item.substr(0, eq) + "' has no strategies of its own family; 'own' works for brass, guitar and winds");
                id = family->strategies.front();
            }
            auto info = reg.info(id);
            if (!info) return R::fail("cli.strategy", "unknown strategy '" + id + "' (see: midigenesis catalog)");
            if (!reg.enabled(id)) return R::fail("cli.strategy", "strategy '" + id + "' is disabled");
            r.strategyOverride[role.value()] = id;
            // A role outside the preset joins the song: list the preset roles explicitly plus the new one.
            bool inPreset = false;
            for (const auto& rs : preset.value().roles) inPreset = inPreset || rs.role == role.value();
            if (!inPreset || a.has("instruments")) {  // MG-1645: --instruments may have left a preset role out
                if (r.roles.empty()) for (const auto& rs : preset.value().roles) r.roles.push_back(rs.role);
                if (std::find(r.roles.begin(), r.roles.end(), role.value()) == r.roles.end()) r.roles.push_back(role.value());
            }
            any = true;
        }
        if (!any) return R::fail("cli.strategy", "--strategy needs ROLE=ID");
    }
    r.reuseTheme = a.has("reuse-theme");            // MG-1543 (off by default)
    r.independentBass = a.has("independent-bass");  // MG-1543 (off by default)
    r.drumsFollowBass = a.has("drums-follow-bass");  // MG-2073 (off by default)
    r.drumsFollowParts = a.has("drums-follow-parts");
    // MG-3496 AC-2: --kick-bass guides each section's bass by its kick (MG-1063 route, off by default); --bass-budget N
    // caps the bass notes per section and names every dropped kick.
    r.coordinatedKickBass = a.has("kick-bass");
    // MG-3496 follow-up: the bass following the kick and the kick following the bass would chase each other.
    if (r.coordinatedKickBass && r.drumsFollowParts)
        return R::fail("cli.kick_bass_conflict", "--kick-bass (the bass follows the kick) and --drums-follow-parts (the kick follows the bass) cannot be combined");
    if (r.coordinatedKickBass && r.drumsFollowBass)
        return R::fail("cli.kick_bass_conflict", "--kick-bass (the bass follows the kick) and --drums-follow-bass (the kick follows the bass) cannot be combined");
    if (a.has("bass-budget")) {
        if (!r.coordinatedKickBass) return R::fail("cli.bass_budget", "--bass-budget needs --kick-bass");
        auto v = cli::wholeOption("bass-budget", a.get("bass-budget"), true, nullptr);
        if (auto* f = std::get_if<cli::ParseFailure>(&v)) return R::fail("cli.bass_budget", f->message);
        if (std::get<long long>(v) < 1 || std::get<long long>(v) > 4096) return R::fail("cli.bass_budget", "--bass-budget must be 1..4096");
        r.kickBassBudget = static_cast<int>(std::get<long long>(v));
    }
    // MG-1550/MG-1493: --drum-rules 2 asks every drums_* engine of the song for drum rules 2 (default 1, unchanged).
    if (a.has("drum-rules")) {
        const std::string v = a.get("drum-rules");
        if (v != "1" && v != "2") return R::fail("cli.drum_rules", "--drum-rules must be 1 or 2, not '" + v + "'");
        if (v == "2") r.roleParams[TrackRole::Drums]["rules"] = 2.0;
    }
    // MG-2116: --velocity-arc section makes each section softest in its first bar; phrase (the default) is the four-bar arc.
    if (a.has("velocity-arc")) {
        const std::string v = a.get("velocity-arc");
        if (v != "phrase" && v != "section") return R::fail("cli.bad_velocity_arc", "--velocity-arc must be phrase or section, not '" + v + "'");
        if (v == "section") r.velocityArc = v;
    }
    r.guardPadBass = true;  // MG-1544: a new song has the pad and bass guard (owner 2026-12-21); --no-guard-pad-bass turns it off
    if (auto st = readPadBassGuard(a, r.guardPadBass, r.oneNoteRiff); !st) return st.error();
    r.boundaryMelody = a.has("boundary-melody");  // MG-1530: cadential section endings of the lead (off by default)
    r.seed = seed;
    return r;
}

// MG-3646: chord-aware output. A fit is asked for by --chords, --fit-parent or (preview) --key; without them nothing here
// runs and both commands keep their bytes.
struct FitSetup {
    bool on = false;
    KeySignature key;
    std::string keySource = "given", planSource = "given";
    std::vector<ChordEvent> barPlan;  // one chord per bar of the plan (preview window or parent section), from bar 0
    TimeMap timeMap{480};             // --fit-parent: the section's tempo and metre
    int sectionBars = 0;
    Json parent;                      // null, or {sha256, section, lane}
};

// MG-5166: names each numeral of --chords whose flat lowers a degree that the key has already lowered (bVI in D minor).
void noteLoweredNumerals(const std::string& plan, const KeySignature& key) {
    std::set<std::string> said;
    std::stringstream entries(plan);
    for (std::string text; std::getline(entries, text, ',');) {
        text.erase(0, text.find_first_not_of(" \t"));
        text.erase(text.find_last_not_of(" \t") + 1);
        if (const auto note = theory::loweredTwice(text, key); note && said.insert(text).second)
            std::cerr << "note: " << note->message << "; " << note->hint << "\n";
    }
}

bool fitAsked(const Args& a, bool preview) {
    return a.has("chords") || a.has("fit-parent") || (preview && a.has("key"));
}

// Checks the option combinations and reads the parent chart. Errors are [cli.fit] or the plan's own codes.
Result<FitSetup> fitSetup(const Args& a, bool preview) {
    using R = Result<FitSetup>;
    FitSetup f;
    f.parent = Json();
    const bool parent = a.has("fit-parent");
    for (const char* o : {"dialect", "section", "lane"})
        if (a.has(o) && !parent) return R::fail("cli.fit", std::string("--") + o + " goes with --fit-parent");
    if (a.has("fit-report") && !fitAsked(a, preview))
        return R::fail("cli.fit", preview ? "--fit-report needs --key, --chords or --fit-parent" : "--fit-report needs --chords or --fit-parent");
    if (!fitAsked(a, preview)) return f;
    f.on = true;
    if (!parent) {
        if (preview && a.has("chords") && !a.has("key")) return R::fail("cli.fit", "--chords needs --key (the key the roman numerals and the scale rule use)");
        return f;
    }
    for (const char* o : {"key", "chords", "start-bar"})
        if (a.has(o)) return R::fail("cli.fit", std::string("--fit-parent takes the key, chords and start from the parent; drop --") + o);
    if (!a.has("dialect") || !a.has("section")) return R::fail("cli.fit", "--fit-parent needs --dialect and --section");
    const auto dialect = chart::dialectFromName(a.get("dialect"));
    if (!dialect) return R::fail("cli.fit", "--dialect must be funk or industrial");
    auto number = cli::parseNumber(a.get("section"));
    const bool selector = !number && !a.get("section").empty() && !std::isdigit(static_cast<unsigned char>(a.get("section").front()));
    if (!selector && (!number || *number != std::floor(*number))) return R::fail("cli.fit", "--section needs a whole number, NAME, KIND[N] or KIND[last]");
    auto text = readText(a.get("fit-parent"), 16 * 1024 * 1024);
    if (!text) return R::fail("cli.fit", text.error().message);
    auto built = chart::compileChart(text.value(), *dialect);
    if (!built) return R::fail("cli.fit", "the parent chart does not build: " + built.error().message);
    if (selector) {  // MG-3765
        std::vector<std::string> names;
        for (const auto& sec : built.value().doc.sections) names.push_back(sec.name);
        const auto resolved = chart::resolveSection(names, a.get("section"));
        if (!resolved) return R::fail(resolved.error().code, "--section " + resolved.error().message);
        number = static_cast<double>(resolved.value());
    }
    const Composition score = chart::toComposition(built.value().song, built.value().doc);
    const int count = static_cast<int>(score.sections.size());
    if (*number < 1 || *number > count)
        return R::fail("cli.fit", "--section " + a.get("section") + " is outside the chart's sections 1.." + std::to_string(count));
    const auto& sec = score.sections[static_cast<std::size_t>(*number) - 1];
    std::set<std::size_t> excluded;
    std::string lane;
    if (a.has("lane")) {
        lane = a.get("lane");
        const int index = chart::dialectInfo(*dialect).laneIndex(lane);
        if (index < 0 || static_cast<std::size_t>(index) >= score.tracks.size()) return R::fail("cli.fit", "the chart has no lane '" + lane + "'");
        excluded.insert(static_cast<std::size_t>(index));
    }
    if (score.keyDeclared) {
        f.key = score.key;
        f.keySource = "declared";
    } else {
        // MG-5143: the first of several equal keys, or C major for no notes at all, is a key that nobody chose.
        const auto estimate = analysis::estimateKeyWith(score, {});
        if (!estimate) return R::fail("cli.fit", estimate.error().message);
        const auto& e = estimate.value();
        if (!e.defined || !e.key)
            return R::fail("cli.fit", "the parent chart has no KEY line, and its key " + analysis::keyNotEstimableText(e.reason) + "; add a KEY line to the chart");
        if (e.tied) {
            std::string names;
            for (std::size_t i = 0; i < e.tiedKeys.size(); ++i)
                names += (i == 0 ? "" : i + 1 == e.tiedKeys.size() ? " and " : ", ") + analysis::adherenceKeyText(e.tiedKeys[i]);
            return R::fail("cli.fit", "the parent chart has no KEY line, and " + names + " fit its notes equally well; add a KEY line to the chart");
        }
        f.key = *e.key;
        f.keySource = "estimated";
    }
    const Tick begin = score.timeMap.barToTick(sec.startBar), end = score.timeMap.barToTick(sec.startBar + sec.bars);
    const auto meter = score.timeMap.meterAtBar(sec.startBar);
    f.timeMap.setTempoMicros(0, score.timeMap.microsAt(begin));
    f.timeMap.setMeter(0, meter.numerator, meter.denominator);
    f.sectionBars = std::clamp(sec.bars, 1, gen::kFitPlanLimit);
    const auto declared = gen::chordsInside(score.chords, begin, end);
    if (!declared.empty()) {
        f.planSource = "declared";
        for (int b = 0; b < f.sectionBars; ++b) {  // one chord per bar: the declared chord sounding at the bar's start
            const Tick at = f.timeMap.barToTick(b);
            const ChordEvent* hit = nullptr;
            for (const auto& c : declared) if (c.start <= at) hit = &c;
            ChordEvent e = hit ? *hit : declared.front();
            e.start = at;
            e.duration = f.timeMap.ticksPerBar(b);
            f.barPlan.push_back(e);
        }
    } else {
        f.planSource = "estimated";
        f.barPlan = gen::estimateBarChords(score, sec.startBar, f.sectionBars, excluded, f.key, f.timeMap);
    }
    f.parent = JsonObject{{"sha256", sha256Hex(text.value())}, {"section", static_cast<std::int64_t>(*number)},
                          {"lane", lane.empty() ? Json() : Json(lane)}, {"meter", std::to_string(meter.numerator) + "/" + std::to_string(meter.denominator)}};
    return f;
}

void printFit(const gen::FitTrack& t, const FitSetup& f, const std::vector<ChordEvent>& plan) {
    if (!t.fitted) {
        std::cout << "fit track=" << t.track << " percussion, not fitted\n";
        return;
    }
    std::cout << "fit track=" << t.track << " key=" << gen::keyText(f.key) << " chords=" << gen::planText(plan) << " source=" << f.planSource
              << " strong=" << t.strong << " moved=" << t.moved << "\n";
}

std::string fitReportText(const FitSetup& f, const std::vector<ChordEvent>& plan, const TimeMap& tm, const std::vector<gen::FitTrack>& tracks,
                          const std::vector<gen::FitMove>& moves) {
    return gen::fitReportJson(f.key, f.keySource, plan, f.planSource, tm, tracks, moves, f.parent).dump(1) + "\n";
}


// MG-3329: `generate --prompt TEXT --read-back [--json]`: the brief's six fields with their sources, before any notes
// exist; the --tempo, --key, --meter and --bars flags are the edits. Writes no file and builds no provider.
int cmdReadBack(const Args& a) {
    if (!a.has("prompt")) return fail(2, "--read-back needs --prompt");
    if (a.has("out") || a.has("project")) std::cerr << "notice: --read-back writes no file; --out and --project are ignored\n";
    ai::ReadBackEdits edits;
    if (a.has("tempo")) {
        auto t = cli::parseNumber(a.get("tempo"));
        if (!t) return fail(2, "--tempo needs a complete finite number, got '" + a.get("tempo") + "'");
        edits.tempo = *t;
    }
    if (a.has("key")) {
        const std::string k = a.get("key");
        const auto colon = k.find(':');
        auto tonic = theory::pitchClassFromName(k.substr(0, colon));
        if (!tonic) return fail(2, tonic.error().message);
        edits.key = KeySignature{tonic.value(), colon == std::string::npos ? "major" : k.substr(colon + 1)};
    }
    if (a.has("meter")) {
        auto m = parseMeter(a.get("meter"));
        if (!m) return fail(2, "--meter needs N/D, for example 3/4, got '" + a.get("meter") + "'");
        edits.meter = *m;
    }
    if (a.has("bars")) {
        auto b = cli::wholeOption("bars", a.get("bars"), a.has("strict"), nullptr);
        if (auto* f = std::get_if<cli::ParseFailure>(&b)) return fail(f->exitCode, f->message);
        if (std::get<long long>(b) < 1) return fail(2, "--bars needs a whole number >= 1");
        edits.bars = static_cast<int>(std::min<long long>(std::get<long long>(b), 100000));
    }
    std::uint64_t seed = 1;
    if (a.has("seed")) {
        auto v = cli::parseNumber(a.get("seed"));
        if (!v || *v < 0) return fail(2, "--seed needs a whole number >= 0");
        seed = static_cast<std::uint64_t>(std::floor(*v));
    }
    auto r = ai::briefReadBack(a.get("prompt"), edits, seed);
    if (!r) return fail(5, r.error().message);
    if (a.has("json")) std::cout << ai::readBackJson(r.value()).dump() << "\n";
    else std::cout << ai::readBackText(r.value());
    return 0;
}

int cmdGenerate(const Args& a) {
    if (a.has("read-back")) return cmdReadBack(a);  // MG-3329
    if (!a.has("out")) return fail(2, "--out is required");
    // MG-653: whole-number and numeric options are parsed completely; a fractional --seed warns or (--strict) fails.
    const bool strict = a.has("strict");
    if (a.has("seed")) {
        auto s = cli::wholeOption("seed", a.get("seed"), strict, nullptr);
        if (auto* f = std::get_if<cli::ParseFailure>(&s)) return fail(f->exitCode, f->message);
        if (std::get<long long>(s) < 0) return fail(2, "--seed needs a whole number >= 0");
    }
    if (a.has("tempo") && !cli::parseNumber(a.get("tempo"))) return fail(2, "--tempo needs a complete finite number, got '" + a.get("tempo") + "'");
    if (a.has("bars")) {
        auto b = cli::wholeOption("bars", a.get("bars"), strict, nullptr);
        if (auto* f = std::get_if<cli::ParseFailure>(&b)) return fail(f->exitCode, f->message);
    }
    if (a.has("meter") && !parseMeter(a.get("meter"))) return fail(2, "--meter needs N/D, for example 3/4, got '" + a.get("meter") + "'");
    if (a.has("beats") && a.get("beats") != gen::kDottedBeats) return fail(2, "--beats takes only the word dotted, got '" + a.get("beats") + "'");
    const auto brief = cli::readBriefOptions(a.opts);  // MG-1645
    if (brief.exitCode != 0) return fail(brief.exitCode, brief.message);
    auto fit = fitSetup(a, false);  // MG-3646 (nothing changes without the new options)
    if (!fit) return fail(chartRefusalCode(fit.error().code), "[" + fit.error().code + "] " + fit.error().message);
    auto req = requestFrom(a, brief);
    if (!req) return fail(req.error().code == "cli.bad_velocity_arc" ? 2 : 5, req.error().message);  // MG-2116: a usage error
    if (fit.value().on && a.has("fit-parent")) req.value().key = fit.value().key;
    gen::ComposeReport report;
    auto c = gen::composeSong(req.value(), &report);
    if (!c && (c.error().code == "song.bad_length" || c.error().code == "song.bad_meter")) return fail(5, "[" + c.error().code + "] " + c.error().message);
    if (!c) return fail(6, c.error().message);
    for (const auto& f : report.fallbacks) std::cout << "fallback: " << gen::describeFallback(f.detail, f.track, f.section) << "\n";  // MG-636
    // MG-1544: every section the pad and bass guard repaired, with its bars, the engine that played and the reasons.
    // MG-2073: only with --drums-follow-bass or --drums-follow-parts, one line per section whose kicks moved and, with
    // the latter, one per fill fitted to the parts (other notes stay unprinted).
    if (req.value().drumsFollowBass || req.value().drumsFollowParts)
        for (const auto& n : report.notes)
            if (n.find(" kicks follow the bass (") != std::string::npos || n.find(" fill fits the parts (") != std::string::npos) std::cout << "note: " << n << "\n";
    // MG-3496 AC-2: only with --bass-budget, one line per kick (and per section's in-between notes) the budget dropped.
    // MG-3496 follow-up: with --kick-bass, a section whose bass fell back to its ordinary engine is named too (the budget
    // does not apply there).
    if (req.value().coordinatedKickBass)
        for (const auto& n : report.notes)
            if (n.find(": bass budget ") != std::string::npos || n.find(": coordinated bass fell back to ") != std::string::npos)
                std::cout << "note: " << n << "\n";
    if (req.value().boundaryMelody)  // MG-1530: one line per section whose lead ending changed
        for (const auto& n : report.notes)
            if (n.find(" ending held on a chord tone") != std::string::npos || n.rfind("boundary-aware melody:", 0) == 0) std::cout << "note: " << n << "\n";
    if (!req.value().lyrics.empty())  // MG-1613: how many syllables were set and whether stress marks were given
        for (const auto& n : report.notes)
            if (n.rfind("lyric", 0) == 0) std::cout << "note: " << n << "\n";
    if (req.value().velocityArc == "section")  // MG-2116: the section arc is said once
        for (const auto& n : report.notes)
            if (n == "velocity arc: per section") std::cout << "note: " << n << "\n";
    for (const auto& r : report.padBassRepairs) std::cout << gen::padBassRepairText(r) << "\n";
    std::vector<gen::FitTrack> fitTracks;
    std::vector<gen::FitMove> fitMoves;
    if (fit.value().on) {  // MG-3646: the song's chords become the plan, then every pitched non-drum track is fitted
        Composition& song = c.value();
        FitSetup& f = fit.value();
        if (!a.has("fit-parent")) {
            f.key = song.key;
            const std::string text = a.get("chords");
            const int entries = static_cast<int>(std::count(text.begin(), text.end(), ',')) + 1;
            auto plan = gen::parseChordPlan(text, song.key, song.timeMap, 0, entries);  // one chord per entry, in order
            if (!plan) return fail(5, "[" + plan.error().code + "] " + plan.error().message);
            f.barPlan = plan.value();
            noteLoweredNumerals(text, song.key);
        }
        song.chords = gen::cyclePlan(f.barPlan, song.timeMap, std::max(1, song.totalBars()));
        gen::Context ctx;
        ctx.timeMap = song.timeMap;
        ctx.key = song.key;
        ctx.chords = song.chords;
        for (auto& t : song.tracks) {
            if (t.channel == kPercussionChannel) {
                fitTracks.push_back(gen::FitTrack{t.name, false, static_cast<int>(t.notes.size()), 0, 0});
                continue;
            }
            fitTracks.push_back(gen::fitNotes(t.notes, ctx, t.name, fitMoves));
        }
    }
    midi::SmfExportReport midiReport;  // MG-830: the same export report as every MIDI export path (stderr)
    const auto smf = midi::writeSmf(midi::compositionToSmf(c.value(), midi::SmfExportVersion::V3, &midiReport));
    std::vector<FileToWrite> files{{a.get("out"), std::string(smf.begin(), smf.end())}};  // MG-4759: written together or not at all
    // MG-064 fix (research RP-164 X8): the key is the one the prompt states, or an announced default (never silent).
    std::string keyLine, tempoLine;
    std::vector<std::string> conflictLines;  // MG-2969: the prompt's conflicts, one printed line each (never resolved silently)
    if (a.has("prompt")) {
        auto pc = ai::compileNewPrompt(a.get("prompt"));
        ai::readAsNewBrief(pc);  // MG-3385: as requestFrom read it
        for (const auto& conflict : pc.conflicts) conflictLines.push_back("conflict: " + conflict);
        ai::applyTempoWords(pc, a.get("prompt"), ai::TempoWordRoute::Ranges);  // MG-2603/MG-1405: as requestFrom read it
        // MG-064 tempo fix (research RP-164 X8): likewise the tempo is the stated one or an announced default.
        if (a.has("tempo"))
            tempoLine = "prompt tempo: " + (pc.tempoResolution.stated ? ai::formatBpm(*pc.tempo) + " BPM" : std::string("not stated;")) + " overridden by --tempo " + a.get("tempo");
        else if (req.value().tempo)
            tempoLine = ai::tempoAnnouncement(pc, *req.value().tempo, pc.genre.value_or(gen::kPromptFallbackPreset));
        if (a.has("key"))
            keyLine = "prompt key: " + (pc.keyResolution.stated ? ai::describeKey(*pc.key) : std::string("not stated;")) + " overridden by --key " + a.get("key");
        else if (req.value().key)
            keyLine = ai::keyAnnouncement(pc, *req.value().key, pc.genre.value_or(gen::kPromptFallbackPreset));
        else if (auto pr = gen::findPreset(req.value().preset))
            keyLine = ai::keyAnnouncement(pc, pr.value().defaultKey, req.value().preset);
    }
    if (a.has("project")) {
        Composition withReq = c.value();
        withReq.metadata["request"] = exporter::requestToJson(req.value()).dump();
        if (!keyLine.empty()) withReq.metadata["promptKey"] = keyLine;
        if (!tempoLine.empty()) withReq.metadata["promptTempo"] = tempoLine;
        if (a.has("prompt")) withReq.metadata["tempoWords"] = "ranges";  // MG-1405: the tempo-word route of a new brief
        if (!conflictLines.empty()) {  // MG-2969: the printed conflict lines, joined with a line feed
            std::string joined;
            for (const auto& line : conflictLines) joined += (joined.empty() ? "" : "\n") + line;
            withReq.metadata["promptConflicts"] = joined;
        }
        if (!brief.unused.empty()) withReq.metadata["brief"] = composer::canonicalBriefText(brief.brief);  // MG-1645
        files.push_back({a.get("project"), projectText(withReq), true});
        if (const auto st = checkProjectText(files.back().bytes); !st.ok()) return fail(3, st.error().message);  // MG-4922
    }
    if (fit.value().on && a.has("fit-report"))
        files.push_back({a.get("fit-report"), fitReportText(fit.value(), c.value().chords, c.value().timeMap, fitTracks, fitMoves)});
    if (const auto st = writeFilesTogether(files); !st) return fail(3, st.error().message);
    exporter::printMidiExportReport(std::cerr, pathToUtf8(pathFromUtf8(a.get("out")).filename()), midiReport);
    if (!keyLine.empty()) std::cout << keyLine << "\n";
    if (!tempoLine.empty()) std::cout << tempoLine << "\n";
    if (a.has("prompt")) {  // MG-2207: the words the prompt compiler ignored are named (never silently dropped); not stored.
        // The MG-2603 tempo words below are read by this command, so they are not named as ignored here.
        auto words = ai::unsupportedPromptWords(a.get("prompt"));
        if (words.empty()) {
            if (const auto note = ai::unsupportedWordsNotice(a.get("prompt")); !note.empty()) std::cout << note << "\n";  // over the word limit
        } else {
            const auto lower = [](std::string w) { for (auto& ch : w) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch))); return w; };
            std::vector<std::string> used;
            for (const auto& t : ai::tempoWordsInPrompt(a.get("prompt"))) {
                std::string part, all = lower(t.word) + " ";
                for (const char ch : all) { if (ch == ' ') { if (!part.empty()) used.push_back(part); part.clear(); } else part += ch; }
            }
            std::string listed;
            for (const auto& w : words) {
                if (std::find(used.begin(), used.end(), lower(w)) != used.end()) continue;
                listed += (listed.empty() ? "" : ", ") + std::string("\"") + w + "\"";
            }
            if (!listed.empty()) std::cout << "notice: unsupported words ignored: " << listed << "\n";
        }
    }
    if (a.has("prompt")) {  // MG-2603: every field is honoured or announced: the metre and the length too
        auto pc = ai::compileNewPrompt(a.get("prompt"));
        ai::readAsNewBrief(pc);  // MG-3385: a length in words counts, as requestFrom read it
        auto tw = pc;
        ai::applyTempoWords(tw, a.get("prompt"), ai::TempoWordRoute::Ranges);  // MG-1405
        if (!tw.tempoResolution.unusedWord.empty() && !a.has("tempo"))
            std::cout << "notice: tempo word \"" << tw.tempoResolution.unusedWord << "\" not used: the stated tempo wins\n";
        const auto& song = c.value();
        const auto meter = song.timeMap.meterAtBar(0);
        const std::string made = std::to_string(meter.numerator) + "/" + std::to_string(meter.denominator);
        if (a.has("meter"))
            std::cout << "prompt meter: " << (pc.meter ? "\"" + pc.meterText + "\"" : std::string("not stated;")) << " overridden by --meter " << a.get("meter") << "\n";
        else if (pc.meter && pc.meterSource == "inherited")  // MG-3385: a genre word is no stated metre
            std::cout << "prompt meter: " << made << " (inherited from the genre word \"" << pc.meterText << "\")\n";
        else if (pc.meter)
            std::cout << "prompt meter: " << made << " (stated \"" << pc.meterText << "\")\n";
        else if (std::any_of(pc.conflicts.begin(), pc.conflicts.end(), ai::metreNoteLine))  // MG-4310: said, but not read
            std::cout << "notice: meter not read from the text; using " << made << "\n";
        else
            std::cout << "notice: meter not stated; using " << made << "\n";
        const int bars = song.totalBars();
        char secs[32];
        std::snprintf(secs, sizeof secs, "%.1f", song.timeMap.tickToSeconds(song.timeMap.barToTick(bars)));
        if (a.has("duration") || a.has("bars"))
            std::cout << "prompt length: " << (pc.durationSeconds ? "\"" + pc.durationText + "\"" : std::string("not stated;")) << " overridden by "
                      << (a.has("duration") ? "--duration " + a.get("duration") : "--bars " + a.get("bars")) << "\n";
        else if (pc.durationSeconds)
            std::cout << "prompt length: " << ai::formatBpm(*pc.durationSeconds) << " seconds (stated \"" << pc.durationText << "\"); made " << bars << " bars, " << secs
                      << " seconds\n";
        else
            std::cout << "notice: length not stated; using the form of preset " << req.value().preset << " (" << bars << " bars, " << secs << " seconds)\n";
    }
    if (a.has("prompt")) {  // MG-634: say which words chose the preset, or announce the fallback (never silent)
        const auto res = gen::resolvePromptPreset(a.get("prompt"));
        if (a.has("preset"))
            std::cout << "prompt preset: " << (res.fallback ? std::string("no genre word matched;") : res.preset) << " overridden by --preset " << a.get("preset") << "\n";
        else if (res.fallback)
            std::cout << "notice: " << res.announcement << "\n";
        else
            std::cout << "prompt preset: " << res.announcement << "\n";
        for (const auto& line : conflictLines) std::cout << line << "\n";  // MG-2969
        // MG-3321: each instrument name of the prompt, realised or its fallback named (printed only, not saved).
        for (const auto& entry : ai::instrumentReport(ai::compileNewPrompt(a.get("prompt")).instrumentRequests, c.value()))
            std::cout << ai::instrumentEntryLine(entry) << "\n";
    }
    if (!brief.parts.empty()) std::cout << partsLine(req.value(), brief.parts) << "\n";  // MG-1645
    if (brief.brief.durationSeconds) {  // MG-1645: whole bars, so the length made stands beside the length asked for
        const int bars = c.value().totalBars();
        char made[32];
        std::snprintf(made, sizeof made, "%.1f", c.value().timeMap.tickToSeconds(c.value().timeMap.barToTick(bars)));
        std::cout << "length: " << made << " seconds in " << bars << " bars (asked for " << a.get("duration") << ")\n";
    }
    for (const auto& option : brief.unused)
        std::cout << "notice: " << option << " changed no note: the offline engines do not read it"
                  << (a.has("project") ? " (kept in the project file)" : "") << "\n";
    std::size_t notes = 0;
    for (auto& t : c.value().tracks) notes += t.notes.size();
    std::cout << "wrote " << a.get("out") << " bars=" << c.value().totalBars() << " tracks=" << c.value().tracks.size() << " notes=" << notes
              << " seconds=" << c.value().timeMap.tickToSeconds(c.value().endTick()) << " engine=algorithmic\n";
    if (a.has("strategy"))
        for (const auto& t : c.value().tracks) {
            const std::string played = gen::enginesPlayed(report, t.name);  // MG-4278: empty when the asked engine wrote all of it
            std::cout << "track " << roleName(t.role) << " strategy=" << t.engine << (played.empty() ? "" : " played=" + played) << " notes=" << t.notes.size() << "\n";
        }
    if (fit.value().on) {  // MG-3646: one line per track, after every existing line
        const auto& f = fit.value();
        for (const auto& t : fitTracks) printFit(t, f, f.barPlan);
    }
    if (a.has("prompt")) {  // MG-3385: the take comparison columns, after every other line
        auto pc = ai::compileNewPrompt(a.get("prompt"));
        ai::readAsNewBrief(pc);
        const auto meter = c.value().timeMap.meterAtBar(0);
        ai::SourceItem m{"meter", std::to_string(meter.numerator) + "/" + std::to_string(meter.denominator), "default", ""};
        if (a.has("meter")) { m.source = "explicit"; m.option = "--meter"; }
        else if (pc.meter && pc.meterSource == "explicit") m.source = "explicit";
        else if (pc.meter || (a.has("preset") && gen::findGenreProfile(a.get("preset")))) m.source = "inherited";
        ai::SourceItem len{"length", std::to_string(c.value().totalBars()) + " bars", "default", ""};
        if (a.has("bars") || a.has("duration")) { len.source = "explicit"; len.option = a.has("bars") ? "--bars" : "--duration"; }
        else if (pc.durationSeconds) len.source = "explicit";
        else if (pc.genre || a.has("preset")) len.source = "inherited";
        std::cout << ai::sourcesLine({m, len}) << "\n";
    }
    return 0;
}

int cmdValidate(const Args& a) {
    if (a.positional.size() != 1) return usage();
    if (exporter::isScorePath(a.positional[0])) {  // MG-1603
        auto score = exporter::loadScoreFile(a.positional[0], std::cerr);
        if (!score) return fail(score.error().code.rfind("io.", 0) == 0 ? 3 : 4, "[" + score.error().code + "] " + score.error().message);
        const auto found = validateComposition(score.value());
        std::cout << formatDiagnostics(found) << "tracks=" << score.value().tracks.size() << " ppq=" << score.value().timeMap.ppq() << "\n";
        return hasErrors(found) ? 5 : 0;
    }
    auto bytes = midi::readMidiFile(a.positional[0]);
    if (!bytes) return fail(3, bytes.error().message);
    auto opened = midi::openSong(bytes.value(), a.positional[0], {a.has("lenient")});
    if (!opened) return fail(4, "[" + opened.error().code + "] " + opened.error().message);
    const Composition& song = opened->song;
    for (const auto& loss : opened->losses) std::cout << "loss [" << loss.code << "] " << loss.message << "\n";  // MG-1604
    // MG-4163: loss lines first; the tempo notes as one line when there are several; only the two MG-4163 notes print as
    // notes (nothing was lost), every other line as a warning, as before.
    for (const auto& w : midi::importLinesForPeople(opened->report)) {
        if (midi::isPlausibilityWarning(w.code)) std::cout << "warning " << midi::describeImportWarning(w) << "\n";  // MG-879
        else if (midi::isNothingLostNote(w.code)) std::cout << "note [" << w.code << "] " << w.message << "\n";
        else std::cout << "warning [" << w.code << "] " << w.message << "\n";
    }
    auto diags = validateComposition(song);
    std::cout << formatDiagnostics(diags) << "tracks=" << song.tracks.size() << " ppq=" << song.timeMap.ppq() << "\n";
    return hasErrors(diags) ? 5 : 0;
}

int cmdAnalyze(const Args& a) {
    // MG-121 follow-up (paper/code mismatch item 13): --all reports every registered metric (metric catalogue) instead
    // of the 39 baseline metrics, with the same entry shape; the default output is unchanged. --all is a flag in the
    // option table, so `analyze --all FILE` keeps FILE as the positional file.
    const std::vector<std::string>& positional = a.positional;
    const bool all = a.has("all");
    if (positional.size() != 1) return usage();
    // MG-4724: --role-reading program_v1|program_v2 (contracts/role-reading-v2.md); program_v1 when not given.
    midi::RoleReading reading = midi::RoleReading::ProgramV1;
    if (a.has("role-reading")) {
        const auto parsed = midi::parseRoleReading(a.get("role-reading"));
        if (!parsed) return fail(2, "--role-reading must be program_v1 or program_v2");
        reading = *parsed;
    }
    auto c = analysis::openSongForAnalysis(positional[0], std::cerr, &std::cerr, reading);  // loadAny with the reading
    if (!c) return fail(c.error().code.rfind("io.", 0) == 0 ? 3 : 4, c.error().message);
    const Track* selected = nullptr;
    if (a.has("melody-track")) {
        const auto name = a.get("melody-track");
        for (const auto& t : c.value().tracks) {
            if (t.name != name) continue;
            if (selected) return fail(5, "ambiguous melody track '" + name + "'");
            selected = &t;
        }
        if (name.empty() || !selected || selected->notes.empty() || selected->role == TrackRole::Drums ||
            selected->role == TrackRole::Percussion)
            return fail(5, "--melody-track must name one sounding pitched track");
    }
    std::optional<std::string> wantedGenre;
    if (a.has("brief")) {
        auto g = mg::cli::briefGenre(a.get("brief"));  // MG-1959: shared with `mgl validate --brief`
        if (!g) return fail(g.error().code.rfind("io.", 0) == 0 ? 3 : 4, "[" + g.error().code + "] " + g.error().message);
        wantedGenre = g.value();
    }
    // MG-3527 (lead option a): `analyze` is a Music-lane reader (accept.py's ruling-134 known set and its composite), so
    // it reads the four v2-unknown baseline metrics as mg.metrics.v1 did. Its output is unchanged.
    auto metrics = analysis::computeMetricsLegacyV1(c.value());
    auto sourceLine = analysis::melodySource(c.value());
    if (selected) {
        // As in chart analysis, only the baseline melody measurements use the isolated line.
        // Retain the full score and its original roles for harmony, arrangement and the hard gate.
        Composition line = c.value();
        line.tracks = {*selected};
        line.tracks.front().role = TrackRole::Lead;
        sourceLine = analysis::melodySource(line);
        sourceLine.note = "explicit melody track " + selected->name;
        const auto chosen = analysis::computeMetricsLegacyV1(line);
        for (auto& metric : metrics) {
            if (metric.category != analysis::MetricCategory::Melody) continue;
            if (auto replacement = analysis::findMetric(chosen, metric.id)) metric = *replacement;
        }
    }
    Json out = Json::object();
    Json m = Json::object();
    auto entry = [](double value, bool unknown, double confidence, const std::string& explanation) {
        Json e = Json::object();
        e["value"] = value; e["unknown"] = unknown; e["confidence"] = confidence; e["explanation"] = explanation;
        return e;
    };
    if (all) {
        if (!selected) {  // MG-3041: the same assembly as the per-role view (analysis::listedMetricValues)
            const auto listed = analysis::listedMetricValues(c.value());
            for (const auto& r : listed) m[r.id] = analysis::listedMetricEntry(r);
            out["metricCount"] = static_cast<std::int64_t>(listed.size());
        } else {
            const auto values = analysis::registryReport(c.value()).values;  // MG-667: the one registry-wide engine
            for (const auto& r : values) m[r.id] = entry(r.value, r.unknown, r.confidence, r.explanation);
            for (const auto& r : metrics)  // MG-3527: the baseline entries as v1 (equal to the registry's except the four)
                if (r.category != analysis::MetricCategory::Melody) m[r.id] = entry(r.value, r.unknown, r.confidence, r.explanation);
            out["metricCount"] = static_cast<std::int64_t>(values.size());
        }
        out["seams"] = analysis::seamReportToJson(analysis::seamReport(c.value()));  // MG-756 per-boundary seam values
    }
    for (const auto& r : metrics)
        if (!all || (selected && r.category == analysis::MetricCategory::Melody))
            m[r.id] = entry(r.value, r.unknown, r.confidence, r.explanation);
    out["metrics"] = m;
    {  // MG-617: which tracks formed the melody line; says "no Lead-role track" when there is none
        const auto& src = sourceLine;
        JsonArray names;
        for (const auto& t : src.tracks) names.emplace_back(t);
        out["melodySource"] = Json(JsonObject{{"kind", Json(analysis::melodySourceKindName(src.kind))}, {"tracks", Json(std::move(names))}, {"note", Json(src.note)}});
    }
    {  // MG-623: song-level metrics (descriptors and guards) and the per-track melody-chord fit (docs/lab/songs/fit.py fields)
        Json sm = Json::object();
        for (const auto& v : analysis::computeSongDescriptors(c.value())) {
            const auto* spec = analysis::findMetricSpec(v.id);
            sm[v.id] = Json(JsonObject{{"value", Json(v.value)}, {"raw", Json(v.raw)}, {"unknown", Json(v.unknown)}, {"confidence", Json(v.confidence)},
                                       {"kind", Json(spec ? analysis::kindName(spec->kind) : std::string())}, {"explanation", Json(v.explanation)}});
        }
        out["songMetrics"] = sm;
        JsonArray fits;
        for (const auto& f : analysis::melodyChordFitByTrack(c.value(), analysis::harmonicSettingsFrom(c.value()))) {
            JsonArray range{Json(static_cast<std::int64_t>(f.low)), Json(static_cast<std::int64_t>(f.high))};
            JsonObject fit{{"track", Json(f.track)}, {"role", Json(f.role)}, {"notes", Json(static_cast<std::int64_t>(f.notes))},
                           {"chord_tone_time", Json(f.chordToneTime)},
                           {"strong_beat_chord_tones", f.strongBeatChordTones ? Json(*f.strongBeatChordTones) : Json()},
                           {"in_scale_time", Json(f.inScaleTime)}, {"range", Json(std::move(range))}};
            if (c.value().chords.empty()) {  // MG-4739: no chords to compare with, so no share (as in studio adherence)
                fit["chord_tone_time"] = Json();
                fit["strong_beat_chord_tones"] = Json();
                fit["reason"] = Json("no chord map");
            }
            fits.emplace_back(std::move(fit));
        }
        out["melodyChordFit"] = Json(std::move(fits));
    }
    if (a.has("markov-compare"))  // MG-2288: additive; without the flag the output is unchanged
        out["markovMotifComparison"] = analysis::toJson(analysis::markovMotifComparison(c.value(), selected));
    if (const auto expression = analysis::expressionReport(c.value()); !expression.empty())  // MG-1393
        out["expression"] = analysis::expressionReportToJson(expression);
    if (const auto playing = analysis::playingReport(c.value()); !all && !playing.empty())  // MG-3056
        out["playing"] = analysis::playingReportToJson(playing);
    if (const auto coverage = analysis::coverageReport(c.value()); !all && !coverage.empty())  // MG-3043
        out["coverage"] = analysis::coverageReportToJson(coverage);
    if (const auto density = analysis::densityReport(c.value()); !all && !density.empty())  // MG-3045
        out["density"] = analysis::densityReportToJson(density);
    if (const auto dynamics = analysis::dynamicsReport(c.value()); !all && !dynamics.empty())  // MG-3042
        out["dynamics"] = analysis::dynamicsReportToJson(dynamics);
    if (!all) out["context"] = analysis::songContextToJson(analysis::songContext(c.value()));  // MG-3000
    if (!all) out["phrases"] = analysis::phraseBoundaryJson(analysis::phraseBoundaryReport(c.value()));  // MG-3027
    if (!all) out["motifReference"] = analysis::motifReferenceToJson(analysis::motifReference(c.value()));  // MG-3003
    if (a.has("by-role")) out["byRole"] = analysis::roleMetricsJson(c.value());  // MG-3041: opt-in, the rest unchanged
    const auto statedGenre = c.value().metadata.find("mgl.genre");  // MG-1396: GENRE of the MGL plan
    const bool stated = statedGenre != c.value().metadata.end();
    if (stated || a.has("brief"))
        out["genre"] = Json(JsonObject{{"stated", stated ? Json(statedGenre->second) : Json()},
                                       {"brief", wantedGenre ? Json(*wantedGenre) : Json()},
                                       {"matchesBrief", stated && wantedGenre ? Json(statedGenre->second == *wantedGenre) : Json()}});
    // MG-634, MG-895: explicit weights, else the project's preset, else the announced default; every preset has a profile.
    // The rule is shared with `studio analyze --composite` (analysis::chooseCompositeProfile).
    const auto choice = analysis::chooseCompositeProfile(c.value(), a.has("weights") ? std::optional<std::string>(a.get("weights")) : std::nullopt);
    const std::string& genre = choice.profile;
    const std::string& source = choice.source;
    if (!choice.note.empty()) out["profileNote"] = choice.note;
    auto w = analysis::scoringProfileFor(genre);  // MG-3706: reporting only (a range profile is scored, never a target)
    if (!w && a.has("weights"))  // MG-3749: an explicit profile that does not exist is a bad argument
        return fail(2, "[analyze.weights] --weights " + a.get("weights") + ": " + w.error().message);
    if (w) {
        if (a.has("weight-details")) {
            Json terms = Json::object();
            for (const auto& [id, weight] : w.value().weights) {
                if (weight <= 0) continue;
                terms[id] = JsonObject{{"weight", weight}};
                const auto target = w.value().targets.find(id);
                if (target != w.value().targets.end()) terms[id]["target"] = target->second;
            }
            out["weightDetails"] = std::move(terms);
            const auto* tuning = theory::tuningOfSong(c.value());
            const auto* inferred = theory::tuningOfNotes(c.value());
            JsonArray ranges;
            for (const auto& tr : c->tracks) {
                if (tr.notes.empty() || tr.role == TrackRole::Drums) continue;
                const auto instrument = theory::instrumentInSong(c.value(), tr.role, tr.program);
                const auto& range = *instrument.profile;
                Json first;
                Composition isolated;
                isolated.tracks.push_back(tr);
                const auto* required = theory::tuningOfNotes(isolated);
                for (const auto& n : tr.notes) {
                    if (n.pitch >= range.low && n.pitch <= range.high) continue;
                    if (!first.isObject() || n.start < first["tick"].asInt())
                        first = JsonObject{{"tick",n.start},{"pitch",n.pitch},{"bar",c->timeMap.tickToBar(n.start).bar+1}};
                }
                ranges.emplace_back(JsonObject{{"track",tr.name},{"low",range.low},{"high",range.high},
                    {"program",tr.program},{"inferred",required ? required->id : "standard"},
                    {"first_outside",first}});
            }
            out["rangeDetails"] = JsonObject{{"applied",tuning ? tuning->id : "standard"},
                {"inferred",inferred ? inferred->id : "standard"},{"tracks",std::move(ranges)}};
        }
        auto s = analysis::compositeScore(metrics, w.value());
        out["composite"] = Json(JsonObject{{"profile", Json(genre)}, {"score", Json(s.score)}, {"coverage", Json(s.coverage)}, {"basis", Json(w.value().basis)},
                                           {"source", Json(source)}});
    } else {
        out["compositeError"] = w.error().message;
    }
    if (a.has("range-profile-file")) {  // MG-3706 (decision 260): report only, from a profile file (prototype or unlocked)
        auto text = readText(a.get("range-profile-file"), 4 * 1024 * 1024);
        if (!text) return fail(3, "[range.profile_file] " + text.error().message);
        auto profile = analysis::readRangeProfileDocument(text.value());
        if (!profile) return fail(4, "[" + profile.error().code + "] " + profile.error().message);
        Json flat = Json::object();  // metric id -> value (null when unknown), the whole registry plus the chosen melody line
        if (!all)
            for (const auto& r : analysis::registryReport(c.value()).values) flat[r.id] = r.unknown ? Json() : Json(r.value);
        for (const auto& [id, e] : m.asObject()) flat[id] = e["unknown"].asBool() ? Json() : e["value"];
        const Json doc = Json::parse(text.value()).value();
        const bool prototype = doc["prototype"].isBool() && doc["prototype"].asBool();
        Json r = analysis::rangeTermReport(flat, profile.value(), analysis::RangeGateState{}, doc["diagnostics"]);
        r["source"] = "file";
        r["prototype"] = prototype;
        r["profile_label"] = std::string(prototype ? "prototype, unlocked" : "unlocked file") + ": " + profile.value().name + " sha256 " +
                             profile.value().sha256.substr(0, 12) + "; report only, never a target";
        out["range_report"] = std::move(r);
    }
    if (a.has("drums")) {  // MG-2373: the percussion review with fill intents marked apart from playability findings
        mgl::Project project;
        project.score = c.value();
        orch::PercOptions po;
        po.markFillIntents = true;
        out["drumReview"] = orch::percussionReviewToJson(orch::analysePercussion(orch::buildSnapshot(std::move(project), {}, 1, 0), po));
    }
    const auto gate = analysis::hardGate(c.value(), {});
    out["hardGatePassed"] = gate.passed;
    // MG-4139: the range each track was judged by and the check version, when asked or when a range check fails; without
    // either the output is as before.
    const bool rangeFailed = std::any_of(gate.diagnostics.begin(), gate.diagnostics.end(), [](const Diagnostic& d) { return d.code == "gate.range"; });
    if (a.has("gate-ranges") || rangeFailed) out["hardGateRangeCheck"] = analysis::gateRangesJson(gate);
    if (!gate.passed) out["hardGateReasons"] = analysis::gateReasonsJson(c.value(), gate);  // MG-618: never a silent failure
    out["note"] = "Metrics are explained estimates, not aesthetic judgements.";
    std::cout << out.dump(1) << "\n";
    return 0;
}

// MG-1387: the shared rule for two names as typed (UTF-8).
// MG-1387: "-18.21", "none" without a value; a value that rounds to zero has no sign.
std::string twoDecimals(const std::optional<double>& v) {
    if (!v) return "none";
    char buf[48];
    std::snprintf(buf, sizeof buf, "%.2f", std::abs(*v) < 0.005 ? 0.0 : *v);
    return buf;
}

// MG-1387: render A --ab B --out A.wav --out-b B.wav [--match-loudness].
int cmdRenderAb(const Args& a) {
    if (!a.has("ab") || !a.has("out-b")) return fail(2, "--ab needs --out-b; --match-loudness works only with --ab");
    const std::string inA = a.positional[0], inB = a.get("ab"), outA = a.get("out"), outB = a.get("out-b");
    for (const auto& out : {outA, outB})
        for (const auto& in : {inA, inB})
            if (const auto why = fileClash(out, {in}, "an output names an input file: " + out); !why.empty()) return fail(2, why);  // MG-4870
    auto first = loadToWrite(inA);
    if (!first) return fail(4, "side A: " + first.error().message);
    auto second = loadToWrite(inB);
    if (!second) return fail(4, "side B: " + second.error().message);
    auto r = exporter::renderAbPair(first.value(), second.value(), outA, outB, a.has("match-loudness"));
    if (!r) return fail(r.error().code == "audio.ab_same_file" ? 2 : 6, "[" + r.error().code + "] " + r.error().message);
    const auto line = [](const std::string& path, const char* side, const exporter::AbLoudnessSide& s) {
        std::cout << "wrote " << path << " side=" << side << " lufs_before=" << twoDecimals(s.lufsBefore) << " gain_db=" << twoDecimals(s.gainDb)
                  << " lufs_after=" << twoDecimals(s.lufsAfter) << "\n";
    };
    line(outA, "A", r.value().a);
    line(outB, "B", r.value().b);
    std::cout << "loudness_match=" << (r.value().matched ? "on" : "off") << " difference_lu=" << twoDecimals(r.value().differenceLu) << "\n";
    for (const auto& n : r.value().notes) std::cerr << "note: " << n << "\n";
    return 0;
}

// MG-1427: render FILE --out FILE.wav --loop-bars A-B [--lead-in N] [--lead-out N] [--passes N] [--transpose N].
int cmdRenderLoop(const Args& a) {
    if (!a.has("loop-bars")) return fail(2, "--lead-in, --lead-out, --passes and --transpose need --loop-bars A-B");
    if (a.has("ab") || a.has("out-b") || a.has("match-loudness")) return fail(2, "--loop-bars and --ab cannot be used together");
    const auto whole = [](const std::string& text) -> std::optional<int> {
        const auto v = cli::parseNumber(text);
        if (!v || *v != std::floor(*v)) return std::nullopt;
        return static_cast<int>(std::clamp(*v, -1e6, 1e6));  // beyond any limit the planner accepts
    };
    const std::string bars = a.get("loop-bars");
    const auto dash = bars.find('-');
    const auto from = whole(bars.substr(0, dash));
    const auto to = dash == std::string::npos ? std::nullopt : whole(bars.substr(dash + 1));
    if (!from || !to) return fail(2, "--loop-bars needs two bar numbers, for example 5-8");
    std::map<std::string, int> n = {{"lead-in", 1}, {"lead-out", 0}, {"passes", 2}, {"transpose", 0}};
    for (auto& [name, value] : n) {
        if (!a.has(name)) continue;
        const auto v = whole(a.get(name));
        if (!v) return fail(2, "--" + name + " needs a whole number, got '" + a.get(name) + "'");
        value = *v;
    }
    auto c = loadToWrite(a.positional[0]);
    if (!c) return fail(4, c.error().message);
    auto region = transport::planLoopRegion(c.value(), *from, *to, n["lead-in"], n["lead-out"]);
    if (!region) return fail(5, "[" + region.error().code + "] " + region.error().message);
    auto r = exporter::renderLoopAudition(c.value(), region.value(), n["passes"], n["transpose"]);
    if (!r) return fail(r.error().code.rfind("transport.", 0) == 0 ? 5 : 6, "[" + r.error().code + "] " + r.error().message);
    const audio::Buffer& sound = r.value().audio;
    if (auto st = midi::writeFileAtomic(a.get("out"), audio::encodeWav16(sound)); !st) return fail(6, st.error().message);
    for (const auto& p : r.value().passes) {
        char line[96];
        std::snprintf(line, sizeof line, "loop pass %d: %.3f-%.3f s", p.number, p.startSeconds, p.endSeconds);
        std::cout << line << "\n";
    }
    const auto d = audio::describe(sound);
    std::cout << "wrote " << a.get("out") << " seconds=" << sound.seconds() << " peak_dbfs=" << d.peakDbfs << " clipped=" << d.clippedSamples
              << " instruments=" << audio::kInstrumentSetId << " transpose=" << n["transpose"] << "\n";
    return 0;
}

int cmdRender(const Args& a) {
    if (a.positional.size() != 1 || !a.has("out")) return usage();
    for (const char* name : {"loop-bars", "lead-in", "lead-out", "passes", "transpose"})
        if (a.has(name)) return cmdRenderLoop(a);
    if (a.has("ab") || a.has("out-b") || a.has("match-loudness")) return cmdRenderAb(a);
    auto c = loadToWrite(a.positional[0]);
    if (!c) return fail(4, c.error().message);
    auto r = exporter::renderWav(c.value(), a.get("out"));
    if (!r) return fail(6, r.error().message);
    std::cout << "wrote " << r.value().path << " seconds=" << r.value().seconds << " peak_dbfs=" << r.value().peakDbfs << " clipped=" << r.value().clippedSamples
              << " instruments=" << r.value().instrumentSet << "\n";
    return 0;
}

// MG-1041 (FR-004): an existing bundle is replaced only with --replace (replace = true); otherwise bundle.exists.
int exportOne(const Composition& c, const gen::ComposeRequest* req, const std::string& dir, const std::string& name, const exporter::BundleOptions& bo) {
    std::error_code ec;
    const bool madeFolder = std::filesystem::create_directories(pathFromUtf8(dir), ec);
    auto b = exporter::exportBundle(c, req, dir, name, bo);
    if (!b) {
        if (madeFolder) std::filesystem::remove(pathFromUtf8(dir), ec);  // a refused export leaves no empty folder; remove() keeps a folder with content
        // Only a bundle or an empty folder can be replaced (MG-1041 amendment 002), so only then --replace is a way out.
        const auto there = exporter::existingBundle(dir, name);
        const bool replaceable = there == exporter::ExistingBundle::Bundle || there == exporter::ExistingBundle::EmptyFolder;
        if (b.error().code == "bundle.exists" && replaceable) return fail(6, "[bundle.exists] " + b.error().message + "; pass --replace to replace it");
        return fail(6, "[" + b.error().code + "] " + b.error().message);
    }
    std::cout << "bundle " << b.value().directory << " files=" << b.value().files.size() << "\n";
    // MG-1533 (CAP-0178 AC-6): the register check beside the success line; it never blocks the export.
    std::cout << "register_check: " << exporter::registerCheck(c).line.substr(std::string("register check: ").size()) << "\n";
    // MG-4195: each muted part, and whether it is in the MIDI files; the files do not change.
    for (const auto& l : exporter::mutedPartLines(c, bo.excludeMuted)) std::cout << "muted_part: " << l << "\n";
    // MG-1041 amendment 001: an earlier interrupted export (old bundle put back, older copy kept); nothing otherwise.
    for (const auto& n : b.value().notes) std::cout << "bundle_note: " << n << "\n";
    // MusicXML fidelity report (research mismatch item 10): what score.musicxml does not carry, also in quality_report.json.
    for (const auto& u : b.value().musicXmlUnsupported) std::cout << "musicxml_not_exported: " << u << "\n";
    // SMF v2 same-key overlap rewrites in full_composition.mid (research mismatch item 10): listed, never silent.
    for (const auto& r : b.value().midiRewritten) std::cout << "midi_rewritten: " << r << "\n";
    // MG-648 (R6-027): the export report sidecar lists every difference item by item; counts per kind, sorted.
    const auto& dr = b.value().dropReport;
    std::cout << "export_report: " << b.value().directory << "/export_report.json items=" << dr.items.size() << "\n";
    for (const auto& [kind, n] : dr.counts()) std::cout << "export_drop: " << kind << "=" << n << "\n";
    for (const auto& l : exporter::exportDropClassLines(dr)) std::cout << l << "\n";  // MG-1533: audible or cosmetic per kind
    std::cout << exporter::summarizeLosses(dr).line() << "\n";  // MG-1530: MIDI, score and key-name counts apart
    printFindings(std::cout, "score_notation", b.value().notation);  // MG-1529
    if (const auto& tn = b.value().textNotation)  // MG-1524
        std::cout << "text_notation: score.ly score.abc voices=" << tn->voices << " moved_to_grid=" << tn->movedToGrid << " drums_left_out=" << tn->drumsLeftOut
                  << " key_changed=" << (tn->keyChanged ? 1 : 0) << "\n";
    if (!b.value().roundTrip.empty()) std::cout << "round-trip: " << b.value().roundTrip << "\n";  // MG-2991
    if (!dr.length.isNull()) std::cout << exporter::lengthReportLine(dr.length) << "\n";  // MG-2276
    for (const auto& w : b.value().dawWarnings) std::cout << "daw_warning: " << w << "\n";  // MG-2318
    return 0;
}

// MG-2117: the score of a song, made in memory and read back: its notation mistakes and everything it lost. A score file has
// no song to compare with, so its notation mistakes and the markings that are not read are listed.
int cmdScoreCheck(const Args& a) {
    if (a.positional.size() != 1) return usage();
    const std::string& path = a.positional[0];
    const auto loadError = [](const Error& e) { return fail(e.code.rfind("io.", 0) == 0 ? 3 : 4, "[" + e.code + "] " + e.message); };
    Json out = Json::object();
    out["schema"] = "midigenesis.score_check";
    out["version"] = 1;
    if (exporter::isScorePath(path)) {
        auto bytes = midi::readFileBytes(path);
        if (!bytes) return loadError(bytes.error());
        auto score = exporter::readMusicXml(std::string(bytes.value().begin(), bytes.value().end()));
        if (!score) return loadError(score.error());
        if (a.has("json")) {
            out["notation"] = exporter::scoreFindingsJson(score.value().notation);
            out["not_read"] = exporter::scoreFindingsJson(score.value().notRead);
            std::cout << out.dump(1) << "\n";
            return 0;
        }
        std::cout << "score notation=" << score.value().notation.size() << " not_read=" << score.value().notRead.size() << "\n";
        printByKind(std::cout, "notation", score.value().notation);
        printByKind(std::cout, "not_read", score.value().notRead);
        return 0;
    }
    auto song = loadAny(path);
    if (!song) return loadError(song.error());
    auto score = exporter::toMusicXml(song.value());
    if (!score) return fail(6, "[" + score.error().code + "] " + score.error().message);
    const auto notation = exporter::scoreNotation(score.value().xml);
    auto lost = exporter::musicXmlLosses(song.value(), score.value().xml);
    if (!lost) return fail(6, "[" + lost.error().code + "] " + lost.error().message);
    if (a.has("json")) {
        out["notation"] = exporter::scoreFindingsJson(notation);
        out["score"] = lost.value().toJson();
        std::cout << out.dump(1) << "\n";
        return 0;
    }
    std::cout << "score notes=" << lost.value().notes << " kept=" << lost.value().kept << " f1=" << std::fixed << std::setprecision(4) << lost.value().f1() << "\n";
    printByKind(std::cout, "notation", notation);
    printByKind(std::cout, "loss", lost.value().losses);
    return 0;
}

// MG-3591: `export FILE --out OUT.mid [--ports N] [--no-source-routes]` writes the song as MIDI through the channel plan
// (export/export_planned.h): every lane gets a port and channel, compatible lanes share, and a song that needs more ports
// than allowed is refused with export.channels.needs_ports before anything is written. One file per used port, named
// OUT-port<N>.mid when more than one is used. The report goes to stdout.
int cmdExportPlanned(const Args& a) {
    if (a.has("dir") || a.has("name")) return fail(2, "--out writes MIDI files only; it goes without --dir and --name");
    for (const char* k : {"no-audio", "replace", "format-0", "chord-symbols", "exclude-muted", "song-marks", "text-notation", "roundtrip-report", "length-report", "ai-disclosure", "plan-marks"})
        if (a.has(k)) return fail(2, std::string("--") + k + " belongs to the bundle export (--dir), not to --out");
    if (a.get("out").empty()) return usage();
    exporter::PlannedExportOptions po;
    if (a.has("ports")) {
        const std::string v = a.get("ports");
        if (v.empty() || v.size() > 2 || v.find_first_not_of("0123456789") != std::string::npos || std::stoi(v) < 1 || std::stoi(v) > 32)
            return fail(2, "--ports must be an integer in 1..32");
        po.ports = std::stoi(v);
    }
    if (a.has("no-source-routes")) po.keepSourceRoutes = false;
    auto c = loadToWrite(a.positional[0]);
    if (!c) return fail(c.error().code.rfind("io.", 0) == 0 ? 3 : 4, c.error().message);
    // MG-2205: --routing R.json maps each role to an instrument, channel and program. A missing file is written from the
    // song (after every check passed); an existing one is only read. Without the option nothing below changes the song.
    Composition song = c.value();
    std::vector<std::string> routingLines;
    std::optional<std::pair<std::string, std::string>> routingToWrite;  // path, text
    if (a.has("routing")) {
        const std::string rp = a.get("routing");
        if (rp.empty()) return fail(2, "--routing needs a file name");
        if (const auto why = fileClash(rp, {a.positional[0], a.get("out")}, "--routing is the input or output file: " + rp); !why.empty()) return fail(2, why);
        exporter::RoutingDictionary dict;
        std::error_code ec;
        if (std::filesystem::exists(pathFromUtf8(rp), ec)) {
            auto text = readText(rp, exporter::kRoutingMaxBytes + 1);
            if (!text) return fail(5, "[export.routing.invalid] routing file refused: " + text.error().message);
            auto d = exporter::routingFromText(text.value());
            if (!d) return fail(5, "[" + d.error().code + "] " + d.error().message);
            dict = d.value();
            routingLines.push_back("routing: read " + rp + " routes=" + std::to_string(dict.routes.size()));
        } else {
            dict = exporter::routingFromSong(song);
            routingToWrite = std::make_pair(rp, exporter::routingToJson(dict).dump(1) + "\n");
            routingLines.push_back("routing: wrote " + rp + " routes=" + std::to_string(dict.routes.size()));
        }
        auto routed = exporter::applyRouting(song, dict);
        if (!routed) return fail(5, "[" + routed.error().code + "] " + routed.error().message);
        for (const auto& ch : routed.value().changes)
            routingLines.push_back("routing_change: track " + std::to_string(ch.track + 1) + " role " + roleName(ch.role) + " channel " +
                                   std::to_string(ch.fromChannel) + "->" + std::to_string(ch.toChannel) + " program " +
                                   std::to_string(ch.fromProgram) + "->" + std::to_string(ch.toProgram));
        song = std::move(routed.value().song);
    }
    const auto planned = exporter::exportMidiPlanned(song, a.get("out"), po);
    if (!planned) return fail(5, "[" + planned.error().code + "] " + planned.error().message);
    // MG-4754: with more than one port the written names are not the one typed, so each is compared, before any other refusal.
    const auto& files = planned.value().files;
    std::vector<NamedFile> outputs;
    for (const auto& f : files) outputs.push_back({files.size() > 1 ? "the file for port " + std::to_string(f.port + 1) : "--out", f.name});
    if (const auto clash = outputClash(outputs, {{"the input file", a.positional[0]}, {"the --routing file", a.get("routing")}}); !clash.empty())
        return fail(2, clash);
    for (const auto& o : outputs)
        if (const auto why = midiOverSong(o); !why.empty()) return fail(2, why);  // MG-5327
    if (a.has("routing")) {
        const auto moves = exporter::routingMoves(song, planned.value().plan);
        if (!moves.empty()) {
            std::string all;
            for (const auto& m : moves) all += (all.empty() ? "" : "; ") + m;
            return fail(5, "[export.routing.moved] the routing file puts lanes on one channel that cannot share it: " + all);
        }
    }
    std::vector<std::string> names;
    std::vector<FileToWrite> toWrite;
    if (routingToWrite) toWrite.push_back({routingToWrite->first, routingToWrite->second});
    for (const auto& f : files) {
        names.push_back(f.name);
        toWrite.push_back({f.name, std::string(f.bytes.begin(), f.bytes.end())});
    }
    // An older file with an output's name is replaced, as one --out file always was; a name the person did not type is told.
    const auto replaced = files.size() > 1 ? existingFiles(names) : std::vector<std::string>();
    const auto st = writeFilesTogether(toWrite);
    if (filesInPlace(st))  // also when the disk did not confirm the last step
        for (const auto& n : replaced) std::cerr << "replaced: " << pathToUtf8(pathFromUtf8(n).filename()) << " (it existed before this export)\n";
    if (!st) return fail(3, st.error().message);
    for (const auto& f : files) exporter::printMidiExportReport(std::cerr, pathToUtf8(pathFromUtf8(f.name).filename()), f.midiReport);
    for (const auto& line : routingLines) std::cout << line << "\n";
    for (const auto& line : exporter::plannedExportReportLines(planned.value())) std::cout << line << "\n";
    // MG-4195: each muted part is in the MIDI file; named without the hint to --exclude-muted, which --out refuses.
    for (const auto& l : exporter::mutedPartLines(song, false, false)) std::cout << "muted_part: " << l << "\n";
    for (const auto& f : planned.value().files) std::cout << "wrote " << f.name << " sha256=" << f.sha256 << "\n";
    return 0;
}

int cmdExport(const Args& a) {
    if (a.positional.size() == 1 && a.has("out")) return cmdExportPlanned(a);
    if (a.has("ports") || a.has("no-source-routes") || a.has("routing"))
        return fail(2, "--ports, --no-source-routes and --routing go with --out (MIDI export), not with --dir");
    if (a.positional.size() != 1 || !a.has("dir")) return usage();
    auto c = loadToWrite(a.positional[0]);
    if (!c) return fail(4, c.error().message);
    exporter::BundleOptions bo;
    bo.renderAudio = !a.has("no-audio");
    bo.replace = a.has("replace");
    bo.format0Midi = a.has("format-0");  // MG-1523
    bo.chordSymbols = a.has("chord-symbols");  // MG-2246
    bo.excludeMuted = a.has("exclude-muted");  // MG-1529
    bo.songMarks = a.has("song-marks");        // MG-1532
    bo.planMarks = a.has("plan-marks");        // MG-2723
    bo.textNotation = a.has("text-notation");  // MG-1524: score.abc and score.ly
    bo.roundTripReport = a.has("roundtrip-report");  // MG-2991: roundtrip_report.json
    bo.lengthReport = a.has("length-report");        // MG-2276: "length" in export_report.json
    bo.disclosureSidecar = a.has("ai-disclosure");   // MG-2318: ai_disclosure.json
    if (bo.excludeMuted)  // refused before the destination folder is made
        if (const auto rest = exporter::withoutMutedTracks(c.value()); !rest) return fail(6, "[" + rest.error().code + "] " + rest.error().message);
    if (bo.replace) {  // MG-4755: the old bundle's folder is removed whole, so the song must not lie in it
        const std::string folder = pathToUtf8(pathFromUtf8(a.get("dir")) / pathFromUtf8(exporter::safeFileName(a.get("name", c.value().title))));
        if (insideFolder(a.positional[0], folder))
            return fail(2, "the input file " + a.positional[0] + " lies in the folder that --replace would remove: " + folder + "; nothing was written");
    }
    // Projects written by `generate` carry their compose request so the bundle is reproducible.
    auto it = c.value().metadata.find("request");
    if (it != c.value().metadata.end()) {
        auto j = Json::parse(it->second);
        if (j) {
            auto req = exporter::requestFromJson(j.value());
            return exportOne(c.value(), &req, a.get("dir"), a.get("name", c.value().title), bo);
        }
    }
    return exportOne(c.value(), nullptr, a.get("dir"), a.get("name", c.value().title), bo);
}

// MG-296: MG-131 audiovisual package plus the versioned visual feed (visual_feed.json) for an external visualiser.
// MG-4292: a muted part of the song is in the written MIDI file and plays there; each one is named before the command's
// summary line (these commands have no --exclude-muted).
void printMutedParts(const Composition& song) {
    for (const auto& line : exporter::mutedPartLines(song, false, false)) std::cout << "muted_part: " << line << "\n";
}

int cmdAv(const Args& a) {
    if (a.positional.size() != 1 || !a.has("dir")) return usage();
    int fps = 30;
    if (a.has("fps")) {
        const std::string v = a.get("fps");
        if (v.empty() || v.size() > 3 || v.find_first_not_of("0123456789") != std::string::npos) return fail(2, "--fps must be an integer in 1..240");
        fps = std::stoi(v);
        if (fps < exporter::kFeedMinFps || fps > exporter::kFeedMaxFps) return fail(2, "--fps must be an integer in 1..240");
    }
    auto c = loadToWrite(a.positional[0]);
    if (!c) return fail(4, c.error().message);
    std::error_code ec;
    std::filesystem::create_directories(pathFromUtf8(a.get("dir")), ec);
    auto av = exporter::exportAudiovisual(c.value(), a.get("dir"), a.get("name", exporter::safeFileName(c.value().title)));
    if (!av) return fail(6, "[" + av.error().code + "] " + av.error().message);
    auto feed = exporter::exportVisualFeed(av.value().directory, fps);
    if (!feed) return fail(6, "[" + feed.error().code + "] " + feed.error().message);
    auto text = readText(feed.value());
    auto doc = text ? Json::parse(text.value()) : Result<Json>(text.error());
    if (!doc) return fail(6, doc.error().message);
    auto sum = exporter::validateVisualFeed(doc.value());
    if (!sum) return fail(6, sum.error().message);
    printMutedParts(c.value());
    std::cout << "av " << av.value().directory << " feed_frames=" << sum.value().frames << " section_cues=" << sum.value().sectionCues
              << " beat_cues=" << sum.value().beatCues << " fps=" << sum.value().fps << "\n";
    return 0;
}

int cmdBatch(const Args& a) {
    if (a.positional.size() != 1 || !a.has("dir")) return usage();
    auto text = readText(a.positional[0], 4 * 1024 * 1024);
    if (!text) return fail(3, text.error().message);
    auto j = Json::parse(text.value());
    if (!j || j.value()["schema"].asString() != "midigenesis.batch") return fail(4, "not a midigenesis.batch config");
    int failures = 0, done = 0;
    exporter::BundleOptions withoutAudio;
    withoutAudio.renderAudio = false;
    for (const auto& it : j.value()["items"].asArray()) {
        gen::ComposeRequest r;
        r.preset = it["preset"].asString("progressive_trance");
        r.seed = static_cast<std::uint64_t>(it["seed"].asInt(1));
        r.form = it["form"].asString();
        r.title = it["name"].asString("untitled");
        r.guardPadBass = it["guardPadBass"].asBool(true);  // MG-1544: on for a new song; false in the item turns it off
        gen::ComposeReport report;
        auto c = gen::composeSong(r, &report);
        if (!c) { ++failures; std::cerr << "item '" << r.title << "' failed: " << c.error().message << "\n"; continue; }
        if (exportOne(c.value(), &r, a.get("dir"), exporter::safeFileName(r.title), withoutAudio) != 0) { ++failures; continue; }
        // MG-2973: `"av": true` (only the JSON value true) also writes the MG-131 audiovisual package next to the bundle.
        if (it["av"].isBool() && it["av"].asBool()) {
            auto av = exporter::exportAudiovisual(c.value(), a.get("dir"), exporter::safeFileName(r.title) + "_av");
            if (!av) {
                std::cerr << "item '" << r.title << "' av package failed: [" << av.error().code << "] " << av.error().message << "\n";
                ++failures;
                continue;
            }
        }
        ++done;
        std::cout << gen::engineSwapLines(gen::engineSwaps(report), "item '" + r.title + "': ");  // MG-4278
    }
    std::cout << "batch done=" << done << " failed=" << failures << "\n";
    return failures ? 6 : 0;
}

int campaignExit(const Error& e) {
    const std::string& c = e.code;
    if (c.rfind("io.", 0) == 0 || c == "campaign.no_campaign") return 3;
    if (c == "campaign.checkpoint_corrupt" || c == "campaign.config_invalid" || c == "campaign.bad_schema" || c == "campaign.bad_version" || c.rfind("json.", 0) == 0) return 4;
    if (c == "campaign.job_failed") return 6;
    return 5;  // validation: config mismatch, bad job ids/presets/weights/evolution settings
}

int cmdCampaign(const Args& a) {
    evo::CampaignOptions opt;
    opt.cancel = &platform::stopOnCtrlC();  // MG-4674
    if (a.has("max-jobs")) {  // MG-4870: a number is read whole
        const auto n = readWhole("--max-jobs", a.get("max-jobs"), 0, static_cast<std::uint64_t>(std::numeric_limits<int>::max()));
        const auto any = readNumber("--max-jobs", a.get("max-jobs"));
        const bool all = any.ok() && any.value() == -1;  // every job that remains (campaign.h)
        if (!n && !all) return fail(2, n.error().message + "; -1 runs all that remain");
        opt.maxJobs = all ? -1 : static_cast<int>(n.value());
    }
    const auto joined = [](const std::vector<std::string>& codes) {
        std::string t;
        for (const auto& c : codes) t += (t.empty() ? "" : ",") + c;
        return t;
    };
    opt.onJobDone = [joined](const evo::JobResult& r, int done, int total) {
        if (r.status == "rejected") {  // MG-4180: the campaign goes on after a rejected job
            std::cout << "job " << r.id << " rejected " << done << "/" << total << " flagged=" << r.flagged << " codes=" << joined(r.codes) << "\n"
                      << std::flush;
            return;
        }
        std::cout << "job " << r.id << " done " << done << "/" << total << " score=" << r.bestScore << " generations=" << r.generationsRun
                  << " wall_s=" << r.wallSeconds << " best_sha256=" << r.bestMidiSha256 << " guard=" << r.guard << " flagged=" << r.flagged << "\n"
                  << std::flush;
    };
    // MG-671: --guard on|off (default on). The state is part of the stored campaign, so it cannot change on resume.
    std::optional<bool> guard;
    if (a.has("guard")) {
        const std::string g = a.get("guard");
        if (g != "on" && g != "off") return fail(2, "--guard expects on or off, got '" + g + "'");
        if (a.has("resume")) return fail(2, "--guard cannot be used with --resume: the guard state is stored in the campaign");
        guard = g == "on";
    }
    Result<evo::CampaignReport> rep = Error{};
    std::string guardState = "on";
    if (a.has("resume")) {
        if (!a.positional.empty()) return usage();
        if (auto t = readText(a.get("resume") + "/campaign.json", 16 * 1024 * 1024))
            if (auto j = Json::parse(t.value()); j && j.value().contains("guard") && !j.value()["guard"].asBool(true)) guardState = "off";
        rep = evo::resumeCampaign(a.get("resume"), opt);
    } else {
        if (a.positional.size() != 1 || !a.has("dir")) return usage();
        auto text = readText(a.positional[0], 16 * 1024 * 1024);
        if (!text) return fail(3, text.error().message);
        auto j = Json::parse(text.value());
        if (!j) return fail(4, j.error().message);
        auto cfg = evo::campaignFromJson(j.value());
        if (!cfg) return fail(campaignExit(cfg.error()), "[" + cfg.error().code + "] " + cfg.error().message);
        auto c = cfg.value();
        if (guard) c.guard = *guard;
        guardState = c.guard ? "on" : "off";
        rep = evo::runCampaign(c, a.get("dir"), opt);
    }
    if (!rep) return fail(campaignExit(rep.error()), "[" + rep.error().code + "] " + rep.error().message);
    const auto& r = rep.value();
    for (const auto& n : r.notes) std::cerr << "campaign note: " << n << "\n";  // MG-4138: a job seed has no effect
    std::cout << "campaign status=" << r.status << " stop=" << r.stopReason << " completed=" << r.jobsCompleted << "/" << r.jobsTotal
              << " ran=" << r.jobsRunThisSession << (r.resumed ? " resumed" : "") << " wall_s=" << r.session.wallSeconds
              << " cpu_user_s=" << r.session.cpuUserSeconds << " cpu_kernel_s=" << r.session.cpuKernelSeconds << " cpu_source=" << r.session.cpuTimeSource
              << " total_wall_s=" << r.totalWallSeconds << " sessions=" << r.sessions.size()
              << (r.jobsRejected > 0 ? " rejected=" + std::to_string(r.jobsRejected) : std::string()) << " guard=" << guardState << "\n";
    for (const auto& x : r.rejected) std::cerr << "campaign: job '" << x.id << "' rejected: " << joined(x.codes) << "\n";
    if (r.stopReason == "cancelled") {  // MG-4674
        std::cerr << "stopped after " << r.jobsCompleted + r.jobsRejected << " of " << r.jobsTotal << " jobs; continue with --resume "
                  << (a.has("resume") ? a.get("resume") : a.get("dir")) << "\n";
        return 130;  // as a shell says for Ctrl+C
    }
    return r.jobsRejected > 0 ? 6 : 0;  // MG-4180: 6, the code of a failed job (campaignExit), when a job was rejected
}

int cmdReproduce(const Args& a) {
    if (a.positional.size() != 1) return usage();
    auto text = readText(a.positional[0]);
    if (!text) return fail(3, text.error().message);
    auto m = Json::parse(text.value());
    if (!m) return fail(4, m.error().message);
    if (auto s = exporter::checkBundleFiles(pathToUtf8(pathFromUtf8(a.positional[0]).parent_path())); !s.ok())  // MG-2609
        return fail(4, "[" + s.error().code + "] " + s.error().message);
    auto r = exporter::reproduce(m.value(), m.value()["midiSha256"].asString());
    std::cout << (r.identical ? "identical" : "not reproduced") << ": " << r.reason << "\n" << gen::engineSwapLines(r.engineSwaps);
    return r.identical ? 0 : 5;
}

// MG-300: list the genre profiles accepted by `generate --preset` (id, family, metre, default tempo, name);
// the last line is the total, which the documentation checker compares with the documented count. MG-1442: --search and
// --meter list only the profiles that fit.
int cmdPresets(const Args& a) {
    if (!a.positional.empty()) return usage();
    if (a.has("search") && gen::normalizePromptWords(a.get("search")).empty()) return fail(2, "--search needs a text with a letter or a digit");
    std::optional<std::pair<int, int>> meter;
    if (a.has("meter")) {
        meter = parseMeter(a.get("meter"));
        if (!meter) return fail(2, "--meter needs N/D, for example 3/4, got '" + a.get("meter") + "'");
    }
    const auto ids = gen::findPresetIds(a.get("search"), meter);
    for (const auto& p : gen::genreProfiles()) {
        if (std::find(ids.begin(), ids.end(), p.preset.id) == ids.end()) continue;
        std::cout << p.preset.id << "\t" << p.family << "\t" << p.meterNumerator << "/" << p.meterDenominator << "\t"
                  << p.preset.tempoDefault << "\t" << p.preset.name << (p.historical ? "\thistorical" : "") << "\n";
    }
    std::cout << ids.size() << " presets\n";
    return 0;
}

// MG-3841: the generated block of the alias reference page (scope statement, alias table, profile basis table).
std::vector<std::string> aliasPageLines() {
    std::vector<std::string> l{"<!-- mg:aliases-page begin (generated by midigenesis aliases --page) -->", "",
                               "**Scope of the prompt words.** " + std::string(gen::promptWordScope()), "",
                               "| Phrase | Preset | Origin |", "|---|---|---|"};
    const auto& table = gen::presetAliases();
    for (const auto& al : table) l.push_back("| " + al.phrase + " | `" + al.preset + "` | " + al.origin + " |");
    l.insert(l.end(), {"", "Total: " + std::to_string(table.size()) + " aliases.", "", "| Preset | Basis |", "|---|---|"});
    int authored = 0, derived = 0, neutral = 0;
    for (const auto& p : analysis::presetWeightProfiles()) {
        l.push_back("| `" + p.name + "` | `" + p.basis + "` |");
        if (p.basis == "authored") ++authored;
        else if (p.basis == "neutral") ++neutral;
        else ++derived;
    }
    l.insert(l.end(), {"", "Profiles: " + std::to_string(authored) + " authored, " + std::to_string(derived) + " derived, " +
                               std::to_string(neutral) + " neutral.", "", "<!-- mg:aliases-page end -->"});
    return l;
}

// MG-3841: compare the block between the markers of a page with the generated block (CR stripped from each line).
int checkAliasPage(const std::string& file) {
    auto text = readText(file, 16 * 1024 * 1024);
    if (!text) return fail(3, text.error().message);
    std::vector<std::string> lines;
    std::istringstream in(text.value());
    for (std::string line; std::getline(in, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        lines.push_back(line);
    }
    const auto want = aliasPageLines();
    const auto begin = std::find(lines.begin(), lines.end(), want.front());
    const auto end = begin == lines.end() ? lines.end() : std::find(begin, lines.end(), want.back());
    if (begin == lines.end() || end == lines.end())
        return fail(6, "[aliases.page_markers] " + file + " has no " + (begin == lines.end() ? "begin" : "end") +
                           " marker line; paste the output of `midigenesis aliases --page`");
    const std::vector<std::string> have(begin, end + 1);
    for (std::size_t k = 0; k < std::max(have.size(), want.size()); ++k) {
        const std::string h = k < have.size() ? "\"" + have[k] + "\"" : "(no line)";
        const std::string w = k < want.size() ? "\"" + want[k] + "\"" : "(no line)";
        if (h != w)
            return fail(6, "[aliases.page_stale] " + file + " line " + std::to_string(k + 1) + " of the alias block: page " + h +
                               ", generated " + w + "; rerun `midigenesis aliases --page`");
    }
    std::cout << "alias page current: " << file << "\n";
    return 0;
}

// MG-634: the prompt alias table (phrase, preset, origin; last line is the total) or one prompt's resolution as JSON.
// MG-3841: --scope, --profiles, --page and --check-page FILE; every option is exclusive.
int cmdAliases(const Args& a) {
    if (!a.positional.empty()) return usage();
    const std::size_t given = a.opts.size();
    if (given > 1) return usage();
    if (a.has("scope")) {
        std::cout << gen::promptWordScope() << "\n";
        return 0;
    }
    if (a.has("profiles")) {
        const auto& profiles = analysis::presetWeightProfiles();
        for (const auto& p : profiles) {
            std::vector<std::pair<std::string, double>> w(p.weights.begin(), p.weights.end());
            std::stable_sort(w.begin(), w.end(), [](const auto& x, const auto& y) { return x.second > y.second; });
            std::cout << p.name << "\t" << p.basis << "\t";
            for (std::size_t i = 0; i < w.size(); ++i) {
                char buf[32];
                std::snprintf(buf, sizeof buf, "%.3f", w[i].second);
                std::cout << (i ? "," : "") << w[i].first << "=" << buf;
            }
            std::cout << "\n";
        }
        std::cout << profiles.size() << " profiles\n";
        return 0;
    }
    if (a.has("page")) {
        for (const auto& line : aliasPageLines()) std::cout << line << "\n";
        return 0;
    }
    if (a.has("check-page")) return checkAliasPage(a.get("check-page"));
    if (a.has("resolve")) {
        if (a.opts.size() != 1) return usage();
        const auto r = gen::resolvePromptPreset(a.get("resolve"));
        JsonArray also;
        for (const auto& p : r.alsoMatched) also.push_back(Json(p));
        Json out = Json(JsonObject{{"words", Json(gen::normalizePromptWords(a.get("resolve")))}, {"preset", Json(r.preset)}, {"matched", Json(r.matchedPhrase)},
                                   {"fallback", Json(r.fallback)}, {"alsoMatched", Json(also)}, {"announcement", Json(r.announcement)}});
        if (!r.unmatchedGenre.empty()) {  // MG-3743: a genre word without a preset and the presets suggested for it
            JsonArray sug;
            for (const auto& p : r.suggestions) sug.push_back(Json(p));
            out["unmatchedGenre"] = Json(r.unmatchedGenre);
            out["suggestions"] = Json(std::move(sug));
        }
        std::cout << out.dump(1) << "\n";
        return 0;
    }
    if (!a.opts.empty()) return usage();
    const auto& table = gen::presetAliases();
    for (const auto& al : table) std::cout << al.phrase << "\t" << al.preset << "\t" << al.origin << "\n";
    std::cout << table.size() << " aliases\n";
    return 0;
}

int cmdCatalog(const Args& a) {
    const auto& reg = gen::GeneratorRegistry::builtin();
    if (a.has("metadata")) {  // MG-3617: the versioned capability snapshot (same bytes as tests/catalog/metadata.json)
        if (!a.positional.empty()) return usage();
        std::cout << gen::catalogMetadata(reg).dump(1) << "\n";
        return 0;
    }
    if (a.positional.empty()) {
        for (const auto& s : reg.list(true)) std::cout << s.id << "\t" << s.category << "\tv" << s.version << "\t" << s.name << "\n";
        std::cout << reg.size() << " strategies\n";
        return 0;
    }
    if (a.positional.size() != 1) return usage();
    // MG-252: describe one strategy and run it on the catalog fixture (D minor, 128 BPM, 8 bars, seed 2026).
    auto info = reg.info(a.positional[0]);
    if (!info) return fail(5, "unknown strategy '" + a.positional[0] + "'");
    const auto& s = info.value();
    std::string roles;
    for (auto r : s.roles) roles += (roles.empty() ? "" : ",") + roleName(r);
    std::cout << "id=" << s.id << "\nname=" << s.name << "\nversion=" << s.version << "\ncategory=" << s.category << "\nroles=" << roles
              << "\nenabled=" << (reg.enabled(s.id) ? "true" : "false") << "\ndescription=" << s.description << "\nprovenance=" << s.provenance << "\nseed_policy=" << gen::seedPolicyName(s.seedPolicy) << "\n";
    if (s.seedPolicy != gen::SeedPolicy::Open) std::cout << "seed_policy_reason=" << s.seedPolicyReason << "\n";
    // MG-1262: measured on the catalog fixture input with seeds 1 and 2 (same notes = the seed has no effect).
    const auto sens = gen::measureSeedSensitivity(reg, s.id, gen::catalogFixtureInput(s));
    std::cout << "seed_sensitive=" << (sens ? (*sens ? "true" : "false") : "unknown") << "\n";
    // MG-1543: a sentence saying the seed does not matter (empty for an engine whose seed changes its notes: no line).
    if (const std::string note = gen::seedIndependenceNote(reg, s); !note.empty()) std::cout << "seed_note=" << note << "\n";
    for (const auto& p : s.params) std::cout << "param=" << p.name << " min=" << p.min << " max=" << p.max << " default=" << p.def << "\n";
    // MG-636: measured limits on the catalog fixture (tests/resources/generated/reference/catalog/engine-limits.md describes the probe).
    const auto lim = gen::measureEngineLimits(reg, s);
    std::cout << "min_section_bars=" << (lim.minBars > 0 ? std::to_string(lim.minBars) : "none")
              << "\nmin_register_span=" << (lim.minSpan > 0 ? std::to_string(lim.minSpan) : "none") << "\n";
    // MG-3789: the same limits in both situations, each with what it was measured on.
    for (const auto situation : {gen::LimitSituation::Catalogue, gen::LimitSituation::Song}) {
        const auto l = situation == gen::LimitSituation::Catalogue ? lim : gen::measureEngineLimits(reg, s, situation);
        std::cout << "limits." << gen::limitSituationName(situation) << "=min_section_bars:" << (l.minBars > 0 ? std::to_string(l.minBars) : "none")
                  << " min_register_span:" << (l.minSpan > 0 ? std::to_string(l.minSpan) : "none") << " measured_on:\"" << gen::limitProvenance(s, situation)
                  << "\"\n";
    }
    auto out = reg.run(s.id, gen::catalogFixtureInput(s), RandomStream(gen::kCatalogFixtureSeed));
    if (!out) return fail(6, out.error().message);
    std::cout << "fixture_sha256=" << gen::catalogFingerprint(out.value()) << "\nnotes=" << out.value().size() << "\n";
    // MG-1545 (opt-in): what a control really does (--control PARAM [--values A,B,...] [--declares pitch,onset,...]) and
    // whether the engine follows a change of harmony (--chord-response [--chord-shift N]), on the catalog fixture.
    if (a.has("control")) {
        std::vector<double> values;
        if (a.has("values")) {
            std::stringstream ss(a.get("values"));
            std::string item;
            while (std::getline(ss, item, ',')) {
                auto v = cli::parseNumber(item);
                if (!v) return fail(2, "--values needs numbers separated by commas, got '" + item + "'");
                values.push_back(*v);
            }
        }
        // No --declares: the contract's declared control effects (empty when it declares none).
        std::set<std::string> declared = a.has("declares") ? std::set<std::string>{} : gen::declaredControlEffects(s.id, a.get("control"));
        if (a.has("declares")) {
            std::stringstream ss(a.get("declares"));
            std::string item;
            while (std::getline(ss, item, ',')) {
                const auto& known = gen::controlEffectNames();
                if (std::find(known.begin(), known.end(), item) == known.end())
                    return fail(2, "--declares takes pitch, onset, duration, velocity or count, got '" + item + "'");
                declared.insert(item);
            }
        }
        auto rep = gen::controlResponse(reg, s.id, gen::catalogFixtureInput(s), a.get("control"), values, declared, gen::kCatalogFixtureSeed);
        if (!rep) return fail(5, "[" + rep.error().code + "] " + rep.error().message);
        for (const auto& line : gen::controlResponseLines(rep.value())) std::cout << "control: " << line << "\n";
    }
    if (a.has("chord-response") || a.has("chord-shift")) {
        int shift = 2;
        if (a.has("chord-shift")) {
            auto v = cli::parseNumber(a.get("chord-shift"));
            if (!v || *v != std::floor(*v) || *v < 1 || *v > 11) return fail(2, "--chord-shift needs a whole number 1..11");
            shift = static_cast<int>(*v);
        }
        auto cr = gen::chordResponsiveness(reg, s.id, gen::catalogFixtureInput(s), shift, gen::kCatalogFixtureSeed);
        if (!cr) return fail(5, "[" + cr.error().code + "] " + cr.error().message);
        std::cout << "chord_response: shift=" << shift << " share_a=" << cr.value().shareA << " share_b=" << cr.value().shareB
                  << " share_a_under_b=" << cr.value().shareAUnderB << " pitches_changed=" << (cr.value().pitchesChanged ? "true" : "false") << "\n";
    }
    return 0;
}

// MG-256: pins file (`--pins FILE`, schema midigenesis.pins). Exit 3 I/O, 4 JSON, 5 validation.
int loadPins(const Args& a, std::map<std::string, std::uint64_t>& pins) {
    if (!a.has("pins")) return 0;
    auto text = readText(a.get("pins"), 256 * 1024);
    if (!text) return fail(3, text.error().message);
    auto p = gen::parsePinsText(text.value());
    if (!p) return fail(p.error().code == "pins.bad_json" ? 4 : 5, "[" + p.error().code + "] " + p.error().message);
    pins = p.value();
    return 0;
}

// MG-256: search and filter the catalog (same query rule as the studio Generators panel).
int cmdStrategies(const Args& a) {
    if (!a.positional.empty()) return usage();
    gen::StrategyQuery q;
    q.text = a.get("search");
    q.category = a.get("category");
    q.includeDisabled = a.has("include-disabled");
    if (a.has("role")) {
        auto r = roleFromName(a.get("role"));
        if (!r) return fail(5, "unknown role '" + a.get("role") + "'");
        q.role = r.value();
    }
    if (a.has("seed-policy")) {
        auto p = gen::parseSeedPolicy(a.get("seed-policy"));
        if (!p) return fail(5, "[" + p.error().code + "] " + p.error().message);
        q.seedPolicy = p.value();
    }
    std::map<std::string, std::uint64_t> pins;
    if (int rc = loadPins(a, pins)) return rc;
    auto found = gen::findStrategies(gen::GeneratorRegistry::builtin(), q);
    if (a.has("shape-notes")) std::erase_if(found, [](const auto& s) { return !s.id.starts_with("ex_"); });
    for (const auto& s : found) {
        std::string roles;
        for (auto r : s.roles) roles += (roles.empty() ? "" : ",") + roleName(r);
        std::cout << s.id << "\t" << roles << "\t" << s.category << "\t" << gen::seedPolicyName(s.seedPolicy) << "\t" << s.name;
        if (auto it = pins.find(s.id); it != pins.end()) std::cout << "\tpinned=" << it->second;
        std::cout << "\n";
    }
    std::cout << found.size() << " strategies\n";
    return 0;
}

// MG-256: preview one strategy on the catalog fixture context (D minor, 128 BPM, 4/4, i-VI-III-VII) and export it.
// MG-295: production MIDI folder (song + per-track stems sharing the conductor, stems.json, DAW import checklist).
// MG-1536: shapes the notes of one track with an ex_* expression strategy (velocity, timing, duration and articulation;
// pitches, order and count never change) and, opt-in, writes its tempo map (--tempo-map), sustain pedal (--pedal, CC64)
// and expression controller (--expression, CC11). Writes a project (.mgproj) or a MIDI file; the input is not changed.
int cmdShape(const Args& a) {
    if (a.positional.size() != 1 || !a.has("track") || !a.has("strategy") || !a.has("out")) return usage();
    std::uint64_t seed = 0;
    if (a.has("seed")) {
        auto s = cli::wholeOption("seed", a.get("seed"), true, nullptr);
        if (auto* f = std::get_if<cli::ParseFailure>(&s)) return fail(f->exitCode, f->message);
        if (std::get<long long>(s) < 0) return fail(2, "--seed needs a whole number >= 0");
        seed = static_cast<std::uint64_t>(std::get<long long>(s));
    }
    auto loaded = loadToWrite(a.positional[0]);
    if (!loaded) return fail(4, loaded.error().message);
    Composition comp = std::move(loaded).value();
    const Composition before = comp;
    auto track = std::find_if(comp.tracks.begin(), comp.tracks.end(), [&](const Track& t) { return t.name == a.get("track"); });
    if (track == comp.tracks.end()) return fail(5, "no track named '" + a.get("track") + "'");
    if (track->locked) return fail(5, "[shape.locked] track '" + track->name + "' is locked");
    gen::ex::ExpressionControlOptions o;
    o.tempo = a.has("tempo-map");
    o.pedal = a.has("pedal");
    o.expression = a.has("expression");
    const bool controlsAsked = o.tempo || o.pedal || o.expression;
    const auto lockedSections = lockedSectionRegions(comp);
    // A tempo change, a pedal or a CC11 value set before the locked bars still sounds in them, so any control is refused
    // while a section is locked.
    if (controlsAsked && !lockedSections.empty())
        return fail(5, "[shape.locked_section] --tempo-map, --pedal and --expression reach into the locked section of the song; shape without them");
    // Lead 2026-12-12: a second run would scale an already scaled tempo map and pile pedal and CC11 on the first run's.
    // Each run is recorded (metadata "shape.<track>"); a run with controls after any earlier run, or any run after one
    // with controls, is refused: shape the unshaped song instead.
    const std::string markerKey = "shape." + track->name;
    if (auto it = comp.metadata.find(markerKey); it != comp.metadata.end() && (controlsAsked || it->second.find(';') != std::string::npos))
        return fail(5, "[shape.already_shaped] track '" + track->name + "' was already shaped (" + it->second +
                           ") and controls change the whole song; shape the unshaped song instead");
    gen::StrategyInput in;
    in.ctx = gen::contextFromComposition(comp);
    in.role = track->role;
    in.startBar = 0;
    in.bars = std::max(1, comp.totalBars());
    in.low = 0;
    in.high = 127;
    RandomStream rng(seed);
    const std::string id = a.get("strategy");
    auto shaped = gen::ex::shapeExpression(id, track->notes, in, rng);
    if (!shaped) return fail(5, "[" + shaped.error().code + "] " + shaped.error().message);
    if (shaped.value().size() != track->notes.size()) return fail(6, "internal: note count changed while shaping");
    for (std::size_t i = 0; i < shaped.value().size(); ++i)
        if (shaped.value()[i].pitch != track->notes[i].pitch) return fail(6, "internal: a pitch changed while shaping");  // never expected
    // With a tempo map the strategy's timing is carried by the tempo, so the notes keep their own timing (no double
    // timing against the other tracks); velocity and articulation still change.
    std::vector<Note> result = o.tempo && gen::ex::shapesTime(id) ? gen::ex::keepTiming(shaped.value(), track->notes) : shaped.value();
    for (std::size_t i = 0; i < result.size(); ++i)
        if (track->notes[i].locked ||
            std::any_of(lockedSections.begin(), lockedSections.end(), [&](const RegionLock& l) { return noteSoundsIn(track->notes[i], l); }))
            result[i] = track->notes[i];  // a locked note, or one sounding in a locked section, is never reshaped
    track->notes = std::move(result);
    std::size_t tempos = 0, controls = 0;
    if (controlsAsked) {
        auto ec = gen::ex::expressionControls(id, track->notes, in, o);
        if (!ec) return fail(5, "[" + ec.error().code + "] " + ec.error().message);
        for (const auto& t : ec.value().tempos) comp.timeMap.setTempoMicros(t.tick, t.microsPerQuarter);
        // The new pedal / CC11 replace the track's existing ones (never written beside them).
        std::erase_if(track->controls, [&](const ControlEvent& c) {
            return c.type == ControlType::ControlChange &&
                   ((o.pedal && c.a == gen::ex::kPedalController) || (o.expression && c.a == gen::ex::kExpressionController));
        });
        track->controls.insert(track->controls.end(), ec.value().controls.begin(), ec.value().controls.end());
        std::stable_sort(track->controls.begin(), track->controls.end(), [](const ControlEvent& x, const ControlEvent& y) { return x.tick < y.tick; });
        tempos = ec.value().tempos.size();
        controls = ec.value().controls.size();
    }
    comp.metadata[markerKey] = id + (o.tempo ? ";tempo-map" : "") + (o.pedal ? ";pedal" : "") + (o.expression ? ";expression" : "");
    if (int rc = refuseLocked(before, comp, "shape.lock_violation"); rc != 0) return rc;
    const std::string out = a.get("out");
    if (out.size() > 7 && out.substr(out.size() - 7) == ".mgproj") {
        auto ps = saveProject(out, comp);
        if (!ps) return fail(3, ps.error().message);
    } else {
        if (controlsAsked) std::cerr << "note: MIDI cannot retain the second-run guard. Save a project to preserve it.\n";
        midi::SmfExportReport midiReport;
        auto st = midi::writeFileAtomic(out, midi::writeSmf(midi::compositionToSmf(comp, midi::SmfExportVersion::V3, &midiReport)));
        if (!st) return fail(3, st.error().message);
        exporter::printMidiExportReport(std::cerr, pathToUtf8(pathFromUtf8(out).filename()), midiReport);
        printMutedParts(comp);
    }
    std::cout << "shaped track=" << track->name << " strategy=" << id << " notes=" << track->notes.size() << " pitches_unchanged=true"
              << " tempo_changes=" << tempos << " controls=" << controls << "\n";
    return 0;
}

// MG-3496: one track's beat delay (AC-1, e.g. the lead's downbeats 30 ms late), kept apart from the swing of the small
// beats (AC-4), or swing by bar region with each region marked done or not done (AC-5). Other tracks never change.
namespace {
bool parseReal(const std::string& text, double& out) {
    if (text.empty()) return false;
    char* end = nullptr;
    out = std::strtod(text.c_str(), &end);
    return end && *end == '\0' && std::isfinite(out);
}
std::vector<std::string> splitOn(const std::string& s, char sep) {
    std::vector<std::string> v;
    std::size_t a = 0;
    for (std::size_t b; (b = s.find(sep, a)) != std::string::npos; a = b + 1) v.push_back(s.substr(a, b - a));
    v.push_back(s.substr(a));
    return v;
}
bool isProjectPath(const std::string& out) { return out.size() > 7 && out.substr(out.size() - 7) == ".mgproj"; }
// nameMuted: false when the command puts the muted parts into its own JSON answer.
int saveAny(const std::string& out, const Composition& comp, bool nameMuted = true) {
    if (isProjectPath(out)) {
        auto ps = saveProject(out, comp);
        if (!ps) return fail(3, ps.error().message);
        return 0;
    }
    midi::SmfExportReport midiReport;
    auto st = midi::writeFileAtomic(out, midi::writeSmf(midi::compositionToSmf(comp, midi::SmfExportVersion::V3, &midiReport)));
    if (!st) return fail(3, st.error().message);
    exporter::printMidiExportReport(std::cerr, pathToUtf8(pathFromUtf8(out).filename()), midiReport);
    if (nameMuted) printMutedParts(comp);
    return 0;
}
}  // namespace

int cmdBeatFeel(const Args& a) {
    if (a.positional.size() != 1 || !a.has("track") || !a.has("out")) return usage();
    if (a.has("swing") && a.has("regions")) return fail(2, "give --swing (the whole track) or --regions, not both");
    gen::BeatFeelSpec spec;
    if (a.has("delay-beats"))
        for (const auto& b : splitOn(a.get("delay-beats"), ',')) {
            auto v = cli::wholeOption("delay-beats", b, true, nullptr);
            if (auto* f = std::get_if<cli::ParseFailure>(&v)) return fail(f->exitCode, f->message);
            spec.delayBeats.push_back(static_cast<int>(std::clamp<long long>(std::get<long long>(v), -1, 64)));
        }
    if (a.has("delay-ms") && !parseReal(a.get("delay-ms"), spec.delayMs)) return fail(2, "--delay-ms needs a number, not '" + a.get("delay-ms") + "'");
    if (a.has("swing") && !parseReal(a.get("swing"), spec.swingRatio)) return fail(2, "--swing needs a number, not '" + a.get("swing") + "'");
    if (spec.delayBeats.empty() != !a.has("delay-ms")) return fail(2, "--delay-beats and --delay-ms go together");
    auto loaded = loadToWrite(a.positional[0]);
    if (!loaded) return fail(4, loaded.error().message);
    Composition comp = std::move(loaded).value();
    auto track = std::find_if(comp.tracks.begin(), comp.tracks.end(), [&](const Track& t) { return t.name == a.get("track"); });
    if (track == comp.tracks.end()) return fail(5, "no track named '" + a.get("track") + "'");
    if (track->locked) return fail(5, "[beat_feel.locked] track '" + track->name + "' is locked");
    // MG-3558: notes that sound in locked bars (a locked section, or a region lock that protects the notes of this track) stay
    // exactly as they are: held as locked while the feel is applied, their own lock flags restored after. locked_kept counts
    // every held note the feel would have moved; locked_section_notes counts the notes held only for the locked bars.
    const Composition before = comp;
    const std::vector<Note> original = track->notes;
    std::vector<RegionLock> lockedBars = lockedSectionRegions(comp);
    if (auto locks = regionLocksOf(comp))
        for (const auto& l : locks.value())
            if ((l.kinds & kRegionNotes) && regionLockCovers(l, track->id)) lockedBars.push_back(l);
    auto inLockedBars = [&](const Note& n) { return std::any_of(lockedBars.begin(), lockedBars.end(), [&](const RegionLock& l) { return noteSoundsIn(n, l); }); };
    int inLockedSections = 0;
    for (auto& n : track->notes)
        if (!n.locked && inLockedBars(n)) {
            ++inLockedSections;
            n.locked = true;
        }
    gen::BeatFeelReport rep;
    auto felt = gen::applyBeatFeel(track->notes, comp.timeMap, spec, &rep);
    if (!felt) return fail(5, "[" + felt.error().code + "] " + felt.error().message);
    track->notes = felt.value();
    std::vector<gen::SwingRegionResult> regionResults;
    const std::vector<Note> beforeRegions = track->notes;
    if (a.has("regions")) {
        std::vector<gen::SwingRegion> regions;
        for (const auto& item : splitOn(a.get("regions"), ',')) {
            const auto colon = item.find(':'), dash = item.find('-');
            double ratio = 0.0;
            if (colon == std::string::npos || dash == std::string::npos || dash > colon || !parseReal(item.substr(colon + 1), ratio))
                return fail(2, "--regions needs FIRST-LAST:RATIO items (bars from 1), not '" + item + "'");
            auto b0 = cli::wholeOption("regions", item.substr(0, dash), true, nullptr), b1 = cli::wholeOption("regions", item.substr(dash + 1, colon - dash - 1), true, nullptr);
            if (auto* f = std::get_if<cli::ParseFailure>(&b0)) return fail(f->exitCode, f->message);
            if (auto* f = std::get_if<cli::ParseFailure>(&b1)) return fail(f->exitCode, f->message);
            const long long first = std::get<long long>(b0), last = std::get<long long>(b1);
            if (first < 1 || last < first || last > 100000) return fail(5, "[beat_feel.bad_region] bars run from 1 and FIRST <= LAST: '" + item + "'");
            regions.push_back({comp.timeMap.barToTick(static_cast<int>(first - 1)), comp.timeMap.barToTick(static_cast<int>(last)), ratio});
        }
        auto sw = gen::swingRegions(track->notes, comp.timeMap, regions, &regionResults);
        if (!sw) return fail(5, "[" + sw.error().code + "] " + sw.error().message);
        track->notes = sw.value();
    }
    // Both steps keep the notes' order and count; restore each note's own lock flag, then put the notes in time order.
    if (track->notes.size() != original.size()) return fail(6, "beat-feel changed the number of notes");
    // MG-4570: the counts compare the notes that are stored with the input, so a note put back counts as unchanged.
    int stayedOutside = 0, delayed = 0, swung = 0;
    for (std::size_t i = 0; i < original.size(); ++i) {
        const Tick from = original[i].start, middle = beforeRegions[i].start, to = track->notes[i].start;
        track->notes[i].locked = original[i].locked;
        if (inLockedBars(track->notes[i]) && !inLockedBars(original[i])) {  // MG-3558: nothing is moved into locked bars
            track->notes[i] = original[i];
            ++stayedOutside;
            if (to != middle)
                for (auto& r : regionResults)
                    if (r.done && middle >= r.region.start && middle < r.region.end) --r.moved;
        } else if (to != from) {
            const bool byDelay = middle != from && std::find(rep.delayedFrom.begin(), rep.delayedFrom.end(), from) != rep.delayedFrom.end();
            ++(byDelay ? delayed : swung);
        }
    }
    int lockedKept = rep.lockedKept;
    for (auto& r : regionResults) {
        lockedKept += r.lockedLeft;
        if (r.done && r.moved == 0) {
            r.done = false;
            r.reason = "its notes would have moved into locked bars";
        }
    }
    track->sortEvents();
    if (int rc = refuseLocked(before, comp); rc != 0) return rc;
    if (int rc = saveAny(a.get("out"), comp); rc != 0) return rc;
    std::cout << "beat_feel track=" << track->name << " delayed=" << delayed << " swung=" << swung
              << " unchanged=" << static_cast<int>(original.size()) - delayed - swung << " locked_kept=" << lockedKept << " locked_section_notes=" << inLockedSections
              << " other_tracks_unchanged=true\n";
    if (stayedOutside > 0)
        std::cout << "note: " << stayedOutside << (stayedOutside == 1 ? " note would have moved into locked bars and stayed where it was\n"
                                                                      : " notes would have moved into locked bars and stayed where they were\n");
    for (std::size_t i = 0; i < regionResults.size(); ++i) {
        const auto& r = regionResults[i];
        std::string left;
        if (r.lockedLeft > 0) left = ", " + std::to_string(r.lockedLeft) + (r.lockedLeft == 1 ? " locked note left alone" : " locked notes left alone");
        std::cout << "region " << (i + 1) << " bars " << (comp.timeMap.tickToBar(r.region.start).bar + 1) << "-" << comp.timeMap.tickToBar(r.region.end).bar
                  << " swing " << r.region.ratio << ": " << (r.done ? "done (" + std::to_string(r.moved) + " moved" : "not done (" + r.reason) << left << ")\n";
    }
    return 0;
}

// MG-3496 AC-6: how late the bass plays against the kick; a constant lag is printed with its amount.
int cmdBassLag(const Args& a) {
    if (a.positional.size() != 1 || !a.has("bass") || !a.has("drums")) return usage();
    Tick window = 0;
    if (a.has("window")) {
        auto v = cli::wholeOption("window", a.get("window"), true, nullptr);
        if (auto* f = std::get_if<cli::ParseFailure>(&v)) return fail(f->exitCode, f->message);
        if (std::get<long long>(v) < 1 || std::get<long long>(v) > 100000) return fail(5, "[bass_lag.bad_window] --window must be 1..100000 ticks");
        window = static_cast<Tick>(std::get<long long>(v));
    }
    auto loaded = loadAny(a.positional[0]);
    if (!loaded) return fail(4, loaded.error().message);
    const Composition& comp = loaded.value();
    auto byName = [&](const std::string& n) { return std::find_if(comp.tracks.begin(), comp.tracks.end(), [&](const Track& t) { return t.name == n; }); };
    auto bass = byName(a.get("bass")), drums = byName(a.get("drums"));
    if (bass == comp.tracks.end()) return fail(5, "no track named '" + a.get("bass") + "'");
    if (drums == comp.tracks.end()) return fail(5, "no track named '" + a.get("drums") + "'");
    auto lag = gen::measureBassLag(bass->notes, drums->notes, comp.timeMap, window);
    if (!lag) return fail(5, "[" + lag.error().code + "] " + lag.error().message);
    const auto& l = lag.value();
    std::cout << "bass_lag bass=" << bass->name << " drums=" << drums->name << " bass_notes=" << l.bassNotes << " matched=" << l.matched
              << " offsets=" << l.minOffset << ".." << l.maxOffset << "\n";
    std::cout << "constant lag: ";
    if (l.constant) {
        const auto ms = [](int decimals, double value) {
            char text[32];
            std::snprintf(text, sizeof text, "%.*f", decimals, value);
            return std::string(text);
        };
        if (!l.sameTicks) std::cout << ms(0, l.lagMs) << " ms (" << l.minOffset << " to " << l.maxOffset << " ticks)";
        else if (l.tempoChanges) std::cout << l.lagTicks << " ticks (" << ms(1, l.minMs) << " to " << ms(1, l.maxMs) << " ms)";
        else std::cout << l.lagTicks << " ticks (" << ms(1, l.lagMs) << " ms)";
        std::cout << ", " << l.matched << " of " << l.bassNotes << " bass notes matched\n";
    } else if (l.kicks == 0) {
        std::cout << "not measured, the drums have no kick\n";
    } else if (l.kicksWithBassBefore > 0) {
        std::cout << "not measured, the bass plays before " << l.kicksWithBassBefore << (l.kicksWithBassBefore == 1 ? " kick\n" : " kicks\n");
    } else if (l.matched == 0) {
        std::cout << "not measured, no bass note starts close after a kick\n";
    } else {
        std::cout << "none\n";
    }
    return 0;
}

// MG-3482: one part of one section as a named MIDI clip and an audition sound file (exporter::makePartClip). The song is
// only read; every refusal writes nothing. Contract: specs/3482-mg-3482-part-clip-and-bounce/contracts/part-clip.md.
int cmdPartClip(const Args& a) {
    if (a.positional.size() != 1 || !a.has("part") || (!a.has("section") && !a.has("start-bar")) || a.get("dir").empty())
        return fail(2, "part-clip needs SONG --part NAME|ID (--section LABEL | --start-bar N) [--lead-in SECONDS] [--tail SECONDS] --dir DIR [--overwrite]");
    exporter::PartClipRequest q;
    q.part = a.get("part");
    q.section = a.get("section");
    if (a.has("start-bar")) {
        auto v = cli::wholeOption("start-bar", a.get("start-bar"), true, nullptr);
        if (auto* f = std::get_if<cli::ParseFailure>(&v)) return fail(f->exitCode, f->message);
        if (std::get<long long>(v) < 1 || std::get<long long>(v) > 100000) return fail(2, "--start-bar must be 1..100000");
        q.startBar = static_cast<int>(std::get<long long>(v));
    }
    if (a.has("lead-in") && !parseReal(a.get("lead-in"), q.leadInSeconds)) return fail(2, "--lead-in needs a number of seconds, not '" + a.get("lead-in") + "'");
    if (a.has("tail") && !parseReal(a.get("tail"), q.tailSeconds)) return fail(2, "--tail needs a number of seconds, not '" + a.get("tail") + "'");
    std::error_code ec;
    if (!std::filesystem::is_directory(pathFromUtf8(a.get("dir")), ec)) return fail(3, "--dir '" + a.get("dir") + "' is not an existing folder");
    auto loaded = loadToWrite(a.positional[0]);
    if (!loaded) return fail(4, loaded.error().message);
    auto clip = exporter::makePartClip(loaded.value(), q);
    if (!clip) return fail(5, "[" + clip.error().code + "] " + clip.error().message + "; nothing was written");
    const auto names = exporter::partClipFiles(clip.value(), a.get("dir"));
    if (const auto clash = outputClash({{"the clip", names.midi}, {"its sound file", names.wav}}, {{"the input file", a.positional[0]}}); !clash.empty())
        return fail(2, clash);  // MG-4755: --overwrite or not
    auto files = exporter::writePartClip(clip.value(), a.get("dir"), a.has("overwrite"));
    if (!files) return fail(files.error().code == "export.part_clip.exists" ? 5 : 6, "[" + files.error().code + "] " + files.error().message);
    const auto& c = clip.value();
    const std::size_t notes = c.clip.tracks.empty() ? 0 : c.clip.tracks.front().notes.size();
    char secs[32];
    std::snprintf(secs, sizeof secs, "%.3f", c.sectionSeconds);
    std::cout << "part_clip name=\"" << c.name << "\" notes=" << notes << " section_seconds=" << secs
              << " audio_frames=" << c.audio.frames() << "\n"
              << "midi: " << files.value().midi << "\n"
              << "wav: " << files.value().wav << "\n";
    for (const auto& s : files.value().left) std::cout << "note: " << s << "\n";  // MG-3922: from an export that was cut off
    return 0;
}

// MG-3762: the kick/bass lock as an edit on an existing song (gen::lockBassToKick). Input .mid/.mgproj (song opener) or
// .mgchart with --dialect; output by extension: .mid, .mgproj, or .mgchart through the whole-song importer (needs
// --dialect). Refusals write nothing. Contract: specs/3762-mg-3762-kick-bass-lock-edit/contracts/kick-lock-cli.md.
// MG-3936: a run that would change locked notes, or what is heard in locked bars, is refused as a whole.
int cmdKickLock(const Args& a) {
    if (a.positional.size() != 1 || !a.has("bass") || !a.has("drums") || a.get("out").empty())
        return fail(2, "kick-lock needs SONG --bass NAME --drums NAME [--window TICKS] [--kick-pitches A,B] [--dialect funk|industrial] [--json] --out OUT");
    const std::string& in = a.positional[0];
    const std::string& out = a.get("out");
    const auto endsWith = [](const std::string& s, const char* ext) {
        const std::string e = ext;
        if (s.size() < e.size()) return false;
        std::string tail = s.substr(s.size() - e.size());
        for (auto& c : tail) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return tail == e;
    };
    std::optional<chart::Dialect> dialect;
    if (a.has("dialect")) {
        dialect = chart::dialectFromName(a.get("dialect"));
        if (!dialect) return fail(2, "--dialect is funk or industrial");
    }
    const bool outChart = endsWith(out, ".mgchart");
    if (!outChart && !endsWith(out, ".mid") && !endsWith(out, ".midi") && !endsWith(out, ".mgproj"))
        return fail(2, "--out must end in .mid, .mgproj or .mgchart");
    if ((outChart || endsWith(in, ".mgchart")) && !dialect) return fail(2, "a chart needs --dialect funk|industrial");
    gen::KickLockOptions options;
    if (a.has("window")) {
        auto v = cli::wholeOption("window", a.get("window"), true, nullptr);
        if (auto* f = std::get_if<cli::ParseFailure>(&v)) return fail(f->exitCode, f->message);
        const long long w = std::get<long long>(v);
        if (w < 1 || w > 100000) return fail(5, "[kick_lock.bad_window] --window must be 1 tick up to one beat");
        options.window = static_cast<Tick>(w);
    }
    if (a.has("kick-pitches")) {
        options.kickPitches.clear();
        std::stringstream ss(a.get("kick-pitches"));
        std::string item;
        while (std::getline(ss, item, ',')) {
            if (item.empty() || item.size() > 3 || !std::all_of(item.begin(), item.end(), [](unsigned char c) { return std::isdigit(c); }))
                return fail(2, "--kick-pitches is a comma list of MIDI pitches 0..127");
            options.kickPitches.push_back(std::stoi(item));
        }
        if (options.kickPitches.empty()) return fail(2, "--kick-pitches is a comma list of MIDI pitches 0..127");
    }
    Composition comp;
    if (endsWith(in, ".mgchart")) {
        auto source = readText(in, 16u * 1024u * 1024u);
        if (!source) return fail(3, source.error().message);
        auto built = chart::compileChart(source.value(), *dialect);
        if (!built) return fail(4, built.error().message);
        for (const auto& problem : built.value().doc.problems)
            if (problem.severity == chart::Severity::Error) return fail(4, problem.text());
        for (const auto& row : chart::filledRowWarnings(built.value().doc)) std::cerr << "warning " << row << "\n";  // MG-4253
        auto smf = midi::readSmf(built.value().smf);
        if (!smf) return fail(4, smf.error().message);
        midi::ImportReport report;
        auto c = midi::smfToComposition(smf.value(), report);
        if (!c) return fail(4, c.error().message);
        comp = std::move(c.value());
    } else {
        auto loaded = loadToWrite(in);
        if (!loaded) return fail(4, loaded.error().message);
        comp = std::move(loaded.value());
    }
    // A track by name; in a chart also by lane code (KICK, BASS, ...).
    const auto find = [&](const std::string& name) -> std::variant<std::size_t, int> {
        std::string wanted = name;
        if (dialect)
            if (const auto* lane = chart::dialectInfo(*dialect).lane(name)) wanted = lane->trackName;
        std::vector<std::size_t> hits;
        for (std::size_t i = 0; i < comp.tracks.size(); ++i)
            if (comp.tracks[i].name == wanted || comp.tracks[i].name == name) hits.push_back(i);
        if (hits.empty()) return fail(5, "[kick_lock.no_track] no track named '" + name + "'");
        if (hits.size() > 1) return fail(5, "[kick_lock.ambiguous_track] " + std::to_string(hits.size()) + " tracks are named '" + name + "'");
        return hits.front();
    };
    const auto bassAt = find(a.get("bass"));
    if (const int* rc = std::get_if<int>(&bassAt)) return *rc;
    const auto drumsAt = find(a.get("drums"));
    if (const int* rc = std::get_if<int>(&drumsAt)) return *rc;
    const std::size_t bi = std::get<std::size_t>(bassAt), di = std::get<std::size_t>(drumsAt);
    if (bi == di) return fail(5, "[kick_lock.same_track] --bass and --drums name the same track");
    const Composition before = comp;
    auto locked = gen::lockBassToKick(comp.tracks[bi], comp.tracks[di], comp.timeMap.ppq(), options);
    if (!locked) return fail(5, "[" + locked.error().code + "] " + locked.error().message);
    if (int rc = refuseLocked(before, comp); rc != 0) return rc;
    const auto& rep = locked.value();
    if (outChart) {
        chart::ImportOptions io;
        io.dialect = *dialect;
        io.title = comp.title;
        const auto bytes = midi::writeSmf(midi::compositionToSmf(comp, midi::SmfExportVersion::V3));
        const auto imported = chart::importMidi(bytes, io);
        if (!imported.ok()) return fail(5, "[" + imported.refusalCode + "] " + imported.refusalMessage);
        if (auto st = writeTextAtomic(out, imported.chart, false); !st) return fail(3, st.error().message);
    } else if (int rc = saveAny(out, comp, !a.has("json")); rc != 0) {
        return rc;
    }
    if (a.has("json")) {
        JsonArray moved;
        for (const auto& m : rep.moved)
            moved.push_back(Json(JsonObject{{"index", Json(static_cast<std::int64_t>(m.index))}, {"from", Json(static_cast<std::int64_t>(m.from))},
                                            {"to", Json(static_cast<std::int64_t>(m.to))}}));
        JsonObject o{{"schema", Json("mg.kick_lock/1")},
                     {"bass", Json(comp.tracks[bi].name)},
                     {"drums", Json(comp.tracks[di].name)},
                     {"window", Json(static_cast<std::int64_t>(rep.window))},
                     {"bass_notes", Json(static_cast<std::int64_t>(rep.bassNotes))},
                     {"on_kick_before", Json(static_cast<std::int64_t>(rep.onKickBefore))},
                     {"on_kick_after", Json(static_cast<std::int64_t>(rep.onKickAfter))},
                     {"moved", Json(std::move(moved))}};
        if (!outChart && !isProjectPath(out)) {  // MG-4292: only a MIDI file plays a muted part
            JsonArray muted;
            for (const auto& line : exporter::mutedPartLines(comp, false, false)) muted.push_back(Json(line));
            if (!muted.empty()) o["muted_parts"] = Json(std::move(muted));
        }
        std::cout << Json(std::move(o)).dump() << "\n";
    } else {
        std::cout << "kick_lock bass=" << comp.tracks[bi].name << " drums=" << comp.tracks[di].name << " window=" << rep.window
                  << " bass_notes=" << rep.bassNotes << " on_kick=" << rep.onKickBefore << "/" << rep.bassNotes << " -> " << rep.onKickAfter
                  << "/" << rep.bassNotes << " moved=" << rep.moved.size() << "\n";
    }
    return 0;
}

// MG-1469: a chord track written under a melody. The song's chord list becomes the new chords over the melody's bars
// and a chord track (role Chords, default name "Harmony") is added; every other track is unchanged.
// "C major" for a key the song does not declare (harmonize, restyle).
std::string assumedKeyText(const KeySignature& k) {
    static const char* names[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
    return std::string(names[((k.tonic % 12) + 12) % 12]) + " " + k.scale;
}

int cmdHarmonize(const Args& a) {
    if (a.positional.size() != 1 || !a.has("melody") || !a.has("out")) return usage();
    auto loaded = loadToWrite(a.positional[0]);
    if (!loaded) return fail(4, loaded.error().message);
    Composition comp = std::move(loaded).value();
    const Composition before = comp;
    auto mel = std::find_if(comp.tracks.begin(), comp.tracks.end(), [&](const Track& t) { return t.name == a.get("melody"); });
    if (mel == comp.tracks.end()) return fail(5, "no track named '" + a.get("melody") + "'");
    const std::string melName = mel->name;
    gen::HarmonizeSongOptions o;
    if (a.has("name")) o.name = a.get("name");
    if (a.has("grammar")) o.grammar = a.get("grammar");
    o.splitBars = !a.has("no-split");
    gen::HarmonizeSongReport r;
    // MG-3827: the step itself is shared with the tool melody.harmonize.
    const auto done = gen::harmonizeSong(comp, static_cast<std::size_t>(mel - comp.tracks.begin()), o, &r);
    if (r.keyAssumed) std::cout << "note: the file declares no key; harmonizing in " << assumedKeyText(before.key) << " (assumed)\n";
    if (!done) return fail(5, "[" + done.error().code + "] " + done.error().message + (done.error().code == "harmonize.name_taken" ? "; pass --name" : ""));
    const gen::HarmonizeReport& rep = r.chords;
    if (int rc = refuseLocked(before, comp, "harmonize.lock_violation"); rc != 0) return rc;
    if (int rc = saveAny(a.get("out"), comp); rc != 0) return rc;
    std::cout << "harmonize melody=" << melName << " grammar=" << o.grammar << " bars=" << (r.firstBar + 1) << "-" << (r.lastBar + 1)
              << " spans=" << rep.spans << " strong_notes=" << rep.strongNotes << " chord_tones=" << rep.strongChordTones << " share=";
    if (rep.strongNotes == 0) {
        std::cout << "none_found";
    } else {
        char share[16];
        std::snprintf(share, sizeof share, "%.2f", rep.strongShare);
        std::cout << share;
    }
    std::cout << " distinct_chords=" << rep.distinctChords << " tolerance_ticks=" << r.strongTolerance << " chords_replaced=" << r.replaced
              << " protected_spans=" << r.protectedSpans << "\nprogression:";
    for (const auto& roman : rep.romans) std::cout << " " << roman;
    std::cout << "\n";
    if (r.keysDiffer) std::cout << "keys: " << gen::keyStretchText(r.keys) << "\n";
    if (rep.strongNotes == 0) std::cout << "note: no melody note falls on a strong beat (within " << r.strongTolerance << " ticks), so no share was measured\n";
    for (const auto index : r.oldPlayers) std::cout << "note: track '" << comp.tracks[index].name << "' still plays the chords from before in these bars\n";
    return 0;
}

// MG-1473: restyle bars A-B (1-based, inclusive) of one track; notes outside them stay, and repetitions and sequences
// between the selected bars stay repetitions and sequences. Prints the relations kept.
int cmdRestyle(const Args& a) {
    if (a.positional.size() != 1 || !a.has("track") || !a.has("bars") || !a.has("out")) return usage();
    const std::string range = a.get("bars");
    const auto dash = range.find('-');
    if (dash == std::string::npos) return fail(2, "--bars needs FIRST-LAST (bars from 1), not '" + range + "'");
    auto b0 = cli::wholeOption("bars", range.substr(0, dash), true, nullptr), b1 = cli::wholeOption("bars", range.substr(dash + 1), true, nullptr);
    if (auto* f = std::get_if<cli::ParseFailure>(&b0)) return fail(f->exitCode, f->message);
    if (auto* f = std::get_if<cli::ParseFailure>(&b1)) return fail(f->exitCode, f->message);
    const long long first = std::get<long long>(b0), last = std::get<long long>(b1);
    if (first < 1 || last < first || last > 100000) return fail(5, "[restyle.bad_bars] bars run from 1 and FIRST <= LAST: '" + range + "'");
    std::uint64_t seed = 1;
    if (a.has("seed")) {
        auto v = cli::wholeOption("seed", a.get("seed"), true, nullptr);
        if (auto* f = std::get_if<cli::ParseFailure>(&v)) return fail(f->exitCode, f->message);
        if (std::get<long long>(v) < 0) return fail(2, "--seed needs a whole number >= 0");
        seed = static_cast<std::uint64_t>(std::get<long long>(v));
    }
    gen::VariationOptions o;
    for (const auto& [opt, target] : {std::pair<const char*, double*>{"ornament", &o.ornament}, {"passing", &o.passing}, {"neighbor", &o.neighbor},
                                      {"syncopation", &o.syncopation}, {"octave", &o.octave}}) {
        if (!a.has(opt)) continue;
        if (!parseReal(a.get(opt), *target)) return fail(2, std::string("--") + opt + " needs a number, not '" + a.get(opt) + "'");
        if (*target < 0.0 || *target > 1.0) return fail(5, std::string("[restyle.bad_amount] --") + opt + " must lie in 0..1");
    }
    auto loaded = loadToWrite(a.positional[0]);
    if (!loaded) return fail(4, loaded.error().message);
    Composition comp = std::move(loaded).value();
    const Composition before = comp;
    auto track = std::find_if(comp.tracks.begin(), comp.tracks.end(), [&](const Track& t) { return t.name == a.get("track"); });
    if (track == comp.tracks.end()) return fail(5, "no track named '" + a.get("track") + "'");
    if (track->locked) return fail(5, "[restyle.locked] track '" + track->name + "' is locked");
    // Lead 2026-12-13: drums are not melodies; locked sections are left alone; the selection must lie inside the song.
    if (track->role == TrackRole::Drums || track->role == TrackRole::Percussion || track->channel == 9)
        return fail(5, "[restyle.drum_track] track '" + track->name + "' is a drum track; restyle works on pitched lines");
    {
        Tick songEnd = 0;
        for (const auto& t : comp.tracks)
            for (const auto& n : t.notes) songEnd = std::max(songEnd, n.start + std::max<Tick>(n.duration, 1));
        for (const auto& sec : comp.sections) songEnd = std::max(songEnd, comp.timeMap.barToTick(sec.startBar + sec.bars));
        const long long songBars = songEnd > 0 ? comp.timeMap.tickToBar(songEnd - 1).bar + 1 : 0;
        if (last > songBars) return fail(5, "[restyle.bad_bars] the song has " + std::to_string(songBars) + " bars; --bars " + range + " goes past its end");
    }
    const Tick selA = comp.timeMap.barToTick(static_cast<int>(first - 1)), selB = comp.timeMap.barToTick(static_cast<int>(last));
    for (const auto& l : lockedSectionRegions(comp))
        if (l.start < selB && l.end > selA) return fail(5, "[restyle.locked_section] section '" + l.reason + "' is locked and lies in bars " + range);
    if (!comp.keyDeclared) std::cout << "note: the file declares no key; restyling in " << assumedKeyText(comp.key) << " (assumed)\n";
    RandomStream rng(seed);
    gen::RestyleReport rep;
    auto out = gen::restyleBars(track->notes, gen::contextFromComposition(comp, static_cast<int>(first - 1)), static_cast<int>(first - 1), static_cast<int>(last - 1), o, rng, &rep);
    if (!out) return fail(5, "[" + out.error().code + "] " + out.error().message);
    track->notes = out.value();
    for (auto& n : track->notes)
        if (n.id == 0) n.id = comp.allocateId();
    if (int rc = refuseLocked(before, comp, "restyle.lock_violation"); rc != 0) return rc;
    if (int rc = saveAny(a.get("out"), comp); rc != 0) return rc;
    std::cout << "restyle track=" << track->name << " bars=" << first << "-" << last << " seed=" << seed << " notes_in=" << rep.notesIn
              << " notes_out=" << rep.notesOut << " outside_kept=" << rep.outsideKept << " kept_original=" << rep.keptOriginal << "\n";
    for (const auto& r : rep.relations)
        std::cout << "kept: bar " << (r.bar + 1) << " " << (r.steps == 0 ? std::string("repeats") : "is a sequence (" + std::string(r.steps > 0 ? "+" : "") + std::to_string(r.steps) + " steps) of")
                  << " bar " << r.bar << "\n";
    return 0;
}

// MG-1066/MG-1418: builds a song from an 8-bar source (project or MIDI file) and a section plan (JSON):
//   {"sections": [{"label": "intro", "type": "intro", "bars": 8, "energy": 0.4, "roles": ["Drums", "Bass"],
//                  "carries_source": true, "transition_in": "none|fill|pickup"}, ...], "preset": "synthwave", "seed": 1,
//    "additive_groups": [3, 2, 2], "hats_per_unit": 2}   (both optional; MG-3497, x/8 sources only)
// "channels": "repeat" allows more than 15 melodic tracks, which then share channels (MG-3546, for a DAW).
// --preset and --seed override the plan's; --no-transitions leaves out every planned fill and pickup and changes no
// other note (MG-1418 AC-2). Writes a project (.mgproj) or a MIDI file and prints the build report.
int cmdSongFromSource(const Args& a) {
    if (a.positional.size() != 1 || !a.has("plan") || !a.has("out")) return usage();
    auto source = loadToWrite(a.positional[0]);
    if (!source) return fail(4, source.error().message);
    auto text = readText(a.get("plan"), 1u << 20);
    if (!text) return fail(4, text.error().message);
    auto plan = Json::parse(text.value());
    if (!plan || !plan.value().isObject() || !plan.value()["sections"].isArray())
        return fail(5, "[song_from_source.bad_plan] the plan must be a JSON object with a \"sections\" array");
    arrange::SongFromSourceRequest req;
    req.source = std::move(source).value();
    const Json& p = plan.value();
    req.preset = p["preset"].asString(req.preset);
    req.seed = static_cast<std::uint64_t>(p["seed"].asInt(static_cast<std::int64_t>(req.seed)));
    if (p.contains("channels")) {
        if (p["channels"].asString() != "repeat") return fail(5, "[song_from_source.bad_plan] \"channels\" can only be \"repeat\"");
        req.repeatChannels = true;
    }
    // MG-3497: "additive_groups" ([3, 2, 2], the x/8 drum grouping) and "hats_per_unit" (1..4) reach the request.
    if (p.contains("additive_groups")) {
        if (!p["additive_groups"].isArray()) return fail(5, "[song_from_source.bad_plan] \"additive_groups\" must be an array of whole numbers");
        for (const auto& g : p["additive_groups"].asArray()) {
            if (!g.isNumber() || g.asDouble() != std::floor(g.asDouble()) || g.asDouble() < 1 || g.asDouble() > 16)
                return fail(5, "[song_from_source.bad_plan] \"additive_groups\" holds whole numbers 1..16");
            req.additiveGroups.push_back(static_cast<int>(g.asInt()));
        }
    }
    if (p.contains("hats_per_unit")) {
        const double h = p["hats_per_unit"].asDouble(0);
        if (!p["hats_per_unit"].isNumber() || h != std::floor(h) || h < 1 || h > 4)
            return fail(5, "[song_from_source.bad_plan] \"hats_per_unit\" must be 1, 2, 3 or 4");
        req.additiveHatsPerUnit = static_cast<int>(h);
    }
    for (const auto& s : p["sections"].asArray()) {
        arrange::SourceSection sec;
        sec.label = s["label"].asString();
        sec.type = s["type"].asString(sec.type);
        sec.bars = static_cast<int>(s["bars"].asInt(sec.bars));
        sec.energy = s["energy"].asDouble(sec.energy);
        for (const auto& r : s["roles"].asArray()) {
            auto role = roleFromName(r.asString());
            if (!role) return fail(5, "[song_from_source.bad_plan] unknown role '" + r.asString() + "' in section " + sec.label);
            sec.roles.push_back(role.value());
        }
        sec.carriesSource = s["carries_source"].asBool(sec.carriesSource);
        sec.transitionIn = s["transition_in"].asString(sec.transitionIn);
        req.requestedBars += sec.bars;
        req.sections.push_back(std::move(sec));
    }
    if (a.has("preset")) req.preset = a.get("preset");
    if (a.has("seed")) {
        auto s = cli::wholeOption("seed", a.get("seed"), true, nullptr);
        if (auto* f = std::get_if<cli::ParseFailure>(&s)) return fail(f->exitCode, f->message);
        if (std::get<long long>(s) < 0) return fail(2, "--seed needs a whole number >= 0");
        req.seed = static_cast<std::uint64_t>(std::get<long long>(s));
    }
    req.transitions = !a.has("no-transitions");
    // MG-1544: "guard_pad_bass" (on for a new song) and "one_note_riff": ["Bass"] of the plan, or the switches.
    if (p.contains("guard_pad_bass") && !p["guard_pad_bass"].isBool()) return fail(5, "[song_from_source.bad_plan] \"guard_pad_bass\" must be true or false");
    req.guardPadBass = p["guard_pad_bass"].asBool(true);
    if (p.contains("one_note_riff")) {
        if (!p["one_note_riff"].isArray() || !req.guardPadBass) return fail(5, "[song_from_source.bad_plan] \"one_note_riff\" is a list of roles and needs the guard (\"guard_pad_bass\" is false)");
        for (const auto& name : p["one_note_riff"].asArray()) {
            auto role = roleFromName(name.asString());
            if (!role) return fail(5, "[song_from_source.bad_plan] unknown role '" + name.asString() + "' in \"one_note_riff\"");
            req.oneNoteRiff.push_back(role.value());
        }
    }
    if (auto st = readPadBassGuard(a, req.guardPadBass, req.oneNoteRiff); !st) return fail(2, "[" + st.error().code + "] " + st.error().message);
    arrange::SongFromSourceReport report;
    auto song = arrange::songFromSource(req, &report);
    if (!song) return fail(5, "[" + song.error().code + "] " + song.error().message);
    const std::string out = a.get("out");
    if (out.size() > 7 && out.substr(out.size() - 7) == ".mgproj") {
        auto ps = saveProject(out, song.value());
        if (!ps) return fail(3, ps.error().message);
    } else {
        midi::SmfExportReport midiReport;
        auto st = midi::writeFileAtomic(out, midi::writeSmf(midi::compositionToSmf(song.value(), midi::SmfExportVersion::V3, &midiReport)));
        if (!st) return fail(3, st.error().message);
        exporter::printMidiExportReport(std::cerr, pathToUtf8(pathFromUtf8(out).filename()), midiReport);
        printMutedParts(song.value());  // a part of the source keeps its mute
    }
    for (const auto& n : report.notes) std::cout << "note: " << n << "\n";
    for (const auto& r : report.padBassRepairs) std::cout << gen::padBassRepairText(r) << "\n";
    std::size_t notes = 0;
    for (const auto& t : song.value().tracks) notes += t.notes.size();
    std::cout << "wrote " << out << " bars=" << song.value().totalBars() << " tracks=" << song.value().tracks.size() << " notes=" << notes
              << " transitions=" << (req.transitions ? "on" : "off") << "\n";
    return 0;
}

// MG-3750: an edit result on stdout, indented; with --out the file holds the chart, so `source` gives way to `out`.
// MG-4253: drum rows filled with rests, on standard error as midi-export names them.
void printFilledRows(const Json& result) {
    if (!result.contains("warnings")) return;
    for (const auto& row : result["warnings"].asArray()) std::cerr << "warning " << row.asString() << "\n";
}

void printEditResult(Json result, const Args& a) {
    printFilledRows(result);
    if (a.has("out") && result.isObject()) {
        result.mutObject().erase("source");
        result["out"] = a.get("out");
    }
    std::cout << result.dump(2) << '\n';
}

// MG-3765: --section takes a 1-based number (as before) or a selector (NAME, KIND[N], KIND[last]) for chart.extract.
bool sectionArgument(const std::string& value, Json& args) {
    const auto number = Json::parse(value);
    if (number && number->isInt()) {
        args["section"] = number.value();
        return true;
    }
    if (value.empty() || value.size() > 64 || std::isdigit(static_cast<unsigned char>(value.front())) || value.front() == '-') return false;
    args["section_selector"] = value;
    return true;
}

int cmdChartExtract(const Args& a) {
    if (a.positional.size() != 1 || !a.has("dialect") || !a.has("section") || a.has("track") == a.has("lane")) return usage();
    const auto& input = a.positional.front();
    const auto source = readText(input, 262144);
    if (!source) return fail(3, source.error().message);
    Json args = JsonObject{{"dialect",a.get("dialect")},{"source",source.value()}};
    if (!sectionArgument(a.get("section"), args)) return fail(2, "--section needs a 1-based number, NAME, KIND[N] or KIND[last]");
    const std::string key = a.has("track") ? "track" : "lane";
    args[key] = a.get(key);
    if (a.has("source-sha256")) args["source_sha256"] = a.get("source-sha256");
    if (a.has("boundary-policy")) args["boundary_policy"] = a.get("boundary-policy");
    if (a.has("legacy-reader")) args["legacy_reader"] = true;  // MG-3683 amendment 001
    const auto result = chart::extractChart(args);
    if (!result) return chartRefusal(result.error(), a.get("dialect"));
    if (a.has("out")) {
        const auto path = a.get("out");
        if (const auto why = fileClash(path, {input}, "choose a separate request path"); !why.empty()) return fail(2, why);
        const auto text = result.value()["request"].dump(2) + "\n";
        if (auto st = midi::writeFileAtomic(path, {text.begin(), text.end()}); !st) return fail(3, st.error().message);
    }
    printFilledRows(result.value());
    std::cout << result.value().dump(2) << '\n';  // MG-3750: indented, no huge single line
    return 0;
}

// MG-3751: the 1-based line where the value at PATH (`source`, `lanes[0].notes[57]`) starts in a JSON text, or 0.
// A small walk over strings, objects and arrays; the text was already parsed, so it is well formed.
int requestLine(const std::string& text, const std::string& path) {
    std::vector<std::string> want;  // keys and [index] steps
    for (std::size_t i = 0; i < path.size();) {
        if (path[i] == '.') { ++i; continue; }
        const std::size_t end = path.find_first_of(".[", path[i] == '[' ? i + 1 : i);
        if (path[i] == '[') {
            const std::size_t close = path.find(']', i);
            if (close == std::string::npos) return 0;
            want.push_back(path.substr(i, close - i + 1));
            i = close + 1;
        } else {
            want.push_back(path.substr(i, end == std::string::npos ? std::string::npos : end - i));
            i = end == std::string::npos ? path.size() : end;
        }
    }
    struct Frame { bool array; int index; std::string key; };
    std::vector<Frame> stack;
    int line = 1;
    std::string lastKey;
    bool expectKey = false;
    auto here = [&]() {  // the path of a value starting now
        std::vector<std::string> p;
        for (const auto& f : stack) p.push_back(f.array ? "[" + std::to_string(f.index) + "]" : f.key);
        return p;
    };
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (c == '\n') { ++line; continue; }
        if (c == ' ' || c == '\t' || c == '\r' || c == ',' ) {
            if (c == ',' && !stack.empty()) { if (stack.back().array) ++stack.back().index; else expectKey = true; }
            continue;
        }
        if (c == '"') {
            std::string str;
            std::size_t j = i + 1;
            for (; j < text.size() && text[j] != '"'; ++j) {
                if (text[j] == '\\') ++j;
                else str += text[j];
            }
            if (!stack.empty() && !stack.back().array && expectKey) {
                stack.back().key = str;
                expectKey = false;
                i = j;
                continue;
            }
            if (here() == want) return line;
            i = j;
            continue;
        }
        if (c == ':') continue;
        if (c == '}' || c == ']') { stack.pop_back(); continue; }
        if (!stack.empty() && here() == want) return line;  // a value starts here
        if (stack.empty() && want.empty()) return line;
        if (c == '{') { stack.push_back({false, 0, {}}); expectKey = true; }
        else if (c == '[') stack.push_back({true, 0, {}});
    }
    return 0;
}

// MG-3751: "REQUEST line N: " before a refusal whose message starts with a request position.
std::string requestWhere(const std::string& file, const std::string& text, const std::string& message) {
    const auto colon = message.find(": ");
    if (colon == std::string::npos || colon == 0) return {};
    const auto pos = message.substr(0, colon);
    if (pos.find_first_not_of("abcdefghijklmnopqrstuvwxyz_0123456789[].") != std::string::npos) return {};
    const int line = requestLine(text, pos);
    return line > 0 ? file + " line " + std::to_string(line) + ": " : std::string();
}

// MG-3644: replace whole lanes (or single sections) of a parent chart; --out is written only after every check passes.
int cmdChartReplace(const Args& a) {
    if (a.positional.size() != 1 || !a.has("base")) return usage();
    const auto& input = a.positional.front();
    auto raw = readText(input, 8 * 1024 * 1024);
    if (!raw) return fail(3, raw.error().message);
    Json::Limits limits;
    limits.strictUtf8 = limits.strictIntegers = true;
    auto request = Json::parse(raw.value(), limits);
    if (!request || !request.value().isObject()) return fail(4, "chart-replace expects a JSON object");
    if (request.value().contains("source"))  // MG-3751: name the field and its line
        return fail(2, input + " line " + std::to_string(requestLine(raw.value(), "source")) +
                           ": source: remove it from the request; --base supplies the parent chart");
    auto base = readText(a.get("base"), 262144);
    if (!base) return fail(3, base.error().message);
    request.value()["source"] = base.value();
    if (a.has("legacy-reader")) request.value()["legacy_reader"] = true;  // MG-3683 amendment 001
    const auto result = chart::replaceChart(request.value());
    if (!result) {
        const auto& e = result.error();
        return fail(chartRefusalCode(e.code), requestWhere(input, raw.value(), e.message) + "[" + e.code + "] " + e.message);
    }
    if (a.has("out")) {
        const auto path = a.get("out");
        if (const auto why = fileClash(path, {input, a.get("base")}, "choose a separate output path"); !why.empty()) return fail(2, why);
        const auto text = result.value()["source"].asString();
        if (auto st = midi::writeFileAtomic(path, {text.begin(), text.end()}); !st) return fail(3, st.error().message);
    }
    printEditResult(result.value(), a);
    return 0;
}

// MG-3618 (F11): the patch-profile check shared with the review package. Exit 0 with the file's SHA-256, 5 refused.
int cmdChartPatchProfile(const Args& a) {
    if (a.positional.size() != 1 || !a.has("dialect") || !a.has("lane")) return usage();
    const auto bytes = readText(a.positional.front(), chart::kMaxPatchProfileBytes);
    if (!bytes && bytes.error().code != "io.too_large") return fail(3, bytes.error().message);
    const auto checked = chart::checkPatchProfile(bytes ? std::string_view(bytes.value()) : std::string_view(),
                                                  a.get("dialect"), a.get("lane"));
    if (!checked) return fail(5, checked.error().message);
    std::cout << Json(JsonObject{{"ok", true}, {"sha256", checked.value()}}).dump() << '\n';
    return 0;
}

int cmdChartWrite(const Args& a, bool morph = false) {
    if (morph && a.has("catalog")) {
        if (!a.positional.empty() || a.opts.size()!=1) return usage();
        auto catalog = chart::morphChart(JsonObject{{"catalog",true}});
        if (!catalog) return fail(5, catalog.error().message);
        std::cout << catalog.value().dump(2) << '\n';  // MG-3750
        return 0;
    }
    if (a.positional.size() != 1) return usage();
    const auto& input = a.positional.front();
    auto raw = readText(input, 2 * 1024 * 1024);
    if (!raw) return fail(3, raw.error().message);
    Json::Limits limits;
    limits.strictUtf8 = limits.strictIntegers = true;
    auto request = Json::parse(raw.value(), limits);
    if (morph && (a.has("lane") || a.has("section") || a.has("dialect") || a.has("source-sha256"))) {
        Json query = JsonObject{{"source",raw.value()},{"lane",a.get("lane")},{"dialect",a.get("dialect")},{"boundary_policy","preserve"}};
        if (!a.has("section") || !sectionArgument(a.get("section"), query) || !a.has("lane") || !a.has("dialect") || a.has("base"))
            return fail(2, "Supply a chart, --section, --lane and --dialect together");
        if (a.has("source-sha256")) query["source_sha256"] = a.get("source-sha256");
        const auto part = chart::extractChart(query);
        if (!part) return chartRefusal(part.error(), a.get("dialect"));
        request = Json(part.value()["request"]);
        request.value()["source"] = raw.value();
    }
    if (!request || !request.value().isObject()) return fail(4, "chart-write expects a JSON object");
    if (morph) {
        for (const auto& option : {"strategy","policy","input-policy","strength","seed","indices","params"}) {
            if (!a.has(option)) continue;
            const std::string field=std::string(option)=="input-policy"?"input_policy":option;
            auto& op = request.value()["morph"];
            if (op.isNull()) op = Json::object();
            if (!op.isObject() || op.contains(field)) return fail(2, "Conflicting Morph option");
            if (field == "strategy") op[field] = a.get(option);
            else {
                auto v = Json::parse(field == "indices" ? "[" + a.get(option) + "]" : a.get(option), limits);
                if (!v) return fail(2, std::string("Invalid --")+field);
                op[field] = v.value();
            }
        }
    }
    if (a.has("base")) {
        if (request.value().contains("source")) return fail(2, "choose --base or inline source");
        auto base = readText(a.get("base"), 262144);
        if (!base) return fail(3, base.error().message);
        request.value()["source"] = base.value();
    }
    if (a.has("legacy-reader")) request.value()["legacy_reader"] = true;  // MG-3683 amendment 001
    if (a.has("track") && !a.has("notes-from-midi")) return fail(2, "--track requires --notes-from-midi");
    if (a.has("empty")) {  // MG-3673: an explicit empty TAKE; it replaces the extraction's notes, never MIDI notes
        if (a.has("notes-from-midi") || request.value().contains("empty"))
            return fail(2, "--empty takes no --notes-from-midi and no empty field in the request");
        request.value()["empty"] = true;
        request.value()["notes"] = JsonArray{};
    }
    if (a.has("notes-from-midi")) {
        if (request.value().contains("notes")) return fail(2, "choose either JSON notes or --notes-from-midi");
        const auto bytes = midi::readMidiFile(a.get("notes-from-midi"));
        if (!bytes) return fail(3, bytes.error().message);
        const auto smf = midi::readSmf(bytes.value());
        if (!smf || smf->division != 480) return fail(4, "expected a readable 480 PPQ MIDI file");
        midi::ImportReport report;
        const auto imported = midi::smfToComposition(smf.value(), report);
        if (!imported || report.unmatchedNoteOffs || report.danglingNoteOns)
            return fail(4, "MIDI import failed or contains unpaired notes");
        const Track* selected = nullptr;
        for (const auto& t : imported->tracks) {
            if (t.notes.empty() || (a.has("track") && t.name != a.get("track"))) continue;
            if (selected) return fail(5, "select one unique sounding MIDI track with --track");
            selected = &t;
        }
        if (!selected) return fail(5, "no matching sounding track");
        if (selected->notes.size() > 4096) return fail(5, "a TAKE holds at most 4096 notes");
        JsonArray notes;
        for (const auto& n : selected->notes)
            notes.emplace_back(JsonObject{{"start",n.start},{"duration",n.duration},{"pitch",n.pitch},{"velocity",n.velocity}});
        request.value()["notes"] = std::move(notes);
    }
    for (const std::string option : {"transpose", "transpose-degrees", "pitch-range", "note-indices"}) {
        if (!a.has(option)) continue;
        auto key = option;
        std::replace(key.begin(), key.end(), '-', '_');
        if (request->contains(key)) return fail(2, "Duplicate pitch edit field: " + key);
        const auto rawValue = a.get(option);
        const auto value = Json::parse(option == "pitch-range" || option == "note-indices" ? "[" + rawValue + "]" : rawValue, limits);
        if (!value) return fail(2, "Invalid number or comma-separated list for --" + option);
        request.value()[key] = value.value();
    }
    // MG-3752, MG-4141: the writer's edit path keeps the parent's bytes for an edit that adds and removes no note
    // (unchanged: true, receipt and trace naming them) and lists new register overlaps; the note is printed from that list.
    auto result = morph ? chart::morphChartEdit(request.value()) : chart::writeChartEdit(request.value());
    if (!result) return fail(5, "[" + result.error().code + "] " + result.error().message);
    const Json& seen = result.value();  // reads through a const view add no null members
    if (seen["register_overlaps"].isArray())
        for (const auto& o : seen["register_overlaps"].asArray()) {
            const auto& bars = o["bars"].asArray();
            std::cerr << "note: after this edit " << o["lane"].asString() << " shares its register with " << o["with"].asString()
                      << " in bar " << bars.front().asInt();
            if (bars.size() > 1) std::cerr << " and " << bars.size() - 1 << " more bar" << (bars.size() > 2 ? "s" : "");
            std::cerr << '\n';
        }
    if (morph && a.has("approve-sha256") && (!a.has("out") || a.get("approve-sha256") != result.value()["source_sha256"].asString()))
        return fail(5, "Approval must match the preview source_sha256 and name a new output");
    if (morph && a.has("out") && (a.has("lane") || result->contains("input_policy") || result->contains("policy") || a.has("approve-sha256"))) {
        if (!a.has("approve-sha256")) return fail(5, "Preview without --out and approve the returned source_sha256");
        if (std::filesystem::exists(a.get("out"))) return fail(5, "Choose an unused proposal path");
    }
    if (a.has("out")) {
        const auto path = a.get("out");
        if (const auto why = fileClash(path, {input, a.get("base"), a.get("notes-from-midi")}, "choose a separate proposal path"); !why.empty()) return fail(2, why);
        const auto text = result.value()["source"].asString();
        if (auto st = midi::writeFileAtomic(path, {text.begin(), text.end()}); !st) return fail(3, st.error().message);
    }
    printEditResult(result.value(), a);
    return 0;
}

// MG-3714: midigenesis chart-import FILE.mid --out SONG.mgchart [--dialect funk|industrial] [--report REPORT.json]
int cmdChartImport(const Args& a) {
    if (a.positional.size() != 1 || a.get("out").empty()) return fail(2, "chart-import needs FILE.mid --out SONG.mgchart [--dialect funk|industrial] [--report REPORT.json]");
    const auto& path = a.positional.front();
    chart::ImportOptions options;
    if (a.has("dialect")) {
        const auto d = chart::dialectFromName(a.get("dialect"));
        if (!d) return fail(2, "--dialect is funk or industrial");
        options.dialect = *d;
    }
    std::string clash = fileClash(a.get("out"), {path}, "--out and --report need their own files");
    if (clash.empty() && a.has("report")) clash = fileClash(a.get("report"), {path, a.get("out")}, "--out and --report need their own files");
    if (!clash.empty()) return fail(2, clash);
    const auto bytes = midi::readMidiFile(path);
    if (!bytes) return fail(3, bytes.error().message);
    const auto result = chart::importMidi(bytes.value(), options);
    const std::string report = result.report.dump() + "\n";
    std::cout << report;
    if (!result.ok()) {
        std::cerr << result.refusalCode << ": " << result.refusalMessage << "\n";
        return 4;
    }
    // MG-3728: a lane chosen by order (no lane name, no fitting program) is a warning, not a refusal.
    for (const auto& d : result.report["diagnostics"].asArray())
        if (d["code"].asString() == "chart.import.lane_by_order")
            std::cerr << "warning: chart.import.lane_by_order: " << d["count"].asInt()
                      << " part(s) took a lane by order (no lane name, no fitting program)\n";
        else if (d["code"].asString() == "chart.import.names_changed")  // MG-4869
            std::cerr << "warning: chart.import.names_changed: " << d["count"].asInt() << " name(s) changed to fit a chart; the report lists them\n";
        else if (d["code"].asString() == "chart.import.text_unreadable")  // MG-4869
            std::cerr << "warning: chart.import.text_unreadable: " << d["count"].asInt()
                      << " name(s) seem to be in the Japanese encoding Shift JIS, which is not read\n";
    if (!result.leftOutTracks.empty()) std::cerr << "warning: chart.import.tracks_left_out: " << result.leftOutTracks << "\n";  // MG-4264
    std::vector<FileToWrite> files{{a.get("out"), result.chart}};  // MG-4846: written together or not at all
    if (a.has("report")) files.push_back({a.get("report"), report});
    if (const auto st = writeFilesTogether(files); !st) return fail(6, withFileNames(st.error(), files));
    return 0;
}

int cmdChartMidiExport(const Args& a) {
    const auto dialect = chart::dialectFromName(a.get("dialect"));
    const bool preflight=a.has("reader-check");
    if (a.positional.size() != 1 || !dialect || (preflight ? a.has("out") : a.get("out").empty()) ||
        a.opts.size() != (a.has("credit") ? 3u : 2u) + (a.has("occurrences") ? 1u : 0u) + (a.has("lineage-sidecar") ? 1u : 0u) +
                             (a.has("lineage-trace") ? 1u : 0u) + (a.has("legacy-reader") ? 1u : 0u) +
                             (a.has("strict-warnings") ? 1u : 0u) + (a.has("sound-programs") ? 1u : 0u) + (a.has("keymap") ? 1u : 0u) +
                             (a.has("kit") ? 1u : 0u) ||
        (a.has("kit") && !a.has("keymap")) || (preflight && a.has("keymap")) ||
        (preflight && a.has("occurrences")) || a.has("lineage-sidecar") != a.has("lineage-trace") ||
        (a.has("lineage-sidecar") && !a.has("occurrences")))
        return fail(2, "chart export needs FILE --dialect funk|industrial --out FILE.mid [--credit TEXT] [--occurrences FILE.json "
                       "[--lineage-sidecar PREV.json --lineage-trace TRACE.json]] [--legacy-reader] [--strict-warnings] [--sound-programs] [--keymap MAP.json [--kit KITFILE]]");
    const auto& path = a.positional.front();
    auto source = readText(path, 16u * 1024u * 1024u);  // MG-3714: imported songs (was 256 KiB)
    if (!source) return fail(3, source.error().message);
    chart::ExpandOptions options;
    // A standalone chart has no archival writer or build date to attribute.
    options.credit = a.get("credit", "MG Chart");
    if (options.credit.empty()) return fail(2, "--credit needs nonempty text");
    // MG-3747: the export writes the chart's SOUND programs; --reader-check keeps the reader's program-free bytes.
    // MG-3747 (lead decision): SOUND programs are written on request. Default-on would change the bytes that the factory,
    // suggest batch and the review scripts use as each chart's MIDI identity; that flip waits for a follow-up.
    const bool programsOff = !a.has("sound-programs");
    options.soundPrograms = !programsOff && !preflight;
    auto result = chart::compileChart(source.value(), *dialect, options);
    if (!result) return fail(4, result.error().message);
    // MG-3620: reader diagnostics on standard error as "<severity> <code>: line N: ..."; they never change the MIDI or a
    // warning's exit code. An MG-3620 error replaces the generic refusal text of its line.
    const auto diags = chart::readerDiagnostics(result.value().doc);
    std::size_t warnings = 0;  // MG-3742: the warning lines printed below
    for (const auto& d : diags)
        if (d.severity != chart::Severity::Error) {
            std::cerr << (chart::isUnplayedControlCode(d.code) ? chart::placedLine(result.value().song, result.value().doc, d) : chart::diagnosticLine(d)) << "\n";  // MG-4575
            if (d.severity == chart::Severity::Warning) ++warnings;
        }
    // MG-3683 amendment 001: --legacy-reader reads as chart analyze does: a reader error is reported as tolerated and the
    // MIDI is still written; only a fatal reading refuses. The tolerated count is named on standard error and in the
    // --reader-check report. Without the flag nothing changes.
    const bool legacy = a.has("legacy-reader");
    std::size_t tolerated = 0;
    if (legacy && !result.value().doc.fatal.empty()) return fail(4, "the chart cannot be read: " + result.value().doc.fatal);
    for (const auto& problem : result.value().doc.problems) {
        if (legacy && problem.severity == chart::Severity::Error) {
            ++tolerated;
            std::cerr << "tolerated (legacy reader): " << problem.text() << "\n";
            ++warnings;  // MG-3742: a tolerated error counts as a warning
            continue;
        }
        if (problem.severity == chart::Severity::Error) {
            for (const auto& d : diags)
                if (d.severity == chart::Severity::Error && !problem.songLevel && d.span.line == problem.span.line) {
                    std::cerr << chart::diagnosticLine(d) << "\n";
                    return 4;
                }
            return fail(4, problem.text());
        }
        if (problem.code == "chart.count.bar_steps") std::cerr << "warning " << problem.code << ": ";  // MG-4253: a filled drum row
        std::cerr << problem.text() << "\n";
        if (problem.severity == chart::Severity::Warning) ++warnings;
    }
    if (result.value().smf.empty()) return fail(5, "chart contains no sounding notes");
    if (legacy)
        std::cerr << "reader: legacy (MG-3683/001), tolerated_errors=" << tolerated << "\n";
    // MG-3747: the programs written, and one warning per MIDI channel whose tracks were given different programs.
    std::size_t programs = 0;
    if (!preflight) {
        std::string list;
        std::map<int, const chart::BuiltLane*> firstOn;
        std::set<int> warned;
        for (const auto& lane : result.value().song.lanes) {
            if (!lane.program) continue;
            ++programs;
            list += (list.empty() ? "" : "; ") + lane.info.trackName + "=" + std::to_string(*lane.program);
            const int ch = lane.info.channel;
            auto [it, fresh] = firstOn.emplace(ch, &lane);
            if (!fresh && *it->second->program != *lane.program && warned.insert(ch).second) {
                std::cerr << "warning chart.sound.shared_channel: tracks " << it->second->info.trackName << " and " << lane.info.trackName
                          << " share channel " << ch + 1 << " with programs " << *it->second->program << " and " << *lane.program
                          << "; a player uses one program per channel\n";
                ++warnings;
            }
        }
        if (!list.empty()) std::cerr << "programs: " << list << "\n";
    }
    // MG-3742: authored controls the MIDI never plays, counted once each; --strict-warnings refuses before any write.
    const auto unplayed = chart::unplayedControls(diags);
    if (a.has("strict-warnings") && warnings > 0)
        return fail(5, "--strict-warnings: " + std::to_string(warnings) + " warning(s), " + std::to_string(unplayed.size()) +
                           " unplayed authored control(s); nothing written");
    if (preflight) {
        Json report=reviewReader(result.value().doc);
        if (legacy) report["reader"] = JsonObject{{"mode", "legacy"}, {"amendment", "MG-3683/001"}, {"tolerated_errors", static_cast<std::int64_t>(tolerated)}};
        report["source_sha256"]=sha256Hex(source.value());
        report["midi_sha256"]=sha256Hex(result.value().smf);
        std::cout<<report.dump()<<'\n';
        return 0;
    }
    analysis::ranges::KitInput kit;  // MG-4576: read before anything is written, so a bad map refuses the export
    if (const int bad = readKitInput(a.opts, kit); bad != 0) return bad;
    // MG-3677: the occurrence sidecar is built before anything is written, so a refused lineage writes nothing.
    std::string sidecar;
    if (a.has("occurrences")) {
        if (const auto why = fileClash(a.get("occurrences"), {a.get("out"), path}, "--occurrences needs its own file"); !why.empty()) return fail(2, why);
        std::optional<chart::Lineage> lineage;
        if (a.has("lineage-sidecar")) {
            chart::Lineage l;
            auto prev = readText(a.get("lineage-sidecar"), 64 * 1024 * 1024);
            if (!prev) return fail(3, prev.error().message);
            auto trace = readText(a.get("lineage-trace"), 64 * 1024 * 1024);
            if (!trace) return fail(3, trace.error().message);
            auto pj = Json::parse(prev.value());
            auto tj = Json::parse(trace.value());
            if (!pj || !tj) return fail(3, "a lineage file is not JSON");
            auto traces = chart::tracesOf(tj.value());
            if (!traces) return fail(5, "[" + traces.error().code + "] " + traces.error().message);
            l.previous = pj.value();
            l.previousText = prev.value();
            l.traces = traces.value();
            l.traceText = trace.value();
            lineage = std::move(l);
        }
        auto side = chart::occurrenceSidecar(result.value(), source.value(), *dialect, lineage);
        if (!side) return fail(5, "[" + side.error().code + "] " + side.error().message);
        sidecar = side.value().dump() + "\n";
    }
    const auto& smf = result.value().smf;
    std::vector<FileToWrite> files{{a.get("out"), std::string(smf.begin(), smf.end())}};  // MG-4846: written together or not at all
    if (!sidecar.empty()) files.push_back({a.get("occurrences"), sidecar});
    if (const auto st = writeFilesTogether(files); !st) return fail(6, withFileNames(st.error(), files));
    // MG-4575, MG-4576: after the last refusal and outside the warning count. A clean export without a key map prints nothing.
    for (const auto& w : analysis::songWarnings(result.value().song, result.value().doc)) std::cerr << chart::warningLine(w) << "\n";
    const auto ranges = analysis::ranges::checkRanges(result.value().song, result.value().doc, kit);
    if (!ranges.findings.empty() || a.has("keymap"))
        for (const auto& row : analysis::ranges::rangeLines(ranges)) std::cerr << row << "\n";
    std::cout << "midi-export: warnings=" << warnings << " unplayed_controls=" << unplayed.size();  // MG-3742
    if (!unplayed.empty()) {
        std::string per;
        for (const auto& code : chart::unplayedControlCodes()) {
            const auto n = std::count_if(unplayed.begin(), unplayed.end(), [&](const chart::Diagnostic& d) { return d.code == code; });
            if (n > 0) per += (per.empty() ? "" : " ") + code + "=" + std::to_string(n);
        }
        std::cout << " (" << per << ")";
    }
    std::cout << " programs=" << programs;  // MG-3747
    std::cout << "\n";
    return 0;
}

// MG-3677: `midigenesis occurrences join --trace T --before A --after B [--out F]`.
// MG-3687: comma-separated ids ("" entries refused by the caller's checks).
std::vector<std::string> commaList(const std::string& v) {
    std::vector<std::string> out;
    std::size_t start = 0;
    while (true) {
        const auto k = v.find(',', start);
        out.push_back(v.substr(start, k == std::string::npos ? std::string::npos : k - start));
        if (k == std::string::npos) return out;
        start = k + 1;
    }
}

int writeOrPrint(const Args& a, const Json& j) {
    if (!a.has("out")) {
        std::cout << cli::jsonLines(j);  // MG-4144
        return 0;
    }
    if (std::filesystem::exists(pathFromUtf8(a.get("out")))) return fail(3, "--out exists: " + a.get("out"));
    if (auto st = writeTextAtomic(a.get("out"), j.dump() + "\n", false); !st) return fail(3, st.error().message);
    return 0;
}

Result<std::pair<std::string, Json>> readJsonFile(const std::string& path, const char* what) {
    auto t = readText(path, 64 * 1024 * 1024);
    if (!t) return Result<std::pair<std::string, Json>>::fail("io", t.error().message);
    auto j = Json::parse(t.value());
    if (!j) return Result<std::pair<std::string, Json>>::fail("io", std::string("--") + what + " is not JSON");
    return std::make_pair(t.value(), j.value());
}

// MG-3748: midi_id -> 1-based onset bar of the export the sidecar describes (its SHA-256 must match midi_sha256).
Result<std::map<std::string, int>> sidecarBars(const Json& sidecar, const std::string& path) {
    using R = Result<std::map<std::string, int>>;
    const auto bytes = midi::readMidiFile(path);
    if (!bytes) return R::fail("io", bytes.error().message);
    const std::string text(bytes.value().begin(), bytes.value().end());
    if (sha256Hex(text) != sidecar["midi_sha256"].asString())
        return R::fail("chart.lock.selector", "--midi " + path + " is not the export the sidecar describes (its SHA-256 differs from midi_sha256)");
    const auto events = midi::noteEvents(bytes.value());
    const auto smf = midi::readSmf(bytes.value());
    if (!events || !smf) return R::fail("chart.lock.selector", "--midi " + path + " is not a readable MIDI file");
    midi::ImportReport report;
    const auto song = midi::smfToComposition(smf.value(), report);
    if (!song) return R::fail("chart.lock.selector", "--midi " + path + " is not a readable MIDI file");
    std::map<std::string, int> bars;
    for (const auto& e : events.value()) bars[e.id] = song->timeMap.tickToBar(e.onset).bar + 1;
    return bars;
}

int cmdOccurrenceLock(const Args& a) {
    const bool anchored = a.has("anchors") || a.has("phrase");
    if (a.positional.size() != 1 || a.get("sidecar").empty() || a.get("lead").empty() || a.get("hook").empty() ||
        a.get("out").empty() || (anchored && (a.get("anchors").empty() || a.get("phrase").empty())) ||
        (a.has("midi") && a.get("midi").empty()) || a.opts.size() != (anchored ? 6u : 4u) + (a.has("midi") ? 1u : 0u))
        return fail(2, "occurrences lock --sidecar SIDECAR.json --lead LANE --hook ITEM[,ITEM...] [--midi EXPORT.mid] [--anchors FILE.json --phrase ID[,ID...]] --out LOCK.json");
    if (std::filesystem::exists(pathFromUtf8(a.get("out")))) return fail(3, "--out exists: " + a.get("out"));
    auto side = readJsonFile(a.get("sidecar"), "sidecar");
    if (!side) return fail(3, side.error().message);
    const auto lead = chart::resolveSidecarLane(side.value().second, a.get("lead"));  // MG-3748: a lane code or a track name
    if (!lead) return fail(lead.error().code == "chart.lock.lane" ? 2 : 5, "[" + lead.error().code + "] " + lead.error().message);
    std::optional<std::map<std::string, int>> bars;
    if (a.has("midi")) {
        auto b = sidecarBars(side.value().second, a.get("midi"));
        if (!b) return fail(b.error().code == "io" ? 3 : 2, b.error().message);
        bars = std::move(b).take();
    }
    const auto hooks = chart::selectHooks(side.value().second, lead.value(), commaList(a.get("hook")), bars ? &*bars : nullptr);
    if (!hooks) return fail(2, "[" + hooks.error().code + "] " + hooks.error().message);
    std::optional<chart::LockAnchors> link;
    if (anchored) {
        auto an = readJsonFile(a.get("anchors"), "anchors");
        if (!an) return fail(3, an.error().message);
        link = chart::LockAnchors{an.value().second, an.value().first, commaList(a.get("phrase"))};
    }
    auto lock = chart::makeLock(side.value().second, side.value().first, lead.value(), hooks.value(), link);
    if (!lock) return fail(5, "[" + lock.error().code + "] " + lock.error().message);
    return writeOrPrint(a, lock.value());
}

// MG-3748: occurrences list --sidecar S [--lane L] [--midi M]: one line per row, then the count.
int cmdOccurrenceList(const Args& a) {
    if (a.positional.size() != 1 || a.get("sidecar").empty() || (a.has("lane") && a.get("lane").empty()) ||
        (a.has("midi") && a.get("midi").empty()) || a.opts.size() != 1u + (a.has("lane") ? 1u : 0u) + (a.has("midi") ? 1u : 0u))
        return fail(2, "occurrences list --sidecar SIDECAR.json [--lane LANE] [--midi EXPORT.mid]");
    auto side = readJsonFile(a.get("sidecar"), "sidecar");
    if (!side) return fail(3, side.error().message);
    const Json& sidecar = side.value().second;
    std::string lane;
    if (a.has("lane")) {
        const auto r = chart::resolveSidecarLane(sidecar, a.get("lane"));
        if (!r) return fail(r.error().code == "chart.lock.lane" ? 2 : 5, "[" + r.error().code + "] " + r.error().message);
        lane = r.value();
    } else if (sidecar["schema"].asString() != chart::kOccurrencesSchema || !sidecar["rows"].isArray()) {
        return fail(5, "[chart.lock.invalid] not an mg.export.occurrences/1 sidecar");
    }
    std::optional<std::map<std::string, int>> bars;
    if (a.has("midi")) {
        auto b = sidecarBars(sidecar, a.get("midi"));
        if (!b) return fail(b.error().code == "io" ? 3 : 2, b.error().message);
        bars = std::move(b).take();
    }
    const auto selectors = chart::rowSelectors(sidecar);
    std::size_t n = 0, k = 0;
    for (const auto& r : sidecar["rows"].asArray()) {
        const auto& sel = selectors[k++];
        if (!lane.empty() && r["lane"].asString() != lane) continue;
        ++n;
        std::string bar = "-";
        if (bars)
            if (auto it = bars->find(r["midi_id"].asString()); it != bars->end()) bar = std::to_string(it->second);
        std::cout << (r["logical_id"].isString() ? r["logical_id"].asString() : "-") << '\t' << r["lane"].asString() << '\t'
                  << (sel.empty() ? "-" : sel) << '\t' << bar << '\n';
    }
    std::cout << n << " notes\n";
    return 0;
}

int cmdOccurrenceLockCheck(const Args& a) {
    if (a.positional.size() != 1 || a.get("lock").empty() || a.get("join").empty() || a.opts.size() != (a.has("out") ? 3u : 2u))
        return fail(2, "occurrences lock-check --lock LOCK.json --join JOIN.json [--out FILE.json]");
    auto lock = readJsonFile(a.get("lock"), "lock");
    if (!lock) return fail(3, lock.error().message);
    auto join = readJsonFile(a.get("join"), "join");
    if (!join) return fail(3, join.error().message);
    std::vector<Json> joins;
    if (join.value().second.isArray())
        for (const auto& j : join.value().second.asArray()) joins.push_back(j);
    else
        joins.push_back(join.value().second);
    auto check = chart::checkLock(lock.value().second, lock.value().first, joins);
    if (!check) return fail(5, "[" + check.error().code + "] " + check.error().message);
    if (const int rc = writeOrPrint(a, check.value()); rc != 0) return rc;
    if (check.value()["status"].asString() == "pass") return 0;
    std::string ids;
    for (const auto& c : check.value()["changed"].asArray())
        ids += (ids.empty() ? "" : ", ") + c["logical_id"].asString() + " (" + c["kind"].asString() + ")";
    std::cerr << "[" << check.value()["code"].asString() << "] "
              << (ids.empty() ? std::string("the joins do not continue the lock's sidecar") : "locked occurrences changed: " + ids) << "\n";
    return 5;
}

// MG-3718: `occurrences join --by-position --before A --after B --before-midi A.mid --after-midi B.mid [--out F]`.
int cmdOccurrenceJoinByPosition(const Args& a) {
    if (a.positional.size() != 1 || a.get("before").empty() || a.get("after").empty() || a.get("before-midi").empty() ||
        a.get("after-midi").empty() || a.has("trace") || a.opts.size() != (a.has("out") ? 6u : 5u))
        return fail(2, "occurrences join --by-position --before SIDECAR.json --after SIDECAR.json --before-midi A.mid --after-midi B.mid [--out FILE.json]");
    if (a.has("out") && std::filesystem::exists(pathFromUtf8(a.get("out")))) return fail(3, "--out exists: " + a.get("out"));
    auto before = readJsonFile(a.get("before"), "before");
    if (!before) return fail(3, before.error().message);
    auto after = readJsonFile(a.get("after"), "after");
    if (!after) return fail(3, after.error().message);
    auto bm = midi::readFileBytes(a.get("before-midi"));
    if (!bm) return fail(3, bm.error().message);
    auto am = midi::readFileBytes(a.get("after-midi"));
    if (!am) return fail(3, am.error().message);
    auto joined = chart::joinByPosition(before.value().second, before.value().first, bm.value(), after.value().second,
                                        after.value().first, am.value());
    if (!joined) return fail(5, "[" + joined.error().code + "] " + joined.error().message);
    return writeOrPrint(a, joined.value());
}

int cmdOccurrences(const Args& a) {
    if (a.positional.size() == 1 && a.positional[0] == "lock") return cmdOccurrenceLock(a);
    if (a.positional.size() == 1 && a.positional[0] == "lock-check") return cmdOccurrenceLockCheck(a);
    if (a.positional.size() == 1 && a.positional[0] == "list") return cmdOccurrenceList(a);
    if (a.positional.size() == 1 && a.positional[0] == "join" && a.has("by-position")) return cmdOccurrenceJoinByPosition(a);
    if (a.positional.size() != 1 || a.positional[0] != "join" || a.get("trace").empty() || a.get("before").empty() ||
        a.get("after").empty() || a.opts.size() != (a.has("out") ? 4u : 3u))
        return fail(2, "occurrences join --trace TRACE.json --before SIDECAR.json --after SIDECAR.json [--out FILE.json]");
    std::string text[3];
    Json json[3];
    const char* keys[3] = {"trace", "before", "after"};
    for (int i = 0; i < 3; ++i) {
        auto t = readText(a.get(keys[i]), 64 * 1024 * 1024);
        if (!t) return fail(3, t.error().message);
        auto j = Json::parse(t.value());
        if (!j) return fail(3, std::string("--") + keys[i] + " is not JSON");
        text[i] = t.value();
        json[i] = j.value();
    }
    auto traces = chart::tracesOf(json[0]);
    if (!traces) return fail(5, "[" + traces.error().code + "] " + traces.error().message);
    auto joined = chart::joinTrace(traces.value(), text[0], json[1], text[1], json[2], text[2]);
    if (!joined) return fail(5, "[" + joined.error().code + "] " + joined.error().message);
    if (!a.has("out")) {
        std::cout << cli::jsonLines(joined.value());  // MG-4144
        return 0;
    }
    if (auto st = writeTextAtomic(a.get("out"), joined.value().dump() + "\n", false); !st) return fail(6, st.error().message);
    return 0;
}

// MG-1528 (CAP-0173 AC-7): the studio's guided export on the command line. The questions are
// exporter::assistantQuestions() (the dialog's check boxes, in order); the answers come from standard input only.
int cmdExportGuided(const Args& a) {
    if (a.positional.size() != 1 || a.get("dir").empty()) return usage();
    auto loaded = loadToWrite(a.positional[0]);
    if (!loaded) return fail(loaded.error().code.rfind("io.", 0) == 0 ? 3 : 4, loaded.error().message);
    const Composition& c = loaded.value();
    // One answer: y/yes/n/no (any case) or empty for the default; end of input is the default. 0 no, 1 yes, -1 refused 3 times.
    auto ask = [](const std::string& prompt, bool def) -> int {
        for (int attempt = 0; attempt < 3; ++attempt) {
            std::cout << prompt << (def ? " [Y/n] " : " [y/N] ") << std::flush;
            std::string line;
            if (!std::getline(std::cin, line)) {
                std::cout << "\n";
                return def ? 1 : 0;
            }
            if (!line.empty() && line.back() == '\r') line.pop_back();
            std::string l;
            for (char ch : line) l += static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            if (l.empty()) return def ? 1 : 0;
            if (l == "y" || l == "yes") return 1;
            if (l == "n" || l == "no") return 0;
            std::cout << "please answer y or n\n";
        }
        return -1;
    };
    exporter::AssistantChoice choice;
    const bool sections = !exporter::sectionClips(c).empty();
    for (const auto& q : exporter::assistantQuestions()) {
        const int yes = ask(q.text + "?", q.defaultYes);
        if (yes < 0) return fail(2, "no valid answer to: " + q.text);
        bool on = yes == 1;
        if (q.key == "sectionClips" && !sections) {  // the studio greys this box out
            std::cout << "The song has no sections.\n";
            on = false;
        }
        exporter::setAssistantAnswer(choice, q.key, on);
    }
    const std::string defName = exporter::safeFileName(c.title.empty() ? std::string("Untitled") : c.title);
    std::cout << "Name [" << defName << "]: " << std::flush;
    std::string name;
    if (!std::getline(std::cin, name)) name.clear();
    if (!name.empty() && name.back() == '\r') name.pop_back();
    while (!name.empty() && std::isspace(static_cast<unsigned char>(name.front()))) name.erase(name.begin());
    while (!name.empty() && std::isspace(static_cast<unsigned char>(name.back()))) name.pop_back();
    choice.name = name;
    if (!choice.songMidi && !choice.trackMidi && !choice.stemMetadata && !choice.audioPreviews && !choice.sectionClips) {
        std::cerr << "Nothing is selected to export.\n";
        return 1;
    }
    auto plan = exporter::planAssistantExport(c, a.get("dir"), choice);
    if (!plan) return fail(1, plan.error().code + ": " + plan.error().message);
    for (const auto& f : plan.value().files) std::cout << (f.exists ? "will replace " : "will write ") << f.relative << "\n";
    bool asked = false, declined = false;
    auto confirm = [&](const std::vector<std::string>& existing) {
        asked = true;
        const int yes = ask("Replace " + std::to_string(existing.size()) + " existing files?", false);
        declined = yes != 1;
        return yes == 1;
    };
    auto r = exporter::runAssistantExport(c, a.get("dir"), choice, confirm, nullptr, &plan.value());
    if (!r) return fail(1, r.error().code + ": " + r.error().message);
    if (r.value().cancelled || (asked && declined)) {
        std::cout << "cancelled: nothing was written\n";
        return 1;
    }
    for (const auto& w : r.value().written) std::cout << "wrote " << w << "\n";
    if (!r.value().audioError.empty()) std::cout << "audio: " << r.value().audioError << "\n";
    return 0;
}

int cmdMidiExport(const Args& a) {
    if (a.has("dialect") || a.has("out") || a.has("credit") || a.has("reader-check") || a.has("occurrences") || a.has("keymap") || a.has("kit")) return cmdChartMidiExport(a);
    if (a.positional.size() != 1 || (!a.has("dir") && !a.has("preview"))) return usage();
    if (a.has("preview") && (a.has("dir") || a.has("name"))) return fail(2, "--preview writes nothing, so it goes without --dir and --name");
    for (const char* k : {"name", "articulations", "lanes", "clips"})
        if (a.has(k) && a.get(k).empty()) return usage();
    auto c = loadToWrite(a.positional[0]);
    // MG-878: a file that cannot be read is I/O (3), as in analyze; a file that is read but is no song stays 4.
    if (!c) return fail(c.error().code.rfind("io.", 0) == 0 ? 3 : 4, c.error().message);
    exporter::ProductionOptions o;
    const int ppq = c.value().timeMap.ppq();
    const std::string art = a.get("articulations", "none");
    const auto builtins = exporter::builtinArticulationProfiles();
    if (std::find(builtins.begin(), builtins.end(), art) != builtins.end() || art.find_first_of("/\\.") == std::string::npos) {
        auto m = exporter::builtinArticulationMap(art, ppq);
        if (!m) return fail(5, "[" + m.error().code + "] " + m.error().message);
        o.articulation = m.value();
    } else {
        auto text = readText(art, exporter::kMaxProductionJsonBytes + 1);
        if (!text) return fail(3, "[" + text.error().code + "] " + text.error().message);
        auto m = exporter::parseArticulationMap(text.value(), ppq);
        if (!m) return fail(5, "[" + m.error().code + "] " + m.error().message);
        o.articulation = m.value();
    }
    if (a.has("lanes")) {
        auto text = readText(a.get("lanes"), exporter::kMaxProductionJsonBytes + 1);
        if (!text) return fail(3, "[" + text.error().code + "] " + text.error().message);
        auto lanes = exporter::parseControllerLanes(text.value(), c.value());
        if (!lanes) return fail(5, "[" + lanes.error().code + "] " + lanes.error().message);
        o.lanes = lanes.value();
    }
    o.excludeMuted = a.has("exclude-muted");
    o.programChanges = !a.has("no-program-changes");  // MG-2246
    o.songMarks = a.has("song-marks");                // MG-1527
    o.planMarks = a.has("plan-marks");                // MG-2723
    o.createFolders = true;  // MG-1520: as `export` does
    o.name = a.get("name");
    if (a.has("clips")) {  // MG-3555
        auto clips = exporter::parseClips(a.get("clips"), c.value());
        if (!clips) return fail(clips.error().code == "production.clip_text" ? 2 : 5, "[" + clips.error().code + "] " + clips.error().message);
        o.clips = std::move(clips).take();
    }
    if (a.has("preview")) {  // MG-1431: the same checks, no file
        const auto text = exporter::articulationPreview(c.value(), o);
        if (!text) return fail(5, "[" + text.error().code + "] " + text.error().message);
        const auto clips = exporter::clipPreview(c.value(), o);  // nothing without --clips
        if (!clips) return fail(5, "[" + clips.error().code + "] " + clips.error().message);
        std::cout << text.value() << clips.value();
        return 0;
    }
    auto r = exporter::exportProductionMidi(c.value(), a.get("dir"), o);
    if (!r) {
        const auto& code = r.error().code;
        int exitCode = (code == "production.exists" || code == "production.no_parent" || code == "production.io" || code.rfind("io.", 0) == 0) ? 3 : 5;
        return fail(exitCode, "[" + code + "] " + r.error().message);
    }
    const auto& v = r.value();
    exporter::printMidiExportReport(std::cerr, v.files.empty() ? std::string() : v.files.front(), v.midiReport);  // MG-830
    for (const auto& line : v.bendsCentred) std::cout << "midi_bend_centred: " << line << "\n";  // MG-2112
    for (const auto& w : v.dawWarnings) std::cout << "daw_warning: " << w << "\n";  // MG-2318
    for (const auto& n : exporter::exportNotices()) std::cout << "notice: " << n.code << ": " << n.text << "\n";  // MG-2120
    // MG-4195: each muted part, and whether it is in the MIDI files (a .mid input has no mute flag, so no line).
    for (const auto& l : exporter::mutedPartLines(c.value(), o.excludeMuted)) std::cout << "muted_part: " << l << "\n";
    std::cout << "midi-export " << v.directory << " stems=" << v.stems << " excluded=" << v.excluded << " keyswitches=" << v.keyswitches
              << " lane_events=" << v.laneEvents << " song_sha256=" << v.songSha256;
    if (!o.clips.empty()) std::cout << " clips=" << v.clips.size();
    std::cout << "\n";
    return 0;
}

// MG-3497: one additive drum request under two groupings (for example 3+2+2 and 2+2+3 in 7/8), compared role by
// role: the stated places, the places read from the notes, the counts read from the notes, and the roles that differ.
// MG-3754: audits a delivery folder against a manifest (export/delivery_audit.h); read-only.
int cmdDeliveryAudit(const Args& a) {
    if (a.positional.size() != 1 || !a.has("manifest")) return fail(2, "usage: midigenesis delivery-audit DIR --manifest MANIFEST.tsv [--json]");
    const std::string dir = a.positional[0], manifest = a.get("manifest");
    for (const auto& p : {dir, manifest})
        if (auto g = analysis::corpus::holdoutGuard(p); !g.ok()) return fail(7, g.error().message);
    auto bytes = midi::readFileBytes(manifest, 16u * 1024u * 1024u);
    if (!bytes.ok()) return fail(3, "cannot read manifest '" + manifest + "': " + bytes.error().message);
    auto entries = exporter::parseDeliveryManifest(std::string(bytes.value().begin(), bytes.value().end()));
    if (!entries.ok()) return fail(2, entries.error().message);
    auto audit = exporter::auditDelivery(dir, entries.value(), manifest);
    if (!audit.ok()) return fail(3, audit.error().message);
    if (a.has("json")) std::cout << audit.value().json().dump() << "\n";
    else std::cout << audit.value().text();
    return audit.value().findings.empty() ? 0 : 5;
}

int cmdAdditiveCompare(const Args& a) {
    auto groups = [](const std::string& text) -> std::optional<std::vector<int>> {
        std::vector<int> g;
        std::stringstream ss(text);
        std::string item;
        while (std::getline(ss, item, '+')) {
            if (item.empty() || item.find_first_not_of("0123456789") != std::string::npos || item.size() > 2) return std::nullopt;
            g.push_back(std::stoi(item));
        }
        if (g.empty()) return std::nullopt;
        return g;
    };
    if (!a.has("groups") || !a.has("with")) return fail(2, "additive-compare needs --groups A+B+C and --with D+E+F");
    auto ga = groups(a.get("groups")), gb = groups(a.get("with"));
    if (!ga || !gb) return fail(5, "[additive.bad_groups] groups are whole numbers joined by '+', for example 3+2+2");
    int sa = 0, sb = 0;
    for (int g : *ga) sa += g;
    for (int g : *gb) sb += g;
    if (sa != sb || sa < 2 || sa > 32) return fail(5, "[additive.bad_groups] both groupings must fill the same bar (2..32 eighths)");
    gen::AdditiveDrumSpec base;
    base.unit = 240;  // an eighth note at 480 ticks per quarter
    for (const auto& [opt, target] : {std::pair<const char*, int*>{"bars", &base.bars}, {"hats-per-unit", &base.hatsPerUnit}}) {
        if (!a.has(opt)) continue;
        auto v = cli::wholeOption(opt, a.get(opt), true, nullptr);  // "2x" or a word: exit 2; "1.5": exit 5
        if (auto* f = std::get_if<cli::ParseFailure>(&v)) return fail(f->exitCode, f->message);
        *target = static_cast<int>(std::clamp<long long>(std::get<long long>(v), -1, 1000));
    }
    if (base.bars < 1 || base.bars > 64) return fail(5, "[additive.bad_bars] --bars must be 1..64");
    if (base.hatsPerUnit < 1 || base.hatsPerUnit > 4) return fail(5, "[rhythm.bad_hats] --hats-per-unit must be 1..4");
    TimeMap tm(480);
    tm.setMeter(0, sa, 8);
    auto cmp = gen::compareAdditiveGroupings(base, *ga, *gb, tm);
    if (!cmp) return fail(5, "[" + cmp.error().code + "] " + cmp.error().message);
    auto list = [](const std::vector<Tick>& v) {
        std::string s;
        for (Tick t : v) s += (s.empty() ? "" : ",") + std::to_string(t / 240 + 1);
        return s.empty() ? std::string("-") : s;
    };
    auto side = [&](const char* label, const std::vector<int>& g, const std::vector<gen::AdditiveRolePlaces>& roles, const gen::AdditiveHitCount& c) {
        std::string gs;
        for (int x : g) gs += (gs.empty() ? "" : "+") + std::to_string(x);
        std::cout << label << " " << gs << ": kicks=" << c.kicks << " kick_accents=" << c.kickAccents << " snares=" << c.snares
                  << " hats=" << c.hats << " hat_accents=" << c.hatAccents << "\n";
        for (const auto& r : roles)
            std::cout << "  " << r.role << ": stated eighths " << list(r.stated) << "; placed " << list(r.placed)
                      << (r.atStatedPlaces ? " (as stated)" : " (NOT as stated)") << "\n";
    };
    side("groups", cmp.value().groupsA, cmp.value().a, cmp.value().countA);
    side("with", cmp.value().groupsB, cmp.value().b, cmp.value().countB);
    std::string d;
    for (const auto& r : cmp.value().differ) d += (d.empty() ? "" : ",") + r;
    std::cout << "differ: " << (d.empty() ? std::string("none") : d) << "\n";
    // --out FOLDER: both versions as General MIDI files (drums on channel 10), so they can be heard side by side.
    if (a.has("out")) {
        const auto dir = pathFromUtf8(a.get("out"));
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        if (ec) return fail(3, "cannot create " + a.get("out") + ": " + ec.message());
        for (const auto* g : {&cmp.value().groupsA, &cmp.value().groupsB}) {
            gen::AdditiveDrumSpec spec = base;
            spec.groups = *g;
            auto notes = gen::additiveDrumPattern(spec, tm);
            if (!notes) return fail(5, "[" + notes.error().code + "] " + notes.error().message);
            std::string name;
            for (int x : *g) name += (name.empty() ? "" : "-") + std::to_string(x);
            Composition c;
            c.title = "additive " + name;
            c.timeMap = tm;
            Track t;
            t.name = "Drums " + name;
            t.role = TrackRole::Drums;
            t.channel = 9;
            t.notes = notes.value();
            c.tracks.push_back(std::move(t));
            for (auto& tr : c.tracks) {
                tr.id = c.allocateId();
                for (auto& n : tr.notes) n.id = c.allocateId();
            }
            const auto file = dir / pathFromUtf8("additive-" + name + ".mid");
            midi::SmfExportReport midiReport;
            auto st = midi::writeFileAtomic(pathToUtf8(file), midi::writeSmf(midi::compositionToSmf(c, midi::SmfExportVersion::V3, &midiReport)));
            if (!st) return fail(3, st.error().message);
            std::cout << "wrote " << pathToUtf8(file) << "\n";
            exporter::printMidiExportReport(std::cerr, pathToUtf8(file.filename()), midiReport);  // MG-4193
        }
    }
    for (const auto* roles : {&cmp.value().a, &cmp.value().b})
        for (const auto& r : *roles)
            if (!r.atStatedPlaces) return 1;
    return 0;
}

// MG-3024: `preview ID --response` and `preview --response-role ROLE` print the strategy response
// (mg.strategy_response/1): each setting at its minimum and maximum and seeds 2-4 against the default run, with a
// flat | responsive | unknown verdict. Only --bars may go with them; nothing is written.
int previewResponse(const Args& a) {
    for (const char* other : {"out", "manifest", "param", "seed", "pins", "role", "start-bar", "key", "chords", "fit-parent", "dialect", "section", "lane", "fit-report"})
        if (a.has(other)) return fail(2, std::string("[cli.usage] --response and --response-role take only --bars, not --") + other + " (the sweep starts from the defaults and writes nothing)");
    if (a.has("response") && a.has("response-role")) return fail(2, "[cli.usage] give either --response ID or --response-role ROLE");
    int bars = 8;
    if (a.has("bars")) {
        auto v = cli::wholeOption("bars", a.get("bars"), a.has("strict"), nullptr);
        if (auto* f = std::get_if<cli::ParseFailure>(&v)) return fail(f->exitCode, f->message);
        bars = static_cast<int>(std::clamp(std::get<long long>(v), -1LL, 1LL << 20));
    }
    const gen::Context fx = gen::catalogFixtureContext();
    const auto& reg = gen::GeneratorRegistry::builtin();
    if (a.has("response")) {
        if (a.positional.size() != 1) return fail(2, "[cli.usage] preview ID --response needs one strategy id");
        auto r = gen::strategyResponse(a.positional[0], fx, bars, reg);
        if (!r) return fail(5, "[" + r.error().code + "] " + r.error().message);
        std::cout << gen::strategyResponseJson(r.value()).dump(1) << "\n";
        return 0;
    }
    if (!a.positional.empty()) return fail(2, "[cli.usage] preview --response-role ROLE takes no strategy id");
    auto role = roleFromName(a.get("response-role"));
    if (!role) {
        std::string known;
        for (int k = 0; k <= static_cast<int>(TrackRole::Other); ++k) known += (known.empty() ? "" : ", ") + roleName(static_cast<TrackRole>(k));
        return fail(5, "unknown role '" + a.get("response-role") + "'; known roles: " + known);
    }
    gen::StrategyQuery q;
    q.role = role.value();
    Json list = Json::array();
    for (const auto& s : gen::findStrategies(reg, q)) {
        auto r = gen::strategyResponse(s.id, fx, bars, reg);
        if (!r) return fail(5, "[" + r.error().code + "] " + s.id + ": " + r.error().message);
        list.push(gen::strategyResponseJson(r.value()));
    }
    Json doc = Json::object();
    doc["schema"] = gen::kStrategyResponseSchema;
    doc["role"] = roleName(role.value());
    doc["strategies"] = list;
    std::cout << doc.dump(1) << "\n";
    return 0;
}

int cmdPreview(const Args& a) {
    if (a.has("response") || a.has("response-role")) return previewResponse(a);
    if (a.positional.size() != 1) return usage();
    gen::PreviewRequest r;
    r.strategy = a.positional[0];
    const bool strict = a.has("strict");
    cli::ParamRecord record;
    record.strict = strict;
    std::vector<cli::ParamEntry> options;
    std::map<std::string, std::uint64_t> pins;
    if (int rc = loadPins(a, pins)) return rc;
    // MG-653: whole-number options are parsed completely; fractional values warn and are recorded (--strict: exit 5).
    auto whole = [&](const char* name, long long& out) -> int {
        auto v = cli::wholeOption(name, a.get(name), strict, &options);
        if (auto* f = std::get_if<cli::ParseFailure>(&v)) return fail(f->exitCode, f->message);
        out = std::get<long long>(v);
        return 0;
    };
    if (a.has("seed")) {
        long long v = 0;
        if (int rc = whole("seed", v)) return rc;
        if (v < 0) return fail(2, "--seed needs a whole number >= 0");
        r.seed = static_cast<std::uint64_t>(v);
    } else if (auto it = pins.find(r.strategy); it != pins.end()) r.seed = it->second;
    if (a.has("role")) {
        auto role = roleFromName(a.get("role"));
        if (!role) return fail(5, "unknown role '" + a.get("role") + "'");
        r.role = role.value();
    }
    if (a.has("start-bar")) {
        long long v = 0;
        if (int rc = whole("start-bar", v)) return rc;
        r.startBar = static_cast<int>(std::clamp(v, -1LL, 1LL << 20));
    }
    if (a.has("bars")) {
        long long v = 0;
        if (int rc = whole("bars", v)) return rc;
        r.bars = static_cast<int>(std::clamp(v, -1LL, 1LL << 20));
    }
    const auto infoR = gen::GeneratorRegistry::builtin().info(r.strategy);
    std::vector<cli::ParamEntry> params;
    if (a.has("param")) {
        auto items = cli::parseParamItems(a.get("param"));
        if (auto* f = std::get_if<cli::ParseFailure>(&items)) return fail(f->exitCode, f->message);
        for (const auto& item : std::get<std::vector<cli::ParamItem>>(items)) {
            const gen::ParamSpec* spec = nullptr;
            if (infoR)
                for (const auto& p : infoR.value().params) if (p.name == item.name) spec = &p;
            if (!spec) {  // unknown names keep the existing refusal path (registry.unknown_param, exit 5)
                r.params[item.name] = item.value;
                continue;
            }
            auto e = cli::resolveParam(*spec, item, strict);
            if (auto* f = std::get_if<cli::ParseFailure>(&e)) return fail(f->exitCode, f->message);
            auto entry = std::get<cli::ParamEntry>(e);
            if (entry.action == "as_given" && entry.effective == spec->def) entry.action = "default";
            r.params[item.name] = entry.effective;
            params.push_back(entry);
        }
    }
    gen::Context fx = gen::catalogFixtureContext();
    auto fit = fitSetup(a, true);  // MG-3646: without --key, --chords or --fit-parent the fixture context is unchanged
    if (!fit) return fail(chartRefusalCode(fit.error().code), "[" + fit.error().code + "] " + fit.error().message);
    if (fit.value().on) {
        FitSetup& f = fit.value();
        if (a.has("fit-parent")) {
            fx.timeMap = f.timeMap;
            fx.key = f.key;
            r.startBar = 0;
            if (!a.has("bars")) r.bars = f.sectionBars;
            fx.chords = gen::cyclePlan(f.barPlan, f.timeMap, std::clamp(r.bars, 1, 1024));
        } else {
            const std::string k = a.get("key");
            const auto colon = k.find(':');
            auto tonic = theory::pitchClassFromName(k.substr(0, colon));
            const std::string scale = colon == std::string::npos ? "major" : k.substr(colon + 1);
            if (!tonic || !theory::findScale(scale)) return fail(5, "[cli.fit] --key needs NOTE:scale with a built-in scale, got '" + k + "'");
            f.key = KeySignature{tonic.value(), scale};
            fx.key = f.key;
            const int from = std::clamp(r.startBar, 0, 1023), bars = std::clamp(r.bars, 1, 64);
            if (a.has("chords")) {
                auto plan = gen::parseChordPlan(a.get("chords"), f.key, fx.timeMap, from, bars);
                if (!plan) return fail(5, "[" + plan.error().code + "] " + plan.error().message);
                fx.chords = plan.value();
                noteLoweredNumerals(a.get("chords"), f.key);
            } else {
                f.planSource = "diatonic";
                fx.chords = gen::diatonicPlan(f.key, fx.timeMap, from, bars);
            }
        }
    }
    Composition base;
    base.timeMap = fx.timeMap;
    base.key = fx.key;
    base.chords = fx.chords;
    auto p = gen::previewStrategy(r, fx);
    if (!p) return fail(p.error().code == "pipeline.stage_failed" ? 6 : 5, "[" + p.error().code + "] " + p.error().message);
    std::vector<gen::FitTrack> fitTracks;
    std::vector<gen::FitMove> fitMoves;
    if (fit.value().on) {
        if (p.value().type == gen::LayerType::Percussion)
            fitTracks.push_back(gen::FitTrack{r.strategy, false, static_cast<int>(p.value().notes.size()), 0, 0});
        else
            fitTracks.push_back(gen::fitNotes(p.value().notes, fx, r.strategy, fitMoves));
    }
    const auto info = infoR.value();
    // MG-653: a value other than the default whose output equals the default output is reported (never an error).
    // A value whose effective value is the default itself (as given or after rounding) keeps its action.
    for (auto& e : params) {
        double def = 0.0;
        for (const auto& s : info.params) if (s.name == e.name) def = s.def;
        if (e.action == "default" || e.effective == def) continue;
        gen::PreviewRequest d = r;
        d.params.erase(e.name);
        auto q = gen::previewStrategy(d, fx);
        if (q && q.value().fingerprint == p.value().fingerprint) {
            e.action = "no_effect";
            e.code = "cli.param_no_effect";
            cli::warn(e.code, "parameter '" + e.name + "' = " + e.requestedText + " has no effect on this output (same as default " + cli::numberText(def) + ")");
        }
    }
    std::cout << "preview " << r.strategy << " v" << info.version << " role=" << roleName(p.value().role) << " seed=" << r.seed << " bars=" << r.startBar << "+" << r.bars
              << " notes=" << p.value().notes.size() << " sha256=" << p.value().fingerprint << "\n";
    record.strategy = r.strategy;
    record.strategyVersion = info.version;
    record.seed = r.seed;
    record.fingerprint = p.value().fingerprint;
    record.entries = params;
    for (const char* name : {"seed", "start-bar", "bars"})
        for (const auto& o : options) if (o.name == name) record.entries.push_back(o);
    std::vector<FileToWrite> files;  // MG-4846: written together or not at all
    midi::SmfExportReport midiReport;
    if (a.has("manifest")) files.push_back({a.get("manifest"), record.toJson().dump(1) + "\n"});
    if (a.has("out")) {
        const auto smf = midi::writeSmf(midi::compositionToSmf(gen::previewComposition(p.value(), base), midi::SmfExportVersion::V3, &midiReport));
        files.push_back({a.get("out"), std::string(smf.begin(), smf.end())});
    }
    if (fit.value().on && a.has("fit-report"))
        files.push_back({a.get("fit-report"), fitReportText(fit.value(), fx.chords, fx.timeMap, fitTracks, fitMoves)});
    if (!files.empty())
        if (const auto st = writeFilesTogether(files); !st) return fail(3, withFileNames(st.error(), files));
    if (a.has("out")) {
        std::cout << "wrote " << a.get("out") << "\n";
        exporter::printMidiExportReport(std::cerr, pathToUtf8(pathFromUtf8(a.get("out")).filename()), midiReport);  // MG-4193
    }
    // One line per given value, after the existing preview/wrote lines that scripts parse.
    for (const auto& e : record.entries)
        std::cout << e.kind << " " << e.name << " requested=" << e.requestedText << " effective=" << cli::numberText(e.effective) << " action=" << e.action << "\n";
    if (fit.value().on) {  // MG-3646
        for (const auto& t : fitTracks) printFit(t, fit.value(), fx.chords);
    }
    return 0;
}

// MG-254: run a declarative generator pipeline (offline). Without --project the catalog fixture context is used and
// outputs become new tracks; with --project the outputs are applied to the project's tracks (locks honoured, the
// project file itself is never overwritten). Exit 4 parse, 5 validation, 6 run/apply failure.
int cmdPipeline(const Args& a) {
    if (a.positional.size() != 1) return usage();
    std::optional<std::uint64_t> seed;
    if (a.has("seed")) {  // MG-4870: a number is read whole
        const auto n = readWhole("--seed", a.get("seed"));
        if (!n) return fail(2, n.error().message);
        seed = n.value();
    }
    auto text = readText(a.positional[0], 1024 * 1024);
    if (!text) return fail(3, text.error().message);
    auto p = gen::parsePipelineText(text.value());
    if (!p) return fail(4, "[" + p.error().code + "] " + p.error().message);
    if (seed) p.value().seed = *seed;
    // MG-1544: the document's key or the switch; a new song (no --project) has the guard, a project keeps its own setting.
    bool guard = p.value().guardPadBass.value_or(!a.has("project"));
    if (auto st = readPadBassGuard(a, guard, p.value().oneNoteRiff); !st) return fail(2, "[" + st.error().code + "] " + st.error().message);
    if (guard || a.has("no-guard-pad-bass")) p.value().guardPadBass = guard;
    if (auto st = gen::validatePipeline(p.value()); !st) return fail(5, "[" + st.error().code + "] " + st.error().message);
    Composition c;
    if (a.has("project")) {
        auto loaded = loadProject(a.get("project"));
        if (!loaded) return fail(3, loaded.error().message);
        c = loaded.value();
    } else {
        const gen::Context fx = gen::catalogFixtureContext();
        c.title = "Pipeline";
        c.timeMap = fx.timeMap;
        c.key = fx.key;
        c.chords = fx.chords;
    }
    auto res = gen::runPipeline(p.value(), gen::contextFromComposition(c, p.value().startBar));
    if (!res) return fail(6, "[" + res.error().code + "] " + res.error().message);
    if (a.has("json")) std::cout << gen::pipelineResultJson(res.value()).dump(1) << "\n";
    else {
        for (const auto& r : res.value().records)
            std::cout << "stage " << r.stage << " op=" << r.op << (r.strategy.empty() ? "" : " strategy=" + r.strategy + " v" + std::to_string(r.strategyVersion))
                      << " notes=" << r.notesOut << (r.skipped ? " skipped=" + std::to_string(r.skipped) : "") << " sha256=" << r.fingerprint << "\n";
        std::cout << "pipeline sha256=" << res.value().fingerprint << " seed=" << p.value().seed << "\n";
    }
    const Composition before = c;
    auto rep = gen::applyPipeline(c, p.value(), res.value());
    if (!rep) return fail(6, "[" + rep.error().code + "] " + rep.error().message);
    for (const auto& o : rep.value().outputs)
        std::cout << "output " << o.layer << " track=" << o.track << (o.created ? " created" : "") << " removed=" << o.removed << " added=" << o.added
                  << " dropped=" << o.dropped << " clipped=" << o.clipped << "\n" << gen::applyReportText(o, c.timeMap);  // MG-2543
    for (const auto& r : rep.value().padBassRepairs) std::cout << gen::padBassRepairText(r) << "\n";
    if (a.has("out")) {
        if (int rc = refuseLocked(before, c); rc != 0) return rc;  // MG-3558
        midi::SmfExportReport midiReport;
        auto st = midi::writeFileAtomic(a.get("out"), midi::writeSmf(midi::compositionToSmf(c, midi::SmfExportVersion::V3, &midiReport)));
        if (!st) return fail(3, st.error().message);
        printMutedParts(c);
        std::cout << "wrote " << a.get("out") << " tracks=" << c.tracks.size() << "\n";
        exporter::printMidiExportReport(std::cerr, pathToUtf8(pathFromUtf8(a.get("out")).filename()), midiReport);  // MG-4193
    }
    return 0;
}
}  // namespace

// Run the adjacent private experiment tools. Never interpret the plan as a command.
static int runExperiment(int argc, char** argv) {
    namespace fs = std::filesystem;
    // MG-3634 (F25): status and cancel read and write the run workspace through the shared monitor service, the same
    // answers as the chart.experiment status and cancel actions; resume reruns the matching workspace's plan.
    int first = 2;
    if (argc >= 3 && (std::string(argv[2]) == "status" || std::string(argv[2]) == "cancel")) {
        if (argc != 4) return fail(2, "experiment status|cancel WORKSPACE");
        const fs::path workspace = fs::path(argv[3]);
        auto status = monitor::runStatus(workspace);
        if (!status) return fail(5, "[" + status.error().code + "] " + status.error().message);
        if (std::string(argv[2]) == "status") {
            std::cout << status.value().dump() << '\n';
            return 0;
        }
        if (auto st = monitor::cancelRun(workspace); !st) return fail(5, "[" + st.error().code + "] " + st.error().message);
        std::cout << Json(JsonObject{{"run_id", status.value()["run_id"].asString()}, {"stop", "cancellation requested"}}).dump() << '\n';
        return 0;
    }
    if (argc >= 3 && std::string(argv[2]) == "resume") {
        first = 3;
        std::string workspace;
        for (int i = 3; i + 1 < argc; ++i)
            if (std::string(argv[i]) == "--workspace") workspace = argv[i + 1];
        if (!workspace.empty() && fs::is_regular_file(fs::path(workspace) / "run.json")) {
            // A lifecycle controller run (MG-3629): resume is `lifecycle run` over the same plan and workspace.
            std::vector<char*> forwarded{argv[0], const_cast<char*>("lifecycle"), const_cast<char*>("run")};
            for (int i = 3; i < argc; ++i) forwarded.push_back(argv[i]);
            return runLifecycleCommand(static_cast<int>(forwarded.size()), forwarded.data());
        }
        if (workspace.empty() || !fs::is_regular_file(fs::path(workspace) / "experiment.json"))
            return fail(5, "[experiment.resume.nothing] resume needs PLAN.json --workspace DIR of an earlier run");
    }
    // MG-3629: a lifecycle plan (mg.experiment.controller/1) runs in the C++ controller: `lifecycle run` with the same
    // arguments (it needs --observations DIR); review plans (mg.experiment/1) keep the offline review runner below.
    if (first < argc) {
        std::error_code ec;
        std::string planText;  // stays empty for a folder: Linux and macOS open one as a file and throw at the first read
        if (!fs::is_directory(fs::path(argv[first]), ec)) {
            std::ifstream planFile(fs::path(argv[first]), std::ios::binary);
            planText.assign(std::istreambuf_iterator<char>(planFile), std::istreambuf_iterator<char>());
        }
        const auto plan = Json::parse(planText);
        if (plan && plan.value().isObject() && plan.value()["schema"].asString() == "mg.experiment.controller/1") {
            std::vector<char*> forwarded{argv[0], const_cast<char*>("lifecycle"), const_cast<char*>("run")};
            for (int i = first; i < argc; ++i) forwarded.push_back(argv[i]);
            return runLifecycleCommand(static_cast<int>(forwarded.size()), forwarded.data());
        }
    }
    try {
#ifdef _WIN32
        std::wstring image(32768, L'\0');
        const auto size = GetModuleFileNameW(nullptr, image.data(), static_cast<DWORD>(image.size()));
        if (!size || size >= image.size()) return 3;
        image.resize(size);
        const auto dir = fs::path(image).parent_path();
#elif defined(__APPLE__)
        uint32_t size = 0;
        _NSGetExecutablePath(nullptr, &size);
        std::vector<char> image(size);
        if (_NSGetExecutablePath(image.data(), &size)) return 3;
        const auto dir = fs::canonical(image.data()).parent_path();
#else
        const auto dir = fs::canonical("/proc/self/exe").parent_path();
#endif
        const auto script = dir / "experiment.py";
        if (!fs::is_regular_file(script)) return fail(3, "Install the offline review tools beside the CLI");
        std::ifstream cfg(dir / "experiment-python.txt");
        std::string python;
        std::getline(cfg, python);
        const auto interpreter = fs::path(python);
        if (!interpreter.is_absolute() || !fs::is_regular_file(interpreter))
            return fail(3, "Set experiment-python.txt beside the CLI to an absolute Python 3.12+ path");
#ifdef _WIN32
        // CreateProcess receives an explicit image. Quote trailing slashes before closing quotes.
        auto quote = [](const std::wstring& s) {
            if (s.find(L'"') != std::wstring::npos) throw std::invalid_argument("invalid argument");
            const auto pos = s.find_last_not_of(L'\\');
            const auto trailing = pos == std::wstring::npos ? s.size() : s.size() - 1 - pos;
            return L"\"" + s + std::wstring(trailing,L'\\') + L"\"";
        };
        auto cmd = quote(interpreter.wstring()) + L" -I -B " + quote(script.wstring());
        for (int i=first; i<argc; ++i) cmd += L" " + quote(fs::path(argv[i]).wstring());
        STARTUPINFOW start{};
        start.cb = sizeof(start);
        PROCESS_INFORMATION process{};
        if (!CreateProcessW(interpreter.c_str(),cmd.data(),nullptr,nullptr,TRUE,0,nullptr,nullptr,&start,&process))
            return fail(3, "Cannot start offline review");
        CloseHandle(process.hThread);
        DWORD code = 3;
        WaitForSingleObject(process.hProcess,INFINITE);
        GetExitCodeProcess(process.hProcess,&code);
        CloseHandle(process.hProcess);
        return static_cast<int>(code);
#else
        std::string name = script.string(), iso = "-I", noCache = "-B";
        std::vector<char*> args{python.data(),iso.data(),noCache.data(),name.data()};
        for (int i=first; i<argc; ++i) args.push_back(argv[i]);
        args.push_back(nullptr);
        execv(interpreter.c_str(),args.data());
        return fail(3,"Cannot start offline review");
#endif
    } catch (const std::exception& e) {
        return fail(3,e.what());
    }
}

namespace {
// MG-4340: a command that wrote files from a song with private parts says so, whichever command it was.
void sayPrivateParts(int argc, char** argv) {
    const std::vector<std::string> words(argv + 1, argv + argc);
    if (std::none_of(words.begin(), words.end(), [](const std::string& w) { return w.rfind("--out", 0) == 0 || w == "--dir" || w == "--project"; })) return;
    for (const auto& w : words) {
        const auto path = pathFromUtf8(w);
        const auto kind = path.extension().string();
        std::error_code ec;
        if ((kind != ".mgproj" && kind != ".mgl" && kind != ".mgchart" && kind != ".txt" && kind != ".json") || !std::filesystem::is_regular_file(path, ec)) continue;
        std::ifstream in(path, std::ios::binary);
        const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        if (!isPrivateText(text) && text.find(kPrivateMarksKey) == std::string::npos) continue;
        std::cerr << "private_parts: " << pathToUtf8(path.filename())
                  << " holds parts that are marked private. A file made from it holds them too: whoever gets the file can read them, and so can an AI that gets it.\n";
        return;
    }
}

int runSuggestCommand(const Args& a) {
    if (a.has("batch")) return a.positional.empty() ? runSuggest("", a.opts) : usage();
    if (a.has("score-batch")) return runSuggest(a.positional.empty() ? "" : a.positional[0], a.opts);  // MG-3641
    return a.positional.size() == 1 ? runSuggest(a.positional[0], a.opts) : usage();
}

// brief | pool | check-pool | record ... (MG-3653), post | state | deliver ... (MG-3657) and the batch runner (MG-3656: the
// mock route here, Claude Code in midigenesis_ws).
int runAnyFactoryCommand(int argc, char** argv) {
    static const std::set<std::string> post{"post", "state", "takes", "deliver", "binding-check", "parity", "reprove", "provenance"};
    const std::string sub = argc > 2 ? argv[2] : "";
    if (argc > 2 && mg::cli::isFactoryBatchCommand(argv[2])) {
        mg::cli::setFactoryProgram(mg::pathFromUtf8(argv[0]));  // MG-3679: hashed into the run envelope
        return mg::cli::runFactoryCommand(std::vector<std::string>(argv + 2, argv + argc), std::cout, std::cerr, mg::cli::mockOnlyRoutes());
    }
    return post.count(sub) ? runFactoryPostCommand(argc, argv) : runFactoryCommand(argc, argv);
}

void writeFactoryUsage(std::ostream& os) {
    mg::cli::runFactoryCommand(std::vector<std::string>{"--help"}, os, os, mg::cli::mockOnlyRoutes());
    writeFactoryToolUsage(os);
    writeFactoryPostUsage(os);
}

int runReplies(int argc, char** argv) {  // MG-4907
    try {
        return runRepliesCommand(argc, argv);
    } catch (const std::exception& e) {
        return fail(3, std::string("the run folder can't be read: ") + e.what());
    }
}
int runReviewStdio(int argc, char** argv) { return mg::cli::runReviewStdioCommand(std::vector<std::string>(argv + 2, argv + argc)); }
int runEnvelope(int argc, char** argv) {
    return mg::cli::runEnvelopeCommand(std::vector<std::string>(argv + 2, argv + argc), std::cout, std::cerr);
}

// MG-4144: every command of this program. A command that is not here does not run, and `midigenesis --help` names each one.
struct CliCommand {
    const char* name;
    int (*run)(int argc, char** argv);     // reads its own options; or null, and then
    int (*runOptions)(const Args&);        // gets the options that commandOptions() lists for it
    void (*writeUsage)(std::ostream& os);  // null: its lines of usageText()
};

const std::vector<CliCommand>& cliCommands() {
    static const std::vector<CliCommand> all = {
        // reads its own options
        {"adherence", runAdherenceCommand, nullptr, writeAdherenceUsage},
        {"envelope", runEnvelope, nullptr, mg::cli::writeEnvelopeUsage},  // MG-3679
        {"experiment", runExperiment, nullptr, nullptr},
        {"factory", runAnyFactoryCommand, nullptr, writeFactoryUsage},
        {"judge", runJudgeCommand, nullptr, writeJudgeUsage},
        {"lanes", runLanesCommand, nullptr, writeLanesUsage},
        {"lifecycle", runLifecycleCommand, nullptr, writeLifecycleUsage},
        {"listen", runListenCommand, nullptr, writeListenUsage},
        {"memory", runMemoryCommand, nullptr, writeMemoryUsage},
        {"mgl", runMglCommand, nullptr, writeMglUsage},
        {"nollm", runNollmCommand, nullptr, writeNollmUsage},  // MG-3674
        {"recipes", runRecipesCommand, nullptr, writeRecipesUsage},
        {"replies", runReplies, nullptr, nullptr},  // MG-4907
        {"review-stdio", runReviewStdio, nullptr, mg::cli::writeReviewStdioUsage},  // MG-3698
        {"revisions", runRevisionsCommand, nullptr, writeRevisionsUsage},
        {"seam-preview", runSeamPreviewCommand, nullptr, writeSeamPreviewUsage},
        {"target", runTargetCommand, nullptr, writeTargetUsage},
        {"tension-rank", runTensionRankCommand, nullptr, writeTensionRankUsage},
        // options in commandOptions()
        {"generate", nullptr, cmdGenerate, nullptr},
        {"validate", nullptr, cmdValidate, nullptr},
        {"analyze", nullptr, cmdAnalyze, nullptr},
        {"render", nullptr, cmdRender, nullptr},
        {"export", nullptr, cmdExport, nullptr},
        {"score-check", nullptr, cmdScoreCheck, nullptr},
        {"av", nullptr, cmdAv, nullptr},
        {"midi-export", nullptr, cmdMidiExport, nullptr},
        {"export-guided", nullptr, cmdExportGuided, nullptr},
        {"occurrences", nullptr, cmdOccurrences, nullptr},
        {"suggest", nullptr, runSuggestCommand, nullptr},
        {"events", nullptr, [](const Args& a) { return mg::cli::runEvents(a.positional, a.opts); }, nullptr},
        {"chart-morph", nullptr, [](const Args& a) { return cmdChartWrite(a, true); }, nullptr},
        {"chart-write", nullptr, [](const Args& a) { return cmdChartWrite(a); }, nullptr},
        {"chart-extract", nullptr, cmdChartExtract, nullptr},
        {"chart-replace", nullptr, cmdChartReplace, nullptr},
        {"chart-import", nullptr, cmdChartImport, nullptr},
        {"delivery-audit", nullptr, cmdDeliveryAudit, nullptr},
        {"chart", nullptr, [](const Args& a) { return runChartCommand(a.positional, a.opts); }, nullptr},
        {"chart-patch-profile", nullptr, cmdChartPatchProfile, nullptr},
        {"shape", nullptr, cmdShape, nullptr},
        {"beat-feel", nullptr, cmdBeatFeel, nullptr},
        {"bass-lag", nullptr, cmdBassLag, nullptr},
        {"part-clip", nullptr, cmdPartClip, nullptr},
        {"kick-lock", nullptr, cmdKickLock, nullptr},
        {"harmonize", nullptr, cmdHarmonize, nullptr},
        {"restyle", nullptr, cmdRestyle, nullptr},
        {"song-from-source", nullptr, cmdSongFromSource, nullptr},
        {"batch", nullptr, cmdBatch, nullptr},
        {"campaign", nullptr, cmdCampaign, nullptr},
        {"reproduce", nullptr, cmdReproduce, nullptr},
        {"catalog", nullptr, cmdCatalog, nullptr},
        {"presets", nullptr, cmdPresets, nullptr},
        {"aliases", nullptr, cmdAliases, nullptr},
        {"pipeline", nullptr, cmdPipeline, nullptr},
        {"strategies", nullptr, cmdStrategies, nullptr},
        {"preview", nullptr, cmdPreview, nullptr},
        {"additive-compare", nullptr, cmdAdditiveCompare, nullptr},
    };
    return all;
}

const CliCommand* findCliCommand(const std::string& name) {
    for (const auto& c : cliCommands())
        if (name == c.name) return &c;
    return nullptr;
}

std::string generalHelp() {
    std::string text = usageText();
    for (const auto& c : cliCommands()) {
        const std::string line = std::string("  midigenesis ") + c.name + " ";
        if (text.find("\n" + line) == std::string::npos) text += line + "...   (run: midigenesis " + c.name + " --help)\n";
    }
    return text;
}

// MG-4144: asked before anything else, so help never does what the rest of the line says. True: the help was printed.
// An unknown command stays a wrong call.
bool printedHelp(int argc, char** argv) {
    std::vector<std::string> words(argv + 1, argv + argc);
    const auto first = std::find_if(words.begin(), words.end(), [](const std::string& w) { return w != "--help" && w != "-h"; });
    const std::string name = first == words.end() ? "" : *first;
    const auto table = commandOptions().find(name);
    const bool asked = takeHelp(words, 0, [&](const std::string& option) {
        return table != commandOptions().end() && table->second.valued.count(option) > 0;
    });
    if (!asked) return false;
    if (name.empty() || name == "--version") {
        std::cout << generalHelp();
        return true;
    }
    const CliCommand* command = findCliCommand(name);
    if (!command) return false;
    if (command->writeUsage) command->writeUsage(std::cout);
    else std::cout << commandUsage(name);
    return true;
}

int runMain(int argc, char** argv);
}  // namespace

int main(int argc, char** argv) {
    if (printedHelp(argc, argv)) return 0;
    const int rc = runMain(argc, argv);
    if (rc == 0) sayPrivateParts(argc, argv);
    return rc;
}

namespace {
int runMain(int argc, char** argv) {
    if (argc < 2) return usage();
    std::string cmd = argv[1];
    {  // MG-1646: one rule for a repeated option, checked on the command line before any command reads anything
        const std::vector<std::string> words(argv, argv + argc);
        const std::string sub = argc > 2 ? argv[2] : "";
        std::set<std::string> repeatable;
        std::string command = cmd;
        if (cmd == "factory" && !sub.empty() && sub.rfind("--", 0) != 0) command += " " + sub;
        if (cmd == "factory" && sub == "record") repeatable = {"file"};  // record event: one --file per attached file
        if (cmd == "factory" && sub == "parity")  // one group of options per --catalogue
            repeatable = {"catalogue", "status", "profile", "overrides", "reason-map", "prints"};
        if (const std::string twice = cli::firstRepeatedOption(words, 2, repeatable); !twice.empty())
            return fail(2, cli::repeatedOptionMessage(twice, command) + " (run midigenesis without arguments for the usage)");
    }
    if (cmd == "--version") return runVersionCommand(argc, argv);
    const CliCommand* command = findCliCommand(cmd);
    if (!command) return usage();
    try {
        if (command->run) return command->run(argc, argv);
        const auto parsed = cli::parseOptions(std::vector<std::string>(argv, argv + argc), 2, commandOptions().at(cmd), cmd);
        if (!parsed.error.empty()) return fail(2, parsed.error + " (run midigenesis " + cmd + " --help for the usage)");
        static const std::set<std::string> listed{"chart-extract", "chart-write", "chart-morph", "chart-replace", "chart",
                                                  "occurrences", "midi-export", "analyze"};
        if (listed.count(cmd)) usageCommand() = cmd;
        if (cmd == "generate" && !parsed.positional.empty()) return fail(2, "generate takes no file argument (got '" + parsed.positional[0] + "'); options are written --name VALUE");
        const Args a = toArgs(parsed);
        if (const auto clash = commandClash(cmd, a); !clash.empty()) return fail(2, clash);  // MG-4755
        if (const auto why = midiOverSongFile(cmd, a); !why.empty()) return fail(2, why);    // MG-5327
        return command->runOptions(a);
    } catch (const std::exception& e) {
        return fail(2, std::string("invalid argument: ") + e.what());
    }
}
}  // namespace
