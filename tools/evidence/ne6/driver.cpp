// MG-1150: the ne6 run loop. Guards first (contracts/ne6-cli.md steps 1-5, nothing created or reserved when one
// refuses), then per block one MG-1079 journal reservation, the cells of its pairs in file order and orientation order,
// and the remainder release at block end. No money state is kept here (FR-005).
#include "ne6.h"

#include "midigenesis/ai/budget_journal.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"

#include <cctype>
#include <set>
#include <map>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <sstream>
#include <system_error>

namespace fs = std::filesystem;

namespace mgevidence::ne6 {

// The applied MG-1079 block-reservation surface (amendment 003, research D2 (a)-(d)): the durable budget journal at
// params.journalPath decides every block start under its lock; its refusal codes pass through unchanged. A journal that
// cannot be opened (missing, bad header, lock or I/O failure) gives nullptr, so the run stops before its first block
// with ne6.journal_unavailable and creates nothing. MG-1150 keeps no bookkeeping of its own (FR-005).
namespace {

class AppliedJournal : public BlockJournal {
public:
    explicit AppliedJournal(mg::ai::BudgetJournal j) : j_(std::move(j)) {}
    Reservation reserveBlock(const std::string& pot, const std::string& blockId, const std::string& kind,
                             std::int64_t amountMicros, std::int64_t verifiedHeadroomMicros) override {
        Reservation r;
        auto res = j_.reserveBlock(pot, blockId, kind, amountMicros, verifiedHeadroomMicros, mg::ai::PriceStamp{});
        if (res) {
            r.started = true;
            r.reservationId = res.value();
        } else {
            r.refusalCode = res.error().code;
        }
        return r;
    }
    std::vector<std::string> heldRequests(const std::string& reservationId) override {
        auto b = j_.blockState(reservationId);
        if (!b) throw Refusal("ne6.halt.journal_replay", "journal_code=" + b.error().code + " reservation " + reservationId);
        return b.value().heldRequests;
    }
        void releaseRemainder(const std::string& reservationId) override {
        auto res = j_.releaseRemainder(reservationId);
        // A failed release leaves the remainder reserved (the safe direction) and stops the run with the journal's code.
        if (!res) throw Refusal("ne6.release_failed", "journal_code=" + res.error().code + " reservation " + reservationId);
    }

private:
    mg::ai::BudgetJournal j_;
};

}  // namespace

std::unique_ptr<BlockJournal> openBlockJournal(const Params& params) {
    if (params.journalPath.empty()) return nullptr;
    auto j = mg::ai::BudgetJournal::open(fs::path(params.journalPath));
    if (!j) return nullptr;
    return std::make_unique<AppliedJournal>(std::move(j).take());
}

namespace {

std::string lowerIfWindows(std::string s) {
#ifdef _WIN32
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
#endif
    return s;
}

fs::path normal(const fs::path& p) {
    std::error_code ec;
    fs::path a = fs::absolute(p, ec);
    return (ec ? p : a).lexically_normal();
}

bool under(const fs::path& path, const fs::path& root) {
    const std::string p = lowerIfWindows(normal(path).generic_string());
    std::string r = lowerIfWindows(normal(root).generic_string());
    while (r.size() > 1 && r.back() == '/') r.pop_back();
    return p == r || (p.size() > r.size() && p.compare(0, r.size(), r) == 0 && p[r.size()] == '/');
}

std::vector<std::string> readLines(const fs::path& file) {
    std::vector<std::string> out;
    std::ifstream in(file, std::ios::binary);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty() && line[0] != '#') out.push_back(line);
    }
    return out;
}

}  // namespace

std::optional<fs::path> defaultQuietFlag(const fs::path& from) {
    std::error_code ec;
    for (fs::path dir = normal(from); !dir.empty(); dir = dir.parent_path()) {
        const fs::path dotgit = dir / ".git";
        if (fs::is_directory(dotgit, ec)) return dir / ".claude" / "worktrees" / "build-tokens" / "quiet-window";
        if (fs::is_regular_file(dotgit, ec)) {
            std::ifstream in(dotgit, std::ios::binary);
            std::string line;
            std::getline(in, line);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            const std::string tag = "gitdir: ";
            if (line.rfind(tag, 0) == 0) {
                std::string gitdir = fs::path(line.substr(tag.size())).generic_string();
                const auto at = gitdir.find("/.git/");
                if (at != std::string::npos)
                    return fs::path(gitdir.substr(0, at)) / ".claude" / "worktrees" / "build-tokens" / "quiet-window";
            }
            return dir / ".claude" / "worktrees" / "build-tokens" / "quiet-window";
        }
        if (dir == dir.parent_path()) break;
    }
    return std::nullopt;
}

