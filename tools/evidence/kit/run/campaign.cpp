// MG-1322: `kit campaign-check` (contract: specs/1322-mg-1322-privacy-provider-experiment-runner-mg-evidence-operator-crea/
// contracts/campaign.md, rules C1..C8 in its data-model.md). Reads one kit run folder (plan.json, attempts.jsonl,
// index.csv, artifacts/) and checks that every planned cell has exactly one result, that no finished cell was run
// again and that no cell went past its operation's caps. It only reads: it starts no program and opens no connection.
#include "run.h"

#include "../ops/registry.h"
#include "canonjson.h"
#include "files.h"

#include <map>
#include <set>
#include <sstream>

namespace mgevidence::kit {

namespace {

[[noreturn]] void usage(const std::string& why) { throw EvidenceError(kExitUsage, "evidence.usage.argument", why); }
[[noreturn]] void malformed(const std::string& why) { throw EvidenceError(kExitIo, "evidence.kit.campaign.malformed", why); }

// One cell's facts, gathered from the journal, the index and the artifacts folder.
struct Cell {
    std::string id;
    const Operation* op = nullptr;
    std::int64_t attempts = 0, okLines = 0, notSent = 0, mockCalls = 0, maxSeenCalls = 0, bytes = 0, maxSeenBytes = 0;
    std::int64_t indexRows = 0, files = 0;
    bool okWithOutput = false, startedAfterFinish = false, secondWithoutFirst = false, interrupted = false;
};

bool zeroBudget(const std::string& usd) {
    for (const char ch : usd)
        if (ch >= '1' && ch <= '9') return false;
    return true;
}

}  // namespace

Command campaignCheckCommand() {
    Command c;
    c.name = "kit campaign-check";
    c.summary = "MG-1322: check a kit run folder: one result per planned cell, no finished cell run again, no cap passed";
    c.schema = "mg.kit.campaign_check/1";
    c.usage = "--run-dir DIR [--out FILE] [--json]";
    c.valueOptions = {"run-dir", "out"};
    c.run = [](const Args& a) {
        const auto dir = a.value("run-dir");
        if (!dir || dir->empty()) usage("--run-dir is required");
        const fs::path root = pathFromUtf8(*dir);
        std::error_code ec;

        const auto planBytes = readBytes(root / "plan.json");
        if (!planBytes) malformed(*dir + " holds no plan.json");
        auto parsed = mg::Json::parse(*planBytes);
        if (!parsed.ok() || !parsed.value().isObject()) malformed("plan.json is not a JSON object");
        const mg::Json plan = parsed.value();
        if (plan["plan_sha256"].asString() != planSha256(plan)) malformed("plan.json does not match its plan_sha256");
        const std::string mode = plan["mode"].asString();
        const std::string budget = plan["definition"]["requested_budget_usd"].asString();

        std::vector<Cell> cells;
        std::map<std::string, std::size_t> at;
        for (const auto& x : plan["attempts"].asArray()) {
            Cell cell;
            cell.id = x["attempt_id"].asString();
            cell.op = findOperation(x["operation"].asString(), x["version"].asInt());
            if (!cell.op) malformed("operation " + x["operation"].asString() + " is not registered");
            at[cell.id] = cells.size();
            cells.push_back(cell);
        }

        // the journal; a torn last line from a kill is ignored as in kit run
        const auto journal = readBytes(root / "attempts.jsonl");
        if (!journal) malformed(*dir + " holds no readable attempts.jsonl");
        std::set<std::string> finishedNames;  // artifact names named by an ok line
        {
            std::istringstream in(*journal);
            std::vector<std::string> raw;
            for (std::string l; std::getline(in, l);) raw.push_back(l);
            std::map<std::string, bool> finished;  // a finish line other than the interrupted record of a resume
            for (std::size_t n = 0; n < raw.size(); ++n) {
                auto v = mg::Json::parse(raw[n]);
                if (!v.ok()) {
                    if (n + 1 == raw.size()) continue;
                    malformed("attempts.jsonl line " + std::to_string(n + 1) + " is not JSON");
                }
                const mg::Json& l = v.value();
                const auto it = at.find(l["attempt_id"].asString());
                if (it == at.end()) continue;
                Cell& cell = cells[it->second];
                const std::string st = l["status"].asString();
                if (st == "started") {
                    ++cell.attempts;
                    if (finished[cell.id]) cell.startedAfterFinish = true;
                    if (l["attempt"].asInt() == 2 && !cell.interrupted) cell.secondWithoutFirst = true;
                }
                const bool interrupted = st == "failed" && l["code"].asString() == "evidence.kit.interrupted";
                if (interrupted) cell.interrupted = true;
                if (!interrupted && st != "planned" && st != "started") finished[cell.id] = true;
                if (st == "not_sent") ++cell.notSent;
                if (st == "ok") {
                    ++cell.okLines;
                    if (!l["artifact"].isNull()) {
                        finishedNames.insert(l["artifact"]["name"].asString());
                        if (fs::exists(root / "artifacts" / pathFromUtf8(l["artifact"]["name"].asString()), ec)) cell.okWithOutput = true;
                    }
                }
                if (l.contains("spy")) {
                    const std::int64_t calls = l["spy"]["mock_calls"].asInt();
                    cell.mockCalls += calls;
                    cell.maxSeenCalls = std::max(cell.maxSeenCalls, calls);
                }
            }
        }
        // the cell an output file belongs to: its name starts with "<attempt id>-"
        auto owner = [&](const std::string& name) -> Cell* {  // the longest matching id
            Cell* best = nullptr;
            for (auto& cell : cells)
                if (name.rfind(cell.id + "-", 0) == 0 && (!best || cell.id.size() > best->id.size())) best = &cell;
            return best;
        };
        if (const auto idx = readBytes(root / "index.csv")) {
            std::istringstream in(*idx);
            std::string l;
            std::getline(in, l);  // header
            while (std::getline(in, l)) {
                const std::string path = l.substr(0, l.find(','));
                const std::string prefix = "artifacts/";
                if (path.rfind(prefix, 0) != 0) continue;
                if (Cell* cell = owner(path.substr(prefix.size()))) ++cell->indexRows;
            }
        }
        std::vector<std::string> orphans;
        if (fs::is_directory(root / "artifacts", ec))
            for (const auto& e : fs::directory_iterator(root / "artifacts", ec)) {
                if (!e.is_regular_file(ec) || e.path().extension() == ".part") continue;
                const std::string name = pathToUtf8(e.path().filename());
                Cell* cell = owner(name);
                if (!cell) continue;
                const auto size = static_cast<std::int64_t>(fs::file_size(e.path(), ec));
                ++cell->files;
                cell->bytes += size;
                cell->maxSeenBytes = std::max(cell->maxSeenBytes, size);
                if (!finishedNames.count(name)) orphans.push_back(cell->id + "\t" + name);
            }

        mg::Json reasons = mg::Json::array();
        std::set<std::string> codes;
        auto fail = [&](const std::string& code, const std::string& id, const std::string& message) {
            mg::Json r = mg::Json::object();
            r["code"] = "evidence.kit.campaign." + code;
            r["attempt_id"] = id;
            r["message"] = message;
            reasons.push(r);
            codes.insert("evidence.kit.campaign." + code);
        };
        const bool dry = mode == "dry_run";
        const bool noSend = dry || mode == "offline_development" || mode == "mock" || mode == "replay";
        if (noSend && !zeroBudget(budget)) fail("budget", "", "mode " + mode + " has requested budget " + budget + "; a no-send mode has budget 0");
        std::int64_t one = 0, none = 0, more = 0, replayed = 0;
        mg::Json rows = mg::Json::array();
        for (const auto& cell : cells) {
            const std::int64_t outputs = std::max(cell.indexRows, cell.files);
            const std::int64_t results = dry ? cell.notSent : (cell.okWithOutput ? std::max<std::int64_t>(cell.okLines, outputs) : 0);
            if (results == 0) ++none;
            else if (results == 1) ++one;
            else ++more;
            if (results == 0) fail("no_result", cell.id, dry ? "no not_sent line" : "no ok line with its output");
            if (outputs > 1 || cell.okLines > 1 || (dry && cell.notSent > 1))
                fail("extra_output", cell.id, std::to_string(outputs) + " outputs and " + std::to_string(cell.okLines) + " ok lines");
            if (cell.startedAfterFinish) {
                ++replayed;
                fail("replayed", cell.id, "a started line follows a finish line of the same cell");
            }
            if (cell.attempts > 2 || cell.secondWithoutFirst)
                fail("attempts", cell.id, cell.attempts > 2 ? std::to_string(cell.attempts) + " attempts (at most 2)" : "an attempt 2 without an interrupted attempt 1");
            if (cell.maxSeenCalls > cell.op->maxCalls)
                fail("calls", cell.id, std::to_string(cell.maxSeenCalls) + " mock calls in one attempt; " + cell.op->id + " allows " + std::to_string(cell.op->maxCalls));
            if (cell.maxSeenBytes > cell.op->maxOutputBytes)
                fail("output_size", cell.id, std::to_string(cell.maxSeenBytes) + " bytes; " + cell.op->id + " allows " + std::to_string(cell.op->maxOutputBytes));
            mg::Json row = mg::Json::object();
            row["attempt_id"] = cell.id;
            row["attempts"] = cell.attempts;
            row["outputs"] = outputs;
            row["mock_calls"] = cell.mockCalls;
            row["max_calls"] = cell.op->maxCalls;
            row["bytes"] = cell.bytes;
            row["max_bytes"] = cell.op->maxOutputBytes;
            rows.push(row);
        }
        for (const auto& o : orphans) {
            const auto tab = o.find('\t');
            fail("orphan_output", o.substr(0, tab), "artifacts/" + o.substr(tab + 1) + " has no ok line");
        }

        mg::Json r = mg::Json::object();
        r["schema"] = "mg.kit.campaign_check/1";
        r["verdict"] = codes.empty() ? "pass" : "fail";
        r["mode"] = mode;
        r["budget"] = budget;
        r["planned"] = static_cast<std::int64_t>(cells.size());
        r["with_one_result"] = one;
        r["with_none"] = none;
        r["with_more"] = more;
        r["replayed"] = replayed;
        r["cells"] = rows;
        r["reasons"] = reasons;
        if (const auto out = a.value("out"))
            if (!atomicWrite(pathFromUtf8(*out), dumps(r, Form::Compact) + "\n"))
                throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + *out);
        std::string text;
        if (codes.empty()) {
            text = "campaign pass: " + std::to_string(cells.size()) + " cells, one result each\n";
        } else {
            text = "campaign fail:";
            for (const auto& code : codes) text += " " + code;
            text += "\n";
            for (const auto& x : reasons.asArray())
                text += "  " + x["code"].asString() + " " + x["attempt_id"].asString() + ": " + x["message"].asString() + "\n";
        }
        Outcome o = Outcome::ok(r);
        o.text = text;
        if (!codes.empty()) o.exit = kExitRefused;
        return o;
    };
    return c;
}

}  // namespace mgevidence::kit
