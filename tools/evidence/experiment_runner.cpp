// MG-3697: the decisions of experiment.run() as a step engine (slice 2 of the experiment-script thinning).
//
// The engine runs the old loop's control flow as a C++20 coroutine and suspends whenever it needs something from the
// Python step loop: a clock, CPU, pressure or cancel reading, the answer of a Python helper, or the outcomes of the
// running comparisons. Everything it decides goes back as ordered actions (data-model.md): edits of Python-owned
// objects, helper calls, dispatches and the end of the run. Python owns every dict and applies the edits in order, so
// key order, object identity and json.dumps bytes stay as they were; a value Python produced is never sent back, it is
// referred to by path ({"$":[name, key, ...]}).
//
// Spec forms the Python loop evaluates (experiment.run's `ev`): {"$":PATH} a reference, {"/":[a,b]} a path join,
// {"**":[a,b,..]} dict(a, **b, ..), {"()":[NAME,args..]} an inline helper call, {".":[a,ATTR]} an attribute,
// {"set":[..]} a set, {"-":[a,b]} {k: a[k] - b.get(k, 0)}; any other list or dict is evaluated item by item.
//
// Rules kept from the old loop: the same clock reads in the same order; the old stop and row reasons word for word;
// Python numbers (int op int stays int, round() halves to even, max(0, x) is the int 0 when x <= 0). The engine reads
// no clock, starts no process and touches no file.
#include "experiment_runner.h"

#include "canonjson.h"
#include "pyfmt.h"

#include <algorithm>
#include <cmath>
#include <coroutine>
#include <cstdint>
#include <exception>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace mgevidence {

namespace {

using mg::Json;
using mg::JsonArray;
using mg::JsonObject;
using Type = mg::Json::Type;
using Fields = std::vector<std::pair<std::string, std::string>>;

// ---- exceptions ---------------------------------------------------------------------------------------------------

struct PyExc {  // a Python exception: its class names (type(e).__mro__) and str(e)
    std::vector<std::string> types;
    std::string text;
    bool is(const char* name) const { return std::find(types.begin(), types.end(), name) != types.end(); }
};
struct Finished {};  // the session's last action is out
struct Aborted {};   // runner.end before the run finished

std::vector<std::string> mro(const std::string& type) {
    if (type == "KeyError" || type == "IndexError") return {type, "LookupError", "Exception", "BaseException", "object"};
    return {type, "Exception", "BaseException", "object"};
}
[[noreturn]] void valueError(const std::string& message) { throw PyExc{mro("ValueError"), message}; }
void require(bool ok, const std::string& message) {
    if (!ok) valueError(message);
}
PyExc fromPy(const PyError& e) { return PyExc{mro(e.type), e.text}; }

// ---- Python values --------------------------------------------------------------------------------------------------

bool intLike(const Json& v) { return v.type() == Type::Int || v.type() == Type::Bool; }
bool numeric(const Json& v) { return intLike(v) || v.type() == Type::Double; }
std::int64_t intOf(const Json& v) { return v.type() == Type::Bool ? (v.asBool() ? 1 : 0) : v.asInt(); }
double dbl(const Json& v) {
    if (!numeric(v)) throw PyExc{mro("TypeError"), "unsupported operand type(s): '" + pyTypeName(v) + "'"};
    return v.type() == Type::Double ? v.asDouble() : static_cast<double>(intOf(v));
}
Json sub(const Json& a, const Json& b) {
    if (intLike(a) && intLike(b)) return Json(intOf(a) - intOf(b));
    return Json(dbl(a) - dbl(b));
}
Json add(const Json& a, const Json& b) {
    if (intLike(a) && intLike(b)) return Json(intOf(a) + intOf(b));
    return Json(dbl(a) + dbl(b));
}
bool greater(const Json& a, const Json& b) {
    if (intLike(a) && intLike(b)) return intOf(a) > intOf(b);
    return dbl(a) > dbl(b);
}
Json round4(const Json& x) { return intLike(x) && x.type() != Type::Bool ? x : Json(pyRound(dbl(x), 4)); }
Json max0(const Json& x) { return greater(x, Json(0)) ? x : Json(0); }  // max(0, x)
bool truthy(const Json& v) { return pyTruthy(v); }
bool eq(const Json& a, const Json& b) { return pyEqual(a, b); }
bool eqs(const Json& a, const char* s) { return a.isString() && a.asString() == s; }
const Json* get(const Json& d, const std::string& key) {
    if (!d.isObject()) return nullptr;
    auto it = d.asObject().find(key);
    return it == d.asObject().end() ? nullptr : &it->second;
}
Json getOr(const Json& d, const std::string& key, Json def) {
    const Json* v = get(d, key);
    return v ? *v : std::move(def);
}
const Json& item(const Json& d, const std::string& key) {
    try {
        return pyItem(d, key);
    } catch (const PyError& e) {
        throw fromPy(e);
    }
}
std::string cut(const std::string& s, std::size_t n) {  // s[:n] by code points
    std::vector<std::size_t> offsets;
    const auto cps = utf8CodePoints(s, &offsets);
    return cps.size() <= n ? s : s.substr(0, offsets[n]);
}
std::string percentD(const Json& v) {  // "%d" % v
    if (v.type() == Type::Double) return std::to_string(static_cast<std::int64_t>(std::trunc(v.asDouble())));
    return std::to_string(intOf(v));
}

// ---- spec and action text -------------------------------------------------------------------------------------------

std::string lit(const Json& v) { return dumps(v, Form::CompactAscii); }
std::string S(const std::string& s) { return lit(Json(s)); }
std::string F(double d) { return pyFloatRepr(d); }
std::string obj(const Fields& fields) {
    std::string out = "{";
    for (std::size_t i = 0; i < fields.size(); ++i) out += (i ? "," : "") + S(fields[i].first) + ":" + fields[i].second;
    return out + "}";
}
std::string arr(const std::vector<std::string>& items) {
    std::string out = "[";
    for (std::size_t i = 0; i < items.size(); ++i) out += (i ? "," : "") + items[i];
    return out + "]";
}
std::string strs(const std::vector<std::string>& items) {
    std::vector<std::string> out;
    for (const auto& s : items) out.push_back(S(s));
    return arr(out);
}
std::string path(const std::vector<Json>& p) {
    std::vector<std::string> out;
    for (const auto& e : p) out.push_back(lit(e));
    return arr(out);
}
std::string R(const std::vector<Json>& p) { return "{\"$\":" + path(p) + "}"; }
std::string join(const std::string& a, const std::string& name) { return "{\"/\":[" + a + "," + S(name) + "]}"; }
std::string merge(const std::vector<std::string>& parts) { return "{\"**\":" + arr(parts) + "}"; }
std::string inl(const std::string& name, const std::vector<std::string>& args) {
    std::vector<std::string> all{S(name)};
    all.insert(all.end(), args.begin(), args.end());
    return "{\"()\":" + arr(all) + "}";
}
std::string attr(const std::string& a, const std::string& name) { return "{\".\":[" + a + "," + S(name) + "]}"; }
std::string pyset(const std::vector<std::string>& items) { return "{\"set\":" + arr(items) + "}"; }
std::string minus(const std::string& a, const std::string& b) { return "{\"-\":[" + a + "," + b + "]}"; }

const std::string ROOT = R({"root"});
const std::string PLAN = R({"plan"});
const std::string BASE = R({"base"});
const std::string REMOTE = R({"remote"});
const std::string REF = R({"ref"});
const std::string REPORT_ = R({"report"});

// A lazily started coroutine whose awaiter resumes the caller when it ends (symmetric transfer); an exception is
// rethrown in the awaiting caller. The engine is one chain of these, suspended at its innermost NeedEvent.
template <class T>
class Task {
public:
    struct promise_type {
        std::optional<T> value;
        std::exception_ptr error;
        std::coroutine_handle<> caller;
        Task get_return_object() { return Task(std::coroutine_handle<promise_type>::from_promise(*this)); }
        std::suspend_always initial_suspend() noexcept { return {}; }
        struct Final {
            bool await_ready() noexcept { return false; }
            std::coroutine_handle<> await_suspend(std::coroutine_handle<promise_type> h) noexcept {
                return h.promise().caller ? h.promise().caller : std::noop_coroutine();
            }
            void await_resume() noexcept {}
        };
        Final final_suspend() noexcept { return {}; }
        void return_value(T v) { value = std::move(v); }
        void unhandled_exception() { error = std::current_exception(); }
    };
    explicit Task(std::coroutine_handle<promise_type> h) : h_(h) {}
    Task(Task&& other) noexcept : h_(std::exchange(other.h_, {})) {}
    Task(const Task&) = delete;
    Task& operator=(const Task&) = delete;
    ~Task() {
        if (h_) h_.destroy();
    }
    bool await_ready() const noexcept { return false; }
    std::coroutine_handle<> await_suspend(std::coroutine_handle<> caller) noexcept {
        h_.promise().caller = caller;
        return h_;
    }
    T await_resume() {
        if (h_.promise().error) std::rethrow_exception(h_.promise().error);
        return std::move(*h_.promise().value);
    }
    std::coroutine_handle<promise_type> handle() const { return h_; }

private:
    std::coroutine_handle<promise_type> h_;
};
using Step = Task<int>;  // a coroutine with no value (co_return 0)

struct Outcome {
    bool ok = true;
    Json value;
    PyExc exc;
};

// ---- the engine ---------------------------------------------------------------------------------------------------

class Runner {
public:
    explicit Runner(const JsonObject& begin) : begin_(begin) {}

