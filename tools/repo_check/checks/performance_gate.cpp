// performance-gate (CTest perf.performance_gate_checker, perf.performance_gate_record, perf.performance_gate_rerun_record;
// the MG-551 benchmark runner calls `run` and `check`): the MG-551 performance gate, ported from
// scripts/performance_gate.py with the same rules, order, messages and output bytes (MG-852, R6-276).
//   mg_repo_check performance-gate run RUN_DIR [--manifest M] [--contaminated REPORT=REASON ...]
//       extract every manifest metric from the reports in RUN_DIR, write RUN_DIR/gate.json and RUN_DIR/gate.md
//   mg_repo_check performance-gate check GATE_JSON [--manifest M]
//       validate a gate summary (host metadata, every manifest metric present, target claims carry values)
//   mg_repo_check performance-gate --selftest FIXTURE_DIR [--manifest M]
// The default manifest is <root>/docs/lab/engineering/rounds/round3/performance/gate-manifest.json.
// Exit codes: 0 ok, 1 violations/regressions (check: violations only), 2 unreadable input.
// Regression rule: time p95 regresses when value > baseline x 1.5 + 5 ms; memory when value > baseline x 1.25 + 16 MiB.
// A comparison on a different CPU or memory size is labelled "different host" and never counted as a regression; a run
// whose load was above 0.5 is labelled "loaded host". Targets are "met on this host" / "missed on this host" only.
// Rows whose status is not ok are "not measured" with the recorded error, never a pass.
// gate.json and gate.md are written with the platform's text newlines, as Python's Path.write_text did.
#include <charconv>
#include <fstream>

#include "perf_report.h"

