// mg_evidence ne6 (MG-1150): the NE6' zero-send pair driver. Sealed order (order.cpp), run parameters and block
// amounts (params.cpp), fresh per-cell workspaces (workspace.cpp), the run loop and guards (driver.cpp) and the CLI
// wiring (commands.cpp). Contract: specs/1150-mg-1150-ne6-a-sealed-order-fresh-workspace-block/contracts/ne6-cli.md.
// Qt-free, no network, no key file. Money moves only through the MG-1079 journal (BlockJournal below); the driver
// keeps no money state of its own (FR-005).
#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace mgevidence::ne6 {

// A typed refusal: printed as "error <code>: <message>", exit 7 (MG-1023 table).
struct Refusal : std::runtime_error {
    Refusal(std::string c, const std::string& message) : std::runtime_error(message), code(std::move(c)) {}
    std::string code;
};

// ---- sealed order (mg.ne6_order/1, data-model.md) ----
struct Pair {
    int no = 0;
    std::string briefId;
    std::string orientation;  // "AB" or "BA"
};
struct Order {
    std::string stream;  // pilot, dev, core, extension, verification
    std::vector<Pair> pairs;
    std::string sha256;
};
// Reads the file, compares the sha256 of its bytes with sealedSha256 (ne6.sealed_order_changed), then checks the
// format (ne6.order_invalid naming the line).
Order readOrder(const std::filesystem::path& file, const std::string& sealedSha256);

// ---- run parameters (mg.ne6_params/1) and blocks ----
struct Params {
    std::string pot;
    std::int64_t uMicros = 0;
    std::int64_t uDevMicros = 0;
    std::int64_t s = 8;
    std::int64_t vMicros = 0;
    std::int64_t verifiedHeadroomMicros = 0;
    std::string journalPath;
};
Params readParams(const std::filesystem::path& file);  // ne6.params_invalid

struct Block {
    std::string id;    // <stream>-<n>
    std::string kind;  // = the stream
    std::vector<Pair> pairs;
    std::int64_t amountMicros = 0;
};
struct Plan {
    std::vector<Block> blocks;
    int pairsPerBlock = 0;
    int shortCount = 0;  // pairs missing from the last block of a short order (never invented)
};
// Block sizes and amounts per kind (research D5): core and extension 10 pairs, 20U; pilot 8, 16U; dev s, 2sU_dev;
// verification 0 pairs, V. Multiplication is overflow-checked (ne6.amount_overflow).
Plan planBlocks(const Order& order, const Params& params);
int pairsPerBlock(const std::string& stream, const Params& params);

// ---- the MG-1079 journal seam (research D2) ----
// The four surfaces the driver needs: reserve a block amount under the journal lock with the per-pot, global and §11
// headroom checks; release a block's remainder; read the invariant (test oracle); stable refusal codes.
struct Reservation {
    bool started = false;
    std::string reservationId;
    std::string refusalCode;  // the journal's own code when not started
};
class BlockJournal {
public:
    virtual ~BlockJournal() = default;
    virtual Reservation reserveBlock(const std::string& pot, const std::string& blockId, const std::string& kind,
                                     std::int64_t amountMicros, std::int64_t verifiedHeadroomMicros) = 0;
    virtual void releaseRemainder(const std::string& reservationId) = 0;
    // MG-1151: the dispatched, unsettled requests of a block (holds kept across a restart); throws on a replay failure.
    virtual std::vector<std::string> heldRequests(const std::string& reservationId) = 0;
};
// The applied MG-1079 block-reservation surface, or nullptr while it is not in the tree (research D2 gap note).
std::unique_ptr<BlockJournal> openBlockJournal(const Params& params);