    std::string start() {
        root_.emplace(run());
        resume_ = root_->handle();
        return advance();
    }

    std::optional<std::string> step(const Json& event) {
        if (done_) return std::nullopt;
        event_ = event;
        return advance();
    }

private:
    // Runs the engine until it suspends for an event or ends, and hands out the actions so far.
    std::string advance() {
        resume_.resume();
        if (root_->handle().done()) {
            done_ = true;
            try {
                (void)root_->await_resume();
            } catch (const Finished&) {
            } catch (const PyExc& e) {
                emit(obj({{"raise", obj({{"type", S(e.types.front())}, {"message", S(e.text)}})}}));
            } catch (const PyError& e) {
                emit(obj({{"raise", obj({{"type", S(e.type)}, {"message", S(e.text)}})}}));
            } catch (const std::exception& e) {
                emit(obj({{"raise", obj({{"type", S("RuntimeError")}, {"message", S(std::string("runner engine: ") + e.what())}})}}));
            }
            root_.reset();
        }
        std::string text = arr(out_);
        out_.clear();
        return text;
    }
    struct NeedEvent {  // suspends the whole engine until the next runner.step
        Runner* r;
        bool await_ready() const noexcept { return false; }
        void await_suspend(std::coroutine_handle<> h) noexcept { r->resume_ = h; }
        Json await_resume() const { return r->event_; }
    };
    NeedEvent block() { return NeedEvent{this}; }
    void emit(std::string action) { out_.push_back(std::move(action)); }
    void finish(std::string action) {
        emit(std::move(action));
        throw Finished{};
    }

    // -- actions --
    void set(const std::vector<Json>& p, const Fields& to) { emit(obj({{"set", path(p)}, {"to", obj(to)}})); }
    void let(const std::string& name, const std::string& value) { emit(obj({{"let", S(name)}, {"value", value}})); }
    Task<Json> read(const char* what) {
        emit(obj({{"read", S(what)}}));
        const Json e = co_await block();
        co_return e["answer"];
    }
    Task<double> now() { co_return dbl(co_await read("now")); }
    // A helper call whose raise ends run() at once, as it did in the old loop; the loop does not stop for it.
    void fire(const std::string& name, const std::vector<std::string>& args, const std::string& as = "", const Fields& kw = {}) {
        Fields a{{"call", S(name)}, {"args", arr(args)}};
        if (!kw.empty()) a.emplace_back("kw", obj(kw));
        if (!as.empty()) a.emplace_back("as", S(as));
        emit(obj(a));
    }
    // A helper call whose answer the engine needs, or whose exception it catches (catching): the loop stops for it.
    Task<Outcome> ask(const std::string& name, const std::vector<std::string>& args, const std::string& as = "",
                      bool catching = false, bool keys = false, const Fields& kw = {}) {
        Fields a{{"call", S(name)}, {"args", arr(args)}};
        if (!kw.empty()) a.emplace_back("kw", obj(kw));
        if (!as.empty()) a.emplace_back("as", S(as));
        a.emplace_back("wait", "true");
        if (keys) a.emplace_back("keys", "true");
        emit(obj(a));
        const Json e = co_await block();
        if (!e.contains("raises")) co_return Outcome{true, e["answer"], {}};
        PyExc exc;
        for (const auto& t : e["raises"]["types"].asArray()) exc.types.push_back(t.asString());
        exc.text = e["raises"]["text"].asString();
        if (!catching) finish("{\"reraise\":true}");
        co_return Outcome{false, Json(), exc};
    }
    Task<Json> value(const std::string& name, const std::vector<std::string>& args, const std::string& as = "") {
        co_return (co_await ask(name, args, as)).value;
    }
    void raiseIf(const Outcome& o) {
        if (!o.ok) throw o.exc;
    }

    // -- row mirror (the values the decisions read) --
    Json& row(const std::string& id) { return rows_[id]; }
    void rowSet(const std::string& id, const Fields& to, const std::vector<std::pair<std::string, Json>>& mirror) {
        set({"rows", id}, to);
        for (const auto& [k, v] : mirror) rows_[id][k] = v;
    }
    std::string aliasOf(const std::string& id) {
        const Json* a = get(rows_.at(id), "alias");
        return a && a->isString() ? a->asString() : id;
    }

    // -- the old loop --------------------------------------------------------------------------------------------
    Step run();
    Task<std::optional<std::string>> interruption(double end);
    Step save(const std::string& reason, bool finishRun);
    Step prologue();
    Step completion(const std::string& name, const Json& outcome);
    Step rounds();
    Step final();

    JsonObject begin_;
    std::optional<Step> root_;
    std::coroutine_handle<> resume_;
    bool done_ = false;
    Json event_;
    std::vector<std::string> out_;

