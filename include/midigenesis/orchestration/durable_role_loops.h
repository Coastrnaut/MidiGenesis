#pragma once
// Resumable role tool loops (MG-611 follow-up, 2026-12-02). Contract:
// specs/611-mg-611-role-tool-sets-and-tool-use-prompting/contracts/role-tool-use.md (section "Resumable loops").
// The composer session's tool-loop runner: every role tool loop of one composer run is recorded through the MG-494
// durable tool loop (ws::runDurableToolLoop) on the durable session's task of that role under a STABLE loop id
// "<run>-<role>-<attempt>" (attempt = the role's 1-based loop count within the run). Running the same run again (the
// person's Resume action after an interruption, never automatic) therefore replays every saved turn instead of sending
// it, recomputes the in-memory effects of the propose tool (so the resumed run stages each proposal exactly once),
// continues from the last confirmed turn, and refuses to send a turn whose earlier send has an unknown outcome until
// the person decided it (ws::resolveUnknownTurn). A loop's recorded sends of earlier runs count against its call
// budget (DurableLoopOptions::maxSends), so a resumed loop whose budget is spent refuses before sending; the sends of its earlier
// generations count too (MG-4765: one call limit per role loop and run). When the
// request of a stable id changed (the song or plan changed), the next generation id "<run>-<role>-<attempt>-g<k>" starts
// fresh, unless the old loop still waits for a decision (then nothing is sent). Without a store or a task of the role
// the loop runs in memory, as before. Part of mg_core: no Qt, no network.
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/role_tool_session.h"
#include "midigenesis/workspace/durable_tool_loop.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/store.h"

