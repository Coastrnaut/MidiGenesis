// MG-3524: the take of an exported MIDI file and its report (see include/midigenesis/export/export_take.h).
#include "midigenesis/export/export_take.h"

#include "midigenesis/core/project.h"

namespace mg::exporter {

std::string takeHash(const std::string& midiBytes) { return sha256Hex(midiBytes); }

PairVerdict judgePair(const std::string& midiBytes, const Json* report) {
    PairVerdict v;
    v.midiTake = takeHash(midiBytes);
    if (!report) {
        v.pair = "no_report";
        return v;
    }
    const Json& take = (*report)["take_sha256"];
    if (!take.isString()) {
        v.pair = "unmarked_report";  // a report written before MG-3524: never reported as matching
        return v;
    }
    v.reportTake = take.asString();
    if (*v.reportTake == v.midiTake) {
        v.pair = "same_take";
    } else {
        v.pair = "mixed";
        v.reason = "take_differs";
    }
    return v;
}

}  // namespace mg::exporter
