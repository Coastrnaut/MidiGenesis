#pragma once
// MG-1071 (Round 8 F16-b) FR-005: writes a blind audition pair (gen::motif::AuditionPair) as
//   <out>/listen/A.mid, <out>/listen/B.mid  (the existing SMF writer, atomic writes)
//   <out>/listen/form.txt                   (response form: A, B, tie, neither; no rating is produced or inferred)
//   <out>/key/key.json                      (order, seed, which file is the repetition and which the variation)
// The key stays outside the listening folder. An existing non-empty listen/ or key/ folder is refused
// (export.audition.exists) and nothing is overwritten. Qt-free.
#include <string>

#include "midigenesis/core/result.h"
#include "midigenesis/generators/motif_develop.h"

namespace mg::exporter {

Status writeAuditionPair(const gen::motif::AuditionPair& pair, const std::string& outDir);

}  // namespace mg::exporter
