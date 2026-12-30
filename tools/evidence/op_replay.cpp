// The operator's agent-free replay and report (MG-958; port of scripts/experiments/studio.py op_replay, Normalizer,
// blob, same_content, replay_inputs, place_input, template_ok, provider_of, replay_step, files_problem, script_check,
// replay_rejections and op_report). The volatile list scripts/experiments/studio_volatile.json is read, never edited.
// See op.h.
#include "op.h"

#include "canonjson.h"
#include "run.h"
#include "secret.h"
#include "transcript.h"

#include <algorithm>
#include <regex>
#include <set>

namespace mgevidence::op {

namespace {

const char* const kCompared[] = {"exit", "stdout_sha256", "envelope_revision", "envelope_content_hash", "files",
                                 "runner_result_sha256"};
const char* const kBuildFields[] = {"source_commit", "preset", "compiler", "build_type"};

std::string slashed(std::string s) {
    std::replace(s.begin(), s.end(), '\\', '/');
    return s;
}

char lowerAscii(char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; }

std::size_t codePoints(const std::string& s) {
    std::size_t n = 0;
    for (unsigned char c : s)
        if ((c & 0xC0) != 0x80) ++n;
    return n;
}

// len(re.escape(p)): Python 3.7+ escapes ()[]{}?*+-|^$\.&~# and the whitespace \t\n\r\v\f.
std::size_t escapedLength(const std::string& p) {
    static const std::string special = std::string("()[]{}?*+-|^$\\.&~# \t\n\r\v\f");
    std::size_t n = codePoints(p);
    for (char c : p)
        if (special.find(c) != std::string::npos) ++n;
    return n;
}

// pattern.sub(token, v) for re.compile(re.escape(p), re.I): every non-overlapping case-insensitive match, left to right.
std::string replaceCi(const std::string& v, const std::string& p, const std::string& token) {
    if (p.empty()) {
        std::string out;  // an empty pattern matches between every character
        for (char c : v) out += token + std::string(1, c);
        return out + token;
    }
    std::string out;
    std::size_t i = 0;
    while (i < v.size()) {
        bool match = i + p.size() <= v.size();
        for (std::size_t k = 0; match && k < p.size(); ++k) match = lowerAscii(v[i + k]) == lowerAscii(p[k]);
        if (match) {
            out += token;
            i += p.size();
        } else {
            out.push_back(v[i++]);
        }
    }
    return out;
}

struct Normalizer {
    std::set<std::string> keys, presenceOnly;
    std::vector<std::pair<std::string, std::string>> pairs;  // (literal, token), longest escaped pattern first

    Normalizer(const mg::Json& vol, const std::vector<std::pair<std::string, std::string>>& anchors) {
        for (const auto& k : vol["json_keys"].asArray()) keys.insert(k.asString());
        for (const auto& k : vol["presence_only_files"].asArray()) presenceOnly.insert(k.asString());
        for (const auto& [path, token] : anchors) {
            std::string p = slashed(path);
            while (!p.empty() && p.back() == '/') p.pop_back();
            std::string back = p;
            std::replace(back.begin(), back.end(), '/', '\\');
            pairs.emplace_back(p, token);
            pairs.emplace_back(back, token);
        }
        std::stable_sort(pairs.begin(), pairs.end(),
                         [](const auto& a, const auto& b) { return escapedLength(a.first) > escapedLength(b.first); });
    }

    mg::Json walk(const mg::Json& v) const {
        if (v.isObject()) {
            mg::Json o = mg::Json::object();
            for (const auto& [k, x] : v.asObject())
                if (!keys.count(k)) o[k] = walk(x);
            return o;
        }
        if (v.isArray()) {
            mg::Json a = mg::Json::array();
            for (const auto& x : v.asArray()) a.push(walk(x));
            return a;
        }
        if (v.isString()) {
            std::string s = v.asString();
            for (const auto& [p, token] : pairs) s = replaceCi(s, p, token);
            return s.find('{') != std::string::npos ? mg::Json(slashed(s)) : mg::Json(s);
        }
        return v;
    }

