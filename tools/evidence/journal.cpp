// See journal.h. Python: scripts/experiments/evidence.py point, atomic_write, canon_json, checksum, Journal,
// stage_inputs and outputs_of (MG-789).
#include "journal.h"

#include "canonjson.h"
#include "cli.h"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <thread>

namespace mgevidence::runall {

namespace {

struct PauseHook {
    fs::path file;
    long long at = 0, n = 0;
};
PauseHook g_hook;

void pausePoint(const std::string& label) {
    ++g_hook.n;
    const bool paused = g_hook.n == g_hook.at;
    {
        std::ofstream f(g_hook.file, std::ios::binary | std::ios::app);
        f << g_hook.n << ' ' << label << '\n';
        if (paused) f << "PAUSED " << g_hook.n << ' ' << label << '\n';
    }
    if (paused) std::this_thread::sleep_for(std::chrono::seconds(900));  // the test kills the process tree here
}

const mg::Json* member(const mg::Json& o, const std::string& k) {
    if (!o.isObject()) return nullptr;
    const auto& m = o.asObject();
    const auto it = m.find(k);
    return it == m.end() ? nullptr : &it->second;
}

std::vector<std::string> splitBytes(const std::string& data) {  // bytes.split(b"\n")
    std::vector<std::string> out;
    std::size_t start = 0;
    for (;;) {
        const auto nl = data.find('\n', start);
        if (nl == std::string::npos) {
            out.push_back(data.substr(start));
            return out;
        }
        out.push_back(data.substr(start, nl - start));
        start = nl + 1;
    }
}

}  // namespace

void installPauseHook(const fs::path& file, long long at) {
    g_hook = PauseHook{file, at, 0};
    setKillPointHook(&pausePoint);
}

std::string canonJson(const mg::Json& doc) { return dumps(doc, Form::Compact); }

std::string checksumOf(const mg::Json& rec) {
    mg::Json copy = mg::Json::object();
    for (const auto& [k, v] : rec.asObject())
        if (k != "checksum") copy[k] = v;
    return sha256(canonJson(copy));
}

std::string stageInputs(const std::string& stage, const mg::Json& base, const mg::Json& upstream) {
    mg::Json d = mg::Json::object();
    d["stage"] = mg::Json(stage);
    d["base"] = base;
    d["upstream"] = upstream;
    return sha256(canonJson(d));
}

std::vector<fs::path> filesUnder(const fs::path& folder) {
    std::vector<fs::path> out;
    std::error_code ec;
    if (!fs::is_directory(folder, ec)) return out;
    for (fs::recursive_directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec))
        if (it->is_regular_file(ec)) out.push_back(it->path());
    return out;
}

mg::Json outputsOf(const fs::path& out, const std::vector<fs::path>& paths) {
    mg::Json o = mg::Json::object();
    std::error_code ec;
    for (const auto& p : paths)
        if (fs::is_regular_file(p, ec))
            if (const auto h = fileSha256(p)) o[relativeUtf8(p, out)] = mg::Json(*h);
    return o;
}

Journal::Journal(const fs::path& out, bool resume, bool verifyOutputs)
    : out_(out), path_(out / "journal.jsonl"), prefix_(resume) {
    rec = mg::Json::object();
    rec["schema"] = mg::Json(kResumeSchema);
    rec["records"] = mg::Json(std::int64_t{0});
    rec["torn"] = mg::Json();
    rec["reused"] = mg::Json::array();
    rec["rerun"] = mg::Json::array();
    rec["first_rerun"] = mg::Json();
    rec["removed"] = mg::Json::array();
    rec["verify"] = mg::Json(verifyOutputs);
    rec["deviations"] = mg::Json::array();
    if (resume) read();
}

