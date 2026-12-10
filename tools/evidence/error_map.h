#pragma once
// MG-1023: the one mapping of a helper error (midigenesis/core/errors.h registry) to an mg_evidence error envelope.
// Returned, never thrown here; the caller throws it at its command boundary. Opt-in: no existing source includes this
// header yet (later F08 features move callers after the paid window).
//   io.<detail>  -> exit 3 (kExitIo),         envelope code evidence.io.<detail>
//   json.*       -> exit 5 (kExitValidation), envelope code evidence.validation.json
//   proc.*       -> exit 1 (kExitInternal),   envelope code evidence.internal.proc
//   anything else-> exit 1 (kExitInternal),   envelope code evidence.internal.unmapped
// The message is `<helper code>: <helper message>`.
#include <string>

#include "cli.h"
#include "midigenesis/core/errors.h"
#include "midigenesis/core/result.h"

namespace mgevidence {

inline EvidenceError fromHelperError(const mg::Error& e) {
    const std::string message = e.code + ": " + e.message;
    if (mg::err::inFamily(e, "io")) return EvidenceError(kExitIo, "evidence.io." + e.code.substr(3), message);
    if (mg::err::inFamily(e, "json")) return EvidenceError(kExitValidation, "evidence.validation.json", message);
    if (mg::err::inFamily(e, "proc")) return EvidenceError(kExitInternal, "evidence.internal.proc", message);
    return EvidenceError(kExitInternal, "evidence.internal.unmapped", message);
}

}  // namespace mgevidence