void checkGuards(const std::string& adapter, const GuardPaths& guards, const std::vector<fs::path>& paths) {
    if (adapter != "mock")
        throw Refusal("ne6.real_send_blocked", "adapter '" + adapter + "' refused: only mock while B2 is open");
    std::error_code ec;
    const std::optional<fs::path> marker = guards.quietFlag ? guards.quietFlag : defaultQuietFlag(fs::current_path(ec));
    if (marker && fs::exists(*marker, ec))
        throw Refusal("ne6.quiet_window", "quiet window marker present: " + marker->generic_string());
    std::vector<std::string> roots;
    std::optional<fs::path> rootsFile = guards.protectedRoots;
    if (!rootsFile && marker) rootsFile = marker->parent_path() / "protected-roots.txt";
    if (rootsFile) roots = readLines(*rootsFile);
    for (const auto& p : paths)
        for (const auto& r : roots)
            if (under(p, r))
                throw Refusal("ne6.protected_path", p.generic_string() + " lies under protected root " + r);
}

namespace {

struct RunOptions {
    fs::path order, params, record;
    std::string sealed, adapter;
    std::vector<std::string> cell;  // program and args
    GuardPaths guards;
    bool dryRun = false, resume = false;
    std::string testKillAt;  // MG-1151 test-only: driver:holding_lock | child:<point> (inert unless given)
};

// ---- MG-1151: journal.lock beside the journal, replay after a dead holder, resume state ----

// The lock file of one journal: {"pid","start_time","taken_utc"}, taken create-exclusive. Removed at a normal end (the
// destructor); a killed driver leaves it, and the next driver replaces it only after a logged dead-holder check.
class JournalLockFile {
public:
    JournalLockFile() = default;
    JournalLockFile(const JournalLockFile&) = delete;
    JournalLockFile& operator=(const JournalLockFile&) = delete;
    ~JournalLockFile() {
        if (path_.empty()) return;
        std::error_code ec;
        fs::remove(path_, ec);
    }
    // Returns the dead holder's "pid=<p> start=<t>" when the lock was taken over, "" when it was free.
    std::string take(const fs::path& journal) {
        const fs::path lock = journal.parent_path() / "journal.lock";
        const long long self = mg::platform::currentProcessId();
        mg::Json doc = mg::Json::object();
        doc["pid"] = static_cast<std::int64_t>(self);
        doc["start_time"] = mg::platform::processStartTime(self).value_or("");
        doc["taken_utc"] = utcNow();
        const std::string body = doc.dump() + "\n";
        if (std::FILE* f = std::fopen(lock.string().c_str(), "wx")) {  // create-exclusive (C11 "x")
            const bool ok = std::fwrite(body.data(), 1, body.size(), f) == body.size() && std::fflush(f) == 0;
            std::fclose(f);
            if (!ok) throw Refusal("ne6.lock_write_failed", "cannot write " + lock.generic_string());
            path_ = lock;
            return "";
        }
        std::ifstream in(lock, std::ios::binary);
        const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        auto held = mg::Json::parse(text);
        long long pid = 0;
        std::string start;
        if (held.ok() && held.value().isObject()) {
            pid = held.value()["pid"].asInt(0);
            start = held.value()["start_time"].asString();
        }
        if (pid > 0 && !start.empty()) {
            const auto live = mg::platform::processStartTime(pid);
            if (live && *live == start)
                throw Refusal("ne6.lock_held", "pid=" + std::to_string(pid) + " holds " + lock.generic_string() + "; nothing sent");
        }
        // Dead, reused or unreadable holder: replace the lock (a plain overwrite; the caller replays before any check).
        {
            std::ofstream out(lock, std::ios::binary | std::ios::trunc);
            out << body;
            out.flush();
            if (!out) throw Refusal("ne6.lock_write_failed", "cannot replace " + lock.generic_string());
        }
        path_ = lock;
        return "pid=" + std::to_string(pid) + " start=" + (start.empty() ? std::string("unknown") : start);
    }

private:
    fs::path path_;
};

std::int64_t journalEntryCount(const fs::path& journal) {
    std::ifstream in(journal, std::ios::binary);
    std::string line;
    std::int64_t n = 0;
    while (std::getline(in, line))
        if (!line.empty() && line != "\r") ++n;
    return n;
}

struct BlockRecord {
    std::string state;          // last state in blocks.jsonl
    std::string reservationId;  // from the "started" line
};
std::map<std::string, BlockRecord> readBlockRecords(const fs::path& record) {
    std::map<std::string, BlockRecord> m;
    std::ifstream in(record / "blocks.jsonl", std::ios::binary);
    std::string line;
    while (std::getline(in, line)) {
        auto j = mg::Json::parse(line);
        if (!j.ok() || !j.value().isObject()) continue;
        BlockRecord& r = m[j.value()["block_id"].asString()];
        r.state = j.value()["state"].asString();
        if (r.state == "started") r.reservationId = j.value()["reservation_id"].asString();
    }
    return m;
}

// Cell ids that already have a final line (closed, or stopped for a held request) and the held request ids already
// accounted to a stopped cell.
void readCellRecords(const fs::path& record, std::set<std::string>& finished, std::set<std::string>& accountedHolds) {
    std::ifstream in(record / "cells.jsonl", std::ios::binary);
    std::string line;
    while (std::getline(in, line)) {
        auto j = mg::Json::parse(line);
        if (!j.ok() || !j.value().isObject()) continue;
        const std::string status = j.value()["status"].asString();
        if (status == "closed" || status == "stopped") finished.insert(j.value()["cell_id"].asString());
        if (status == "stopped" && j.value()["held_requests"].isArray())
            for (const auto& h : j.value()["held_requests"].asArray()) accountedHolds.insert(h.asString());
    }
}

void appendStoppedCell(const fs::path& record, const std::string& cellId, const std::string& blockId, int pairNo,
                       const std::string& arm, const std::vector<std::string>& held) {
    mg::Json line = mg::Json::object();
    line["schema"] = "mg.ne6_cell/1";
    line["cell_id"] = cellId;
    line["block_id"] = blockId;
    line["pair_no"] = static_cast<std::int64_t>(pairNo);
    line["arm"] = arm;
    line["status"] = "stopped";
    line["code"] = "held request";
    mg::Json h = mg::Json::array();
    for (const auto& id : held) h.push(mg::Json(id));
    line["held_requests"] = h;
    line["ended_utc"] = utcNow();
    std::ofstream out(record / "cells.jsonl", std::ios::binary | std::ios::app);
    out << line.dump() << "\n";
    if (!out) throw std::runtime_error("cannot append to " + (record / "cells.jsonl").generic_string());
}

// A workspace left by a killed cell is moved aside, so the same cell restarts in a new empty workspace.
void setAsideLeftover(const fs::path& record, const std::string& cellId) {
    const fs::path ws = record / "cells" / cellId / "ws";
    std::error_code ec;
    if (!fs::exists(ws, ec)) return;
    for (int n = 1;; ++n) {
        const fs::path aside = record / "cells" / cellId / ("abandoned-" + std::to_string(n));
        if (fs::exists(aside, ec)) continue;
        fs::rename(ws, aside, ec);
        if (ec) throw std::runtime_error("cannot set aside " + ws.generic_string() + ": " + ec.message());
        return;
    }
}

int resumePair(const RunOptions& o, const Order& order) {
    if (!o.resume) return 1;
    const fs::path runJson = o.record / "run.json";
    std::ifstream in(runJson, std::ios::binary);
    if (!in) throw Refusal("ne6.resume_missing", "no run.json in " + o.record.generic_string());
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    auto doc = mg::Json::parseStrict(text);
    if (!doc.ok() || !doc.value().isObject()) throw Refusal("ne6.resume_missing", "run.json is not a JSON object");
    if (doc.value()["order_sha256"].asString() != order.sha256)
        throw Refusal("ne6.sealed_order_changed", "sealed order changed");
    return static_cast<int>(doc.value()["next_pair"].asInt(1));
}

void writeRunJson(const RunOptions& o, const Order& order, int nextPair, const mg::Json& blocks) {
    mg::Json doc = mg::Json::object();
    doc["schema"] = "mg.ne6_run/1";
    doc["order_sha256"] = order.sha256;
    doc["stream"] = order.stream;
    doc["next_pair"] = static_cast<std::int64_t>(nextPair);
    doc["blocks"] = blocks;
    const fs::path tmp = o.record / "run.json.tmp";
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        out << doc.dump(2) << "\n";
        if (!out) throw std::runtime_error("cannot write " + tmp.generic_string());
    }
    std::error_code ec;
    fs::rename(tmp, o.record / "run.json", ec);
    if (ec) throw std::runtime_error("cannot replace run.json: " + ec.message());
}

