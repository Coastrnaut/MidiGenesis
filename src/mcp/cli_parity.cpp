// MG-3634 (F25): CLI and MCP parity map of the MG Chart and experiment commands. See include/midigenesis/mcp/cli_parity.h.
#include "midigenesis/mcp/cli_parity.h"

namespace mg::mcp {

const std::vector<CliParityRow>& chartCliParity() {
    static const std::vector<CliParityRow> rows = {
        {"midigenesis chart-extract", "chart.extract", "native", "files", "inline", "chart.extract.*", "budget", "parity",
         "--out writes the request file; the tool returns it inline"},
        {"midigenesis chart-write", "chart.write", "native", "files", "inline", "chart.write.*", "budget", "parity",
         "--base and --notes-from-midi read files; the tool takes source and notes inline and never writes"},
        {"midigenesis chart-morph", "chart.morph", "native", "files", "inline", "chart.morph.*", "budget", "parity",
         "--catalog is catalog=true; --approve-sha256 and --out are the CLI's write step, the tool only previews"},
        {"midigenesis midi-export FILE.mgchart", "chart.export_midi", "native", "files", "inline", "chart.export.*", "budget",
         "parity", "--out writes the MIDI file; the tool returns base64 bytes up to 180000 bytes; --reader-check is CLI-only"},
        {"midigenesis_ws studio chart check", "chart.check", "native", "files", "inline", "chart.check.*", "budget", "parity",
         "MG-3593"},
        {"midigenesis chart check --identity", "chart.identity_check", "native", "files", "inline", "chart.identity.*", "budget",
         "parity", "MG-3607: the CLI reads PARENT, CANDIDATE and ANCHORS files (.mid or .mgchart); the tool takes them inline"},
        {"midigenesis chart-import FILE.mid", "chart.import_midi", "native", "files", "inline", "chart.import.*", "budget",
         "parity", "MG-3714: the CLI reads FILE.mid and writes the chart; the tool takes base64 MIDI and returns the chart inline "
         "(charts over 1 MiB only through the CLI)"},
        {"midigenesis chart-patch-profile", "", "cli-only", "files", "none", "chart.patch_profile.*", "none", "cli-only",
         "MG-3618 (F11): checks a patch profile file and prints its SHA-256 for the review package; no MCP tool by design"},
        {"midigenesis chart-replace", "", "cli-only", "files", "none", "chart.replace.*", "none", "cli-only",
         "MG-3644: replaces whole lanes or sections from an mg.chart.replace/1 request with one final-state check; "
         "experiment runs reach it through chart_review.py; no MCP tool yet"},
        {"midigenesis_ws studio chart analyze", "chart.analyze", "native", "files", "inline", "chart.analysis.*", "budget",
         "parity", "references travel inline in the tool"},
        {"midigenesis_ws studio chart headroom", "chart.headroom", "native", "files", "inline", "chart.headroom.*", "budget",
         "parity", "MG-3642: the CLI reads the chart, witness and verdict files and matches verdicts by hashes.final.source; "
         "the tool takes them inline"},
        {"midigenesis_ws studio chart format", "chart.format_preview", "native", "files", "inline", "chart.format.*", "budget",
         "parity", "MG-3594"},
        {"midigenesis_ws studio chart from-score", "chart.from_score", "native", "project", "opaque-id", "chart.from_score.*",
         "budget", "parity", "the song workspace is bound by the host; the tool takes project_id only"},
        {"midigenesis_ws studio chart patch", "chart.patch", "native", "project", "opaque-id", "chart.patch.*", "budget",
         "parity", "stages a candidate; never applies"},
        {"midigenesis suggest", "chart.suggest", "review-stdio", "files", "inline", "suggest.*", "budget", "parity",
         "the tool writes the inline chart and base64 MIDI to a private temporary folder and runs the same command"},
        {"midigenesis experiment", "chart.experiment", "review-stdio", "files", "opaque-id", "monitor.*", "action", "parity",
         "run/start is `experiment PLAN --workspace DIR`; status, cancel and resume are `experiment status|cancel WORKSPACE` "
         "and `experiment resume PLAN --workspace DIR` over the same run record (include/midigenesis/workspace/"
         "experiment_monitor.h); the tool names the run by its opaque run_id under the server's --handoff-root, the CLI by "
         "the folder the person names; the CLI refuses to cancel a finished run. A lifecycle controller workspace (run.json, "
         "MG-3629) gets the answers of `midigenesis lifecycle status|cancel`, and resume forwards to `lifecycle run`"},
        {"midigenesis lifecycle", "chart.experiment", "review-stdio", "files", "opaque-id", "experiment.*", "action", "parity",
         "an mg.experiment.controller/1 plan given to chart.experiment runs `midigenesis lifecycle run` over the inline "
         "observations written into the run's own folder; status and cancel are `midigenesis experiment status|cancel`"},
        {"midigenesis revisions", "", "cli-only", "store", "none", "revision.*", "none", "cli-only",
         "MG-3632 revision store: no MCP tool by design; pointer moves need the title lease and are never offered to a "
         "model; the studio monitor reads the same records"},
        {"scripts/experiments/review/chart_review.py", "chart.review", "review-stdio", "files", "inline", "review.*", "budget", "parity",
         "no files retained"},
        {"scripts/experiments/review/deliver_review.py", "chart.deliver", "review-stdio", "files", "inline", "review.*", "budget", "parity",
         "writes only under the server's configured --handoff-root; listed only when that root is set"},
        {"scripts/experiments/review/morph.py", "morph", "review-stdio", "files", "inline", "morph.*", "budget", "parity", ""},
        {"scripts/experiments/review/catalog_review.py", "morph.opportunities", "review-stdio", "files", "inline", "catalog.*", "budget",
         "parity", ""},
    };
    return rows;
}

Json chartCliParityJson() {
    Json rows = Json::array();
    for (const auto& r : chartCliParity())
        rows.push(JsonObject{{"cli", r.cli}, {"tool", r.tool}, {"server", r.server}, {"cli_inputs", r.cliInputs},
                             {"tool_inputs", r.toolInputs}, {"refusal", r.refusal}, {"cancellation", r.cancellation},
                             {"status", r.status}, {"note", r.note}});
    return JsonObject{{"schema", kCliParitySchema}, {"rows", rows}};
}

}  // namespace mg::mcp
