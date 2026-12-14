#pragma once
// The place of a section (MG-3561): its name and first bar, written "Chorus, bar 17", bars counted from 1. Used wherever a
// person, a role or a tool names a section to lock, unlock or guard, because a song may hold two sections of one name.
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg {

// "Chorus, bar 17"
std::string sectionPlace(const Section& s);

// The index of the one section that `text` names: first a name that exactly one section has, then a place.
// section.none: no such section (the text lists the sections of that name, if any). section.several: the name fits more than
// one (the text lists them), or two of one name begin at the same bar.
Result<std::size_t> findSection(const std::vector<Section>& sections, std::string_view text);

}  // namespace mg
