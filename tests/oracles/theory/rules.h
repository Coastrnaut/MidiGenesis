// Rules and key estimate of mg_oracle_theory (MG-1049), ported from theory_reference.py version 3.
#pragma once

#include "passage.h"

#include <string>

namespace th {

// The mg.theory.reference_result/1 object of one note list (the reference's check()).
// profile: "kk" or "temperley" (the retired "as" profile is refused before this is called).
PV checkPassage(const oracle::JValue& data, const std::string& profile, int version, bool performed, const Plants& plants);

}  // namespace th
