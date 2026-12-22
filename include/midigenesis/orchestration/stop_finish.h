#pragma once
// MG-2519 (extends MG-462): how a production run's song is finished when the run stops. A budget stop or a held, failed or
// abandoned brief finishes the song offline from the accepted plan (announced, as before). A stopped (interrupted) run
// with an accepted plan is offered an offline finish, and only the person's explicit choice makes it one; nothing is sent
// or resent for it. A remote and an offline song are compared note by note before anything is said about them, and the
// wording never claims they are equivalent. Qt-free, part of mg_core.

#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::orch {

struct StopFinishInput {
    std::string stop;        // completed | budget | interrupted | persistence | ""
    std::string briefState;  // "" | held | failed | abandoned | ...
    bool planAccepted = false;        // S1 decided and its stored plan text present
    bool exportedByCampaign = false;  // S8 decided
    bool finishOfflineChosen = false; // the person's explicit --finish-offline yes
};

struct StopFinish {
    std::string source;        // campaign | offline_finish | none (offline_finish only after a successful offline export)
    std::string reason;        // budget | run_stopped | brief_<state> | interrupted | persistence | ""
    bool finishOffline = false;  // the caller exports the accepted plan offline
    std::string why;           // the stop cause used in the announcement
    std::string announcement;  // the text for a successful offline finish, or for the no-song case
    std::string offer;         // non-empty only when an offline finish is offered (interrupted, plan accepted, no choice)
};

inline constexpr const char* kFinishOfflineOffer = "finish offline: run the same command again with --finish-offline yes";

StopFinish decideStopFinish(const StopFinishInput& in);
Json stopFinishToJson(const StopFinish& d);  // {source, reason, finish_offline, announcement, offer}

// Per track name: remote_notes, offline_notes, shared, only_remote, only_offline (notes matched by start, duration, pitch
// and velocity as multisets); totals with the same keys; fixed no-equivalence wording.
Json compareFinishVariants(const Composition& remote, const Composition& offline);
inline constexpr const char* kVariantDiffers =
    "The offline result is a different, offline-made variation of the remote result; it is not claimed to be equivalent.";
inline constexpr const char* kVariantSameNotes =
    "The two results have the same notes; no claim of musical equivalence is made.";

}  // namespace mg::orch