void appendBlockLine(const RunOptions& o, const Block& b, const std::string& state, const std::string& extraKey,
                     const std::string& extraValue) {
    mg::Json line = mg::Json::object();
    line["schema"] = "mg.ne6_block/1";
    line["block_id"] = b.id;
    line["kind"] = b.kind;
    line["amount_micros"] = b.amountMicros;
    line["state"] = state;
    line["utc"] = utcNow();
    if (!extraKey.empty()) line[extraKey] = extraValue;
    std::ofstream out(o.record / "blocks.jsonl", std::ios::binary | std::ios::app);
    out << line.dump() << "\n";
}

std::string planText(const Order& order, const Plan& plan, int fromPair) {
    std::ostringstream s;
    int pairs = 0;
    for (const auto& p : order.pairs) pairs += p.no >= fromPair ? 1 : 0;
    s << "plan stream=" << order.stream << " pairs=" << pairs << " blocks=" << plan.blocks.size()
      << " pairs_per_block=" << plan.pairsPerBlock << " short_count=" << plan.shortCount << " next_pair=" << fromPair
      << "\n";
    for (const auto& b : plan.blocks) {
        s << "block " << b.id << " kind=" << b.kind << " amount_micros=" << b.amountMicros << " pairs="
          << (b.pairs.empty() ? std::string("none")
                              : std::to_string(b.pairs.front().no) + "-" + std::to_string(b.pairs.back().no))
          << "\n";
        for (const auto& p : b.pairs)
            if (p.no >= fromPair) s << "pair " << p.no << " " << p.briefId << " " << p.orientation << "\n";
    }
    return s.str();
}

}  // namespace

