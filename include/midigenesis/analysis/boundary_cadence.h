#pragma once
// MG-1420 (album, musician: present): section boundary cadence labels and punch joins. Contract:
// specs/1420-mg-1420-album-musician-present-part-1-of-2/contracts/boundary-cadence.md.
//  - boundaryCadenceLabels: every section end labelled closing (PAC, IAC, HC), open (DC, PC, none) or unknown from the
//    MG-1985 section-end reading (key in force), with the MG-756 seam cadence at the same boundary ("today") beside it
//    and both unknown counts over the boundaries both readings list.
//  - punchJoins: for one track and a scope [begin, end), the in join (scope start) and the out join (scope end), each
//    with the outside and inside neighbour pitch (top pitch at the neighbouring onset) and the leap, or undefined with a
//    reason; a missing side is never read as 0.
// Descriptions of the music, not quality judgements. Qt-free, offline, deterministic.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kBoundaryCadenceSchema = "mg.boundary_cadence/1";

struct BoundaryCadenceLabel {
    int index = 0;
    std::string section;
    int bar = 1;            // 1-based bar of the boundary: the bar after the section's last bar
    bool songEnd = false;   // the last section's end
    std::string subtype;    // MG-1985 subtype
    std::string key;        // "C major", "" when unknown
    std::string label;      // closing | open | unknown
    std::string reason;     // MG-1985 reason when unknown
    bool compared = false;  // a seam boundary exists at this bar
    std::string today;      // seam cadence subtype at this bar ("" unknown or not compared)
};

struct BoundaryCadenceReport {
    std::vector<BoundaryCadenceLabel> labels;
    int compared = 0;
    int todayUnknown = 0;  // over compared rows
    int newUnknown = 0;    // over compared rows
};

BoundaryCadenceReport boundaryCadenceLabels(const Composition& c);
Json boundaryCadenceJson(const BoundaryCadenceReport& r);  // canonical, schema mg.boundary_cadence/1

struct PunchJoin {
    std::string side;              // in | out
    std::optional<int> outside;    // neighbour pitch outside the scope
    std::optional<int> inside;     // neighbour pitch inside the scope
    std::optional<int> leap;       // in: inside - outside; out: outside - inside; nullopt = undefined
    std::string reason;            // empty_scope | no_neighbour | ""
};

struct PunchJoinReport {
    bool valid = false;  // begin < end
    PunchJoin in, out;
};

PunchJoinReport punchJoins(const Track& t, Tick begin, Tick end);
// The join view's text: "In join: ..." and "Out join: ..." lines (contract), or "No scope." when invalid.
std::string punchJoinText(const PunchJoinReport& r);

}  // namespace mg::analysis
