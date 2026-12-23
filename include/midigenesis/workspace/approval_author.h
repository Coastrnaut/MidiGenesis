// MG-4146: who wrote an applied version, for the readers that say so (the piano roll's note authorship, the export's AI
// provenance mark). A model's work applied by the person is stored as the person's approval with a provider naming the
// model; versions stored before that named no provider, and a lookup the caller passes reads them from the kept candidate
// their reason names, without writing anything. Qt-free.
#pragma once

#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/workspace/service.h"

namespace mg::ws {

// The model label stored when a model's work names no model; shown as "unknown model".
inline constexpr const char* kUnknownModel = "unknown-model";

// MG-4428: the provider profile of an approval of a model's candidate that the person edited before applying it.
inline constexpr const char* kEditedCandidateProfile = "candidate.edited";

// `raw` as a stored model label: printable ASCII without space, '@' or backslash (other bytes become '-'), at most 128
// bytes; an empty label or one that looks like a key becomes kUnknownModel.
std::string modelLabel(std::string_view raw);

enum class StoredAuthor { Person, Model, Unknown };
struct ApprovalAuthor {
    StoredAuthor author = StoredAuthor::Person;
    std::string model;  // Model only: the stored label
    std::vector<StableId> personNotes = {};  // MG-4428: Model only: the notes the person wrote or changed in the candidate
};
// For an approval stored without a provider, or with kEditedCandidateProfile (MG-4428): who wrote it, read from the kept
// candidate its reason names; nullopt when the version is not such an approval (it is read as before).
using ApprovalAuthorLookup = std::function<std::optional<ApprovalAuthor>(const RevisionMetadata&)>;

}  // namespace mg::ws
