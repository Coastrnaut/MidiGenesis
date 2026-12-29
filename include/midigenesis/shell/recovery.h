#pragma once
// MG-1077 recovery catalogue (Qt-free, network-free): one cause sentence and one action sentence for every person-facing
// brief refusal and export failure code, shared by the Compose page, the quick-start wizard, the File export actions,
// the Compose page Export MIDI and the export assistant. Sentences never carry an internal code or a path; inserted
// names are reduced to their last component. Unknown and internal codes get generic sentences (generic = true); the
// code itself stays for the tooltip and the log only. Contract: specs/1077-.../contracts/recovery-catalogue.md.
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace mg::shell {

enum class RecoveryFocus { BriefField, Command, None };

struct RecoveryFacts {
    std::optional<std::string> value;  // e.g. "250"
    std::optional<std::string> range;  // e.g. "40-200"
    std::optional<std::string> name;   // a folder or file name; a path is reduced to its last component
    bool putBack = false;              // MG-1041: the folder `name` was renamed back before the person cancelled
    bool notABundle = false;           // MG-1041: what has the bundle's name is not a song bundle, so it is never replaced
    std::string otherFiles;            // MG-4876: the person's files in the bundle `name`, as one text
};

struct RecoveryMessage {
    std::string code;
    std::string cause;   // one sentence ending in "."
    std::string action;  // one sentence ending in "."
    RecoveryFocus focus = RecoveryFocus::None;
    bool generic = false;
};

RecoveryMessage recoveryMessage(std::string_view code, const RecoveryFacts& facts = {});
const std::vector<std::string_view>& knownRecoveryCodes();
std::string recoveryText(const RecoveryMessage& m);  // "<cause> <action>"
// The last component of a path ("C:/a/b/song" -> "song"); a plain name is returned unchanged.
std::string displayName(std::string_view pathOrName);

}  // namespace mg::shell
