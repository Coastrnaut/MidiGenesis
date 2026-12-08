// MG-948 (Round 7 M7): E26 end-to-end autonomous rerun reproducibility (MG-825, R6-087) as an entry analysis of
// mg_evidence. Port of scripts/experiments/e26/analysis.py at the oracle revision (99dda71f1): classify, content,
// writers, compare_pair, release_problems, not_run_of, stage_times, the control verdict of control_check and judge.
//
// The step list (scripts/experiments/e26/analysis.py) keeps the orchestration (specs/948 research Z6): the three arms
// through evidence.py (run-all --rerun-all in the checkout, the clean-room worktree, cleanroom_build and run for B, the
// main checkout state before and after), the two control copies of arm A's run folder with random tokens, bundled with
// evidence.bundle. It names every bundle in steps.json as {path, sha256}; this analysis compares them with the MG-910
// bundle code (compareReport, openBundle) and writes census.json.
//
// Reversible decisions (slot-3, 2026-12-07; specs/948 research Z6-Z8): a named bundle that is missing or whose sha256
// changed is a technical failure (kept_file.missing / kept_file.hash_mismatch) and the arm counts as having no bundle
// (a control copy: the control is not detected); lineage records are listed in lower-cased name order (Windows Path
// order); a lineage record that is not a JSON object lists no activities (the old .get raised); a summary.json that is
// not an object gives no not_run list (the old .get raised).
#include "entry.h"
#include "m4common.h"
#include "pyjson.h"

#include "bundle.h"
#include "canonjson.h"
#include "files.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <optional>
#include <set>

