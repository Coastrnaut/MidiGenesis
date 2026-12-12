// Licence classes of the evidence release (MG-1247): one table of classes and their terms, the assembly rule that
// gives each released file a class, the README section, and the check of a manifest's `licences` map. These are
// declared C++-only differences from the retained evidence.py release (specs/1247-.../spec.md FR-005). Qt-free.
#pragma once

#include "midigenesis/core/json.h"

#include <string>
#include <utility>
#include <vector>

namespace mgevidence {

struct LicenceClass {
    const char* name;
    const char* terms;
};

// code_mit, model_output, soundfont_render, in that order.
const std::vector<LicenceClass>& licenceClasses();

// The class of one released file, by its release-relative path with forward slashes.
std::string licenceClassFor(const std::string& relPath);

// {output name: class} for every key of a manifest's `outputs` object.
mg::Json licenceMap(const mg::Json& outputs);

// The README "## Licence classes" section, as lines (no trailing blank line).
std::vector<std::string> licenceReadmeLines();

// Licence defects of an assembled release as (code, detail) pairs, in a fixed order: licence_missing and
// licence_unknown in output order, then licence_extra, then licence_readme in class order.
std::vector<std::pair<std::string, std::string>> licenceDefects(const mg::Json& manifest, const std::string& readme,
                                                                bool readmePresent);

}  // namespace mgevidence