// ---- fresh workspace per cell (research D6) ----
struct Read {
    std::string path;  // workspace-relative for staged inputs; as reported by the child otherwise
    std::string sha256;
};
struct CellSpec {
    std::filesystem::path record;  // <record>
    std::string cellId;
    std::string blockId;
    int pairNo = 0;
    std::string arm;  // A or B
    std::vector<std::filesystem::path> inputs;  // staged into the workspace with sha256
    std::string program;                        // cell child
    std::vector<std::string> args;
    double timeoutSeconds = 600.0;
    // MG-1151: passed to the child in its environment (MG_NE6_JOURNAL, MG_NE6_BLOCK_RESERVATION, MG_NE6_KILL_AT); a
    // child that books per-request holds uses the journal and the block reservation; the kill point is test-only.
    std::string journalPath, blockReservation, killAt;
};
struct CellResult {
    std::string workspace;
    std::string emptyListingSha256;
    std::vector<Read> reads;
    std::string status;  // closed or refused
    std::string code;    // refusal code when refused
    std::string closedTo;
    int spySends = 0;    // transport_attempts of the route's transport spy; -1 when the child left no spy record
    long long childPid = 0;  // MG-1151: recorded through onStarted
    std::string childStartTime;
    std::string startedUtc, endedUtc;
};
std::string listingSha256(const std::filesystem::path& dir);  // sha256 of the canonical listing ("" when empty)
// Creates <record>/cells/<cell_id>/ws new (ne6.workspace_not_empty, ne6.workspace_create_failed), stages the inputs,
// runs the child through mg::platform::runBounded with cwd = workspace and its cache folder inside it, merges the
// child-reported reads ("read <path> <sha256>" lines on stdout), reads the route's transport spy from the workspace's
// result.json (`transport_spy`, MG-1078/MG-1127; missing: code ne6.cell_spy_missing), closes the workspace (read-only, moved to
// <record>/closed/<cell_id>/) and appends the mg.ne6_cell/1 line to <record>/cells.jsonl. A refused cell is logged
// with status refused and its code, and the Refusal is rethrown.
CellResult runCell(const CellSpec& spec);

// ---- guards (contracts/ne6-cli.md steps 1-3, research D8) ----
struct GuardPaths {
    std::optional<std::filesystem::path> quietFlag;       // --quiet-flag override
    std::optional<std::filesystem::path> protectedRoots;  // --protected-roots override
};
// The quiet-window marker of the main checkout found from `from` upward (none outside a checkout).
std::optional<std::filesystem::path> defaultQuietFlag(const std::filesystem::path& from);
void checkGuards(const std::string& adapter, const GuardPaths& guards,
                 const std::vector<std::filesystem::path>& paths);

// ---- operator output (MG-1151, FR-006): the one writer for console, operator/operator.log and status.json ----
// Record fields are fixed: no per-arm field and no Q field can be written through it. `message` comes from the closed
// list below (a fixed prefix, then ids, PIDs and start times only).
struct OperatorRecord {
    std::string block;
    std::int64_t cellsDone = 0;
    std::int64_t cellsTotal = 0;
    std::int64_t pooledCostMicroUsd = 0;
    std::string stopClass;  // a design §11 class or empty
    std::string message;
};
class OperatorSink {
public:
    explicit OperatorSink(std::filesystem::path record, std::string* console = nullptr);
    void write(const OperatorRecord& r);
private:
    std::filesystem::path dir_;
    std::string* console_;
};
// Closed list of operator message prefixes (OperatorSink refuses any other).
bool operatorMessageAllowed(const std::string& message);

// ---- own-PID records (MG-1151, FR-001, FR-002) ----
// Appends and flushes {pid, start_time, cell_id, role, started_utc} to <record>/operator/pids.jsonl.
void recordChild(const std::filesystem::path& record, long long pid, const std::string& startTime,
                 const std::string& cellId);
// `ne6 stop`: stops only the children named in pids.jsonl whose live start time matches; a missing or unparsable
// pids.jsonl is ne6.halt.unknown_children (stop nothing). Returns the operator lines written.
std::vector<std::string> stopRecordedChildren(const std::filesystem::path& record, std::string* console);

// ---- commands ----
int runNe6(const std::vector<std::string>& words, std::string& out, std::string& err);

std::string utcNow();
std::string fileSha256(const std::filesystem::path& file);  // ne6.input_unreadable when unreadable

}  // namespace mgevidence::ne6