    Json plan_, stops_, workers_, seconds_, reserve_, limit_, top_, minimum_, ordered_, ref_, original_, build_;
    std::string guardsNotRun_, categoryNone_;
    double start_ = 0, deadline_ = 0, stopAt_ = 0;
    Json cpuStart_, cpuScope_, ownStart_;
    std::vector<std::string> ids_;
    std::map<std::string, Json> rows_;
    std::map<std::string, Json> details_;
    std::map<std::string, std::string> cache_;
    bool firstGain_ = false, cardChecked_ = false;
    Json baseline_, cardRefused_;
    std::vector<std::string> controlIds_;
    Json verifiedSeconds_;
    std::string stop_;  // the round's stop reason ("" none)
};

Task<std::optional<std::string>> Runner::interruption(double end) {
    // CPU, memory and disk pressure wait (bounded by max_wait); the wait does not use up the time budget.
    if (truthy(co_await read("cancelled"))) co_return "cancelled";
    const Json got = co_await value("wait_for_capacity", {ROOT, R({"pressure"}), R({"max_wait"}), R({"cancelled"})});
    const Json why = got.asArray().at(0), waited = got.asArray().at(1);
    if (truthy(waited)) {
        deadline_ = dbl(add(Json(deadline_), waited));
        stopAt_ = dbl(add(Json(stopAt_), waited));
        end = dbl(add(Json(end), waited));
        emit(obj({{"append", path({"report", "capacity_waits"})},
                  {"value", obj({{"reason", truthy(why) ? lit(item(stops_, why.asString())) : S("cleared")},
                                 {"seconds", lit(waited)}})}}));
    }
    if (truthy(co_await read("cancelled"))) co_return "cancelled";
    if (truthy(why)) co_return item(stops_, why.asString()).asString();
    if (co_await now() >= end) co_return "budget";
    co_return std::nullopt;
}

Step Runner::save(const std::string& reason, bool finishRun) {
    const Json cpu = co_await value("cpu_seconds", {});
    std::vector<Json> sizes;
    for (const auto& id : ids_) sizes.push_back(getOr(rows_[id], "bytes", Json(0)));
    std::stable_sort(sizes.begin(), sizes.end(), [](const Json& a, const Json& b) { return greater(a, b); });
    std::vector<std::string> controls;
    bool complete = true;
    for (const auto& id : ids_) {
        if (!truthy(item(rows_[id], "control")) || eqs(item(rows_[id], "state"), "skipped")) continue;
        controls.push_back(id);
        complete = complete && eqs(item(rows_.at(aliasOf(id)), "state"), "completed");
    }
    controlIds_ = controls;
    set({"report"}, {{"controls_complete", complete ? "true" : "false"}});
    set({"report"}, {{"control_ids", strs(controls)}});
    fire("account", {R({"report", "decisions"})}, "counts");
    const Json own = co_await value("process_cpu", {});
    Json peak(0);
    for (std::size_t i = 0; i < sizes.size() && i < static_cast<std::size_t>(std::max<std::int64_t>(0, intOf(workers_))); ++i)
        peak = add(peak, sizes[i]);
    const Json elapsed = round4(Json(co_await now() - start_));
    std::vector<std::string> pending;
    for (const auto& id : ids_)
        if (eqs(item(rows_[id], "state"), "pending")) pending.push_back(id);
    set({"report"}, {{"counts", R({"counts"})},
                     {"stop", S(reason)},
                     {"cpu_seconds", eq(cpu.asArray().at(1), cpuScope_) ? lit(round4(max0(sub(cpu.asArray().at(0), cpuStart_)))) : "null"},
                     {"cpu_seconds_process", lit(round4(max0(sub(own, ownStart_))))},
                     {"peak_scratch_estimate", lit(peak)},
                     {"elapsed", lit(elapsed)},
                     {"pending", strs(pending)}});
    fire("cov.receipt", {inl("coverage_records", {R({"rows"}), R({"asked"})}), R({"expected"}), R({"ref", "lead"}),
                         R({"ref", "source", "sha256"})}, "receipt");
    fire("atomic", {join(ROOT, "coverage.json"), R({"receipt"})});
    set({"report"}, {{"coverage", obj({{"summary", R({"receipt", "summary"})}, {"file", S("coverage.json")},
                                      {"sha256", R({"receipt", "sha256"})}, {"status", R({"receipt", "status"})},
                                      {"lead_tested", R({"receipt", "lead_tested"})}})}});
    if (reason != "running" && reason != "round complete") {
        set({"report"}, {{"time_to_stop_seconds", R({"report", "elapsed"})}});
        fire("keep_receipt", {ROOT, REPORT_, R({"build"}), R({"owner"}), REF, R({"workers"}), R({"started_ns"})});
    }
    fire("atomic", {join(ROOT, "result.json"), REPORT_});
    if (finishRun) finish(obj({{"return", path({"report"})}}));
    co_return 0;
}

Step Runner::prologue() {
    const Json& maxWait = begin_.at("max_wait");
    require((maxWait.type() == Type::Int || maxWait.type() == Type::Double) && dbl(maxWait) >= 0 && dbl(maxWait) <= 86400,
            "max_wait is 0..86400 seconds");
    const Json budget = co_await value("budget_for", {PLAN, R({"workers_in"}), R({"seconds_in"})}, "budget");
    workers_ = budget.asArray().at(0);
    seconds_ = budget.asArray().at(1);
    reserve_ = budget.asArray().at(2);
    limit_ = budget.asArray().at(3);
    top_ = budget.asArray().at(4);
    let("workers", R({"budget", 0}));
    const Json* minimum = get(plan_, "minimum_gain");
    minimum_ = minimum ? *minimum : Json(1e-9);
    require((minimum_.type() == Type::Int || minimum_.type() == Type::Double) && dbl(minimum_) >= 1e-9 && dbl(minimum_) < 1,
            "minimum_gain is a strict floor on both 0..1 deltas, at least 1e-9");
    let("minimum", minimum ? R({"plan", "minimum_gain"}) : F(1e-9));
    ordered_ = co_await value("expand", {PLAN, BASE, REMOTE}, "ordered");
    {
        std::vector<std::string> idSpecs;
        for (std::size_t i = 0; i < ordered_.asArray().size(); ++i) idSpecs.push_back(R({"ordered", static_cast<int>(i), "id"}));
        fire("check_groups", {get(plan_, "groups") ? R({"plan", "groups"}) : "[]", pyset(idSpecs)});
    }
    if (!truthy(co_await value("@exists", {ROOT}))) fire("@mkdir", {ROOT});
    require(truthy(co_await value("@is_dir", {ROOT})), "expected directory");
    const std::string identity = join(ROOT, "experiment.json");
    if (!truthy(co_await value("@exists", {identity}))) {
        require(!truthy(co_await value("any", {inl("@iterdir", {ROOT})})), "use a new workspace or a matching experiment");
        fire("atomic", {identity, obj({{"run_id", attr(inl("uuid.uuid4", {}), "hex")}, {"plan", inl("fingerprint", {PLAN})}})});
    }
    const Json owner = co_await value("load", {identity}, "owner");
    require(eq(item(owner, "plan"), co_await value("fingerprint", {PLAN})), "plan changed, choose a fresh workspace");
    emit("{\"lock\":true}");
    start_ = co_await now();
    deadline_ = dbl(add(Json(start_), seconds_));
    stopAt_ = dbl(sub(Json(deadline_), reserve_));
    fire("time.time_ns", {}, "started_ns");
    const Json cpu = co_await value("cpu_seconds", {}, "cpu0");
    cpuStart_ = cpu.asArray().at(0);
    cpuScope_ = cpu.asArray().at(1);
    ownStart_ = co_await value("process_cpu", {});
    const Json norm = co_await value("normalized", {PLAN, BASE, ROOT, REMOTE}, "norm");
    ref_ = norm.asArray().at(0);
    let("ref", R({"norm", 0}));
    let("inputs", R({"norm", 1}));
    let("asked", "{}");
    std::vector<Json> touched;
    auto touch = [&touched](const Json& v) {
        for (const auto& t : touched)
            if (eq(t, v)) return;
        touched.push_back(v);
    };
    for (std::size_t i = 0; i < ordered_.asArray().size(); ++i) {
        const Json& c = ordered_.asArray()[i];
        const std::string id = item(c, "id").asString();
        const int at = static_cast<int>(i);
        // An if/else, not ?: with co_await in both arms: GCC 15 fails on that (internal compiler error in lower_stmt).
        Outcome o;
        if (get(c, "replace"))
            o = co_await ask("cov.requested_replace", {R({"ordered", at, "replace", "path"})}, "got", true, true);
        else
            o = co_await ask("cov.requested", {get(c, "bundle") ? R({"ordered", at, "bundle"}) : "[]", R({"ref", "lane"}),
                                               get(c, "section") ? R({"ordered", at, "section"}) : R({"ref", "section"})},
                             "got", true, true);
        if (o.ok) {
            set({"asked"}, {{id, R({"got"})}});
            for (const auto& key : o.value.asArray())
                if (key.isArray() && key.asArray().size() > 1 && key.asArray()[1].type() == Type::Int && key.asArray()[1].asInt() > 0)
                    touch(key.asArray()[1]);
            continue;
        }
        bool caught = false;
        for (const char* t : {"OSError", "ValueError", "KeyError", "TypeError", "AttributeError"}) caught = caught || o.exc.is(t);
        if (!caught) finish("{\"reraise\":true}");
        set({"asked"}, {{id, "{}"}});
    }
    touch(item(ref_, "section"));
    {
        std::vector<std::string> sections;
        for (const auto& t : touched) sections.push_back(lit(t));
        fire("cov.expected", {R({"here"}), R({"ref", "source", "path"}), R({"ref", "dialect"}), pyset(sections)}, "expected");
    }
    original_ = co_await value("original_scores", {get(plan_, "original") ? R({"plan", "original"}) : "null", REF, BASE, ROOT, REMOTE},
                      "original");
    const std::string runPlan = join(ROOT, "intent.json");
    if (!truthy(co_await value("@exists", {runPlan}))) fire("atomic", {runPlan, PLAN});
    require(eq(co_await value("load", {runPlan, "50331648"}), plan_), "changed intent");
    build_ = co_await value("q.tool_hashes", {}, "build");
    build_["experiment.py"] = co_await value("digest", {R({"me"})}, "own");
    set({"build"}, {{"experiment.py", R({"own"})}});
    const std::string pinned = join(ROOT, "build.json");
    if (!truthy(co_await value("@exists", {pinned}))) fire("atomic", {pinned, R({"build"})});
    require(eq(co_await value("load", {pinned}), build_), "reader or experiment changed, use a fresh workspace");
    fire("safe", {join(ROOT, "work")}, "work");
    fire("@mkdir", {R({"work"})}, "", {{"exist_ok", "true"}});
    let("rows", "{}");
    let("edits", "{}");
    std::set<std::string> keys;
    const bool card = get(plan_, "card") != nullptr;
    for (std::size_t i = 0; i < ordered_.asArray().size(); ++i) {
        const Json& c = ordered_.asArray()[i];
        const int at = static_cast<int>(i);
        const std::string name = item(c, "id").asString();
        ids_.push_back(name);
        const Json section = getOr(c, "section", item(ref_, "section"));
        Json r = Json::object();
        r["id"] = name;
        r["category"] = "171-none";
        r["state"] = "pending";
        r["batch"] = getOr(c, "batch", Json());
        r["section"] = section;
        r["round"] = getOr(c, "round", Json(1));
        r["control"] = getOr(c, "control", Json(false));
        rows_[name] = r;
        auto field = [&](const char* k, const std::string& def) { return get(c, k) ? R({"ordered", at, k}) : def; };
        set({"rows"}, {{name, obj({{"id", S(name)}, {"category", S("171-none")}, {"state", S("pending")},
                                   {"batch", field("batch", "null")}, {"section", field("section", R({"ref", "section"}))},
                                   {"round", field("round", "1")}, {"control", field("control", "false")}})}});
        try {
            const std::string bundle = field("bundle", "[]");
            if (card) {
                const Outcome frozen = co_await ask("card.frozen_breach", {R({"plan", "card"}), inl("bundle_fields", {bundle})}, "", true);
                raiseIf(frozen);
                std::string list;
                for (const auto& f : frozen.value.asArray()) list += (list.empty() ? "" : ", ") + pyStr(f);
                require(!truthy(frozen.value), "changes card-frozen fields: " + list);
                const Outcome lanes = co_await ask("card.lane_breach", {R({"plan", "card"}), R({"ref", "weights"}), bundle, R({"ref", "lead"})},
                                                   "", true);
                raiseIf(lanes);
                list.clear();
                for (const auto& f : lanes.value.asArray()) list += (list.empty() ? "" : "; ") + pyStr(f);
                require(!truthy(lanes.value), "refused before scoring: " + list);
            }
            raiseIf(co_await ask("entry", {R({"ordered", at}), BASE, R({"inputs"}), REMOTE}, "entry:" + name, true));
            if (get(c, "replace")) rowSet(name, {{"kind", S("lane replace")}}, {{"kind", Json("lane replace")}});
            const Outcome key = co_await ask("fingerprint", {arr({R({"entry:" + name, 0}), R({"rows", name, "section"})})}, "", true);
            raiseIf(key);
            rowSet(name, {{"key", lit(key.value)}}, {{"key", key.value}});
            keys.insert(key.value.asString());
            set({"edits"}, {{name, R({"entry:" + name, 1})}});
        } catch (const PyExc& e) {
            bool caught = false;
            for (const char* t : {"OSError", "KeyError", "ValueError", "TypeError", "AttributeError"}) caught = caught || e.is(t);
            if (!caught) finish("{\"reraise\":true}");
            rowSet(name, {{"state", S("invalid")}, {"reason", S(e.text)}}, {{"state", Json("invalid")}, {"reason", Json(e.text)}});
        }
    }
    require(!greater(Json(static_cast<std::int64_t>(keys.size())), limit_), "too many unique choices");
    let("report", merge({obj({{"minimum_gain", R({"minimum"})}, {"verified_controls", "[]"},
                              {"schema", S("mg.experiment.result/1")}, {"run_id", R({"owner", "run_id"})},
                              {"plan", R({"owner", "plan"})}, {"build", inl("fingerprint", {R({"build"})})},
                              {"question", R({"plan", "question"})}, {"decisions", inl("list", {inl("@values", {R({"rows"})})})},
                              {"workers", R({"budget", 0})}, {"seconds", R({"budget", 1})}, {"reserve", R({"budget", 2})},
                              {"limit", R({"budget", 3})}, {"top", R({"budget", 4})}, {"rounds", "[]"},
                              {"recommendation", "null"}, {"decision", S("retain")}, {"sound", S("unknown")},
                              {"primary_complete", "false"}, {"verified", "[]"}, {"promoted", "false"}, {"owner_actions", "0"},
                              {"baseline", "null"}, {"original", R({"original"})}, {"checkpoint_seconds", "30"},
                              {"cpu_scope", R({"cpu0", 1})}, {"first_gain_seconds", "null"}}),
                         inl("rules", {PLAN, BASE})}));
    const std::string old = join(ROOT, "cancel");
    Json stamp;
    if (truthy(co_await value("@exists", {old})) && truthy(co_await value("@exists", {join(ROOT, "result.json")})))
        stamp = co_await value("getattr", {inl("@stat", {old}), S("st_mtime_ns")});
    let("stamp", lit(stamp));
    fire("q.Pressure", {}, "pressure");
    set({"report"}, {{"capacity_waits", "[]"}});
    co_return 0;
}

Step Runner::completion(const std::string& name, const Json& outcome) {
    const std::string D = "done:" + name;
    try {
        if (outcome.contains("raises")) {
            PyExc e;
            for (const auto& t : outcome["raises"]["types"].asArray()) e.types.push_back(t.asString());
            e.text = outcome["raises"]["text"].asString();
            throw e;
        }
        const JsonArray& got = outcome["ok"].asArray();
        if (got.size() != 3) valueError("expected 3 values to unpack, got " + std::to_string(got.size()));
        Json details = got[0];
        const Json& baseline = got[1];
        if (baseline_.isNull()) {
            set({"report"}, {{"baseline", R({D, 1})}, {"fixed_timing", R({D, 2})}});
            baseline_ = baseline;
        }
        require(eq(baseline_, baseline), "reference changed across choices");
        if (const Json* track = get(plan_, "track"); track && !track->isNull())
            require(eq(*track, item(details, "lead_track")), "wrong lead track");
        if (!original_.isNull() && get(details, "scores")) {
            require(eq(item(details, "lead_track"), item(original_, "track")), "original track differs");
            if (eq(item(original_, "terms"), item(details, "terms"))) {
                Fields delta;
                Json mirror = Json::object();
                for (const char* s : {"chart", "midi"}) {
                    const Json d = sub(item(item(details, "scores"), s), item(item(original_, "scores"), s));
                    delta.emplace_back(s, lit(d));
                    mirror[s] = d;
                }
                set({D, 0}, {{"delta_from_original", obj(delta)}});
                details["delta_from_original"] = mirror;
            } else {
                set({D, 0}, {{"delta_from_original", "null"}});
                details["delta_from_original"] = Json();
            }
        }
        const bool scored = get(details, "scores") != nullptr;
        const Json category = getOr(details, "category", Json());
        if (scored && (eqs(getOr(rows_[name], "kind", Json()), "lane replace") || truthy(getOr(details, "note_count_changed", Json())) ||
                       eqs(category, "171-add-remove") || eqs(category, "171-ambiguous"))) {
            // Only an eligible row keeps its pair; a row that is not eligible stays so unchecked.
            Json verdict;
            if (truthy(getOr(details, "eligible", Json()))) {
                const Outcome a = co_await ask("acceptance", {R({D, 0}), ROOT, REF, PLAN, BASE}, "acc:" + name, true);
                raiseIf(a);
                set({D, 0}, {{"acceptance", R({"acc:" + name})}});
                verdict = item(a.value, "verdict");
            } else {
                set({D, 0}, {{"acceptance", obj({{"verdict", S("not run")}, {"causes", strs({"not eligible before acceptance"})}})}});
                verdict = Json("not run");
            }
            if (!eqs(verdict, "strict pass")) {
                set({D, 0}, {{"eligible", "false"}});
                details["eligible"] = false;
            }
        } else if (scored) {
            set({D, 0}, {{"acceptance", obj({{"verdict", S("not run")}, {"causes", strs({guardsNotRun_})}})}});
        }
        // Owner decision 181: the category is the row's own, or "none" (review_evidence.category_181).
        const Json cat = getOr(details, "category", Json());
        set({D, 0}, {{"category", truthy(cat) ? R({D, 0, "category"}) : S(categoryNone_)}});
        if (!truthy(cat)) details["category"] = categoryNone_;
        bool useful = truthy(getOr(details, "eligible", Json()));
        if (useful) {
            const Json& delta = item(details, "delta");
            std::optional<Json> least;
            for (const auto& [k, v] : delta.asObject())
                if (!least || greater(*least, v)) least = v;
            if (!least) valueError("min() arg is an empty sequence");
            useful = greater(*least, minimum_);
        }
        set({D, 0}, {{"useful", useful ? "true" : "false"}});
        details["useful"] = useful;
        if (get(plan_, "card") && scored) {
            raiseIf(co_await ask("term_values", {R({D, 1})}, "parent:" + name, true));
            if (!cardChecked_) {
                const Outcome t = co_await ask("card.check_terms", {R({"plan", "card"}), R({"parent:" + name}), R({"ref", "weights"}),
                                                                    inl("key_status", {R({D, 1})})}, "", true);
                if (!t.ok && !t.exc.is("ValueError")) throw t.exc;
                cardRefused_ = t.ok ? Json() : Json(t.exc.text);
                set({"report"}, {{"card_refused", lit(cardRefused_)}});
                cardChecked_ = true;
            }
            raiseIf(co_await ask("term_points", {R({D, 1})}, "before:" + name, true));
            const Outcome o = co_await ask("card.outcome", {R({"plan", "card"}), PLAN, R({"parent:" + name}), R({D, 0, "term_values"}),
                                                    R({D, 0, "edit_fields"}), minus(R({D, 0, "points"}), R({"before:" + name})),
                                                    R({D, 0, "delta", "chart"})},
                                   "outcome:" + name, true, false,
                                   {{"weights", R({"ref", "weights"})},
                                    {"key_status", arr({inl("key_status", {R({D, 1})}),
                                                        get(details, "key_status") ? R({D, 0, "key_status"}) : "null"})}});
            raiseIf(o);
            set({D, 0}, {{"card_outcome", R({"outcome:" + name})}});
        }
        emit(obj({{"update", path({"rows", name})}, {"from", path({D, 0})}}));
        for (const auto& [k, v] : details.asObject()) rows_[name][k] = v;
        if (truthy(getOr(details, "eligible", Json())) && !firstGain_) {
            set({"report"}, {{"first_gain_seconds", lit(round4(Json(co_await now() - start_)))}});
            firstGain_ = true;
        }
    } catch (const PyExc& e) {
        const std::string cause = cut(e.text, 400);
        const std::string low = asciiLower(cause);
        bool budget = e.is("TimeoutExpired");
        for (const char* t : {"timeout", "timed out", "budget", "work incomplete"}) budget = budget || low.find(t) != std::string::npos;
        if (budget) {
            stop_ = "budget";
            rowSet(name, {{"state", S("pending")}, {"reason", S("unfinished at deadline")}},
                   {{"state", Json("pending")}, {"reason", Json("unfinished at deadline")}});
        } else {
            rowSet(name, {{"state", S("failed")}, {"reason", S(cause)}}, {{"state", Json("failed")}, {"reason", Json(cause)}});
        }
    }
    co_return 0;
}

Step Runner::rounds() {
    double last = start_, checkpoint = start_ + 30;
    for (int phase = 1; phase <= 3; ++phase) {
        std::vector<std::string> todo;
        for (std::size_t i = 0; i < ordered_.asArray().size(); ++i) {
            const std::string name = ids_[i];
            Json& r = rows_[name];
            if (!eq(item(r, "round"), Json(phase)) || !eqs(item(r, "state"), "pending")) continue;
            const Json c = co_await value("conditions", {R({"ordered", static_cast<int>(i)}), R({"rows"})});
            const JsonArray& why = c.asArray().at(0).asArray();
            const JsonArray& unresolved = c.asArray().at(1).asArray();
            auto joined = [](const JsonArray& items) {
                std::string s;
                for (const auto& x : items) s += (s.empty() ? "" : ", ") + pyStr(x);
                return s;
            };
            if (!unresolved.empty()) {
                const std::string reason = "unresolved: " + joined(unresolved);
                rowSet(name, {{"reason", S(reason)}}, {{"reason", Json(reason)}});
            } else if (!why.empty()) {
                rowSet(name, {{"state", S("skipped")}, {"reason", S(joined(why))}}, {{"state", Json("skipped")}, {"reason", Json(joined(why))}});
            } else if (cache_.count(item(r, "key").asString())) {
                const std::string source = cache_[item(r, "key").asString()];
                rowSet(name, {{"state", S("alias")}, {"alias", S(source)}}, {{"state", Json("alias")}, {"alias", Json(source)}});
            } else {
                cache_[item(r, "key").asString()] = name;
                todo.push_back(name);
            }
        }
        std::vector<std::string> active;
        stop_.clear();
        emit(obj({{"append", path({"report", "rounds"})}, {"value", obj({{"round", std::to_string(phase)}, {"dispatched", "[]"}, {"complete", "false"}})}}));
        emit(obj({{"pool", lit(workers_)}}));
        while (!todo.empty() || !active.empty()) {
            if (stop_.empty())
                if (auto s = co_await interruption(stopAt_)) stop_ = *s;
            while (stop_.empty() && !todo.empty() &&
                   static_cast<std::int64_t>(active.size()) < (truthy(co_await read("unknown")) ? 1 : intOf(workers_))) {
                const std::string name = todo.front();
                todo.erase(todo.begin());
                const double left = stopAt_ - co_await now();
                const std::int64_t cap = std::max<std::int64_t>(1, std::min<std::int64_t>(90, static_cast<std::int64_t>(
                    std::max(-9e18, std::min(9e18, std::trunc(left))))));
                emit(obj({{"dispatch", S(name)},
                          {"args", arr({R({"edits", name}), ROOT, merge({REF, obj({{"section", R({"rows", name, "section"})}})}),
                                        R({"build"}), std::to_string(cap)})}}));
                active.push_back(name);
                emit(obj({{"append", path({"report", "rounds", -1, "dispatched"})}, {"value", S(name)}}));
            }
            if (active.empty()) break;
            emit("{\"poll\":0.2}");
            const Json finished = (co_await block())["done"];
            for (const auto& f : finished.asArray()) {
                const std::string name = f["id"].asString();
                active.erase(std::find(active.begin(), active.end(), name));
                co_await completion(name, f);
            }
            if (co_await now() >= checkpoint) {
                const std::string file = "checkpoint-" + std::to_string(static_cast<std::int64_t>(std::nearbyint(checkpoint - start_))) + ".json";
                co_await save("running", false);
                fire("atomic", {join(ROOT, file), REPORT_});
                checkpoint += 30;
            }
            if ((!finished.asArray().empty() && co_await now() - last >= .5) || co_await now() - last >= 30) {
                co_await save("running", false);
                last = co_await now();
            }
        }
        emit("{\"pool\":null}");
        if (stop_.empty())
            if (auto s = co_await interruption(deadline_)) stop_ = *s;
        bool failed = false;
        for (const auto& id : ids_) failed = failed || eqs(item(rows_[id], "state"), "failed");
        if (!stop_.empty() || failed) co_await save(!stop_.empty() ? stop_ : "required comparison failed", true);
        // Share evidence without letting an earlier control suppress a selectable request.
        for (const auto& id : ids_) {
            Json& alias = rows_[id];
            if (!eq(item(alias, "round"), Json(phase)) || !truthy(getOr(alias, "alias", Json()))) continue;
            const Json& source = rows_.at(item(alias, "alias").asString());
            if (truthy(item(source, "control")) && !truthy(item(alias, "control"))) {
                emit(obj({{"setdefault", path({"rows", id})}, {"from", path({"rows", item(alias, "alias").asString()})},
                          {"skip", strs({"seconds", "bytes", "cached"})}}));
                for (const auto& [k, v] : source.asObject())
                    if (k != "seconds" && k != "bytes" && k != "cached" && !alias.contains(k)) alias[k] = v;
            }
        }
        set({"report", "rounds", -1}, {{"complete", "true"}});
        co_await save("round complete", false);
    }
    co_return 0;
}

Step Runner::final() {
    if (!original_.isNull()) {
        for (const auto& id : ids_) {
            if (!truthy(getOr(rows_[id], "eligible", Json()))) continue;
            const Json tenA = co_await value("link_records", {inl("record", {R({"rows", id}), merge({R({"original"}), obj({{"role", S("original")}})}),
                                                                    R({"minimum"})}),
                                                     inl("record", {R({"rows", id}), "null", R({"minimum"})})},
                                    "ten:" + id);
            set({"rows", id}, {{"ten_a", R({"ten:" + id})}});
            rows_[id]["ten_a"] = tenA;
            const Json useful = truthy(item(rows_[id], "useful")) ? item(tenA, "pass") : item(rows_[id], "useful");
            set({"rows", id}, {{"useful", truthy(item(rows_[id], "useful")) ? R({"ten:" + id, "pass"}) : R({"rows", id, "useful"})}});
            rows_[id]["useful"] = useful;
        }
    }
    for (const auto& id : ids_) {  // an alias shares its source's edit, so it shares its category
        if (!truthy(getOr(rows_[id], "alias", Json()))) continue;
        const std::string source = item(rows_[id], "alias").asString();
        for (const char* key : {"category", "category_added", "category_removed", "category_ambiguous"}) {
            if (!rows_.at(source).contains(key)) continue;
            set({"rows", id}, {{key, R({"rows", source, key})}});
            rows_[id][key] = rows_.at(source)[key];
        }
    }
    const Json chosen = co_await value("choose", {R({"report", "decisions"}), R({"budget", 4})});
    std::vector<std::string> ranking, selected;
    for (const auto& x : chosen.asArray().at(0).asArray()) ranking.push_back(x.asString());
    for (const auto& x : chosen.asArray().at(1).asArray()) selected.push_back(x.asString());
    if (get(plan_, "card")) {
        fire("card.digest", {R({"plan", "card"})}, "card_sha256");
        set({"report"}, {{"card_sha256", R({"card_sha256"})}});
        if (cardChecked_ && truthy(cardRefused_)) selected.clear();
    }
    const Json groups = co_await value("group_results", {get(plan_, "groups") ? R({"plan", "groups"}) : "[]", R({"rows"})}, "groups");
    set({"report"}, {{"groups", R({"groups"})}});
    std::vector<Json> blocked;
    for (const auto& g : groups.asArray())
        if (!truthy(item(g, "qualified"))) blocked.push_back(item(g, "primary"));
    {
        std::vector<std::string> kept;
        for (const auto& s : selected)
            if (std::none_of(blocked.begin(), blocked.end(), [&](const Json& b) { return eqs(b, s.c_str()); })) kept.push_back(s);
        selected = kept;
    }
    std::vector<std::string> outstanding;
    for (const auto& id : ids_)
        if (eqs(item(rows_[id], "state"), "pending")) outstanding.push_back(id);
    set({"report"}, {{"primary_complete", "true"}, {"ranking", strs(ranking)}, {"shortlist", strs(selected)},
                     {"best_verified_gain", "null"}, {"outstanding", strs(outstanding)}});
    for (const auto& id : ids_)
        if (truthy(item(rows_[id], "control")) && eqs(item(rows_[id], "state"), "invalid")) co_await save("invalid required control", true);
    for (const auto& id : ids_)
        if (truthy(item(rows_[id], "control")) && eqs(item(rows_[id], "state"), "pending")) co_await save("required control unresolved", true);
    std::vector<std::string> order;
    const std::int64_t top = intOf(top_);
    auto addName = [&order](const std::string& n) {
        if (std::find(order.begin(), order.end(), n) == order.end()) order.push_back(n);
    };
    for (std::size_t i = 0; i < ranking.size() && static_cast<std::int64_t>(i) < top; ++i) addName(ranking[i]);
    for (const auto& s : selected) addName(s);
    for (const auto& c : controlIds_) addName(c);
    std::map<std::string, std::string> checked;  // key -> the namespace name of its verification entry
    std::vector<std::pair<std::string, std::string>> verified;  // (id, entry name)
    for (const auto& name : order) {
        if (auto stop = co_await interruption(deadline_)) co_await save(*stop, true);
        std::optional<std::string> failure;
        try {
            const std::string id = getOr(rows_.at(name), "alias", Json(name)).asString();
            if (!rows_.count(id)) throw PyExc{mro("KeyError"), pyReprStr(id)};
            const Json& r = rows_.at(id);
            const std::string key = item(r, "key").asString();
            if (!checked.count(key)) {
                const std::string entry = "checked:" + key;
                if (truthy(getOr(r, "eligible", Json()))) {
                    raiseIf(co_await ask("reprove", {R({"rows", id}), ROOT, REF, R({"build"})}, entry, true));
                } else {
                    raiseIf(co_await ask("safe", {join(join(ROOT, "work"), item(r, "proof").asString())}, "folder", true));
                    const std::string manifest = join(R({"folder"}), "manifest.json");
                    const Outcome isFile = co_await ask("@is_file", {manifest}, "", true);
                    raiseIf(isFile);
                    bool ok = truthy(isFile.value);
                    if (ok) {
                        const Outcome d = co_await ask("digest", {manifest}, "", true);
                        raiseIf(d);
                        ok = eq(d.value, item(r, "manifest"));
                    }
                    raiseIf(co_await ask("proven", {R({"rows", id}), ROOT, ok ? "true" : "false", S("control proof drift")}, "", true));
                    item(r, "manifest");
                    item(r, "status");
                    let(entry, obj({{"manifest", R({"rows", id, "manifest"})}, {"status", R({"rows", id, "status"})}}));
                }
                checked[key] = entry;
            }
            const Json& named = rows_.at(name);
            item(named, "category");
            const std::string bucket = truthy(item(named, "control")) ? "verified_controls" : "verified";
            emit(obj({{"append", path({"report", bucket})},
                      {"value", merge({obj({{"id", S(name)}, {"category", R({"rows", name, "category"})},
                                            {"category_added", named.contains("category_added") ? R({"rows", name, "category_added"}) : "0"},
                                            {"category_removed", named.contains("category_removed") ? R({"rows", name, "category_removed"}) : "0"}}),
                                       R({checked[key]})})}}));
            if (bucket == "verified") verified.emplace_back(name, checked[key]);
        } catch (const PyExc& e) {
            failure = "reproof failed: " + cut(e.text, 300);
        }
        if (failure) co_await save(*failure, true);
    }
    if (co_await interruption(deadline_)) co_await save("interrupted during verification", true);
    {
        Json tools = build_;
        tools.mutObject().erase("experiment.py");
        require(eq(co_await value("q.tool_hashes", {}), tools), "build drift");
        require(eq((co_await value("normalized", {PLAN, BASE, ROOT, REMOTE})).asArray().at(0), ref_), "reference changed");
        for (std::size_t i = 0; i < ordered_.asArray().size(); ++i)
            if (get(ordered_.asArray()[i], "take") && !eqs(item(rows_[ids_[i]], "state"), "invalid"))
                fire("binding", {BASE, R({"ordered", static_cast<int>(i), "take"}), "262144"});
        bool same = eq(co_await value("load", {join(ROOT, "intent.json"), "50331648"}), plan_);
        same = same && eq(co_await value("expand", {PLAN, BASE, REMOTE}), ordered_);
        require(same, "intent drift");
        require(eq(co_await value("digest", {R({"me"})}), item(build_, "experiment.py")), "scheduler changed");
    }
    if (co_await interruption(deadline_)) co_await save("interrupted during verification", true);
    verifiedSeconds_ = round4(Json(co_await now() - start_));
    std::vector<std::string> best;
    for (std::size_t i = 0; i < ranking.size() && static_cast<std::int64_t>(i) < top; ++i) best.push_back(ranking[i]);
    set({"report"}, {{"verified_seconds", lit(verifiedSeconds_)}});
    set({"report"}, {{"best_verified_gain", ranking.empty() ? "null" : S(ranking[0])}});
    set({"report"}, {{"best_comparisons", strs(best)}});
    {
        std::vector<std::string> finalists;
        for (const auto& name : best) {
            Fields f;
            for (const char* k : {"id", "category", "category_added", "category_removed", "batch", "scores", "margin_points", "delta",
                                  "contacts", "effects", "strict", "useful", "worst_bar"})
                f.emplace_back(k, R({"rows", name, k}));
            finalists.push_back(obj(f));
        }
        set({"report"}, {{"finalists", arr(finalists)}});
    }
    const Json batches = getOr(plan_, "morph_batches", Json::array());
    {
        Fields counts, costs;
        for (const auto& b : batches.asArray()) {
            const Json& id = item(b, "id");
            std::vector<std::string> members;
            for (const auto& rid : ids_)
                if (eq(item(rows_[rid], "batch"), id)) members.push_back(R({"rows", rid}));
            counts.emplace_back(pyStr(id), inl("account", {arr(members)}));
            Fields cost;
            for (const char* k : {"changed", "added", "removed", "total"}) {
                Json total(0);
                for (const auto& rid : ids_)
                    if (eq(item(rows_[rid], "batch"), id)) total = add(total, getOr(getOr(rows_[rid], "cost", Json::object()), k, Json(0)));
                cost.emplace_back(k, lit(total));
            }
            costs.emplace_back(pyStr(id), obj(cost));
        }
        set({"report"}, {{"batches", obj(counts)}});
        // Round 6: the expanded per-note mutations per entry (row "cost") and per batch (summed over scored rows).
        set({"report"}, {{"batch_costs", obj(costs)}});
    }
    std::vector<std::string> guarded;
    for (const auto& name : selected) {
        const std::string id = getOr(rows_.at(name), "alias", Json(name)).asString();
        const auto pair = std::find_if(verified.begin(), verified.end(), [&](const auto& v) { return v.first == name; });
        if (pair == verified.end()) throw PyExc{mro("StopIteration"), ""};
        const std::string midi = "{\"/\":[" + ROOT + "," + R({pair->second, "midi"}) + "]}";
        Json audibility = co_await value("audibility_guard", {R({"ref", "midi", "path"}), midi,
                                                     get(plan_, "audibility") ? R({"plan", "audibility"}) : "null", BASE, REMOTE},
                                "aud:" + name);
        set({"rows", id}, {{"audibility", R({"aud:" + name})}});
        if (truthy(getOr(plan_, "keymap", Json()))) {
            const Json silent = co_await value("keymap_report", {R({"plan", "keymap"}), R({"ref", "midi", "path"}), midi,
                                                        get(plan_, "original") ? R({"plan", "original"}) : "null", BASE,
                                                        get(plan_, "title") ? R({"plan", "title"}) : "null",
                                                        get(plan_, "audibility") ? R({"plan", "audibility"}) : "null", REMOTE},
                                      "silent:" + name);
            set({"rows", id}, {{"silent", R({"silent:" + name})}});
            set({"rows", id}, {{"silent_new", R({"rows", id, "silent", "silent_new"})}});
            if (truthy(item(silent, "refused"))) {
                std::string reason = "decision 140: ";
                bool first = true;
                for (const auto& c : item(silent, "codes").asArray()) {
                    reason += (first ? "" : ", ") + pyStr(c) + " " +
                              percentD(item(silent, eqs(c, "silent_new") ? "silent_new" : "unknown_new"));
                    first = false;
                }
                set({"rows", id}, {{"audibility", merge({R({"rows", id, "audibility"}), obj({{"outcome", S("refused")}, {"reason", S(reason)}})})}});
                audibility["outcome"] = "refused";
            }
        }
        if (eqs(item(audibility, "outcome"), "ok")) guarded.push_back(name);
    }
    selected = guarded;
    set({"report"}, {{"shortlist", strs(selected)}});
    if (!selected.empty())
        set({"report"}, {{"recommendation", S(selected[0])}, {"decision", S("verified symbolic comparison")}});
    const double seconds = dbl(verifiedSeconds_);
    set({"report"}, {{"qualified_titles_per_minute", F((selected.empty() ? 0.0 : 60.0) / (seconds < .001 ? .001 : seconds))}});
    fire("handoff", {merge({PLAN, obj({{"choices", R({"ordered"})}})}), strs(selected), REF, ROOT, REPORT_});
    co_await save("authorized choices exhausted", true);
    co_return 0;
}

Step Runner::run() {
    plan_ = begin_.at("plan");
    stops_ = begin_.at("stops");
    guardsNotRun_ = begin_.at("guards").asString();
    categoryNone_ = begin_.at("none").asString();
    co_await prologue();
    co_await save("running", false);
    if (auto stop = co_await interruption(stopAt_)) co_await save(*stop, true);
    const Json ceiling = co_await value("conditional_limit", {merge({PLAN, obj({{"choices", R({"ordered"})}})}), REF}, "ceiling");
    if (truthy(ceiling) && !greater(getOr(ceiling, "at_max_span", Json(1)), Json(.90))) {
        for (const auto& id : ids_)
            if (eqs(item(rows_[id], "state"), "pending"))
                rowSet(id, {{"state", S("skipped")}, {"reason", S("fixed timing ceiling")}},
                       {{"state", Json("skipped")}, {"reason", Json("fixed timing ceiling")}});
        set({"report"}, {{"fixed_timing", R({"ceiling"})}, {"primary_complete", "true"}, {"shortlist", "[]"}, {"ranking", "[]"}});
        co_await save("conditional ceiling", true);
    }
    co_await rounds();
    co_await final();
    co_return 0;
}

// ---- sessions -------------------------------------------------------------------------------------------------------

std::mutex sessionsMu;
std::map<std::string, std::unique_ptr<Runner>> sessions;
std::int64_t nextSession = 0;

Json fault(const std::string& reason) { return Json(JsonObject{{"error", reason}, {"kind", "value"}}); }

}  // namespace