namespace mg::orch {

struct SessionConfig;

inline constexpr std::size_t kMaxRoleLoopRunIdBytes = 16;
inline constexpr int kMaxRoleLoopGenerations = 4;

// Opens a store connection for the calling thread (SQLite stores are thread-bound). Null or failure: in memory.
using LoopStoreOpener = std::function<Result<std::shared_ptr<ws::WorkspaceStore>>()>;
// The task a role's loops are recorded on, nullopt when the role has none (the loop then runs in memory).
// MG-5313: no task = the role has no place; an error = nobody can tell, and then nothing is sent for the role, whatever the model costs.
using LoopTaskResolver = std::function<Result<std::optional<ws::TaskId>>(ws::WorkspaceStore& store, std::string_view role)>;

// The task of `role` in durable session `session` (current assignment role or record role).
LoopTaskResolver sessionRoleTask(ws::SessionId session);

// MG-4749: no paid request leaves without a stored place for its answer.
inline constexpr const char* kNoPlaceCode = "orch.run.no_place";
// Gives each role of `roles` that has no task in `session` one. Fails when the session takes no new task.
Status ensureRoleTasks(ws::WorkspaceStore& store, const ws::SessionId& session, const std::vector<std::string>& roles);
// The session that keeps the answers of runs started without one: the newest active one of its kind on `branch`, else a new one.
Result<ws::SessionId> answerSession(ws::WorkspaceStore& store, std::string_view branch, const std::vector<std::string>& roles);

// A run id is 1..16 of [a-z0-9].
bool validRoleLoopRunId(std::string_view runId);
// "<run>-<role>-<attempt>" (+ "-g<generation>" from generation 2); the role is lower-cased, other characters than
// [a-z0-9_] become '_', and it is clipped so the id fits ws::kMaxLoopIdBytes. MG-4749: a request without tools is no tool loop;
// its record is named "<run>_<role>-<attempt>".
std::string roleLoopId(std::string_view runId, std::string_view role, int attempt, int generation = 1, bool tools = true);

// MG-4765: a role whose request is another one than in an earlier part of the run, which sent something for it already.
struct RoleAskedAgain {
    std::string role;
    bool answered = false;       // the song holds an answer
    bool withoutAnswer = false;  // a request was sent, no answer is stored, and it may have been charged
    int callsLeft = 0;           // what the role's call limit leaves for this run; 0: it can't be asked again
};

// MG-5292: what the song could not record of a role's request.
struct UnrecordedAnswer {
    std::string role;
    bool reply = false;  // the reply to a request that was sent; false: the step before a send
    std::string text;    // ai::answerForThePerson; may be empty
    bool used = false;   // the run gets the answer all the same (a request without tools)
};

struct DurableRoleLoopConfig {
    LoopStoreOpener openStore;
    LoopTaskResolver taskFor;
    // MG-4749: a record couldn't be stored, so the run should send nothing more. An answer that isn't `used` is replaced by the
    // offline engine's work.
    std::function<void(const UnrecordedAnswer&)> onNotRecorded;
    // MG-5313: the role's place or its earlier requests can't be told (`why`), so nothing was sent for it. The run ends there.
    std::function<void(const Error& why)> onUnread;
    std::string runId;  // stable for one composer run, kept with the run so the person can resume it
    // Tools whose handlers run again on replay (default: the propose tool, whose staging lives in the run's memory).
    std::function<bool(std::string_view providerToolName)> recompute;
    // Optional observer of every durable run (tests and the run log); called on the loop's thread.
    std::function<void(std::string_view role, const std::string& loopId, const ws::DurableLoopRun& run)> observe;
    // Test seam passed to DurableLoopOptions::recordLimit (a crash after that many records of one loop run).
    std::optional<int> recordLimit;
    // MG-4765: the model that is asked now, and the one whose answers the song holds without a name (DurableLoopOptions).
    std::optional<ai::AnsweredBy> asked, unnamedAnswersBy;
    // MG-4765: a resumed run, see DurableLoopOptions::openWithoutAnswer.
    bool resumed = false;
    // MG-4765: asked on the loop's thread before a role that was asked already is asked again, because its request has changed. False:
    // nothing is sent (kAskAgainCode). Empty: no question. With callsLeft 0 it only tells, and nothing is sent (kNoCallsLeftCode).
    std::function<bool(const RoleAskedAgain& role)> mayAskAgain;
    // MG-4765: loops for which the person has chosen "Retry" and the choice isn't stored yet.
    std::function<bool(std::string_view loopId)> retryChosen;
};
inline constexpr const char* kAskAgainCode = "orch.run.ask_again";
inline constexpr const char* kNoCallsLeftCode = "orch.run.no_calls_left";
inline constexpr const char* kRunLimitCode = "orch.run.limit";  // MG-4765: the run's own limit leaves no request; a stored answer is still used

// MG-4765: what the song holds of the role's request in this run, so that a resumed run asks for it in the same way although less of the run's
// limit is left now: whether it had tools, and the largest recorded output limit that is not above `maxTokens`. `review`: 1, or 2 for a role's
// second review. Null: nothing was sent.
// cfg.onUnread hears of a read that failed; the answer is empty then, too.
std::function<std::optional<StoredRequest>(const std::string& role, int maxTokens, int review)> storedRequests(const DurableRoleLoopConfig& cfg);

// The ToolLoopRunner for RoleToolPolicy::runner. Durable failures (ws.toolloop.*) become loop failures with that code.
ToolLoopRunner durableRoleLoopRunner(DurableRoleLoopConfig cfg);

// MG-4765: the roles of an interrupted run that would be asked again although a request was sent for them, because the request would be
// another one now (its tools, the output limit, the output schema, what the model can do). Goes through the run as `config` would and only reads:
// nothing is sent, recorded or changed. A role that comes after a decision about the plan is not reached (mayAskAgain is for it).
Result<std::vector<RoleAskedAgain>> rolesAskedAgain(mgl::Project song, SessionConfig config, DurableRoleLoopConfig loops);

// MG-4749: one request without tools through `runner`, so that its answer is recorded like a tool turn. A request that was
// answered before in this run is not sent: its recorded answer is returned. `mayGoOn` as SessionConfig::mayGoOn.
ai::StructuredResponse sendRecorded(const ToolLoopRunner& runner, std::string_view role, ai::ModelProvider& provider,
                                    const ai::StructuredRequest& req, std::function<bool()> mayGoOn, std::optional<int> runCallLimit = std::nullopt,
                                    std::optional<int> newCallLimit = std::nullopt, bool storedOnly = false);

// MG-1313: stands for the model of a role that is offline by its settings but was answered before the stop. It sends nothing, whatever it is
// asked. `mock`: the run's model is a test one.
std::shared_ptr<ai::ModelProvider> storedAnswersOnly(bool mock);
// Is `loop` a record of `role` in this run?
bool loopOfRole(std::string_view runId, std::string_view role, const std::string& loop);

// The roles of `roles` for which the song holds no record of this run: a program before MG-4749 kept the answers of some roles only
// in memory, so asking them again may be paid again. Read-only.
std::vector<std::string> rolesWithoutRecord(ws::WorkspaceStore& store, const ws::SessionId& session, std::string_view runId,
                                            const std::vector<std::string>& roles);

// The unfinished loops of a run (in progress or waiting for a decision), from ws::openLoops. Read-only. MG-4765: with `alsoFailed` also the
// ended ones with a request that got no answer (LoopInfo::failedTurn), which a resumed run asks the person about.
Result<std::vector<ws::LoopInfo>> openRunLoops(ws::WorkspaceStore& store, std::string_view runId, bool alsoFailed = false);

// MG-4783: what one run sent, over all its recorded loops (finished and replaced ones too). A request that was refused on this
// computer before it left counts nowhere. Read-only; records that cannot be read are an error, never a zero.
struct RunSends {
    int answered = 0;    // requests with a stored answer
    int unanswered = 0;  // requests that left, or may have left, without a stored answer
    int counted = 0;     // MG-4765: those that count towards the run's limit (not the ones that the provider refused)
};
Result<RunSends> runSends(ws::WorkspaceStore& store, std::string_view runId);

}  // namespace mg::orch
