#pragma once
// MG-3474 (privacy clause of MG-1031): one free-text redaction result for every surface that keeps or shows provider text:
// the desktop transcript (qt TranscriptStore), the CLI transcript (the session audit transcript the studio command line
// records and replays) and the consent preview (sanitizeRequest, rendered by the payload preview). Each surface calls
// redactSurfaceText; none keeps its own copy. redactionParity names each surface that keeps a planted value. Qt-free.

#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/core/json.h"

namespace mg::ai {

// The one free-text redaction of the three surfaces: byte for byte what redactText returns (policy, then the registered
// session secrets, then the boundary scanner's passes), so stored transcripts and recorded hashes do not change.
std::string redactSurfaceText(std::string_view text, const PrivacyPolicy& p, RedactionReport* report = nullptr);

struct PlantedValue {
    std::string kind;   // key | email | path | personal | session_secret
    std::string value;  // at least 8 bytes, built at run time
};
struct SurfaceText {
    std::string name;      // desktop_transcript | cli_transcript | consent_preview (or a planted name)
    std::string text;      // everything the surface keeps or shows
    std::string freeText;  // the part compared with the shared result
};

// {surfaces: [{name, leaked: [kind...], equals_shared}], leaking: [name...], all_equal}. A value is leaked by a surface
// when it appears in the surface's text byte for byte.
Json redactionParity(const std::vector<PlantedValue>& planted, const std::vector<SurfaceText>& surfaces, const std::string& shared);

}  // namespace mg::ai
