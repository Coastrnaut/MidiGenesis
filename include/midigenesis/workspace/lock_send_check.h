#pragma once
// MG-4740: locks are looked at before a request to an AI is paid for. Contract:
// specs/4740-mg-4740-locks-before-send/contracts/locks-before-send.md.
//
// The commit refuses a change of locked music (lock_rule.h). When the locks refuse every change that a request could bring, the
// request is not worth its price and is not sent. This function finds that out by trying small changes on a copy and asking
// checkLockRule about each. It holds no rule of its own. Part of mg_core: no Qt, no files, no network.
#include <string>
#include <vector>

#include "midigenesis/core/score.h"

namespace mg::ws {

// What the answer to a request may change.
struct SendReach {
    bool wholeSong = false;        // a new song takes the place of this one; the other fields are not read
    std::vector<StableId> tracks;  // in these tracks,
    Tick begin = 0, end = 0;       // in [begin, end)
    std::vector<StableId> notes;   // when not empty: only these notes are changed or removed
    bool add = false, remove = false;
    bool pitch = false, velocity = false, length = false, timing = false;
    bool controllers = false;
};

// Empty: a change in reach could be stored, or the reach holds nothing to try; the request may go out. Otherwise a sentence
// without its full stop: which locks are in the way and how to go on. It never holds the person's reason of a region lock.
// MG-5098: region locks that cannot be read are answered with the ways out of core/region_locks.h, not with "unlock it".
std::string lockInTheWayOfSend(const Composition& song, const SendReach& reach);

}  // namespace mg::ws
