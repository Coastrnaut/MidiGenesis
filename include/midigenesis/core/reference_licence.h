#pragma once
// MG-1637 (CAP-0229 AC-2): a reference's licence declaration, kept with the song. The declarations live in the song's
// metadata under kLicenceMetadataKey as a JSON array text, so every carrier of the song (workspace versions, .mgproj,
// composition JSON, the portable archive and the bundle) keeps them with no format change. Qt-free; the address is text
// only and is never fetched.
#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg {

inline constexpr const char* kLicenceMetadataKey = "reference_licences";
inline constexpr std::size_t kMaxLicenceDeclarations = 64;

struct LicenceDeclaration {
    std::string reference;   // 1..200 bytes
    std::string licence;     // 1..300 bytes
    std::string declaredBy;  // 1..100 bytes
    std::string url;         // http:// or https:// + host, <= 2000 bytes, no spaces
    std::string date;        // YYYY-MM-DD, a real calendar date
    bool operator==(const LicenceDeclaration&) const = default;
};

// ws.licence.field (the message names the field); no control characters in any field.
Status validateLicenceDeclaration(const LicenceDeclaration& d);
// Absent key: empty. A stored value that is not a valid list: ws.licence.unreadable.
Result<std::vector<LicenceDeclaration>> licenceDeclarationsOf(const Composition& c);
// The song with `d` appended (validated). ws.licence.field, ws.licence.full (64 kept), ws.licence.unreadable.
Result<Composition> withLicenceDeclaration(Composition c, const LicenceDeclaration& d);

// MG-4351: what a song says about rights: the declarations above, `licence` (the copyright line of an imported file) and
// `ai_provenance` (its AI mark). `to` was made from a plan for the song `from`: each entry of `from` replaces the one of `to`, as text
// and unread; an entry that `from` does not have changes nothing. Every step that makes a version from a plan calls this.
void keepSongRights(Composition& to, const Composition& from);

Json licenceDeclarationJson(const LicenceDeclaration& d);  // {reference, licence, declared_by, url, date}
Json licenceDeclarationsJson(const std::vector<LicenceDeclaration>& list);

}  // namespace mg
