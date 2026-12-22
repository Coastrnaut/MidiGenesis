// MG-1109 (Round 8 G10): the scoped paid route as kit operations scoped_s/1 (M1), scoped_s_nolock/1 (M3) and
// scoped_w/1 (M2), on the Qt-free request builder of include/midigenesis/evolution/scoped_request.h.
//
// A scoped brief is a plan brief with a `scoped` object (mg.kit.scoped_brief/1 members): prompt, description, hints
// {genre, tempo}, base_plan (MGL 1 text), seed (the brief seed of the base compile), scope {text, from_bar, to_bar,
// tracks} and lock_tracks (track names locked in the base: the lock table L).
//
// Pre-dispatch (store.cpp, `kit run` calls it for every attempt before the first dispatch): the base is compiled once
// at the brief seed through the plan path (orch::wb::loadPlan), L is applied, the scope payload is built from the locked
// base, and the S and W first requests are built and stored ONCE per brief under <run>/requests/<brief id>/
// (S.request, W.request, base.mid, store.json = mg.kit.scoped_store/1). A later attempt of the brief reads the stored
// record and never rebuilds or rewrites it. S_nolock sends S.request unchanged (its paired_attempt_id is the S attempt
// of the same pair key; W pairs the same way). Refused before send: base_plan_missing, scope_invalid, model_mismatch,
// effort_mismatch (arm params against the run's pins), request_too_large (params.max_request_bytes, default 400000).
//
// Dispatch (apply.cpp): the stored bytes (re-hashed: a difference from the recorded first_request_sha256 is
// request_differs, nothing sent) go through the transport seam only; the reply's MGL is applied through the studio plan
// path (orch::wb::loadPlan over the base, the refusal code from orch::wb::planPathRefusal copied verbatim): S over the
// base with L, S_nolock and W over the recorded lock-free copy (kit.scoped.copy_unlocked: the same base with every lock
// cleared, L0, tagged ablation, in the attempt's own work folder; never promoted or offered as a candidate). At most
// one repair turn: the bench compile-error text, plus the lock-refusal line after a ws.service.locked refusal (S only).
// A second failure ends the cell with no output (P = 0/|L|, E = E_max).
//
// Hashes recorded (defined here, listed in store.json so a brief manifest can take them): K0 context_sha256 = sha256 of
// the empty context (""), X regen_scope_sha256 = sha256 of the scope payload's canonical JSON, G = sha256 of
// {"scope":"whole"}; lock_table_sha256 = sha256 of orch::wb::lockSnapshot of the base (L) or of the copy (L0).
#pragma once

#include "../registry.h"
#include "cli.h"

#include "midigenesis/core/score.h"
#include "midigenesis/evolution/scoped_request.h"

#include <cstdint>
#include <optional>
#include <string>

namespace mgevidence::kit::scoped {

inline constexpr const char* kStoreSchema = "mg.kit.scoped_store/1";
inline constexpr std::int64_t kDefaultMaxRequestBytes = 400000;
inline constexpr const char* kCopyOperation = "kit.scoped.copy_unlocked";

// The brief's base, compiled through the plan path at the brief seed, with L applied (`locked`) and the lock-free copy
// (`copy`, L0); error code base_plan_missing or scope_invalid.
struct Base {
    mg::Composition locked, copy;
    std::uint64_t seed = 0;
    std::string baseSha256;   // sha256 of the base plan text
    std::string lockSha256;   // L
    std::string copySha256;   // L0
    std::int64_t lockedNotes = 0;  // |L| in notes
    std::string error, message;
};
Base compileBase(const mg::Json& scopedBrief);

// The builder's brief of a scoped object over its compiled base (error scope_invalid from the scope payload). The kit
// stores the requests built from it once (store.cpp) and rebuilds them at dispatch to check the stored bytes (apply.cpp).
mg::Result<mg::bench::ScopedBrief> scopedBrief(const mg::Json& scopedObject, const Base& base);

std::string wholeScopeSha256();   // G
std::string emptyContextSha256(); // K0

// The canonical SMF bytes of a composition (product writer).
std::string smfBytes(const mg::Composition& c);

// MG-1873: `kit base-check --brief FILE` (base_check.cpp): the base plan's feasibility at the fixed check seed 0,
// mg.kit.base_check/1 {schema, seed, feasible, codes}; codes only, never notes.
mg::Json baseCheck(const mg::Json& briefOrScopedObject);
Command baseCheckCommand();

}  // namespace mgevidence::kit::scoped