    std::optional<std::string> operator()(const std::string& data) const {
        const auto doc = parseJson(data);
        if (!doc) return std::nullopt;
        return canonical(walk(*doc));
    }
};

std::string digestName(const mg::Json& d) { return d.isString() ? d.asString() : d.isNull() ? "None" : d.dump(); }

// blob: the kept bytes of a recorded sha256 (blobs/, else a fallback file whose sha256 still matches).
std::optional<std::string> blob(const Session& s, const mg::Json& digest, const std::optional<fs::path>& fallback = std::nullopt) {
    const fs::path path = s.dir / "blobs" / pathFromUtf8(digestName(digest));
    if (isFile(path)) return readBytes(path);
    if (fallback && fileSha(*fallback) == digest) {
        auto data = readBytes(*fallback);
        if (!data) throw std::runtime_error("[Errno 2] No such file or directory: '" + pathToUtf8(*fallback) + "'");
        return data;
    }
    return std::nullopt;
}

bool sameContent(const Session& s, const mg::Json& a, const mg::Json& b, const Normalizer& norm,
                 const std::optional<fs::path>& fallback = std::nullopt) {
    const auto x = blob(s, a, fallback), y = blob(s, b);
    if (!x || !y) return false;
    const auto nx = norm(*x);
    return nx && nx == norm(*y);
}

std::vector<mg::Json> replayInputs(const Session& s, const std::vector<mg::Json>& recs) {
    std::vector<mg::Json> out;
    const fs::path path = s.dir / "inputs.jsonl";
    if (isFile(path)) {
        for (const auto& line : splitLinesText(readBytes(path).value_or("")))
            if (line.find_first_not_of(" \t\f\v") != std::string::npos) {
                auto doc = parseJson(line);
                if (!doc) throw std::runtime_error("an inputs.jsonl line is not JSON");
                out.push_back(*doc);
            }
        return out;
    }
    std::set<std::string> produced;
    for (const auto& r : recs)
        if (r["kind"] == mg::Json("child") && r["files"].isArray())
            for (const auto& f : r["files"].asArray()) produced.insert(f["path"].asString());
    std::error_code ec;
    if (!fs::is_directory(s.scratch, ec)) return out;
    for (const auto& [k, v] : scratchHashes(s.scratch)) {
        if (produced.count(k)) continue;
        mg::Json item = mg::Json::object();
        item["after_children"] = mg::Json(0);
        item["path"] = k;
        item["sha256"] = v;
        out.push_back(item);
    }
    return out;
}

mg::Json placeInput(const Session& s, const mg::Json& item, const fs::path& fresh) {
    const std::string path = item["path"].asString();
    const auto data = blob(s, item["sha256"], s.scratch / pathFromUtf8(path));
    if (!data) throw OpError("io", "op.io.input", "recorded input " + path + " is no longer available");
    const fs::path target = fresh / pathFromUtf8(path);
    std::error_code ec;
    fs::create_directories(target.parent_path(), ec);
    writeBytes(target, *data);
    mg::Json o = mg::Json::object();
    o["path"] = path;
    o["sha256"] = item["sha256"];
    return o;
}

bool templateOk(const mg::Json& id, const std::vector<std::string>& argv) {
    const std::vector<std::string>* t = id.isString() ? templateOf(id.asString()) : nullptr;
    if (!t || argv.empty()) return false;
    static const std::regex binProgram(R"(\{bin\}/[A-Za-z0-9_.-]+)");
    for (std::size_t k = 0; k < std::min(t->size(), argv.size()); ++k) {
        const std::string& part = (*t)[k];
        if (part == "{words}" || part == "{options}" || part == "{build}" || part == "{entry}") return true;
        if (part == "{bin}/{program}") {
            if (!std::regex_match(argv[k], binProgram)) return false;
        } else if (part != argv[k]) {
            return false;
        }
    }
    return argv.size() >= t->size();
}

std::optional<std::string> providerOf(const std::vector<std::string>& argv) {
    for (std::size_t i = 0; i < argv.size(); ++i) {
        if (argv[i] == "--provider" && i + 1 < argv.size()) return argv[i + 1];
        if (argv[i].rfind("--provider=", 0) == 0) return argv[i].substr(11);
    }
    return std::nullopt;
}

mg::Json pathMissing(const std::string& path, const char* key, const mg::Json& sha) {
    mg::Json o = mg::Json::object();
    o["path"] = path;
    if (key) o[key] = true;
    else o["sha256"] = sha;
    return o;
}

void addVolatile(mg::Json& step, const char* field) {
    mg::Json& list = step["volatile_only"];
    const auto& a = list.asArray();
    if (std::find(a.begin(), a.end(), mg::Json(field)) == a.end()) list.push(mg::Json(field));
}

// files_problem: (recorded, replayed) of the first differing output file (missing, extra or other content).
std::optional<std::pair<mg::Json, mg::Json>> filesProblem(const Session& s, const mg::Json& recorded, const mg::Json& replayed,
                                                         const Normalizer& norm, mg::Json& step) {
    std::map<std::string, mg::Json> a, b;
    for (const auto& f : recorded.isArray() ? recorded.asArray() : mg::JsonArray{}) a[f["path"].asString()] = f["sha256"];
    for (const auto& f : replayed.isArray() ? replayed.asArray() : mg::JsonArray{}) b[f["path"].asString()] = f["sha256"];
    std::set<std::string> all;
    for (const auto& [k, v] : a) all.insert(k);
    for (const auto& [k, v] : b) all.insert(k);
    for (const auto& path : all) {
        if (!b.count(path)) return std::make_pair(pathMissing(path, nullptr, a[path]), pathMissing(path, "missing", mg::Json()));
        if (!a.count(path)) return std::make_pair(pathMissing(path, "extra", mg::Json()), pathMissing(path, nullptr, b[path]));
        if (a[path] == b[path]) continue;
        const auto slash = path.rfind('/');
        if (norm.presenceOnly.count(slash == std::string::npos ? path : path.substr(slash + 1))) {
            addVolatile(step, "files");
            continue;
        }
        if (!sameContent(s, a[path], b[path], norm, s.scratch / pathFromUtf8(path)))
            return std::make_pair(pathMissing(path, nullptr, a[path]), pathMissing(path, nullptr, b[path]));
        addVolatile(step, "files");
    }
    return std::nullopt;
}

std::vector<std::string> strings(const mg::Json& a) {
    std::vector<std::string> out;
    for (const auto& x : a.isArray() ? a.asArray() : mg::JsonArray{}) out.push_back(x.asString());
    return out;
}

// script_check: a `studio run --transcript T` step is also checked with `studio replay` on the kept bytes of T.
void scriptCheck(Session& s, const mg::Json& r, const fs::path& bin, const fs::path& fresh, std::vector<mg::Json>& newRecs,
                 mg::Json& step) {
    const std::vector<std::string> argv = strings(r["argv"]);
    const auto at = std::find(argv.begin(), argv.end(), "--transcript");
    const std::string t = *(at + 1);
    std::optional<std::string> rel;
    if (t.rfind("{scratch}/", 0) == 0) rel = t.substr(10);
    if (!rel && t.rfind("{", 0) != 0 && !pathFromUtf8(t).is_absolute()) rel = pathToUtf8(pathFromUtf8(t));
    mg::Json digest;
    if (rel)
        for (const auto& f : r["files"].isArray() ? r["files"].asArray() : mg::JsonArray{})
            if (f["path"] == mg::Json(*rel)) {
                digest = f["sha256"];
                break;
            }
    std::optional<std::string> data;
    if (digest.isString() && !digest.asString().empty() && rel) data = blob(s, digest, s.scratch / pathFromUtf8(*rel));
    if (!data) {
        step["verdict"] = "mismatch";
        step["field"] = "script_replay";
        step["recorded"] = t;
        mg::Json m = mg::Json::object();
        m["missing"] = true;
        step["replayed"] = m;
        return;
    }
    const fs::path copy = s.dir / "replay-check" / (std::to_string(r["seq"].asInt()) + ".jsonl");
    std::error_code ec;
    fs::create_directories(copy.parent_path(), ec);
    writeBytes(copy, *data);
    std::vector<std::string> check = {s.expand(argv[0], bin), "studio", "replay", "--transcript", run::nativeString(copy)};
    for (std::size_t i = 0; i + 1 < argv.size(); ++i)
        if (argv[i] == "--input" || argv[i] == "--project" || argv[i] == "--seed" || argv[i] == "--clock") {
            check.push_back(argv[i]);
            check.push_back(s.expand(argv[i + 1], bin, fresh));
        }
    check.push_back("--json");
    Child c = runChild(s, "replay", "studio", check, bin, fresh);
    newRecs.push_back(c.rec);
    const mg::Json res = jsonOut(c.out).value_or(mg::Json::object())["result"];
    const mg::Json outcome = res.isObject() ? res["outcome"] : mg::Json();
    mg::Json sr = mg::Json::object();
    sr["exit"] = c.rec["exit"];
    sr["outcome"] = outcome;
    step["script_replay"] = sr;
    if (step["verdict"] == mg::Json("identical") &&
        (!(c.rec["exit"].isInt() && c.rec["exit"].asInt() == kExitOk) || outcome != mg::Json("identical"))) {
        step["verdict"] = "mismatch";
        step["field"] = "script_replay";
        step["recorded"] = "identical";
        step["replayed"] = outcome;
    }
}

mg::Json replayStep(Session& s, const mg::Json& r, const fs::path& bin, const fs::path& fresh, const Normalizer& norm,
                    std::vector<mg::Json>& newRecs) {
    const std::vector<std::string> argv = strings(r["argv"]);
    mg::Json words;
    if (r["template"] == mg::Json("studio")) {
        words = mg::Json::array();
        for (std::size_t k = 2; k < argv.size(); ++k) {
            if (argv[k].rfind("--", 0) == 0) break;
            words.push(mg::Json(argv[k]));
        }
    }
    mg::Json step = mg::Json::object();
    step["seq"] = r["seq"];
    step["template"] = r["template"];
    step["command"] = words;
    step["verdict"] = "identical";
    step["field"] = mg::Json();
    step["code"] = mg::Json();
    step["recorded"] = mg::Json();
    step["replayed"] = mg::Json();
    step["volatile_only"] = mg::Json::array();
    step["script_replay"] = mg::Json();
    if (!templateOk(r["template"], argv)) {
        step["verdict"] = "refused";
        step["field"] = "template";
        step["code"] = "op.replay.template";
        return step;
    }
    static const std::regex replayProvider("^(offline|mock:.+|replay:.+)$");
    if (const auto provider = providerOf(argv); provider && !std::regex_search(*provider, replayProvider)) {
        step["verdict"] = "refused";
        step["field"] = "provider";
        step["code"] = "op.replay.provider_refused";
        step["recorded"] = *provider;
        return step;
    }
    std::vector<std::string> expanded;
    for (const auto& a : argv) expanded.push_back(s.expand(a, bin, fresh));
    Child c = runChild(s, "replay", r["template"].asString(), expanded, bin, fresh);
    newRecs.push_back(c.rec);
    for (const char* field : kCompared) {
        const mg::Json a = r[field], b = c.rec[field];
        if (std::string(field) == "files") {
            if (const auto problem = filesProblem(s, a, b, norm, step)) {
                step["verdict"] = "mismatch";
                step["field"] = "files";
                step["recorded"] = problem->first;
                step["replayed"] = problem->second;
                return step;
            }
            continue;
        }
        if (a == b) continue;
        if ((std::string(field) == "stdout_sha256" || std::string(field) == "runner_result_sha256") && sameContent(s, a, b, norm)) {
            addVolatile(step, field);
            continue;
        }
        step["verdict"] = "mismatch";
        step["field"] = field;
        step["recorded"] = a;
        step["replayed"] = b;
        return step;
    }
    if (words == [] {
            mg::Json w = mg::Json::array();
            w.push(mg::Json("run"));
            return w;
        }() && std::find(argv.begin(), argv.end(), "--transcript") != argv.end())
        scriptCheck(s, r, bin, fresh, newRecs, step);
    return step;
}

mg::Json replayRejections(const Session& s, const std::vector<mg::Json>& recs) {
    std::map<std::string, mg::Json> side;
    if (isFile(s.dir / "rejected.jsonl"))
        for (const auto& line : splitLinesText(readBytes(s.dir / "rejected.jsonl").value_or("")))
            if (line.find_first_not_of(" \t\f\v") != std::string::npos) {
                const auto e = parseJson(line);
                if (!e) throw std::runtime_error("a rejected.jsonl line is not JSON");
                side[(*e)["record_sha256"].asString()] = *e;
            }
    mg::Json catalog;
    if (isFile(s.dir / "catalog.json")) {
        const auto doc = parseJson(readBytes(s.dir / "catalog.json").value_or(""));
        if (!doc) throw std::runtime_error("catalog.json is not JSON");
        catalog = *doc;
    }
    static const std::regex refusalOnRequest(R"(^op\.(usage|validation)\.)");
    mg::Json rows = mg::Json::array();
    for (const auto& r : recs) {
        if (r["kind"] != mg::Json("rejected")) continue;
        mg::Json row = mg::Json::object();
        row["seq"] = r["seq"];
        row["code"] = r["code"];
        row["replayed_code"] = mg::Json();
        row["verdict"] = "withheld";
        row["reason"] = mg::Json();
        const auto e = side.find(r["sha256"].asString());
        const std::string code = r["code"].isString() ? r["code"].asString() : "";
        if (code == "op.validation.secret_like") {
            row["reason"] = "secret_like";
        } else if (e == side.end()) {
            row["reason"] = "no_argv";
        } else if (!std::regex_search(code, refusalOnRequest)) {
            row["reason"] = "session_state";
        } else {
            const auto replayed = revalidate(s, e->second, catalog);
            row["replayed_code"] = replayed ? mg::Json(*replayed) : mg::Json();
            row["verdict"] = row["replayed_code"] == r["code"] ? "identical" : "mismatch";
        }
        rows.push(row);
    }
    return rows;
}

// MG-5348: a replay works on copies in the session's own folders. When it ends, also with a refusal, those that hold a key-shaped
// value are deleted; the report and all other copies stay.
struct KeyedCopies {
    std::vector<fs::path> folders;
    ~KeyedCopies() {
        try {
            for (const auto& folder : folders) {
                std::error_code walk, ec;
                std::vector<fs::path> files;
                for (fs::recursive_directory_iterator it(folder, walk), end; !walk && it != end; it.increment(walk))
                    if (it->is_regular_file(ec)) files.push_back(it->path());
                for (const auto& f : files)
                    if (const auto data = readBytes(f); data && keyShapedText(*data)) fs::remove(f, ec);
            }
        } catch (const std::exception&) {  // the replay's own result counts
        }
    }
};

std::string pyStr(const mg::Json& v) {
    if (v.isNull()) return "None";
    if (v.isString()) return v.asString();
    if (v.isBool()) return v.asBool() ? "True" : "False";
    return v.dump();
}

}  // namespace

std::optional<std::string> normalizeForReplay(const mg::Json& vol, const std::vector<std::pair<std::string, std::string>>& anchors,
                                              const std::string& data) {
    return Normalizer(vol, anchors)(data);
}

mg::Json opReplay(const std::vector<std::string>& tokens) {
    auto [opts, pos] = parseOptions(tokens, verbOptions("replay"));
    Session s(opts);
    if (opts.get("root").empty() && s.local["root"].isString() && !s.local["root"].asString().empty())
        s.root = run::resolvePath(pathFromUtf8(s.local["root"].asString()));
    const mg::Json check = verifyTranscript(s.dir, repo() / kSchemaFile, true);
    if (check["outcome"] != mg::Json("verified")) {
        const mg::Json why = check["reason"].isString() && !check["reason"].asString().empty() ? check["reason"] : check["field"];
        throw OpError("refused", "op.replay.unverified",
                      "the transcript does not verify (" + pyStr(check["outcome"]) + " at record " + pyStr(check["step"]) +
                          ": " + pyStr(why) + "); nothing was run");
    }
    fs::path fresh;
    std::error_code ec;
    KeyedCopies copies{{s.dir / "replay-check"}};
    if (!opts.get("fresh").empty()) {
        fresh = run::resolvePath(pathFromUtf8(opts.get("fresh")));
        if (fs::exists(fresh, ec) && (!fs::is_directory(fresh, ec) || !fs::is_empty(fresh, ec)))
            throw OpError("refused", "op.replay.fresh_not_empty", "--fresh must name a new or empty folder");
    } else {
        fresh = s.dir / "replay-scratch";
        fs::remove_all(fresh, ec);
        copies.folders.push_back(fresh);
    }
    const std::vector<mg::Json> recs = s.records();
    if (opts.get("bin").empty() && !s.local.contains("bin")) throw std::runtime_error("'bin'");
    const fs::path bin = run::resolvePath(pathFromUtf8(!opts.get("bin").empty() ? opts.get("bin") : s.local["bin"].asString()));
    const mg::Json recordedBuild = recs[0]["build"].isObject() ? recs[0]["build"] : mg::Json::object();
    std::vector<std::string> programs;
    for (const auto& [p, v] : recordedBuild.asObject()) programs.push_back(p);
    auto [verRecs, build] = versionRecords(s, "replay", bin, programs);
    mg::Json differs = mg::Json::object();
    for (const auto& [p, v] : recordedBuild.asObject()) {
        mg::Json fields = mg::Json::array();
        for (const char* f : kBuildFields)
            if (!(build[p][f] == v[f])) fields.push(mg::Json(f));
        if (fields.size()) differs[p] = fields;
    }
    if (differs.size() && !opts.flag("cross-build")) {
        std::string what;
        for (const auto& [p, f] : differs.asObject()) {
            std::string list;
            for (const auto& x : f.asArray()) list += (list.empty() ? "" : ", ") + x.asString();
            what += (what.empty() ? "" : "; ") + p + ": " + list;
        }
        throw OpError("refused", "op.replay.build_mismatch",
                      "the replaying build differs from the recorded one in " + what +
                          "; nothing was run (--cross-build replays without identity evidence)");
    }
    fs::create_directories(fresh, ec);
    const auto volText = readBytes(repo() / kVolatileFile);
    const auto vol = volText ? parseJson(*volText) : std::nullopt;
    if (!vol) throw std::runtime_error("cannot read " + std::string(kVolatileFile));
    std::vector<std::pair<std::string, std::string>> anchorList;
    for (const auto& [token, path] : s.anchors(bin)) anchorList.emplace_back(run::nativeString(path), token);
    anchorList.emplace_back(run::nativeString(fresh), "{scratch}");
    const Normalizer norm(*vol, anchorList);
    std::vector<mg::Json> pending = replayInputs(s, recs);
    mg::Json inputs = mg::Json::array(), steps = mg::Json::array();
    std::vector<mg::Json> newRecs;
    long long ordinal = 0;
    for (const auto& r : recs) {
        if (r["kind"] != mg::Json("child") || r["verb"] == mg::Json("replay")) continue;
        ++ordinal;
        while (!pending.empty() && pending.front()["after_children"].asInt() < ordinal) {
            inputs.push(placeInput(s, pending.front(), fresh));
            pending.erase(pending.begin());
        }
        if (r["template"] != mg::Json("version")) steps.push(replayStep(s, r, bin, fresh, norm, newRecs));
    }
    for (const auto& x : pending) inputs.push(placeInput(s, x, fresh));
    const mg::Json rejections = replayRejections(s, recs);
    mg::Json first;
    for (const auto& st : steps.asArray())
        if (st["verdict"] != mg::Json("identical")) {
            first = st["seq"];
            break;
        }
    if (first.isNull())
        for (const auto& x : rejections.asArray())
            if (x["verdict"] == mg::Json("mismatch")) {
                first = x["seq"];
                break;
            }
    const std::string outcome = first.isNull() ? "replayed" : "replay_mismatch";
    long long identical = 0, withheld = 0;
    for (const auto& st : steps.asArray()) identical += st["verdict"] == mg::Json("identical") ? 1 : 0;
    for (const auto& x : rejections.asArray()) withheld += x["verdict"] == mg::Json("withheld") ? 1 : 0;
    mg::Json report = mg::Json::object();
    report["schema"] = kReplaySchema;
    report["session"] = s.name;
    report["chain_head"] = check["head"];
    mg::Json b = mg::Json::object();
    b["recorded"] = recordedBuild;
    b["replaying"] = build;
    b["differs"] = differs;
    b["cross_build"] = differs.size() > 0;
    report["build"] = b;
    report["volatile_version"] = (*vol)["version"];
    report["fresh"] = s.anchor(run::nativeString(fresh), bin);
    report["inputs"] = inputs;
    report["steps"] = steps;
    report["rejections"] = rejections;
    report["outcome"] = outcome;
    report["first_mismatch"] = first;
    mg::Json counts = mg::Json::object();
    counts["steps"] = mg::Json(static_cast<std::int64_t>(steps.size()));
    counts["identical"] = mg::Json(static_cast<std::int64_t>(identical));
    counts["rejections"] = mg::Json(static_cast<std::int64_t>(rejections.size()));
    counts["withheld"] = mg::Json(static_cast<std::int64_t>(withheld));
    report["counts"] = counts;
    report["identity_evidence"] = outcome == "replayed" && differs.size() == 0;
    writeBytes(fresh / "replay-report.json", dumps(report, Form::Pretty));
    std::vector<mg::Json> appended = verRecs;
    appended.insert(appended.end(), newRecs.begin(), newRecs.end());
    s.append(appended);
    return verdict(s, "replay", outcome, first, report);
}

mg::Json opReport(const std::vector<std::string>& tokens) {
    auto [opts, pos] = parseOptions(tokens, verbOptions("report"));
    Session s(opts);
    const auto recs = s.records();
    if (recs.empty()) throw std::runtime_error("list index out of range");
    const fs::path result = s.scratch / "run" / "result.json";
    mg::Json children = mg::Json::array(), verdicts = mg::Json::array();
    for (const auto& r : recs) {
        if (r["kind"] == mg::Json("child")) {
            mg::Json o = mg::Json::object();
            for (const char* k : {"seq", "verb", "template", "exit", "stdout_sha256"}) {
                if (!r.contains(k)) throw std::runtime_error(std::string("'") + k + "'");
                o[k] = r[k];
            }
            children.push(o);
        }
        if (r["kind"] == mg::Json("verdict")) {
            mg::Json o = mg::Json::object();
            for (const char* k : {"seq", "verb", "outcome", "step"}) {
                if (!r.contains(k)) throw std::runtime_error(std::string("'") + k + "'");
                o[k] = r[k];
            }
            verdicts.push(o);
        }
    }
    mg::Json out = mg::Json::object();
    out["session"] = s.name;
    out["plan_sha256"] = recs[0]["plan_sha256"];
    out["build"] = recs[0]["build"];
    out["children"] = children;
    out["verdicts"] = verdicts;
    if (isFile(result)) {
        const std::string data = readBytes(result).value_or("");
        mg::Json rr = mg::Json::object();
        rr["sha256"] = sha256(data);
        rr["outcome"] = jsonOut(data).value_or(mg::Json::object())["outcome"];
        out["runner_result"] = rr;
    } else {
        out["runner_result"] = mg::Json();
    }
    return out;
}

}  // namespace mgevidence::op
