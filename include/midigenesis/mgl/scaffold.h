#pragma once
// MG-3761: an MGL skeleton from an arrangement template (specs/3761-mg-3761-template-mgl-skeleton). Part of mg_core: no Qt, no I/O,
// deterministic. The skeleton has the template's sections in order (label upper-cased, TYPE and ENERGY), a four-chord main harmony and
// one ENGINE track per role the template uses, playing only in the sections that name that role.
#include <string>

#include "midigenesis/core/result.h"

namespace mg::mgl {

struct ScaffoldOptions {
    std::string templateId;          // id or alias of gen::arrangementTemplates()
    std::string key = "C_MAJOR";     // a KEY word, e.g. D_MINOR
};

// The canonical MGL text of the skeleton; mgl.scaffold.unknown_template for an unknown id (the message lists the ids),
// mgl.scaffold.bad_key when the key is not accepted by the parser.
Result<std::string> scaffoldText(const ScaffoldOptions& options);

}  // namespace mg::mgl
