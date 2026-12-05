// CI run evidence recorder (MG-839, R6-263). See ci_evidence.h; each step mirrors scripts/ci_evidence.py record.
#include "ci_evidence.h"

#include "ledger.h"
#include "pyfmt.h"
#include "reports.h"
#include "sha256.h"
#include "text.h"

#include <cstdio>
#include <optional>
#include <system_error>

namespace mgledger {

namespace fs = std::filesystem;

namespace {

const char* const kFields = "databaseId,headSha,status,conclusion,workflowName,url,jobs";

int usage(const std::string& why) {
    std::fprintf(stderr, "mg_ledger ci-evidence: %s\nusage: mg_ledger ci-evidence record --run ID --commit SHA "
                         "--from-json FILE [--out DIR]\n", why.c_str());
    return 2;
}

void say(const std::string& s) {
    pyWrite(s);
    pyWrite("\n");
}

std::string strGet(const Value& d, const char* key, const char* dflt = nullptr) {
    const Value* v = pyGet(d, key);
    if (!v) return dflt ? std::string(dflt) : std::string("None");
    return pyStr(*v);
}

bool eqStr(const Value* v, const char* s) {
    return v && v->isString() && v->text == s;
}

Value orNull(const Value* v) {
    return v ? *v : Value::null();
}

}  // namespace

int cmdCiEvidence(const fs::path& repo, const std::vector<std::string>& args) {
    if (args.empty() || args[0] != "record") return usage(args.empty() ? "missing subcommand" : "invalid choice " + args[0]);
    std::optional<std::string> run, commit, fromJson, out;
    for (size_t i = 1; i < args.size(); ++i) {
        const std::string& a = args[i];
        std::optional<std::string>* dst = a == "--run" ? &run : a == "--commit" ? &commit : a == "--from-json" ? &fromJson
                                        : a == "--out" ? &out : nullptr;
        if (!dst) return usage("unrecognized argument " + a);
        if (i + 1 >= args.size()) return usage(a + " needs a value");
        *dst = args[++i];
    }
    if (!run || !commit) return usage("the following arguments are required: --run, --commit");
    if (!fromJson) {
        say("ERROR --from-json is required: mg_ledger makes no network call; export the run first with "
            "`gh run view " + *run + " --json " + kFields + " > run.json`");
        return 2;
    }
    std::string raw;
    Value d;
    {
        auto bytes = readFileBytes(pathFromUtf8(*fromJson));
        if (!bytes) {
            say("ERROR [Errno 2] No such file or directory: " + pyReprString(*fromJson));
            return 2;
        }
        if (!decodeUtf8Strict(*bytes)) {
            say("ERROR 'utf-8' codec can't decode " + pyReprString(*fromJson));
            return 2;
        }
        raw = universalNewlines(*bytes);
        try {
            d = parse(raw);
        } catch (const ParseError& e) {
            say(std::string("ERROR ") + e.what());
            return 2;
        }
    }
    try {
        if (!eqStr(pyGet(d, "status"), "completed")) {
            say("REFUSED in_progress (status=" + strGet(d, "status") + ")");
            return 1;
        }
        if (!eqStr(pyGet(d, "conclusion"), "success")) {
            say("REFUSED not_success (conclusion=" + strGet(d, "conclusion") + ")");
            return 1;
        }
        std::string head = strGet(d, "headSha", "");
        if (pyLower(wtf8ToU32(head)) != pyLower(wtf8ToU32(*commit))) {
            say("REFUSED commit_mismatch (run " + strGet(d, "headSha") + " != gated " + *commit + ")");
            return 1;
        }
        Value steps;
        steps.kind = Value::Kind::Array;
        const Value* jobs = pyGet(d, "jobs");
        if (jobs) {
            for (const Value& j : pyIter(*jobs)) {
                const Value* ss = pyGet(j, "steps");
                if (!ss) continue;
                for (const Value& s : pyIter(*ss)) {
                    Value st;
                    st.kind = Value::Kind::Object;
                    st.set("job", orNull(pyGet(j, "name")));
                    st.set("name", orNull(pyGet(s, "name")));
                    st.set("conclusion", orNull(pyGet(s, "conclusion")));
                    steps.arr.push_back(st);
                }
            }
        }
        size_t nSteps = steps.arr.size();
        Value ev;
        ev.kind = Value::Kind::Object;
        ev.set("schema", Value::str("midigenesis.ci-run-evidence"));
        ev.set("version", Value::integer(1));
        ev.set("run_id", orNull(pyGet(d, "databaseId")));
        ev.set("head_sha", orNull(pyGet(d, "headSha")));
        ev.set("workflow", orNull(pyGet(d, "workflowName")));
        ev.set("status", orNull(pyGet(d, "status")));
        ev.set("conclusion", orNull(pyGet(d, "conclusion")));
        ev.set("url", orNull(pyGet(d, "url")));
        ev.set("steps", steps);
        ev.set("raw_sha256", Value::str(sha256Hex(raw)));
        ev.set("recorded_by", Value::str("mg_ledger ci-evidence"));
        fs::path dir = out ? pathFromUtf8(*out) : repo / ".autonomy" / "evidence" / "MG-142";
        std::error_code ec;
        fs::create_directories(dir, ec);
        fs::path path = dir / pathFromUtf8("ci-run-" + strGet(d, "databaseId") + ".json");
        if (!writeFileBytes(path, platformNewlines(dumpIndent2(ev) + "\n"))) {
            std::fprintf(stderr, "mg_ledger: cannot write %s\n", pathToUtf8(path).c_str());
            return 1;
        }
        say("recorded " + pathToUtf8(fs::path(path).make_preferred()) + " (" + std::to_string(nSteps) +
            " steps, conclusion " + pyStr(*ev.find("conclusion")) + ")");
        std::fflush(stdout);
        return 0;
    } catch (const PythonError& e) {
        std::fflush(stdout);
        std::fprintf(stderr, "mg_ledger: %s (ci_evidence.py raises here)\n", e.what());
        return 1;
    }
}

}  // namespace mgledger
