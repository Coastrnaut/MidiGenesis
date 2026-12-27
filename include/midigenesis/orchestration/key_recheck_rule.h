#pragma once
// MG-4237 (specs/4237-mg-4237-flipped-key-estimate-does-not-reject-an-edit/contracts/key-recheck.md): the key rule of the
// brief re-check, shared by the critique iteration, the autonomous loop (studio auto run, studio auto album) and the
// revision arms (studio auto revise). EstimateV1 is the MG-674/MG-1054 rule (the key field breaks when the notes-only
// estimate names the asked key before an edit and not after); ScaleShareV2 keeps the field, with a warning, when the song
// declares the same key (or the asked key) before and after and the share of note time inside the asked scale did not
// fall. Every default is EstimateV1 (research and lead, 2026-12-22), so a caller that names no rule, and every
// recorded experiment script, gets exactly today's result and record; the studio window and every new caller pass
// ScaleShareV2 by name. A record without key_check means estimate_v1. Part of mg_core: no Qt.
#include <optional>
#include <string>
#include <string_view>

namespace mg::orch {

enum class KeyRecheckRule { EstimateV1, ScaleShareV2 };
std::string keyRecheckRuleName(KeyRecheckRule r);  // "estimate_v1" | "scale_share_v2"
// The command-line value: "estimate-v1" | "scale-share-v2"; nullopt for any other text.
std::optional<KeyRecheckRule> keyRecheckRuleFromFlag(std::string_view flag);

}  // namespace mg::orch