namespace mgevidence::entries {

using mg::Json;

namespace {

const char* const kControl = "control/e26-token.txt";
const char* const kArms[] = {"A", "A_repeat", "B"};
struct Pair {
    const char* name;
    const char* a;
    const char* b;
};
const Pair kPairs[] = {{"A-B", "A", "B"}, {"A-A_repeat", "A", "A_repeat"}};
const char* const kCensusSchema = "mg.r6.e26.census/1";
const int kArmTimeout = 6 * 3600;

std::vector<std::string> deviations() {
    return {
        "E26 D1: the entry's positive control is a test-only pipeline stage; the pipeline (MG-786) has no stage hook, so "
        "E26 plants control/e26-token.txt (a random token) into two copies of arm A's run folder after the run and "
        "bundles and compares both with the same MG-791/MG-795 path the arms use; the token file is never in an arm's "
        "bundle.",
        "E26 D2: a mismatch's entry and stage come from its bundle path (E-NN/ prefix, file name); the writing engine or "
        "script is named from `evidence.py lineage query` only when the arm has a lineage folder, else `lineage: "
        "absent`.",
        "E26 D3: the primary estimate is the file identity rate A vs B (identical content files over the union of the "
        "two bundles' content paths) with mde 'not_applicable (census)'; the verdict is the support predicate, not the "
        "rate.",
        "E26 D4: `evidence.py cleanroom --commit` runs run-all without --rerun-all; arm B repeats the clean-room steps "
        "(worktree add --detach, cleanroom_build, run-all --rerun-all, bundle, worktree remove and prune, main checkout "
        "state compared before and after) so every arm reruns every entry.",
    };
}

std::vector<Constant> constants() {
    Json arms = Json::array(), pairs = Json::array();
    for (const char* a : kArms) arms.push(Json(a));
    for (const auto& p : kPairs) pairs.push(m4::strArray({p.name, p.a, p.b}));
    return {{"CONTROL", Json(kControl)},
            {"ARMS", arms},
            {"PAIRS", pairs},
            {"CENSUS_SCHEMA", Json(kCensusSchema)},
            {"ARM_TIMEOUT", Json(static_cast<std::int64_t>(kArmTimeout))},
            {"DEVIATIONS", m4::strArray(deviations())}};
}

bool startsWith(const std::string& s, const std::string& p) { return s.compare(0, p.size(), p) == 0; }

std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::size_t at = 0;
    for (;;) {
        const auto k = s.find(sep, at);
        out.push_back(s.substr(at, k == std::string::npos ? std::string::npos : k - at));
        if (k == std::string::npos) return out;
        at = k + 1;
    }
}

// re.fullmatch(r"E-\d+", s) (ASCII digits).
bool entryDir(const std::string& s) {
    if (s.size() < 3 || s[0] != 'E' || s[1] != '-') return false;
    return std::all_of(s.begin() + 2, s.end(), [](unsigned char ch) { return std::isdigit(ch) != 0; });
}

// The bundle entries without its manifest (evidence.bundle_entries).
using Entries = std::map<std::string, std::string>;
Entries entriesOf(const fs::path& bundle) {
    Entries e = openBundle(bundle);
    e.erase("bundle-manifest.json");
    return e;
}

// A bundle named in steps.json as {path, sha256}: its path when the file is there with that sha256, else nullopt with a
// technical-failure record.
std::optional<fs::path> keptBundle(const EntryInput& in, EntryOutput& out, const Json& ref) {
    if (!ref.isObject() || !ref["path"].isString()) return std::nullopt;
    const std::string rel = ref["path"].asString();
    const fs::path p = in.runDir / pathFromUtf8(rel);
    const auto sha = fileSha256(p);
    if (!sha) {
        out.technicalFailures.push(technicalFailure(rel, "kept_file.missing"));
        return std::nullopt;
    }
    if (!ref["sha256"].isString() || *sha != ref["sha256"].asString()) {
        out.technicalFailures.push(technicalFailure(rel, "kept_file.hash_mismatch"));
        return std::nullopt;
    }
    return p;
}

// writers(lineage, path): the lineage records that name a content path, with their activities; null without a folder.
Json writers(const fs::path& lineage, const std::string& path) {
    std::error_code ec;
    if (!fs::is_directory(lineage, ec)) return Json();
    std::vector<std::pair<std::string, fs::path>> recs;
    for (const auto& de : fs::directory_iterator(lineage, ec)) {
        std::string name = pathToUtf8(de.path().filename()), low = name;
        std::transform(low.begin(), low.end(), low.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
        if (low.size() >= 5 && low.compare(low.size() - 5, 5, ".json") == 0) recs.emplace_back(low, de.path());
    }
    std::sort(recs.begin(), recs.end());
    Json out = Json::array();
    for (const auto& [low, p] : recs) {
        const auto text = readBytes(p);
        if (!text || text->find(path) == std::string::npos) continue;
        Json acts = Json::array();
        if (const auto doc = parseJson(*text); doc && doc->isObject() && doc->contains("activity") &&
                                               (*doc)["activity"].isObject())
            for (const auto& kv : (*doc)["activity"].asObject()) acts.push(Json(kv.first));
        Json r = Json::object();
        r["record"] = Json(pathToUtf8(p.filename()));
        r["activities"] = acts;
        out.push(r);
    }
    return out;
}

Json comparePair(const std::string& name, const fs::path& ref, const fs::path& cand, const fs::path& lineage) {
    const Json cmp = compareReport(ref, cand);
    Json out = Json::object();
    out["pair"] = Json(name);
    out["verdict"] = cmp["outcome"];
    Json roots = Json::array();
    roots.push(cmp["reference"]["content_root"]);
    roots.push(cmp["candidate"]["content_root"]);
    out["content_roots"] = roots;
    if (cmp["outcome"].asString() == "invalid_bundle") {
        out["invalid"] = cmp["invalid"];
        return out;
    }
    std::set<std::string> paths;
    for (const auto* side : {&ref, &cand})
        for (const auto& kv : entriesOf(*side))
            if (startsWith(kv.first, "content/")) paths.insert(kv.first.substr(8));
    Json mism = Json::array();
    for (const auto& d : cmp["content_differences"].asArray()) {
        const std::string p = d["path"].asString();
        const auto parts = split(p, '/');
        Json m = d;
        m["pair"] = Json(name);
        const auto it = std::find_if(parts.begin(), parts.end(), entryDir);
        m["entry"] = it == parts.end() ? Json() : Json(*it);
        m["stage"] = Json(parts.back());
        const Json found = writers(lineage, p);
        m["lineage"] = found.isNull() ? Json("absent") : found;
        mism.push(m);
    }
    const auto n = static_cast<std::int64_t>(paths.size()), k = static_cast<std::int64_t>(mism.asArray().size());
    out["content_files"] = Json(n);
    out["identical"] = Json(n - k);
    out["identity_rate"] = n ? Json(static_cast<double>(n - k) / static_cast<double>(n)) : Json();
    out["mismatches"] = mism;
    Json env = Json::array();
    for (const auto& e : cmp["environment_differences"].asArray()) {
        Json x = Json::object();
        x["path"] = e["path"];
        x["fields"] = e["fields"];
        env.push(x);
    }
    out["environment"] = env;
    return out;
}

std::vector<std::string> releaseProblems(const fs::path& bundle) {
    const auto e = entriesOf(bundle);
    if (e.count(std::string("content/") + kControl))
        return {pathToUtf8(bundle.filename()) + " holds content/" + kControl};
    return {};
}

Json notRunOf(const fs::path& bundle) {
    const auto e = entriesOf(bundle);
    const auto it = e.find("content/summary.json");
    const auto doc = parseJson(it == e.end() ? std::string("{}") : it->second);
    if (!doc || !doc->isObject()) return Json();
    std::vector<Json> ids;
    const Json& list = (*doc)["entries"];
    if (list.isArray())
        for (const auto& x : list.asArray())
            if (x.isObject() && x["status"].isString() && x["status"].asString() == "not_run") ids.push_back(x["id"]);
    std::stable_sort(ids.begin(), ids.end(), m4::pyLess);
    Json out = Json::array();
    for (auto& v : ids) out.push(v);
    return out;
}

// datetime.fromisoformat (after "Z" -> "+00:00"): microseconds since 1970 and whether an offset was given.
std::optional<std::pair<std::int64_t, bool>> isoMicros(const std::string& s) {
    auto num = [&](std::size_t at, std::size_t len) -> std::optional<int> {
        if (at + len > s.size()) return std::nullopt;
        int v = 0;
        for (std::size_t i = at; i < at + len; ++i) {
            if (!std::isdigit(static_cast<unsigned char>(s[i]))) return std::nullopt;
            v = v * 10 + (s[i] - '0');
        }
        return v;
    };
    const auto y = num(0, 4), mo = num(5, 2), d = num(8, 2);
    if (!y || !mo || !d || s.size() < 10 || s[4] != '-' || s[7] != '-' || *mo < 1 || *mo > 12 || *d < 1 || *d > 31)
        return std::nullopt;
    std::int64_t us = 0;
    std::size_t at = 10;
    bool aware = false;
    if (at < s.size()) {
        if (s[at] != 'T' && s[at] != ' ') return std::nullopt;
        const auto h = num(at + 1, 2);
        if (!h || *h > 23) return std::nullopt;
        at += 3;
        int mi = 0, se = 0;
        std::int64_t frac = 0;
        if (at < s.size() && s[at] == ':') {
            const auto m = num(at + 1, 2);
            if (!m || *m > 59) return std::nullopt;
            mi = *m;
            at += 3;
            if (at < s.size() && s[at] == ':') {
                const auto sc = num(at + 1, 2);
                if (!sc || *sc > 59) return std::nullopt;
                se = *sc;
                at += 3;
                if (at < s.size() && (s[at] == '.' || s[at] == ',')) {
                    std::size_t k = at + 1;
                    int digits = 0;
                    while (k < s.size() && std::isdigit(static_cast<unsigned char>(s[k]))) {
                        if (digits++ < 6) frac = frac * 10 + (s[k] - '0');
                        ++k;
                    }
                    for (; digits < 6; ++digits) frac *= 10;
                    if (k == at + 1) return std::nullopt;
                    at = k;
                }
            }
        }
        us = (*h * 3600LL + mi * 60LL + se) * 1000000LL + frac;
        if (at < s.size()) {
            if (s[at] != '+' && s[at] != '-') return std::nullopt;
            const int sign = s[at] == '+' ? 1 : -1;
            const auto oh = num(at + 1, 2), om = num(at + 4, 2);
            if (!oh || !om || at + 3 >= s.size() || s[at + 3] != ':' || at + 6 != s.size()) return std::nullopt;
            us -= sign * (*oh * 3600LL + *om * 60LL) * 1000000LL;
            aware = true;
        }
    }
    // days from civil (Howard Hinnant)
    const int yy = *y - (*mo <= 2 ? 1 : 0);
    const int era = (yy >= 0 ? yy : yy - 399) / 400;
    const int yoe = yy - era * 400;
    const int doy = (153 * (*mo + (*mo > 2 ? -3 : 9)) + 2) / 5 + *d - 1;
    const int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    const std::int64_t days = static_cast<std::int64_t>(era) * 146097 + doe - 719468;
    return std::make_pair(days * 86400LL * 1000000LL + us, aware);
}

Json stageTimes(const fs::path& bundle) {
    Json out = Json::object();
    for (const auto& [name, raw] : entriesOf(bundle)) {
        const std::string pre = "environment/raw/", post = "/manifest.json";
        if (!startsWith(name, pre) || name.size() < pre.size() + post.size() ||
            name.compare(name.size() - post.size(), post.size(), post) != 0)
            continue;
        const std::string id = name.substr(pre.size(), name.size() - pre.size() - post.size());
        if (!entryDir(id)) continue;
        Json v;
        const auto man = parseJson(raw);
        if (man && man->isObject() && (*man)["started_utc"].isString() && (*man)["ended_utc"].isString()) {
            auto z = [](std::string t) {
                for (auto k = t.find('Z'); k != std::string::npos; k = t.find('Z', k + 6)) t.replace(k, 1, "+00:00");
                return t;
            };
            const auto a = isoMicros(z((*man)["started_utc"].asString()));
            const auto b = isoMicros(z((*man)["ended_utc"].asString()));
            if (a && b && a->second == b->second) v = Json(static_cast<double>(b->first - a->first) / 1e6);
        }
        out[id] = v;
    }
    return out;
}

Json controlVerdict(const EntryInput& in, EntryOutput& out) {
    Json diffs = Json::array();
    const Json& refs = in.steps["control"];
    if (refs.isArray() && refs.asArray().size() == 2) {
        const auto a = keptBundle(in, out, refs.asArray()[0]);
        const auto b = keptBundle(in, out, refs.asArray()[1]);
        if (a && b) {
            std::vector<std::string> paths;
            const Json cmp = compareReport(*a, *b);
            if (cmp["content_differences"].isArray())
                for (const auto& d : cmp["content_differences"].asArray()) paths.push_back(d["path"].asString());
            std::sort(paths.begin(), paths.end());
            for (auto& p : paths) diffs.push(Json(p));
        }
    }
    Json c = Json::object();
    c["token_path"] = Json(kControl);
    c["differences"] = diffs;
    c["detected"] = Json(diffs.asArray().size() == 1 && diffs.asArray()[0].asString() == kControl);
    return c;
}

struct Arm {
    std::optional<fs::path> bundle;
    Json failedStep;
    Json mainUnchanged;  // B only: true | false | null
};

Json withReason(Json r, const char* outcome, const std::string& reason) {
    r["outcome"] = Json(outcome);
    r["reason"] = Json(reason);
    return r;
}

EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    if (in.steps["context"]["dry_run"].isBool() && in.steps["context"]["dry_run"].asBool()) {
        Json r = Json::object(), cov = Json::array();
        for (const char* n : kArms) {
            Json u = Json::object();
            u["unit"] = Json(n);
            u["status"] = Json("not_run");
            cov.push(u);
        }
        r["coverage"] = cov;
        r["family"] = Json();
        r["moves"] = Json::array();
        out.result = withReason(r, "not_estimable",
                                "arms not run: dry run without the evidence build (the three pipeline runs happen only "
                                "in the registered run)");
        return out;
    }
    const Json& armsIn = needObject(in.steps, "arms", "steps.json", "steps.json");
    std::map<std::string, Arm> arms;
    for (const char* n : kArms) {
        const Json& a = needObject(armsIn, n, "steps.json arms", "steps.json");
        Arm arm;
        arm.failedStep = a["failed_step"];
        arm.mainUnchanged = a["main_checkout_unchanged"];
        if (arm.failedStep.isObject())
            out.exclusions.push([&] {
                Json e = Json::object();
                e["unit"] = Json(std::string("arm ") + n);
                e["reason"] = Json("step " + arm.failedStep["name"].asString() + " exit " +
                                   pyDumpsLine(arm.failedStep["exit_code"]));
                return e;
            }());
        if (!a["bundle"].isNull()) arm.bundle = keptBundle(in, out, a["bundle"]);
        arms[n] = arm;
    }
    const Json control = controlVerdict(in, out);

    Json common = Json::object(), cov = Json::array();
    for (const char* n : kArms) {
        Json u = Json::object();
        u["unit"] = Json(n);
        u["status"] = Json(arms[n].bundle ? "bundled" : "failed");
        cov.push(u);
    }
    common["coverage"] = cov;
    common["family"] = Json();
    common["moves"] = Json::array();
    common["control"] = control;

    std::string why;
    for (const char* n : kArms) {
        const Arm& a = arms[n];
        if (a.bundle) continue;
        why += why.empty() ? "" : "; ";
        why += a.failedStep.isObject() ? std::string("arm ") + n + " step " + a.failedStep["name"].asString() +
                                             " exit " + pyDumpsLine(a.failedStep["exit_code"])
                                       : std::string("arm ") + n + " has no bundle";
    }
    if (!why.empty()) {
        out.result = withReason(common, "not_estimable", "incomplete run, not repeated: " + why);
        return out;
    }
    std::string held;
    for (const char* n : kArms)
        for (const auto& p : releaseProblems(*arms[n].bundle)) held += (held.empty() ? "" : "; ") + p;
    if (!held.empty()) {
        out.result = withReason(common, "not_estimable", "control file in an arm bundle: " + held);
        return out;
    }
    if (arms["B"].mainUnchanged.isBool() && !arms["B"].mainUnchanged.asBool()) {
        out.result = withReason(common, "not_estimable", "the clean-room arm left the main checkout changed");
        return out;
    }
    Json pairs = Json::object();
    for (const auto& p : kPairs)
        pairs[p.name] = comparePair(p.name, *arms[p.a].bundle, *arms[p.b].bundle, arms[p.a].bundle->parent_path() / "lineage");
    Json notRun = Json::object(), stages = Json::object(), roots = Json::object();
    for (const char* n : kArms) {
        notRun[n] = notRunOf(*arms[n].bundle);
        stages[n] = stageTimes(*arms[n].bundle);
    }
    roots["A"] = pairs["A-B"]["content_roots"].asArray()[0];
    roots["B"] = pairs["A-B"]["content_roots"].asArray()[1];
    roots["A_repeat"] = pairs["A-A_repeat"]["content_roots"].asArray()[1];
    Json census = Json::object();
    census["schema"] = Json(kCensusSchema);
    census["pairs"] = pairs;
    census["not_run"] = notRun;
    census["control"] = control;
    census["content_roots"] = roots;
    census["stage_seconds"] = stages;
    census["main_checkout_unchanged"] = arms["B"].mainUnchanged;
    const std::string text = pyDumps(census, 1) + "\n";
    if (!writeBytes(in.runDir / "census.json", text))
        throw EvidenceError(kExitIo, "entry.io.write", "cannot write census.json");
    out.written["census.json"] = Json(sha256(text));

    std::string invalid;
    for (const auto& p : kPairs)
        if (pairs[p.name]["verdict"].asString() == "invalid_bundle") invalid += (invalid.empty() ? "" : ", ") + std::string(p.name);
    if (!invalid.empty()) {
        out.result = withReason(common, "not_estimable", "invalid bundle in pair " + invalid);
        return out;
    }
    Json secondary = Json::object(), envFields = Json::object(), counts = Json::object();
    secondary["repeat_identity_rate"] = pairs["A-A_repeat"]["identity_rate"];
    for (const auto& p : kPairs) envFields[p.name] = pairs[p.name]["environment"];
    secondary["environment_fields"] = envFields;
    for (const char* n : kArms)
        counts[n] = notRun[n].isArray() ? Json(static_cast<std::int64_t>(notRun[n].asArray().size())) : Json();
    secondary["not_run_counts"] = counts;
    secondary["stage_seconds"] = stages;
    secondary["control"] = control;
    Json primary = Json::object();
    primary["metric"] = Json("file identity rate A vs B (identical content files over the union of content paths)");
    primary["estimate"] = pairs["A-B"]["identity_rate"];
    primary["mde"] = Json("not_applicable (census)");
    primary["content_roots"] = roots;
    primary["content_files"] = pairs["A-B"]["content_files"];
    primary["identical"] = pairs["A-B"]["identical"];
    common["primary"] = primary;
    common["secondary"] = secondary;

    std::vector<Json> mism;
    for (const auto& p : kPairs)  // pairs.values() in insertion order: A-B, then A-A_repeat
        for (const auto& m : pairs[p.name]["mismatches"].asArray()) mism.push_back(m);
    std::set<std::string> distinct;
    for (const auto& kv : roots.asObject()) distinct.insert(pyDumpsLine(kv.second));
    if (!mism.empty() || distinct.size() != 1) {
        std::string r = std::to_string(mism.size()) + " content mismatch(es): ";
        for (std::size_t i = 0; i < mism.size(); ++i)
            r += (i ? ", " : "") + mism[i]["pair"].asString() + " " + mism[i]["path"].asString();
        out.result = withReason(common, "contrary", r);
        return out;
    }
    if (!control["detected"].asBool()) {
        std::string r = "positive control not detected";
        if (!control["differences"].asArray().empty()) {
            r += " (differences: ";
            for (std::size_t i = 0; i < control["differences"].asArray().size(); ++i)
                r += (i ? ", " : "") + control["differences"].asArray()[i].asString();
            r += ")";
        }
        out.result = withReason(common, "not_estimable", r);
        return out;
    }
    common["outcome"] = Json("support");
    out.result = common;
    return out;
}

}  // namespace

EntryDef e26Entry() {
    EntryDef e;
    e.id = "E26";
    e.summary = "end-to-end autonomous rerun reproducibility (MG-825, R6-087; migrated by MG-948)";
    e.constants = constants();
    e.deviations = deviations();
    e.analyze = analyze;
    return e;
}

}  // namespace mgevidence::entries