void Journal::read() {
    const auto data = readBytes(path_);
    if (!data) throw EvidenceError(kExitIo, "evidence.io.journal", pathToUtf8(out_.filename()) + " has no journal.jsonl");
    auto lines = splitBytes(*data);
    const std::string tail = lines.back();
    lines.pop_back();
    std::vector<std::string> good;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const auto parsed = parseJson(lines[i]);
        bool ok = false;
        if (parsed && parsed->isObject()) {
            const auto* c = member(*parsed, "checksum");
            ok = c && c->isString() && c->asString() == checksumOf(*parsed) && member(*parsed, "stage");
        }
        if (ok) {
            good.push_back(lines[i]);
            take(*parsed);
        } else if (i + 1 == lines.size() && tail.empty()) {
            mg::Json t = mg::Json::object();
            t["line"] = mg::Json(static_cast<std::int64_t>(i + 1));
            t["reason"] = mg::Json("checksum or JSON");
            rec["torn"] = t;
        } else {
            stale = "journal record " + std::to_string(i + 1) + " is damaged (not the last record)";
            return;
        }
    }
    if (!tail.empty()) {
        mg::Json t = mg::Json::object();
        t["line"] = mg::Json(static_cast<std::int64_t>(lines.size() + 1));
        t["reason"] = mg::Json("no line end");
        rec["torn"] = t;
    }
    if (!rec["torn"].isNull()) {
        rec["deviations"].push(mg::Json("torn last journal record ignored (line " +
                                        std::to_string(rec["torn"]["line"].asInt()) + ", " +
                                        rec["torn"]["reason"].asString() + "); its stage re-runs"));
        std::string body;
        for (const auto& g : good) body += g + "\n";
        if (!atomicWrite(path_, body)) throw EvidenceError(kExitIo, "evidence.io.write", "cannot rewrite journal.jsonl");
    }
    rec["records"] = mg::Json(static_cast<std::int64_t>(good.size()));
}

void Journal::take(const mg::Json& r) {
    if (const auto* s = member(r, "seq"); s && s->isNumber()) seq_ = std::max<long long>(seq_, s->asInt());
    const auto* ev = member(r, "event");
    done_[r["stage"].asString()] = (ev && ev->isString() && ev->asString() == "done") ? std::optional<mg::Json>(r)
                                                                                        : std::nullopt;
}

void Journal::append(const std::string& event, const std::string& stage, const std::string& inputs,
                     const mg::Json* outputs, const mg::Json* status) {
    killPoint(event + ":" + stage);
    ++seq_;
    mg::Json r = mg::Json::object();
    r["seq"] = mg::Json(static_cast<std::int64_t>(seq_));
    r["event"] = mg::Json(event);
    r["stage"] = mg::Json(stage);
    r["inputs_sha256"] = mg::Json(inputs);
    if (event == "start" && stage == "plan" && !mode.empty()) r["mode"] = mg::Json(mode);
    if (event == "done") {
        r["outputs"] = outputs ? *outputs : mg::Json::object();
        r["status"] = status ? *status : mg::Json::object();
    }
    r["checksum"] = mg::Json(checksumOf(r));
    {
        std::ofstream f(path_, std::ios::binary | std::ios::app);
        f << canonJson(r) << '\n';
        f.flush();
        if (!f) throw EvidenceError(kExitIo, "evidence.io.write", "cannot append to journal.jsonl");
    }
    take(r);
}

std::optional<mg::Json> Journal::reuse(const std::string& stage, const std::string& inputs, const fs::path* folder) {
    if (!prefix_) return std::nullopt;
    std::optional<std::string> why;
    const auto it = done_.find(stage);
    const mg::Json* r = (it != done_.end() && it->second) ? &*it->second : nullptr;
    if (!r) {
        why = "no completion record";
    } else if ((*r)["inputs_sha256"].asString() != inputs) {
        why = "inputs differ";
    } else if (rec["verify"].asBool()) {
        const auto& outs = (*r)["outputs"];
        for (const auto& [rel, h] : outs.asObject()) {
            const fs::path f = out_ / pathFromUtf8(rel);
            std::error_code ec;
            if (!fs::is_regular_file(f, ec)) {
                why = "output missing: " + rel;
                break;
            }
            if (fileSha256(f).value_or("") != h.asString()) {
                why = "output sha256 differs: " + rel;
                break;
            }
        }
        std::error_code ec;
        if (!why && folder && fs::is_directory(*folder, ec)) {
            std::vector<std::string> extra;
            for (const auto& p : filesUnder(*folder)) {
                const std::string rel = relativeUtf8(p, out_);
                if (!member(outs, rel)) extra.push_back(rel);
            }
            if (!extra.empty()) {
                std::sort(extra.begin(), extra.end());
                why = "unlisted file: " + extra.front();
            }
        }
    }
    if (why) {
        prefix_ = false;
        mg::Json fr = mg::Json::object();
        fr["stage"] = mg::Json(stage);
        fr["reason"] = mg::Json(*why);
        rec["first_rerun"] = fr;
        return std::nullopt;
    }
    rec["reused"].push(mg::Json(stage));
    return *r;
}

void Journal::rerun(const std::string& stage) {
    if (!rec["first_rerun"].isNull()) rec["rerun"].push(mg::Json(stage));
}

}  // namespace mgevidence::runall
