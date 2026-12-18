// `mg_evidence lakh-stats` (MG-3705; contract specs/3705-mg-3705-lakh-genre-statistics/contracts/lakh-stats-command.md):
//
//   mg_evidence lakh-stats --rules RULES.md --corpus combined_corpus.tsv (--selection selection.json --table table.tsv)...
//       --cd2c CD2C.cls --cd2 CD2.cls [--lastfm lastfm_tags.tsv] [--artist-keys artist_keys.tsv] [--lead-rule NAME]
//       --computed-utc YYYY-MM-DDTHH:MM:SSZ [--jobs N] --out FILE [--replace]
//
// --corpus is giga-select's combined corpus (MG-3709: Lakh plus GigaMIDI, final folds, a source column). --selection
// and --table repeat once per source and pair up in order (Lakh from MG-3704, GigaMIDI from MG-3709); each selection's
// schema names its source.
//
// Reads only the named files, writes FILE atomically and prints a one-line summary. Messages name the argument that
// failed, never a path or a row's content. Exit: 0 written, 2 usage, 3 io, 5 validation, 7 output exists.
#include "cli.h"
#include "commands.h"
#include "canonjson.h"
#include "files.h"
#include "lakh_stats.h"

#include <string>

namespace mgevidence {

namespace {

[[noreturn]] void usage(const std::string& message) { throw EvidenceError(kExitUsage, "lakh.usage", message); }

std::string required(const Args& a, const std::string& name) {
    auto v = a.value(name);
    if (!v || v->empty()) usage("--" + name + " is required");
    return *v;
}

std::string readOrFail(const std::string& path, const std::string& option) {
    auto bytes = readBytes(pathFromUtf8(path));
    if (!bytes) throw EvidenceError(kExitIo, "lakh.io", "--" + option + ": unreadable");
    return *bytes;
}

Outcome run(const Args& a) {
    lakhstats::Inputs in;
    const std::string rules = required(a, "rules"), corpus = required(a, "corpus"), cd2c = required(a, "cd2c"), cd2 = required(a, "cd2"),
                      out = required(a, "out");
    auto list = [&](const char* name) {
        auto it = a.lists.find(name);
        return it == a.lists.end() ? std::vector<std::string>{} : it->second;
    };
    const auto selections = list("selection"), tables = list("table");
    if (selections.empty()) usage("--selection is required");
    if (tables.size() != selections.size()) usage("--selection and --table must be given the same number of times (one each per source)");
    if (selections.size() > 2) usage("at most two sources (lakh and giga)");
    in.computedUtc = required(a, "computed-utc");
    if (!lakhstats::validUtc(in.computedUtc)) usage("--computed-utc must have the form YYYY-MM-DDTHH:MM:SSZ");
    if (auto j = a.value("jobs")) {
        if (j->empty() || j->size() > 2 || j->find_first_not_of("0123456789") != std::string::npos) usage("--jobs must be 1..16");
        in.jobs = std::stoi(*j);
        if (in.jobs < 1 || in.jobs > 16) usage("--jobs must be 1..16");
    }
    if (auto l = a.value("lead-rule")) {
        if (l->empty()) usage("--lead-rule must not be empty");
        in.leadRule = *l;
    }
    const fs::path outPath = pathFromUtf8(out);
    std::error_code ec;
    if (fs::exists(outPath, ec) && !a.flag("replace"))
        throw EvidenceError(kExitRefused, "lakh.output_exists", "--out exists (pass --replace)");

    in.rules = readOrFail(rules, "rules");
    in.corpus = readOrFail(corpus, "corpus");
    for (std::size_t i = 0; i < selections.size(); ++i)
        in.sources.push_back({readOrFail(selections[i], "selection"), readOrFail(tables[i], "table")});
    in.cd2c = readOrFail(cd2c, "cd2c");
    in.cd2 = readOrFail(cd2, "cd2");
    if (auto l = a.value("lastfm")) in.lastfm = readOrFail(*l, "lastfm");
    if (auto k = a.value("artist-keys")) in.artistKeys = readOrFail(*k, "artist-keys");

    const mg::Json doc = lakhstats::computeStatistics(in);
    const std::string bytes = lakhstats::render(doc);
    if (!atomicWrite(outPath, bytes)) throw EvidenceError(kExitIo, "lakh.io", "--out: cannot be written");
    const mg::Json summary = lakhstats::summaryOf(doc, sha256(bytes));
    Outcome o = Outcome::ok(summary);
    o.text = dumps(summary, Form::Compact) + "\n";
    return o;
}

}  // namespace

Command lakhStatsCommand() {
    Command c;
    c.name = "lakh-stats";
    c.summary = "MG-3705: per-genre and all-genre metric statistics over the combined Lakh + GigaMIDI scores (aggregate only)";
    c.schema = "mg.lakh.genre_statistics.summary.v1";
    c.usage = "--rules F --corpus F (--selection F --table F)... --cd2c F --cd2 F [--lastfm F] "
              "[--lead-rule NAME] --computed-utc YYYY-MM-DDTHH:MM:SSZ [--jobs N] --out F [--replace]";
    c.valueOptions = {"rules", "corpus", "cd2c", "cd2", "lastfm", "artist-keys", "lead-rule", "computed-utc", "jobs", "out"};
    c.listOptions = {"selection", "table"};
    c.flagOptions = {"replace"};
    c.run = run;
    return c;
}

}  // namespace mgevidence
