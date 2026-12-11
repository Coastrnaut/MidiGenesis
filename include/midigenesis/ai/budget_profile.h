#pragma once
// MG-1079b (MG-1079 slice B, FR-009/FR-010): the budget profile of one paid study (`mg.budget_profile/1`) and the share
// openings of its append-only ledger (`mg.share_opening/1`). Pure C++20 in the composition core: no Qt, no network, no
// file I/O (callers read the bytes). Shapes: specs/1079-mg-1079-share-cap-durable-reserve/data-model.md; contract:
// specs/1111-mg-1079b-budget-profile/contracts/budget-profile-b.md.
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"

namespace mg::ai {

inline constexpr const char* kBudgetProfileSchema = "mg.budget_profile/1";
inline constexpr const char* kShareOpeningSchema = "mg.share_opening/1";
inline constexpr const char* kProfileInvalidCode = "budget.profile_invalid";
inline constexpr const char* kOwnerOnlyShareCode = "budget.owner_only_share";
inline constexpr std::int64_t kDefaultAlbumBibleMaxTokens = 4096;

struct ProfileShare {
    std::int64_t capMicros = 0;
    bool ownerOnly = false;
};

struct BudgetProfile {
    std::string profileId;
    std::int64_t combinedCapMicros = 0;
    std::map<std::string, ProfileShare> shares;  // name -> cap and owner-only flag
    std::string endUtc;                          // as written
    std::int64_t endMillis = 0;
    std::int64_t openingBalanceMicros = 0;
    std::vector<std::string> keyLabels;
    std::string ledgerName;
    std::optional<std::int64_t> albumBibleMaxTokens;
    std::string sha256;  // lower-case hex SHA-256 of the file bytes as read
};

struct ShareOpening {
    std::string share;
    std::string profileSha256;
    std::string quotedUtc;
    std::string recordedUtc;
    // The owner quote is checked for presence and length only and never kept here, so it cannot leave the ledger.
};

// budget.profile_invalid; the message starts with the field it names (`schema`, `profile_id`, `combined_cap_usd`,
// `shares`, `shares.<name>`, `end_utc`, `opening_balance_usd`, `key_labels`, `ledger_name`, `album_bible_max_tokens`,
// `json`, `unknown field <name>`).
Result<BudgetProfile> parseBudgetProfile(std::string_view bytes);

// One strict JSON object per non-empty line. budget.profile_invalid "ledger line N: ..." on any malformed line.
Result<std::vector<ShareOpening>> parseShareOpenings(std::string_view ledgerBytes);

// usage.share for a share that is not in the profile; budget.owner_only_share for an owner-only share without an
// opening that names this share and this profile's SHA-256; ok otherwise.
Status checkShareOpen(const BudgetProfile& profile, std::string_view share, const std::vector<ShareOpening>& openings);

}  // namespace mg::ai