namespace mg::repo_check {
namespace {

using namespace perf;

constexpr const char* kSchema = "mg.performance.gate.v1";
constexpr double kMiB = 1024.0 * 1024.0;

fs::path defaultManifest(const Context& ctx) {
    return ctx.root / "docs" / "lab" / "engineering" / "rounds" / "round3" / "performance" / "gate-manifest.json";
}

// f"{t:g}"
std::string fmtG(const Value& t) {
    if (!t.isNumber()) py::raise(py::ErrorKind::Value, "Unknown format code 'g' for object of type '" + t.typeName() + "'");
    // int.__format__('g') formats the value as a float.
    char buf[64];
    const auto r = std::to_chars(buf, buf + sizeof buf, t.real(), std::chars_format::general, 6);
    return std::string(buf, r.ptr);
}

std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::size_t start = 0;
    for (;;) {
        const auto pos = s.find(sep, start);
        if (pos == std::string::npos) {
            out.push_back(s.substr(start));
            return out;
        }
        out.push_back(s.substr(start, pos - start));
        start = pos + 1;
    }
}

// `needle in container` for a list (==), a str (substring) or a dict (key).
bool pyIn(const Value& needle, const Value& container) {
    if (container.isArr())
        return std::any_of(container.items().begin(), container.items().end(), [&](const Value& x) { return py::eq(x, needle); });
    if (container.isStr()) {
        if (!needle.isStr()) py::raise(py::ErrorKind::Type, "'in <string>' requires string as left operand");
        return container.str().find(needle.str()) != std::string::npos;
    }
    if (container.isObj()) return needle.isStr() && container.contains(needle.str());
    py::raise(py::ErrorKind::Type, "argument of type '" + container.typeName() + "' is not iterable");
}

std::string joinStrs(const Value& list, const std::string& sep) {
    std::string out;
    bool first = true;
    for (const auto& x : iterItems(list)) {
        if (!x.isStr()) py::raise(py::ErrorKind::Type, "sequence item: expected str instance");
        if (!first) out += sep;
        out += x.str();
        first = false;
    }
    return out;
}

// select(report, sel) -> (value, failure reason or None)
std::pair<Value, std::optional<std::string>> select(const Value& report, const Value& sel) {
    Value rows = report;
    const Value rowsKey = getOr(sel, "rows", S("rows"));
    for (const auto& k : split(rowsKey.str(), '.')) rows = rows.isObj() ? getOr(rows, k, Value::array()) : Value::array();
    if (!rows.isArr()) return {Value(), std::nullopt};
    const Value match = getOr(sel, "match", Value::object());
    for (const auto& r : rows.items()) {
        bool all = true;
        for (std::size_t i = 0; i < match.keys().size() && all; ++i) all = py::eq(get(r, match.keys()[i]), match.values()[i]);
        if (!all) continue;
        const Value& st = get(r, "status");
        if (!(st.isNull() || py::eq(st, S("ok")) || py::eq(st, S("measured"))))
            return {Value(), "operation " + py::str(st) + ": " + py::str(getOr(r, "error", S("no detail")))};
        Value v = r;
        for (const auto& k : split(sel["field"].str(), '.')) v = v.isObj() ? get(v, k) : Value();
        return {v, std::nullopt};
    }
    return {Value(), std::nullopt};
}

std::vector<Value> targetsOf(const Value& m) {
    const Value& t = get(m, "target_ms");
    if (t.isNull()) return {};
    return t.isArr() ? t.items() : std::vector<Value>{t};
}

Value targetResults(const Value& value, const std::vector<Value>& targets) {
    Value out = Value::object();
    for (const auto& t : targets)
        out.set(fmtG(t), S(value.real() <= t.real() ? "met on this host" : "missed on this host"));
    return out;
}

Value hostOf(const Value& meta) {
    Value h = Value::object();
    for (const char* k : {"cpu", "logical_processors", "physical_memory_bytes", "os", "qt", "build_config"}) h.set(k, get(meta, k));
    return h;
}

bool regression(const Value& kind, const Value& value, const Value& baseline) {
    if (!baseline.isNumber()) py::raise(py::ErrorKind::Type, "unsupported operand type(s) for *");
    if (py::eq(kind, S("memory"))) return value.real() > baseline.real() * 1.25 + 16 * kMiB;
    return value.real() > baseline.real() * 1.5 + 5.0;
}

std::string textNewlines(const std::string& text) {
#ifdef _WIN32
    std::string out;
    out.reserve(text.size() + text.size() / 32);
    for (char ch : text) {
        if (ch == '\n') out += '\r';
        out += ch;
    }
    return out;
#else
    return text;
#endif
}

bool writeBytes(const fs::path& p, const std::string& bytes) {
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(out);
}

// round(x) on a number: banker's rounding to an int.
std::string pyRoundInt(double x) {
    const double r = std::nearbyint(x);  // default rounding mode: to nearest, ties to even
    char buf[64];
    const auto res = std::to_chars(buf, buf + sizeof buf, static_cast<long long>(r));
    return std::string(buf, res.ptr);
}

std::string renderMd(const Value& g) {
    std::vector<std::string> lines = {"# Performance gate run " + py::str(g["run"]), "",
                                      "Reference host: " + py::str(g["reference_host"]) +
                                          ". Values hold for the host and settings named here only.",
                                      ""};
    const Value& hosts = g["hosts"];
    for (std::size_t i = 0; i < hosts.keys().size(); ++i) {
        const std::string& name = hosts.keys()[i];
        const Value& h = hosts.values()[i];
        const std::string lp = get(h, "logical_processors").truthy() ? py::str(h["logical_processors"]) + " logical processors"
                                                                     : "logical processors not recorded";
        const std::string mem = get(h, "physical_memory_bytes").truthy()
                                    ? pyRoundInt(h["physical_memory_bytes"].real() / 1073741824.0) + " GiB"
                                    : "memory not recorded";
        const Value& load = g["loads"][name];
        lines.push_back("- " + name + ": " + py::str(get(h, "cpu")) + ", " + lp + ", " + mem + "," + py::str(get(h, "os")) +
                        ", Qt " + py::str(get(h, "qt")) + ", " + py::str(get(h, "build_config")) + "; load " +
                        py::str(load.at(0)) + " before / " + py::str(load.at(1)) + " after");
    }
    lines.push_back("");
    lines.push_back("| Metric | Value | Baseline | Regressed | Target | Comparison |");
    lines.push_back("|---|---:|---:|---|---|---|");
    for (const auto& m : g["metrics"].items()) {
        if (py::eq(get(m, "status"), S("not measured"))) {
            lines.push_back("| " + py::str(m["id"]) + " | not measured (" + py::str(m["reason"]) + ") | " + py::str(m["baseline"]) +
                            " | - | - | - |");
            continue;
        }
        std::string tgt = "-";
        if (m.contains("targets")) {
            tgt.clear();
            const Value& t = m["targets"];
            for (std::size_t i = 0; i < t.keys().size(); ++i)
                tgt += (i ? "; " : "") + py::str(t.values()[i]) + " (<= " + t.keys()[i] + " ms)";
        }
        if (get(m, "render_path").truthy()) tgt += " [" + py::str(m["render_path"]) + "]";
        lines.push_back("| " + py::str(m["id"]) + " | " + py::str(m["value"]) + " " + py::str(m["unit"]) + " | " +
                        py::str(m["baseline"]) + " | " + (m["regressed"].truthy() ? "YES" : "no") + " | " + tgt + " | " +
                        py::str(m["comparison"]) + " |");
    }
    const std::string regs = joinStrs(g["regressions"], ", ");
    const std::string miss = joinStrs(g["missing"], ", ");
    lines.push_back("");
    lines.push_back("Regressions: " + (regs.empty() ? std::string("none") : regs) + ". Missing: " +
                    (miss.empty() ? std::string("none") : miss) + ".");
    lines.push_back(std::string("Gate complete: ") + (g["complete"].truthy() ? "yes" : "no") + ".");
    lines.push_back("");
    lines.push_back("Blockers and owner-pending checks:");
    lines.push_back("");
    for (const auto& b : iterItems(g["blockers"])) lines.push_back("- " + py::str(b));
    if (get(g, "contaminated").truthy()) {
        lines.push_back("");
        lines.push_back("Measured under concurrent load (reported, not compared):");
        lines.push_back("");
        const Value& c = g["contaminated"];
        for (std::size_t i = 0; i < c.keys().size(); ++i) lines.push_back("- " + c.keys()[i] + ": " + py::str(c.values()[i]));
    }
    if (get(g, "not_gated").truthy()) {
        lines.push_back("");
        lines.push_back("Not gated here:");
        lines.push_back("");
        for (const auto& b : iterItems(g["not_gated"])) lines.push_back("- " + py::str(b));
    }
    std::string out;
    for (std::size_t i = 0; i < lines.size(); ++i) out += (i ? "\n" : "") + lines[i];
    return out + "\n";
}

std::string runName(const std::string& arg) {
    std::string s = arg;
    while (s.size() > 1 && (s.back() == '/' || s.back() == '\\')) s.pop_back();
    std::string name = utf8(pathFromUtf8(s).filename());
    return name == "." ? std::string() : name;
}

Value runGate(const std::string& runDirArg, const Value& manifest, const Value& contaminated) {
    const fs::path runDir = pathFromUtf8(runDirArg);
    Value reports = Value::object(), metas = Value::object();
    const Value& mreports = manifest["reports"];
    for (std::size_t i = 0; i < mreports.keys().size(); ++i) {
        const std::string& name = mreports.keys()[i];
        const fs::path p = runDir / pathFromUtf8(mreports.values()[i]["file"].str());
        std::error_code ec;
        if (fs::exists(p, ec)) {
            std::string kind;
            auto rep = loadReport(p, kind);
            if (!rep) py::raise(py::ErrorKind::Value, kind + " in " + utf8(p.filename()));
            reports.set(name, *rep);
            metas.set(name, getOr(*rep, "metadata", Value::object()));
        }
    }
    const Value& baseHost = manifest["baseline_host"];
    Value metrics = Value::array(), regressions = Value::array(), missing = Value::array();
    for (const auto& m : manifest["metrics"].items()) {
        const std::string report = m["report"].str();
        const Value* rep = reports.find(report);
        std::pair<Value, std::optional<std::string>> sel{Value(), std::nullopt};
        if (rep && rep->truthy()) sel = select(*rep, m["selector"]);
        const Value& value = sel.first;
        const Value meta = metas.contains(report) ? metas[report] : Value::object();
        Value entry = Value::object();
        entry.set("id", m["id"]);
        entry.set("unit", m["unit"]);
        entry.set("kind", m["kind"]);
        entry.set("baseline", m["baseline"]);
        entry.set("report", m["report"]);
        if (!isNum(value)) {
            const std::string reason = sel.second ? *sel.second : (rep == nullptr ? "report missing" : "metric missing in report");
            entry.set("status", S("not measured"));
            entry.set("reason", S(reason));
            missing.push(m["id"]);
            metrics.push(entry);
            continue;
        }
        entry.set("value", value);
        const Value h = hostOf(meta);
        bool sameHost = py::eq(get(h, "cpu"), get(baseHost, "cpu"));
        for (const char* k : {"logical_processors", "physical_memory_bytes"})
            sameHost = sameHost && (get(h, k).isNull() || py::eq(get(h, k), get(baseHost, k)));
        const bool loaded = get(meta, "loaded_host").truthy();
        entry.set("host", hostOf(meta));
        entry.set("loaded_host", B(loaded));
        const Value baseSettings = getOr(mreports[report], "baseline_settings", Value::object());
        std::vector<std::string> changed;
        for (std::size_t i = 0; i < baseSettings.keys().size(); ++i) {
            const std::string& k = baseSettings.keys()[i];
            if (!py::eq(get(meta, k), baseSettings.values()[i]))
                changed.push_back(k + " " + py::str(get(meta, k)) + " vs " + py::str(baseSettings.values()[i]));
        }
        if (!sameHost) {
            entry.set("comparison", S("different host"));
            entry.set("regressed", B(false));
        } else if (contaminated.contains(report)) {
            entry.set("comparison", S("contaminated (" + py::str(contaminated[report]) + ")"));
            entry.set("regressed", B(false));
        } else if (!changed.empty()) {
            std::string joined;
            for (std::size_t i = 0; i < changed.size(); ++i) joined += (i ? "; " : "") + changed[i];
            entry.set("comparison", S("different settings (" + joined + ")"));
            entry.set("regressed", B(false));
        } else {
            const bool reg = regression(m["kind"], value, m["baseline"]);
            entry.set("regressed", B(reg));
            entry.set("comparison", S(std::string("same host") + (loaded ? ", loaded host" : "")));
            if (reg) regressions.push(m["id"]);
        }
        const auto targets = targetsOf(m);
        if (!targets.empty()) entry.set("targets", targetResults(value, targets));
        if (py::eq(get(m, "render_path"), S("accelerated"))) {
            const Value& glv = get(meta, "gl_renderer");
            const std::string gl = glv.truthy() ? py::str(glv) : "OpenGL not reported";
            const std::string kind = get(meta, "software_gl").truthy() ? "software OpenGL" : "hardware OpenGL";
            entry.set("render_path", S("accelerated (" + kind + ": " + gl + ")"));
        } else if (get(m, "render_path").truthy()) {
            entry.set("render_path", m["render_path"]);
        }
        metrics.push(entry);
    }
    Value gate = Value::object();
    gate.set("schema", S(kSchema));
    gate.set("run", S(runName(runDirArg)));
    Value hosts = Value::object(), loads = Value::object();
    for (std::size_t i = 0; i < metas.keys().size(); ++i) {
        hosts.set(metas.keys()[i], hostOf(metas.values()[i]));
        loads.set(metas.keys()[i], Value::array({get(metas.values()[i], "load_before"), get(metas.values()[i], "load_after")}));
    }
    gate.set("hosts", hosts);
    gate.set("loads", loads);
    gate.set("reference_host", getOr(manifest, "reference_host", S("none designated")));
    gate.set("metrics", metrics);
    gate.set("regressions", regressions);
    gate.set("missing", missing);
    gate.set("contaminated", contaminated);
    gate.set("not_gated", getOr(manifest, "not_gated", Value::array()));
    gate.set("blockers", manifest["blockers"]);
    gate.set("complete", B(missing.items().empty()));
    writeBytes(runDir / "gate.json", textNewlines(py::dumps(gate, 2) + "\n"));
    writeBytes(runDir / "gate.md", textNewlines(renderMd(gate)));
    return gate;
}

std::vector<std::string> check(const Value& gate, const Value& manifest) {
    std::vector<std::string> errs;
    if (!gate.isObj() || !py::eq(get(gate, "schema"), S(kSchema))) return {std::string("schema must be ") + kSchema};
    const Value& hosts = get(gate, "hosts");
    if (!hosts.isObj() || hosts.keys().empty()) {
        errs.push_back("host metadata missing");
    } else {
        for (std::size_t i = 0; i < hosts.keys().size(); ++i) {
            const Value& h = hosts.values()[i];
            if (!h.isObj() || !(get(h, "cpu").truthy() && get(h, "os").truthy() && get(h, "build_config").truthy()))
                errs.push_back("host metadata incomplete for " + hosts.keys()[i]);
        }
    }
    const std::vector<Value> gmetrics = iterItems(getOr(gate, "metrics", Value::array()));
    std::vector<Value> ids;
    for (const auto& m : gmetrics)
        if (m.isObj()) ids.push_back(get(m, "id"));
    for (const auto& m : manifest["metrics"].items()) {
        const Value& id = m["id"];
        if (std::count_if(ids.begin(), ids.end(), [&](const Value& x) { return py::eq(x, id); }) != 1)
            errs.push_back("metric " + py::str(id) + " must appear exactly once");
    }
    for (const auto& m : gmetrics) {
        if (!m.isObj()) continue;
        const std::string mid = py::str(get(m, "id"));
        if (py::eq(get(m, "status"), S("not measured"))) {
            if (m.contains("value") || m.contains("targets") || !get(m, "reason").truthy())
                errs.push_back(mid + ": a metric that was not measured needs a reason and no value or target result");
            continue;
        }
        const Value& v = get(m, "value");
        if (!isNum(v) || std::isnan(v.real())) {
            errs.push_back(mid + ": value missing");
            continue;
        }
        const Value* man = nullptr;
        for (const auto& x : manifest["metrics"].items())
            if (py::eq(x["id"], get(m, "id"))) {
                man = &x;
                break;
            }
        if (man && !targetsOf(*man).empty()) {
            if (!py::eq(get(m, "targets"), targetResults(v, targetsOf(*man))))
                errs.push_back(mid + ": target results disagree with the value or the manifest");
        } else if (m.contains("targets")) {
            errs.push_back(mid + ": target result without a manifest target");
        }
        if (!get(m, "host").isObj()) errs.push_back(mid + ": no host for the value");
        if (man) {
            const Value comparison = getOr(m, "comparison", S(""));
            if (!comparison.isStr()) py::raise(py::ErrorKind::Type, "'" + comparison.typeName() + "' object has no attribute 'startswith'");
            if (py::startsWith(comparison.str(), "same host") &&
                get(m, "regressed").truthy() != regression((*man)["kind"], v, (*man)["baseline"]))
                errs.push_back(mid + ": regression flag disagrees with the rule");
        }
        if (get(m, "regressed").truthy() && !pyIn(get(m, "id"), getOr(gate, "regressions", Value::array())))
            errs.push_back(mid + ": regression not listed");
    }
    if (!get(gate, "blockers").truthy()) errs.push_back("blockers must be listed");
    if (!py::eq(get(gate, "complete"), B(!get(gate, "missing").truthy())))
        errs.push_back("complete must be true only when nothing is missing");
    if (personal(py::dumps(gate))) errs.push_back("summary contains a personal path or e-mail address");
    return errs;
}

const std::vector<std::pair<const char*, bool>> kSelftest = {{"performance_gate_valid.json", true},
                                                             {"performance_gate_no_host.json", false},
                                                             {"performance_gate_missing_metric.json", false},
                                                             {"performance_gate_false_target.json", false},
                                                             {"performance_gate_hidden_regression.json", false}};

int scriptSelftest(const fs::path& dir, const Value& manifest) {
    int bad = 0;
    for (const auto& [name, expect] : kSelftest) {
        std::string kind;
        const auto g = loadReport(dir / name, kind);
        if (!g) {
            std::cerr << "Traceback (Python-compatible): " << kind << ": " << name << "\n";
            return kExitDefects;
        }
        const bool got = check(*g, manifest).empty();
        if (got != expect) {
            ++bad;
            std::cout << "ERROR selftest " << name << ": accepted=" << pyBool(got) << ", expected " << pyBool(expect) << "\n";
        }
    }
    const Value* m = nullptr;
    for (const auto& x : manifest["metrics"].items())
        if (py::eq(x["kind"], S("time"))) {
            m = &x;
            break;
        }
    if (!m) py::raise(py::ErrorKind::Value, "StopIteration");
    const Value& base = (*m)["baseline"];
    if (!regression(S("time"), F(base.real() * 2 + 10), base) || regression(S("time"), base, base)) {
        ++bad;
        std::cout << "ERROR selftest: regression rule\n";
    }
    if (bad) return kExitDefects;
    std::cout << "performance_gate: selftest OK cases=" << kSelftest.size() + 1 << "\n";
    return kExitOk;
}

int run(const Context& ctx) {
    std::optional<std::string> mode, path, selftestDir;
    fs::path manifestPath = defaultManifest(ctx);
    std::vector<std::string> contaminatedArgs;
    for (std::size_t i = 0; i < ctx.args.size(); ++i) {
        const std::string& a = ctx.args[i];
        if (a == "--manifest" || a == "--selftest" || a == "--contaminated") {
            if (i + 1 >= ctx.args.size()) return usageError("argument " + a + ": expected one argument");
            const std::string& val = ctx.args[++i];
            if (a == "--manifest") manifestPath = pathFromUtf8(val);
            else if (a == "--selftest") selftestDir = val;
            else contaminatedArgs.push_back(val);
        } else if (a.size() > 1 && a[0] == '-') {
            return usageError("unrecognized arguments: " + a);
        } else if (!mode) {
            if (a != "run" && a != "check") return usageError("argument mode: invalid choice: '" + a + "' (choose from 'run', 'check')");
            mode = a;
        } else if (!path) {
            path = a;
        } else {
            return usageError("unrecognized arguments: " + a);
        }
    }
    std::string kind;
    const auto manifest = loadReport(manifestPath, kind);
    if (!manifest) {
        std::cout << "ERROR manifest unreadable (" << kind << ")\n";
        return kExitError;
    }
    try {
        if (selftestDir) return scriptSelftest(pathFromUtf8(*selftestDir), *manifest);
        if (mode && *mode == "run") {
            if (!path) py::raise(py::ErrorKind::Type, "expected str, bytes or os.PathLike object, not NoneType");
            Value contaminated = Value::object();
            for (const auto& c : contaminatedArgs) {
                const auto eqPos = c.find('=');
                if (eqPos == std::string::npos)
                    py::raise(py::ErrorKind::Value, "dictionary update sequence element has length 1; 2 is required");
                contaminated.set(c.substr(0, eqPos), S(c.substr(eqPos + 1)));
            }
            const Value g = runGate(*path, *manifest, contaminated);
            std::cout << "performance_gate: run " << g["run"].str() << ": " << g["metrics"].size() << " metrics, regressions "
                      << g["regressions"].size() << ", missing " << g["missing"].size() << ", complete "
                      << pyBool(g["complete"].boolean()) << "\n";
            return (g["regressions"].size() || g["missing"].size()) ? kExitDefects : kExitOk;
        }
        if (mode && *mode == "check") {
            if (!path) py::raise(py::ErrorKind::Type, "expected str, bytes or os.PathLike object, not NoneType");
            std::string k2;
            const auto gate = loadReport(pathFromUtf8(*path), k2);
            if (!gate) {
                std::cout << "ERROR unreadable (" << k2 << ")\n";
                return kExitError;
            }
            const auto errs = check(*gate, *manifest);
            for (const auto& e : errs) std::cout << "ERROR " << e << "\n";
            if (!errs.empty()) return kExitDefects;
            std::cout << "performance_gate: OK metrics=" << (*gate)["metrics"].size()
                      << " regressions=" << (*gate)["regressions"].size() << "\n";
            return kExitOk;
        }
    } catch (const py::Error& e) {
        return traceback(e);
    }
    return usageError("choose run, check or --selftest");
}

// ---- planted cases ----

Value& metric(Value& g, const std::function<bool(const Value&)>& pred) {
    for (auto& m : g["metrics"].items())
        if (pred(m)) return m;
    py::raise(py::ErrorKind::Key, "no matching metric");
}

void selfTest(Cases& c, const Context& ctx) {
    std::string kind;
    const auto manifest = loadReport(defaultManifest(ctx), kind);
    if (!manifest) {
        c.expect("manifest", false, "gate manifest unreadable: " + kind);
        return;
    }
    const fs::path dir = ctx.root / "tests" / "fixtures" / "perf";
    for (const auto& [name, expect] : kSelftest) {
        const auto g = loadReport(dir / name, kind);
        bool got = false;
        try {
            got = g && check(*g, *manifest).empty();
        } catch (const py::Error&) {
            got = false;
        }
        c.expect(std::string("fixture/") + name, g && got == expect, "accepted=" + pyBool(got) + ", expected " + pyBool(expect));
    }
    const auto base = loadReport(dir / "performance_gate_valid.json", kind);
    if (!base) {
        c.expect("plants/base", false, "valid gate fixture unreadable");
        return;
    }
    // A time metric without a manifest target; the plants relabel it as measured on the baseline host.
    const auto sameHostTime = [&](const Value& m) {
        if (!py::eq(get(m, "kind"), S("time")) || !isNum(get(m, "value"))) return false;
        for (const auto& x : (*manifest)["metrics"].items())
            if (py::eq(x["id"], m["id"])) return targetsOf(x).empty();
        return false;
    };
    const auto withTargets = [&](const Value& m) { return m.contains("targets") && isNum(get(m, "value")); };
    struct GatePlant {
        const char* name;
        std::function<void(Value&)> mutate;
        const char* needle;
    };
    const std::vector<GatePlant> plants = {
        {"hidden-regression",
         [&](Value& g) {
             Value& m = metric(g, sameHostTime);
             m.set("comparison", S("same host"));
             m.set("value", F(m["baseline"].real() * 2 + 10));
             m.set("regressed", B(false));
         },
         "regression flag disagrees with the rule"},
        {"target-claimed-over-budget",
         [&](Value& g) {
             Value& m = metric(g, withTargets);
             m.set("value", F(50.0));
         },
         "target results disagree with the value or the manifest"},
        {"regression-not-listed",
         [&](Value& g) {
             Value& m = metric(g, sameHostTime);
             m.set("comparison", S("same host"));
             m.set("value", F(m["baseline"].real() * 2 + 10));
             m.set("regressed", B(true));
             g.set("regressions", Value::array());
         },
         "regression not listed"},
        {"incomplete-claimed",
         [](Value& g) {
             g.set("missing", Value::array({S("studio.paint.p95")}));
             g.set("complete", B(true));
         },
         "complete must be true only when nothing is missing"},
        {"personal-path",
         [](Value& g) {
             for (auto& h : g["hosts"].values()) h.set("cpu", S(std::string("/") + "home/someone/cpu"));
         },
         "personal path"}};
    c.expect("plants/base-accepted", check(*base, *manifest).empty(), "the valid gate fixture is refused");
    for (const auto& p : plants) {
        Value g = *base;
        std::vector<std::string> errs;
        try {
            p.mutate(g);
            errs = check(g, *manifest);
        } catch (const py::Error& e) {
            errs.push_back(std::string("exception: ") + e.what());
        }
        c.expect(std::string("planted/") + p.name,
                 std::any_of(errs.begin(), errs.end(), [&](const std::string& e) { return e.find(p.needle) != std::string::npos; }),
                 std::string("not refused with: ") + p.needle);
    }
    // run: an over-budget measurement on the baseline host is a regression and a missed target; the summary it writes
    // passes check; a failed operation is "not measured", never a pass.
    TempTree t("perf_gate");
    const std::string miniManifest = R"({"baseline_host": {"cpu": "Planted CPU", "logical_processors": 8, "physical_memory_bytes": 1024},
 "reports": {"studio": {"file": "studio.json"}},
 "metrics": [
  {"id": "studio.paint.p95", "report": "studio", "selector": {"rows": "journeys", "match": {"name": "paint"}, "field": "p95_ms"},
   "unit": "ms", "kind": "time", "baseline": 10.0, "target_ms": 16.7},
  {"id": "studio.save.p95", "report": "studio", "selector": {"rows": "journeys", "match": {"name": "save"}, "field": "p95_ms"},
   "unit": "ms", "kind": "time", "baseline": 10.0}],
 "blockers": ["planted"]})";
    t.write("manifest.json", miniManifest);
    t.write("run-planted/studio.json",
            R"({"metadata": {"cpu": "Planted CPU", "logical_processors": 8, "physical_memory_bytes": 1024, "os": "OS",
 "qt": "6", "build_config": "Release", "load_before": 0.1, "load_after": 0.1, "loaded_host": false},
 "journeys": [{"name": "paint", "status": "ok", "p95_ms": 40.0}, {"name": "save", "status": "failed", "error": "planted"}]})");
    Context rc;
    rc.root = ctx.root;
    rc.args = {"run", utf8(t.root() / "run-planted"), "--manifest", utf8(t.root() / "manifest.json")};
    const auto o = runCaptured(&run, rc);
    c.expect("run/over-budget-exit-1", o.exit == 1 && o.contains("regressions 1, missing 1, complete False"),
             "an over-budget run was not reported as a regression with exit 1");
    const auto written = loadReport(t.root() / "run-planted" / "gate.json", kind);
    bool consistent = false, missed = false, notMeasured = false;
    if (written) {
        Value mini = *py::loads(miniManifest);
        consistent = check(*written, mini).empty();
        for (const auto& m : (*written)["metrics"].items()) {
            if (py::eq(m["id"], S("studio.paint.p95")))
                missed = py::eq(get(m, "targets"), [] {
                    Value v = Value::object();
                    v.set("16.7", S("missed on this host"));
                    return v;
                }()) && m["regressed"].truthy();
            if (py::eq(m["id"], S("studio.save.p95")))
                notMeasured = py::eq(get(m, "status"), S("not measured")) && py::eq(get(m, "reason"), S("operation failed: planted"));
        }
    }
    c.expect("run/summary-passes-check", consistent, "the summary written by run does not pass check");
    c.expect("run/target-missed-and-regressed", missed, "the over-budget metric is not a missed target and a regression");
    c.expect("run/failed-operation-not-measured", notMeasured, "a failed operation was not reported as not measured");
}

}  // namespace

MG_REPO_CHECK(performance_gate, "performance-gate", "MG-551 performance gate: run, check and selftest", run, selfTest);

}  // namespace mg::repo_check
