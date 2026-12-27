#include "midigenesis/workspace/shutdown.h"

#include "midigenesis/orchestration/session_service.h"

// Graceful shutdown (MG-345). Contract: specs/345-mg-345-graceful-shutdown/contracts/shutdown.md.
namespace mg::ws {

ShutdownReport gracefulShutdown(const ShutdownInputs& in, std::int64_t nowMs) {
    ShutdownReport rep;
    if (in.stopDispatch) in.stopDispatch();  // 1. no new requests from here on
    if (!in.service) {
        rep.failures.push_back({"ws.shutdown.input", "no workspace service"});
        return rep;
    }
    if (in.service->readOnly()) {  // a second instance never writes and never marks the session closed
        rep.readOnly = true;
        return rep;
    }
    bool ok = true;
    // 2. the pending manual edit
    if (in.autosave) {
        rep.edits = in.autosave->flush();
        if (rep.edits->outcome == FlushOutcome::Failed) {  // kept pending: recovery must stay available
            ok = false;
            rep.failures.push_back(rep.edits->error.value_or(Error{"ws.autosave.flush", "the last edit was not stored"}));
        } else if (rep.edits->outcome == FlushOutcome::Refused && rep.edits->error) {
            rep.failures.push_back(*rep.edits->error);  // the workspace refused the edit itself: reported, not blocking
            if (in.stopWhenTakenBack) return rep;
        }
        // MG-4370: refused edits that stay in the window, or edits whose save failed, must be found by the next open.
        if (in.autosave->hasPending()) {
            const Status kept = in.keepUnsaved ? in.keepUnsaved() : Status::fail("ws.kept.write", "nothing keeps them");
            rep.editsKept = kept.ok();
            if (!kept.ok()) {
                ok = false;
                rep.failures.push_back({"ws.shutdown.unsaved", "edits that were not saved could not be kept: " + kept.error().message});
            }
        }
    }
    // 3. running tasks of every session: the MG-357 restart rule, recorded by the session service (never dispatches).
    // Runs even after a failed edit store: marking the tasks only helps recovery.
    {
        orch::SessionService sessions(in.service->store());
        auto list = sessions.list();
        if (!list.ok()) {
            ok = false;
            rep.failures.push_back(list.error());
        } else {
            for (const auto& s : list.value()) {
                if (s.status != SessionStatus::Active && s.status != SessionStatus::Paused) continue;
                auto r = sessions.recoverAfterRestart(s.id);
                if (!r.ok()) {
                    ok = false;
                    rep.failures.push_back(r.error());
                    continue;
                }
                rep.moved.insert(rep.moved.end(), r->moved.begin(), r->moved.end());
                if (r->sessionInterrupted) rep.sessionsInterrupted.push_back(s.id);
            }
        }
    }
    // 4. the close record, only after everything before it succeeded
    if (ok && in.checkpoints) {
        auto cp = in.checkpoints->close(nowMs);
        if (cp.ok()) rep.closeCheckpoint = cp.value();
        else {
            ok = false;
            rep.failures.push_back(cp.error());
        }
    }
    rep.clean = ok && rep.closeCheckpoint.has_value();
    return rep;
}

std::string describeShutdown(const ShutdownReport& r) {
    if (r.readOnly) return "Closed a read-only view: nothing was written.";
    std::string s;
    if (r.clean) s = r.editsKept ? "Closed normally." : "Closed normally: all edits and drafts are saved.";
    else s = "Not closed normally: recovery will be offered when the song is opened again.";
    if (r.editsKept) s += " Edits that could not be saved are kept and offered when the song is opened again.";
    if (!r.moved.empty()) {
        std::size_t uncertain = 0;
        for (const auto& [id, st] : r.moved)
            if (st == orch::TaskState::Uncertain) ++uncertain;
        s += " " + std::to_string(r.moved.size()) + " running task(s) were interrupted";
        if (uncertain) s += " (" + std::to_string(uncertain) + " may already have sent a request; nothing is resent)";
        s += ".";
    }
    for (const auto& f : r.failures) s += " " + f.code + ": " + f.message + ".";
    return s;
}

}  // namespace mg::ws
