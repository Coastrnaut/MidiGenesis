// The operator's dispatcher and verbs plan, run, studio, status and verify (MG-956/957; port of
// scripts/experiments/studio.py main, record_rejection, studio_request, place_words, validate, check_value, op_plan,
// op_run, op_studio, op_status and op_verify through the MG-908 verifier). See op.h.
#include "op.h"

#include "canonjson.h"
#include "run.h"
#include "secret.h"
#include "transcript.h"

#include <algorithm>
#include <fstream>
#include <regex>
#include <typeinfo>

namespace mgevidence::op {

namespace {

// ---- request checks (studio_request) -------------------------------------------------------------------------------
using Params = std::vector<std::pair<std::string, mg::Json>>;  // a Python dict: insertion order, assignment in place

bool hasParam(const Params& p, const std::string& n) {
    return std::any_of(p.begin(), p.end(), [&](const auto& kv) { return kv.first == n; });
}

void setParam(Params& p, const std::string& n, mg::Json v) {
    for (auto& kv : p)
        if (kv.first == n) {
            kv.second = std::move(v);
            return;
        }
    p.emplace_back(n, std::move(v));
}

std::string replaceAll(std::string s, char from, char to) {
    std::replace(s.begin(), s.end(), from, to);
    return s;
}

std::size_t codePoints(const std::string& s) {
    std::size_t n = 0;
    for (unsigned char c : s)
        if ((c & 0xC0) != 0x80) ++n;
    return n;
}

std::string idOf(const mg::Json& entry) { return entry["id"].isString() ? entry["id"].asString() : entry["id"].dump(); }

std::pair<mg::Json, std::vector<std::string>> findCommand(const mg::Json& catalog, const std::vector<std::string>& words) {
    const mg::Json* best = nullptr;
    std::size_t bestLen = 0;
    const mg::Json& cmds = catalog["commands"];
    if (cmds.isArray())
        for (const auto& c : cmds.asArray()) {
            const mg::Json& w = c["words"];
            const std::size_t n = w.isArray() ? w.size() : 0;
            bool match = n <= words.size();
            for (std::size_t k = 0; match && k < n; ++k) match = w.asArray()[k] == mg::Json(words[k]);
            if (match && (!best || n > bestLen)) {
                best = &c;
                bestLen = n;
            }
        }
    if (!best) {
        std::string joined;
        for (const auto& w : words) joined += (joined.empty() ? "" : " ") + w;
        throw OpError("usage", "op.usage.unknown_request", "unknown studio command " + (joined.empty() ? "(none)" : joined));
    }
    return {*best, std::vector<std::string>(words.begin() + static_cast<std::ptrdiff_t>(bestLen), words.end())};
}

std::optional<std::string> checkValue(const mg::Json& value, const mg::Json& spec) {
    const std::string t = spec["type"].isString() ? spec["type"].asString() : "";
    const bool isTrue = value.isBool() && value.asBool();
    if (t == "boolean" && !(value.isBool() || value == mg::Json("true") || value == mg::Json("false")))
        return "expects true or false";
    if (t == "integer") {
        static const std::regex integer("-?[0-9]+");
        if (!(value.isInt() || (value.isString() && std::regex_match(value.asString(), integer)))) return "expects an integer";
    }
    if ((t == "object" || t == "array") && isTrue) return std::string("expects ") + (t == "object" ? "an object" : "a list");
    if (t == "string") {
        if (isTrue) return "expects a value";
        if (!value.isString()) return "expects a string";
        const std::string v = value.asString();
        if (spec.contains("enum")) {
            bool in = false;
            std::string joined;
            for (const auto& e : spec["enum"].isArray() ? spec["enum"].asArray() : mg::JsonArray{}) {
                in = in || e == value;
                joined += (joined.empty() ? "" : ", ") + (e.isString() ? e.asString() : e.dump());
            }
            if (!in) return "expects one of " + joined;
        }
        if (spec.contains("pattern") && !std::regex_search(v, std::regex(spec["pattern"].asString())))
            return "does not match " + spec["pattern"].asString();
        const std::size_t len = codePoints(v);
        const auto minLen = static_cast<std::size_t>(spec["minLength"].isNumber() ? spec["minLength"].asInt() : 0);
        const auto maxLen = spec["maxLength"].isNumber() ? static_cast<std::size_t>(spec["maxLength"].asInt()) : len;
        if (len < minLen || len > maxLen) return "has the wrong length";
    }
    return std::nullopt;
}

void validate(const mg::Json& entry, const Params& params) {
    const mg::Json schema = entry["params_schema"].isObject() ? entry["params_schema"] : mg::Json::object();
    const mg::Json& props = schema["properties"];
    for (const auto& [given, value] : params) {
        std::string name = given;
        if (!props.contains(name) && props.contains(replaceAll(name, '-', '_'))) name = replaceAll(name, '-', '_');
        if (!props.contains(name)) {
            if (schema["additionalProperties"].isBool() && !schema["additionalProperties"].asBool())
                throw OpError("validation", "op.validation.params", "field " + name + ": not a parameter of studio " + idOf(entry));
            continue;
        }
        if (const auto issue = checkValue(value, props[name]))
            throw OpError("validation", "op.validation.params", "field " + name + ": " + *issue);
    }
    for (const auto& r : schema["required"].isArray() ? schema["required"].asArray() : mg::JsonArray{}) {
        const std::string name = r.asString();
        if (!hasParam(params, name) && !hasParam(params, replaceAll(name, '_', '-')))
            throw OpError("validation", "op.validation.params", "field " + name + ": required by studio " + idOf(entry));
    }
}

void placeWords(const mg::Json& entry, const std::vector<std::string>& words, Params& params) {
    const mg::Json schema = entry["params_schema"].isObject() ? entry["params_schema"] : mg::Json::object();
    const mg::Json& props = schema["properties"];
    const mg::JsonArray required = schema["required"].isArray() ? schema["required"].asArray() : mg::JsonArray{};
    auto unset = [&](const std::string& n) { return !hasParam(params, n) && !hasParam(params, replaceAll(n, '_', '-')); };
    mg::Json rest = mg::Json::array();
    for (const auto& w : words) {
        std::optional<std::string> name;
        for (const auto& r : required) {
            const std::string n = r.asString();
            if (props.contains(n) && unset(n) && props[n]["type"] == mg::Json("string")) {
                name = n;
                break;
            }
        }
        if (!name && !props.contains("args") && props.isObject())
            for (const auto& [n, spec] : props.asObject()) {  // sorted(props)
                if (!unset(n) || !spec["enum"].isArray()) continue;
                const auto& e = spec["enum"].asArray();
                if (std::find(e.begin(), e.end(), mg::Json(w)) != e.end()) {
                    name = n;
                    break;
                }
            }
        if (!name) rest.push(mg::Json(w));
        else setParam(params, *name, mg::Json(w));
    }
    if (rest.size() && !hasParam(params, "args")) params.emplace_back("args", rest);
}

bool isHostOption(const std::string& n) {
    static const std::vector<std::string> host = {"input", "project", "score", "clock", "seed", "base-revision", "dry-run"};
    return std::find(host.begin(), host.end(), n) != host.end();
}

// ---- verbs ---------------------------------------------------------------------------------------------------------
std::string upperAscii(std::string s) {
    for (char& c : s)
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    return s;
}

std::vector<std::string> clockArgs(const Opts& opts) {
    if (!opts.has("clock")) return {};
    const std::string t = opts.get("clock");
    static const std::regex clock(R"(^([0-9]{4})-([0-9]{2})-([0-9]{2})T([0-9]{2}):([0-9]{2}):([0-9]{2})(\.[0-9]{3})?Z$)");
    std::smatch m;
    bool ok = std::regex_match(t, m, clock);
    if (ok) {
        const int y = std::stoi(m[1]), mo = std::stoi(m[2]), d = std::stoi(m[3]), h = std::stoi(m[4]), mi = std::stoi(m[5]),
                  se = std::stoi(m[6]);
        const bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
        static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        ok = y >= 1 && mo >= 1 && mo <= 12 && d >= 1 && d <= days[mo - 1] + (mo == 2 && leap ? 1 : 0) && h < 24 && mi < 60 && se < 60;
    }
    if (!ok)
        throw OpError("validation", "op.validation.clock",
                      "field clock: a UTC time like 2026-01-01T00:00:00Z or 2026-01-01T00:00:00.000Z");
    return {"--clock", t};
}

mg::Json readJsonFile(const fs::path& p) {
    const auto text = readBytes(p);
    auto doc = text ? parseJson(*text) : std::nullopt;
    if (!doc) throw std::runtime_error("cannot read " + pathToUtf8(p.filename()) + " as JSON");
    return *doc;
}

std::string localStr(const Session& s, const std::string& key) {
    if (!s.local.contains(key)) throw std::runtime_error("'" + key + "'");  // KeyError, as studio.py
    return s.local[key].asString();
}

mg::Json planSteps(const fs::path& attempts) {
    mg::Json steps = mg::Json::array();
    if (!isFile(attempts)) return steps;
    for (const auto& line : splitLinesText(readBytes(attempts).value_or(""))) {
        if (line.find_first_not_of(" \t\f\v") == std::string::npos) continue;
        const auto rec = parseJson(line);
        if (!rec) throw std::runtime_error("an attempts.jsonl line is not JSON");
        if ((*rec)["kind"] != mg::Json("call")) continue;
        for (const char* k : {"program", "config", "args", "exit"})
            if (!rec->contains(k)) throw std::runtime_error(std::string("'") + k + "'");
        mg::Json st = mg::Json::object();
        st["step"] = mg::Json(static_cast<std::int64_t>(steps.size() + 1));
        st["program"] = (*rec)["program"];
        st["config"] = (*rec)["config"];
        mg::Json argv = mg::Json::array();
        argv.push((*rec)["program"]);
        argv.push(mg::Json("studio"));
        for (const auto& a : (*rec)["args"].asArray()) argv.push(a);
        st["argv"] = argv;
        mg::Json ex = mg::Json::array();
        ex.push((*rec)["exit"]);
        st["expected_exit"] = ex;
        steps.push(st);
    }
    return steps;
}

mg::Json fetchCatalog(Session& s, const fs::path& bin, const std::string& program) {
    Child c = runChild(s, "studio", "catalog", fill("catalog", {{"bin", run::nativeString(bin)}, {"program", exe(program)}}), bin);
    const mg::Json catalog = jsonOut(c.out).value_or(mg::Json::object())["result"];
    if (!catalog.isObject()) throw OpError("io", "op.io.catalog", "the studio catalog could not be read");
    std::error_code ec;
    fs::create_directories(s.dir, ec);
    writeText(s.dir / "catalog.json", dumps(catalog, Form::Spaced));
    return c.rec;
}

struct StudioSession {
    Session s;
    fs::path bin;
    std::string program;
    mg::Json catalog;
};

StudioSession studioSession(const Opts& opts) {
    Session s(opts, false);
    if (!s.exists() && opts.get("bin").empty())
        throw OpError("usage", "op.usage.missing_bin", "--bin DIR is required for a new session");
    const fs::path bin = run::resolvePath(pathFromUtf8(!opts.get("bin").empty() ? opts.get("bin") : localStr(s, "bin")));
    std::string program = opts.get("program");
    if (program.empty() && s.local["program"].isString()) program = s.local["program"].asString();
    if (program.empty()) program = programFor(bin);
    programFor(bin, program);
    if (!s.exists()) {
        const mg::Json catRec = fetchCatalog(s, bin, program);
        auto [verRecs, build] = versionRecords(s, "studio", bin, {program});
        mg::Json header = mg::Json::object();
        header["entry"] = mg::Json();
        header["plan_sha256"] = mg::Json();
        header["build"] = build;
        mg::Json local = mg::Json::object();
        local["bin"] = run::nativeString(bin);
        local["program"] = program;
        local["root"] = run::nativeString(s.root);
        std::vector<mg::Json> pending = {catRec};
        pending.insert(pending.end(), verRecs.begin(), verRecs.end());
        s.create(header, pending, local);
    } else if (!isFile(s.dir / "catalog.json")) {
        s.append({fetchCatalog(s, bin, program)});
    }
    mg::Json catalog = readJsonFile(s.dir / "catalog.json");
    return {std::move(s), bin, program, std::move(catalog)};
}

void recordRejection(const std::vector<std::string>& tokens, const std::string& verb, const std::string& code,
                     const mg::Json& position) {
    Opts opts;
    const Allowed common = commonOptions();
    for (std::size_t i = 0; i + 1 < tokens.size(); ++i)
        if (tokens[i].rfind("--", 0) == 0 && common.count(tokens[i].substr(2))) opts.values[tokens[i].substr(2)] = tokens[i + 1];
    static const std::regex sessionName("^[A-Za-z0-9._-]{1,64}$");
    if (!std::regex_match(opts.get("session"), sessionName)) return;
    try {
        Session s(opts, false);
        if (!s.exists()) return;
        const auto& verbs = verbNames();
        mg::Json rec = mg::Json::object();
        rec["kind"] = "rejected";
        rec["verb"] = std::find(verbs.begin(), verbs.end(), verb) != verbs.end() ? mg::Json(verb) : mg::Json();
        rec["code"] = code;
        rec["arg_index"] = position;
        s.append({rec});
        if (code != "op.validation.secret_like") {
            const auto head = readBytes(s.dir / "chain-head.txt");
            if (!head) return;
            const char* ws = " \t\r\n\f\v";
            const auto b = head->find_first_not_of(ws);
            mg::Json side = mg::Json::object();
            side["record_sha256"] = b == std::string::npos ? std::string() : head->substr(b, head->find_last_not_of(ws) - b + 1);
            side["verb"] = verb;
            mg::Json argv = mg::Json::array();
            for (const auto& t : tokens) argv.push(mg::Json(s.anchor(t)));
            side["argv"] = argv;
            std::ofstream f(s.dir / "rejected.jsonl", std::ios::binary | std::ios::app);
            f << canonical(side) << "\n";
        }
    } catch (const std::exception&) {
    }
}

std::string emit(const mg::Json& doc) { return dumps(doc, Form::Spaced) + "\n"; }

}  // namespace

const std::vector<std::string>& verbNames() {
    static const std::vector<std::string> v = {"plan",   "run",    "studio",         "status", "verify",
                                               "replay", "report", "new-experiment", "freeze"};
    return v;
}

mg::Json verdict(Session& s, const std::string& verb, const std::string& outcome, const mg::Json& step, mg::Json extra) {
    mg::Json rec = mg::Json::object();
    rec["kind"] = "verdict";
    rec["verb"] = verb;
    rec["outcome"] = outcome;
    rec["step"] = step;
    s.append({rec});
    extra["outcome"] = outcome;
    extra["step"] = step;
    return extra;
}

Request studioRequest(const mg::Json& catalog, std::vector<std::string> rest, const Opts& opts) {
    std::vector<std::string> words;
    while (!rest.empty() && rest.front().rfind("--", 0) != 0) {
        words.push_back(rest.front());
        rest.erase(rest.begin());
    }
    auto [entry, extraWords] = findCommand(catalog, words);
    const mg::Json declared = entry["params_schema"].isObject() ? entry["params_schema"]["properties"] : mg::Json::object();
    Params params;
    std::size_t i = 0;
    while (i < rest.size()) {
        const std::string& t = rest[i];
        if (t.rfind("--", 0) != 0) throw OpError("usage", "op.usage.positional", "unexpected word " + t + " after the options");
        const std::string name = t.substr(2);
        const bool flag = !(i + 1 < rest.size() && rest[i + 1].rfind("--", 0) != 0);
        const mg::Json value = flag ? mg::Json(true) : mg::Json(rest[i + 1]);
        if (name == "params") {
            std::optional<run::OValue> given;
            if (!flag) given = run::parseOrdered(rest[i + 1]);
            if (!given || !given->isObject())
                throw OpError("validation", "op.validation.params", "field params: expects a JSON object");
            for (const auto& [k, v] : std::get<run::OObject>(given->v)) setParam(params, k, run::toJson(v));
        } else if (declared.contains(name) || (!isHostOption(name) && name != "json")) {  // preview outcomes declares its own --input
            setParam(params, name, value);
        }
        i += flag ? 1 : 2;
    }
    placeWords(entry, extraWords, params);
    validate(entry, params);
    static const std::regex digits("[0-9]+");
    for (const auto& x : opts.list("expect"))
        if (!std::regex_match(x, digits)) throw OpError("usage", "op.usage.expect", "--expect takes an exit code");
    return {entry, extraWords, rest};
}

std::optional<std::string> revalidate(const Session& s, const mg::Json& e, const mg::Json& catalog) {
    std::vector<std::string> tokens;
    for (const auto& a : e["argv"].isArray() ? e["argv"].asArray() : mg::JsonArray{}) tokens.push_back(s.expand(a.asString()));
    const std::string verb = e["verb"].isString() ? e["verb"].asString() : "";
    try {
        if (secretLike(tokens)) return std::string("op.validation.secret_like");
        const auto& verbs = verbNames();
        if (std::find(verbs.begin(), verbs.end(), verb) == verbs.end()) throw OpError("usage", "op.usage.unknown_verb", "");
        if (verb == "studio") {
            auto [opts, rest] = splitOpOptions(tokens, studioOptions());
            if (catalog.isNull()) return std::string("op.io.catalog");
            studioRequest(catalog, rest, opts);
            return std::nullopt;
        }
        if (verb == "new-experiment" || verb == "freeze") throw std::runtime_error("'" + verb + "'");  // KeyError (VERB_OPTIONS)
        auto [opts, pos] = parseOptions(tokens, verbOptions(verb));
        if (verb == "plan" && pos.size() != 1) throw OpError("usage", "op.usage.entry", "");
        if (verb == "plan" && std::find(tokens.begin(), tokens.end(), "--dev-bin") == tokens.end())
            throw OpError("usage", "op.usage.missing_bin", "");
        if (verb == "run" && !pos.empty()) throw OpError("usage", "op.usage.positional", "");
    } catch (const OpError& x) {
        return x.code;
    }
    return std::nullopt;
}

mg::Json opPlan(const std::vector<std::string>& tokens) {
    auto [opts, pos] = parseOptions(tokens, verbOptions("plan"));
    const std::vector<std::string> clock = clockArgs(opts);
    if (pos.size() != 1) throw OpError("usage", "op.usage.entry", "op plan takes one entry id (Exx)");
    if (opts.get("dev-bin").empty()) throw OpError("usage", "op.usage.missing_bin", "--dev-bin DIR is required");
    Session s(opts, true, true);
    const fs::path bin = run::resolvePath(pathFromUtf8(opts.get("dev-bin")));
    const std::string entry = upperAscii(pos[0]);
    const Values values = {{"python", python()},
                           {"root", run::nativeString(s.root)},
                           {"entry", entry},
                           {"bin", run::nativeString(bin)},
                           {"scratch", run::nativeString(s.scratch)},
                           {"clock", clock}};
    std::error_code ec;
    fs::create_directories(s.dir, ec);
    Child c = runChild(s, "plan", "runner-dry-run", fill("runner-dry-run", values), bin);
    const mg::Json steps = planSteps(s.scratch / "plan" / "attempts.jsonl");
    std::vector<std::string> programs;
    for (const auto& st : steps.asArray()) programs.push_back(st["program"].asString());
    std::sort(programs.begin(), programs.end());
    programs.erase(std::unique(programs.begin(), programs.end()), programs.end());
    auto [verRecs, build] = versionRecords(s, "plan", bin, programs);
    const Values runValues = {{"python", python()},
                              {"root", run::nativeString(s.root)},
                              {"entry", entry},
                              {"build", std::vector<std::string>{"--dry-run", "--dev-bin", run::nativeString(bin)}},
                              {"scratch", run::nativeString(s.scratch)},
                              {"clock", clock}};
    mg::Json runArgv = mg::Json::array();
    for (const auto& a : fill("runner", runValues)) runArgv.push(mg::Json(s.anchor(a, bin)));
    mg::Json plan = mg::Json::object();
    plan["schema"] = kPlanSchema;
    plan["entry"] = entry;
    plan["runner_exit"] = c.rec["exit"];
    plan["runner_argv"] = runArgv;
    plan["steps"] = steps;
    plan["binaries"] = build;
    const std::string planSha = sha256(canonical(plan));
    writeBytes(s.dir / "plan.json", canonical(plan));
    mg::Json header = mg::Json::object();
    header["entry"] = entry;
    header["plan_sha256"] = planSha;
    header["build"] = build;
    mg::Json local = mg::Json::object();
    local["bin"] = run::nativeString(bin);
    local["root"] = run::nativeString(s.root);
    local["entry"] = entry;
    std::vector<mg::Json> pending = {c.rec};
    pending.insert(pending.end(), verRecs.begin(), verRecs.end());
    s.create(header, pending, local);
    mg::Json extra = mg::Json::object();
    extra["plan"] = plan;
    extra["plan_sha256"] = planSha;
    if (!(c.rec["exit"].isInt() && c.rec["exit"].asInt() == kExitOk))
        return verdict(s, "plan", "step_unexpected_exit", mg::Json("runner"), extra);
    extra["outcome"] = "completed";
    extra["step"] = mg::Json();
    return extra;
}

mg::Json opRun(const std::vector<std::string>& tokens) {
    auto [opts, pos] = parseOptions(tokens, verbOptions("run"));
    const std::vector<std::string> clock = clockArgs(opts);
    if (!pos.empty()) throw OpError("usage", "op.usage.positional", "unexpected word " + pos[0]);
    Session s(opts);
    if (!isFile(s.dir / "plan.json")) throw OpError("refused", "op.refused.no_plan", "run needs a plan: run op plan first");
    const mg::Json plan = readJsonFile(s.dir / "plan.json");
    const fs::path bin = pathFromUtf8(localStr(s, "bin"));
    const bool registered = !opts.get("bin-root").empty();
    const std::vector<std::string> build =
        registered ? std::vector<std::string>{"--bin-root", run::nativeString(run::resolvePath(pathFromUtf8(opts.get("bin-root"))))}
                   : std::vector<std::string>{"--dry-run", "--dev-bin", run::nativeString(bin)};
    const std::string entry = plan["entry"].asString();
    const Values values = {{"python", python()},          {"root", run::nativeString(s.root)},
                           {"entry", entry},              {"build", build},
                           {"scratch", run::nativeString(s.scratch)}, {"clock", clock}};
    Child c = runChild(s, "run", "runner", fill("runner", values), bin);
    s.append({c.rec});
    const fs::path outDir = registered ? s.root / "docs/lab/engineering/rounds/round6/results" / ("E-" + entry.substr(1))
                                       : s.scratch / "run";
    mg::Json result;
    if (isFile(outDir / "result.json")) result = jsonOut(readBytes(outDir / "result.json").value_or("")).value_or(mg::Json());
    mg::Json extra = mg::Json::object();
    extra["runner_exit"] = c.rec["exit"];
    extra["runner_outcome"] = result["outcome"];
    if (!(c.rec["exit"].isInt() && c.rec["exit"].asInt() == kExitOk))
        return verdict(s, "run", "step_unexpected_exit", mg::Json("runner"), extra);
    const mg::Json calls = planSteps(outDir / "attempts.jsonl");
    const mg::Json& steps = plan["steps"];
    const std::size_t n = std::max(calls.size(), steps.size());
    for (std::size_t i = 0; i < n; ++i) {
        bool bad = i >= calls.size() || i >= steps.size();
        if (!bad) {
            const mg::Json want = calls.asArray()[i]["expected_exit"].asArray()[0];
            const auto& allowed = steps.asArray()[i]["expected_exit"].asArray();
            bad = std::find(allowed.begin(), allowed.end(), want) == allowed.end();
        }
        if (bad) return verdict(s, "run", "step_unexpected_exit", mg::Json(static_cast<std::int64_t>(i + 1)), extra);
    }
    return verdict(s, "run", "completed", mg::Json(), extra);
}

mg::Json opStudio(const std::vector<std::string>& tokens) {
    auto [opts, rest] = splitOpOptions(tokens, studioOptions());
    StudioSession ss = studioSession(opts);
    Request req = studioRequest(ss.catalog, rest, opts);
    mg::Json expect = mg::Json::array();
    for (const auto& x : opts.list("expect")) expect.push(mg::Json(static_cast<std::int64_t>(std::stoll(x))));
    if (expect.size() == 0) expect.push(mg::Json(kExitOk));
    std::vector<std::string> words;
    for (const auto& w : req.entry["words"].asArray()) words.push_back(w.asString());
    words.insert(words.end(), req.extraWords.begin(), req.extraWords.end());
    std::vector<std::string> options;
    for (const auto& t : req.rest)
        if (t != "--json") options.push_back(t);
    const Values values = {{"bin", run::nativeString(ss.bin)}, {"program", exe(ss.program)}, {"words", words}, {"options", options}};
    Child c = runChild(ss.s, "studio", "studio", fill("studio", values), ss.bin);
    ss.s.append({c.rec});
    const auto seq = static_cast<std::int64_t>(ss.s.records().size());
    const auto& ex = expect.asArray();
    const bool completed = c.rec["exit"].isInt() && std::find(ex.begin(), ex.end(), c.rec["exit"]) != ex.end();
    mg::Json extra = mg::Json::object();
    extra["command"] = req.entry["id"];
    extra["child_exit"] = c.rec["exit"];
    extra["expected_exit"] = expect;
    extra["envelope"] = jsonOut(c.out).value_or(mg::Json());
    return verdict(ss.s, "studio", completed ? "completed" : "step_unexpected_exit", completed ? mg::Json() : mg::Json(seq), extra);
}

mg::Json opStatus(const std::vector<std::string>& tokens) {
    auto [opts, pos] = parseOptions(tokens, verbOptions("status"));
    Session s(opts);
    const auto recs = s.records();
    if (recs.empty()) throw std::runtime_error("list index out of range");
    long long children = 0;
    mg::Json last;
    for (const auto& r : recs) {
        if (r["kind"] == mg::Json("child")) ++children;
        if (r["kind"] == mg::Json("verdict")) last = r["outcome"];
    }
    mg::Json out = mg::Json::object();
    out["session"] = s.name;
    out["entry"] = recs[0]["entry"];
    out["records"] = mg::Json(static_cast<std::int64_t>(recs.size()));
    out["children"] = mg::Json(static_cast<std::int64_t>(children));
    out["has_plan"] = isFile(s.dir / "plan.json");
    out["last_outcome"] = last;
    return out;
}

mg::Json opVerify(const std::vector<std::string>& tokens) {
    auto [opts, pos] = parseOptions(tokens, verbOptions("verify"));
    Session s(opts);
    return verifyTranscript(s.dir, repo() / kSchemaFile, opts.flag("chain") || opts.flag("schema"));
}

int runOp(const std::vector<std::string>& words, std::string& out, std::string& err) {
    std::vector<std::string> argv = {"op"};
    argv.insert(argv.end(), words.begin(), words.end());
    mg::Json doc = mg::Json::object();
    doc["schema"] = kOutputSchema;
    if (words.empty()) {
        doc["verb"] = mg::Json();
        doc["ok"] = false;
        mg::Json e = mg::Json::object();
        e["code"] = "op.usage.verb";
        e["message"] = "usage: studio.py op <verb> ...";
        doc["error"] = e;
        out = emit(doc);
        return kExitUsage;
    }
    const std::string verb = words[0];
    doc["verb"] = verb;
    const std::vector<std::string> tokens(words.begin() + 1, words.end());
    std::optional<std::size_t> position;
    try {
        position = secretLike(argv);
        if (position)
            throw OpError("validation", "op.validation.secret_like",
                          "argument " + std::to_string(*position) +
                              " looks like a credential; nothing was started and its value was not recorded");
        const auto& verbs = verbNames();
        if (std::find(verbs.begin(), verbs.end(), verb) == verbs.end()) {
            std::string list;
            for (const auto& v : verbs) list += (list.empty() ? "" : ", ") + v;
            throw OpError("usage", "op.usage.unknown_verb", "unknown verb " + verb + "; verbs: " + list);
        }
        mg::Json result;
        if (verb == "plan") result = opPlan(tokens);
        else if (verb == "run") result = opRun(tokens);
        else if (verb == "studio") result = opStudio(tokens);
        else if (verb == "status") result = opStatus(tokens);
        else if (verb == "verify") result = opVerify(tokens);
        else if (verb == "replay") result = opReplay(tokens);
        else if (verb == "report") result = opReport(tokens);
        else if (verb == "new-experiment") result = opNewExperiment(tokens);
        else result = opFreeze(tokens);
        doc["ok"] = true;
        doc["result"] = result;
        out = emit(doc);
        return kExitOk;
    } catch (const OpError& e) {
        const bool secret = e.code == "op.validation.secret_like";
        recordRejection(tokens, verb, e.code, secret && position ? mg::Json(static_cast<std::int64_t>(*position)) : mg::Json());
        err = std::string("error: ") + e.what() + "\n";
        doc["ok"] = false;
        mg::Json body = mg::Json::object();
        body["code"] = e.code;
        body["message"] = e.what();
        doc["error"] = body;
        out = emit(doc);
        return exitOf(e.key);
    } catch (const EvidenceError& e) {  // the MG-908 verifier's own refusals
        err = std::string("error: ") + e.what() + "\n";
        doc["ok"] = false;
        mg::Json body = mg::Json::object();
        body["code"] = e.code;
        body["message"] = e.what();
        doc["error"] = body;
        out = emit(doc);
        return e.exit;
    } catch (const std::exception& e) {  // a bug in the operator itself
        err = std::string("internal error: ") + typeid(e).name() + ": " + e.what() + "\n";
        doc["ok"] = false;
        mg::Json body = mg::Json::object();
        body["code"] = "op.internal";
        body["message"] = e.what();
        doc["error"] = body;
        out = emit(doc);
        return kExitInternal;
    }
}

Command opCommand() {
    Command c;
    c.name = "op";
    c.summary = "the experiment operator (studio.py op): plan, run, studio, status, verify, replay, report, new-experiment, freeze";
    c.schema = kOutputSchema;
    c.usage = "<verb> [arguments...]";
    c.maxPositional = 64;
    c.run = [](const Args&) -> Outcome { throw EvidenceError(kExitInternal, "evidence.internal", "op is a raw command"); };
    c.raw = runOp;
    return c;
}

}  // namespace mgevidence::op