Json runnerAnswer(const std::string& op, const JsonObject& request) {
    if (op == "begin") {
        for (const char* k : {"plan", "max_wait", "stops", "guards", "none"})
            if (!request.count(k)) return fault(std::string("runner.begin needs ") + k);
        if (!request.at("stops").isObject() || !request.at("guards").isString() || !request.at("none").isString())
            return fault("runner.begin: stops, guards or none malformed");
        auto runner = std::make_unique<Runner>(request);
        const std::string text = runner->start();
        std::lock_guard<std::mutex> lock(sessionsMu);
        const std::string id = "r" + std::to_string(++nextSession);
        sessions[id] = std::move(runner);
        return Json(JsonObject{{"session", id}, {"text", text}});
    }
    const auto sid = request.find("session");
    if (sid == request.end() || !sid->second.isString()) return fault("runner op needs a session");
    Runner* runner = nullptr;
    {
        std::lock_guard<std::mutex> lock(sessionsMu);
        const auto it = sessions.find(sid->second.asString());
        if (it == sessions.end()) return fault("unknown runner session " + sid->second.asString());
        if (op == "end") {
            sessions.erase(it);
            return Json(JsonObject{{"ok", true}});
        }
        runner = it->second.get();
    }
    if (op != "step") return fault("unknown op runner." + op);
    const auto event = request.find("event");
    if (event == request.end() || !event->second.isObject()) return fault("runner.step needs an event");
    const auto text = runner->step(event->second);
    if (!text) return fault("runner session " + sid->second.asString() + " has ended");
    return Json(JsonObject{{"text", *text}});
}

}  // namespace mgevidence