int runDriver(const std::vector<std::string>& words, std::string& out);

int runDriver(const std::vector<std::string>& words, std::string& out) {
    RunOptions o;
    bool haveOrder = false, haveSealed = false, haveParams = false, haveRecord = false;
    for (std::size_t i = 0; i < words.size(); ++i) {
        const std::string& w = words[i];
        auto next = [&]() -> std::string {
            if (i + 1 >= words.size()) throw Refusal("ne6.usage", w + " needs a value");
            return words[++i];
        };
        if (w == "--order") o.order = next(), haveOrder = true;
        else if (w == "--sealed-sha256") o.sealed = next(), haveSealed = true;
        else if (w == "--params") o.params = next(), haveParams = true;
        else if (w == "--record") o.record = next(), haveRecord = true;
        else if (w == "--adapter") o.adapter = next();
        else if (w == "--quiet-flag") o.guards.quietFlag = fs::path(next());
        else if (w == "--protected-roots") o.guards.protectedRoots = fs::path(next());
        else if (w == "--dry-run") o.dryRun = true;
        else if (w == "--resume") o.resume = true;
        else if (w == "--test-kill-at") {
            o.testKillAt = next();
            static const char* points[] = {"driver:holding_lock", "child:before_reserve", "child:after_reserve",
                                           "child:after_dispatch", "child:after_settle"};
            bool known = false;
            for (const char* pt : points) known = known || o.testKillAt == pt;
            if (!known) throw Refusal("ne6.usage", "unknown --test-kill-at point " + o.testKillAt);
        } else if (w == "--cell-command") {
            o.cell.assign(words.begin() + static_cast<std::ptrdiff_t>(i) + 1, words.end());
            break;
        } else throw Refusal("ne6.usage", "unknown option " + w);
    }
    if (!haveOrder || !haveSealed || !haveParams || !haveRecord || o.adapter.empty())
        throw Refusal("ne6.usage", "run needs --order, --sealed-sha256, --params, --record and --adapter");
    if (!o.dryRun && o.cell.empty()) throw Refusal("ne6.usage", "run needs --cell-command PROGRAM [ARGS...]");

    // Steps 1-3: adapter, quiet window, protected roots (order, params, record).
    checkGuards(o.adapter, o.guards, {o.order, o.params, o.record});
    // Step 4: order hash and format, params, block amounts (overflow); the journal path is checked against the roots.
    const Order order = readOrder(o.order, o.sealed);
    const Params params = readParams(o.params);
    checkGuards(o.adapter, o.guards, {fs::path(params.journalPath)});
    const Plan plan = planBlocks(order, params);
    // Step 5: resume continues the same order only.
    const int fromPair = resumePair(o, order);
    if (o.dryRun) {
        out = planText(order, plan, fromPair);
        return 0;
    }
    // Step 6: the journal decides each block start. MG-1151: one driver per journal (journal.lock); a dead holder's
    // lock is replaced only after a logged check, and the journal is replayed before any check or send.
    std::error_code ec;
    if (!fs::is_regular_file(fs::path(params.journalPath), ec))  // no lock file is created beside a missing journal
        throw Refusal("ne6.journal_unavailable", "no MG-1079 journal at " + params.journalPath + "; no block started");
    JournalLockFile lock;
    const std::string deadHolder = lock.take(fs::path(params.journalPath));
    std::vector<std::string> pending;  // operator lines written once the record folder exists
    if (!deadHolder.empty()) {
        pending.push_back("lock_holder_dead " + deadHolder);
        auto replayed = mg::ai::BudgetJournal::open(fs::path(params.journalPath));
        if (!replayed || replayed.value().quarantinedAtOpen() > 0)
            throw Refusal("ne6.halt.journal_replay",
                          "journal_code=" + (replayed ? std::string("journal.quarantined") : replayed.error().code) + "; nothing sent");
        pending.push_back("journal_replayed entries=" + std::to_string(journalEntryCount(fs::path(params.journalPath))));
    }
    if (o.testKillAt == "driver:holding_lock") mg::platform::terminateNow(9);
    std::unique_ptr<BlockJournal> journal = openBlockJournal(params);
    if (!journal)
        throw Refusal("ne6.journal_unavailable",
                      "no usable MG-1079 journal at " + params.journalPath + " (missing, bad header, lock or I/O failure); no block started");
    fs::create_directories(o.record, ec);
    if (ec) throw Refusal("ne6.record_create_failed", "cannot create " + o.record.generic_string());
    // On a resume the block states of run.json and blocks.jsonl are kept: a started block is continued under its own
    // reservation (never reserved twice); finished and stopped cells are not run again.
    mg::Json blockStates = mg::Json::object();
    std::map<std::string, BlockRecord> blockRecords;
    std::set<std::string> finishedCells, accountedHolds;
    if (o.resume) {
        std::ifstream in(o.record / "run.json", std::ios::binary);
        const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        auto doc = mg::Json::parse(text);
        if (doc.ok() && doc.value()["blocks"].isObject()) blockStates = doc.value()["blocks"];
        blockRecords = readBlockRecords(o.record);
        readCellRecords(o.record, finishedCells, accountedHolds);
    }
    int nextPair = fromPair;
    writeRunJson(o, order, nextPair, blockStates);
    // MG-1151: every operator-facing line goes through the one sink (no Q field can be written through it).
    std::int64_t cellsTotal = 0, cellsDone = 0;
    for (const auto& p : order.pairs) cellsTotal += p.no >= fromPair ? 2 : 0;
    OperatorSink sink(o.record, &out);
    for (const auto& line : pending) sink.write(OperatorRecord{"", 0, cellsTotal, 0, "", line});
    sink.write(OperatorRecord{"", 0, cellsTotal, 0, "", "run started"});
    bool childKillPending = o.testKillAt.rfind("child:", 0) == 0;
    for (const Block& b : plan.blocks) {
        if (!b.pairs.empty() && b.pairs.back().no < nextPair) continue;  // finished before the resume
        const auto rec = blockRecords.find(b.id);
        if (rec != blockRecords.end() && rec->second.state == "ended") continue;
        std::string reservationId;
        if (rec != blockRecords.end() && rec->second.state == "started" && !rec->second.reservationId.empty()) {
            reservationId = rec->second.reservationId;  // continued under its own reservation
        } else {
            const Reservation res =
                journal->reserveBlock(params.pot, b.id, b.kind, b.amountMicros, params.verifiedHeadroomMicros);
            if (!res.started) {
                appendBlockLine(o, b, "refused", "journal_code", res.refusalCode);
                sink.write(OperatorRecord{b.id, cellsDone, cellsTotal, 0, "budget", "block refused"});
                blockStates[b.id] = "refused";
                writeRunJson(o, order, nextPair, blockStates);
                throw Refusal("ne6.block_refused", "journal_code=" + res.refusalCode + " block " + b.id);
            }
            reservationId = res.reservationId;
            appendBlockLine(o, b, "started", "reservation_id", reservationId);
            sink.write(OperatorRecord{b.id, cellsDone, cellsTotal, 0, "", "block started"});
            blockStates[b.id] = "started";
            writeRunJson(o, order, nextPair, blockStates);
        }
        for (const Pair& p : b.pairs) {
            if (p.no < nextPair) continue;
            for (char arm : p.orientation) {
                CellSpec spec;
                spec.record = o.record;
                spec.blockId = b.id;
                spec.pairNo = p.no;
                spec.arm = std::string(1, arm);
                spec.cellId = b.id + "-p" + std::to_string(p.no) + "-" + spec.arm;
                if (finishedCells.count(spec.cellId)) {
                    ++cellsDone;
                    continue;
                }
                // A dispatched, unsettled request of this block not yet accounted to a stopped cell belongs to the
                // interrupted cell: close it as stopped, keep the hold, send nothing (data-model "Cell resume state").
                std::vector<std::string> held;
                for (const auto& h : journal->heldRequests(reservationId))
                    if (!accountedHolds.count(h)) held.push_back(h);
                if (!held.empty()) {
                    setAsideLeftover(o.record, spec.cellId);
                    appendStoppedCell(o.record, spec.cellId, b.id, p.no, spec.arm, held);
                    for (const auto& h : held) accountedHolds.insert(h);
                    sink.write(OperatorRecord{b.id, cellsDone, cellsTotal, 0, "", "cell=" + spec.cellId + " stopped: held request"});
                    ++cellsDone;
                    continue;
                }
                setAsideLeftover(o.record, spec.cellId);
                spec.program = o.cell.front();
                spec.args.assign(o.cell.begin() + 1, o.cell.end());
                spec.args.insert(spec.args.end(), {"--brief", p.briefId});
                spec.journalPath = params.journalPath;
                spec.blockReservation = reservationId;
                if (childKillPending) {
                    spec.killAt = o.testKillAt.substr(6);
                    childKillPending = false;
                }
                runCell(spec);
                // A child that ended with a dispatched, unsettled request (killed, crashed, uncertain reply) leaves a
                // hold: the cell is recorded as stopped with that hold, which is kept; nothing is resent.
                std::vector<std::string> left;
                for (const auto& h : journal->heldRequests(reservationId))
                    if (!accountedHolds.count(h)) left.push_back(h);
                if (!left.empty()) {
                    appendStoppedCell(o.record, spec.cellId, b.id, p.no, spec.arm, left);
                    for (const auto& h : left) accountedHolds.insert(h);
                    sink.write(OperatorRecord{b.id, cellsDone, cellsTotal, 0, "", "cell=" + spec.cellId + " stopped: held request"});
                }
                ++cellsDone;
            }
            nextPair = p.no + 1;
            writeRunJson(o, order, nextPair, blockStates);
        }
        journal->releaseRemainder(reservationId);
        appendBlockLine(o, b, "ended", "", "");
        sink.write(OperatorRecord{b.id, cellsDone, cellsTotal, 0, "", "block ended"});
        blockStates[b.id] = "ended";
        writeRunJson(o, order, nextPair, blockStates);
    }
    sink.write(OperatorRecord{"", cellsDone, cellsTotal, 0, "", "run ended"});
    return 0;
}

}  // namespace mgevidence::ne6
