// Composer accessibility catalogue (MG-465). See include/midigenesis/shell/composer_access.h.
#include "midigenesis/shell/composer_access.h"

namespace mg::shell {

std::string_view composerControlKindName(ComposerControlKind k) {
    switch (k) {
        case ComposerControlKind::Prompt: return "prompt";
        case ComposerControlKind::Approval: return "approval";
        case ComposerControlKind::Progress: return "progress";
        case ComposerControlKind::Error: return "error";
    }
    return "prompt";
}

const std::vector<ComposerTab>& composerTabs() {
    static const std::vector<ComposerTab> k{
        {"ai_song", "Compose with AI", false, false},        // MG-592 (Round 4): the AI song creation flow
        {"brief", "Brief", false, false},                    // MG-447
        {"templates", "Templates", false, false},            // MG-449
        {"history", "History", false, false},                // MG-450
        {"plan_card", "Plan card", false, false},            // MG-451
        {"plan_editor", "Plan editor", true, false},         // MG-452
        {"regions", "Regions", true, false},                 // MG-453
        {"approvals", "Approvals", true, false},             // MG-454
        {"proposal", "Proposal", true, false},               // MG-455
        {"correction", "Correction", true, false},           // MG-456
        {"variants", "Variants", true, true},                // MG-457
        {"run_policy", "Run policy", true, true},            // MG-458
        {"run_controls", "Run controls", true, true},        // MG-459
        {"next_step", "Next step", true, true},              // MG-460
        {"offline_fallback", "Offline fallback", false, false},  // MG-462
        {"cost_tokens", "Cost and tokens", false, false},        // MG-463
        {"song_factory", "Song factory", false, false},          // MG-3661
    };
    return k;
}

const std::vector<ComposerControl>& composerControls() {
    using K = ComposerControlKind;
    static const std::vector<ComposerControl> k{
        // Prompt: describe the song and instruct changes.
        {"ai_song", "aiSongPrimary", K::Prompt, false},
        {"brief", "briefPrompt", K::Prompt, false},
        {"brief", "briefPlan", K::Prompt, false},
        {"templates", "promptTemplateApply", K::Prompt, false},
        {"history", "promptHistoryReuse", K::Prompt, false},
        {"plan_editor", "planEditorPrompt", K::Prompt, false},
        {"regions", "regionInstructionText", K::Prompt, false},
        {"regions", "regionInstructionSave", K::Prompt, false},
        {"correction", "inlineCorrectionText", K::Prompt, false},
        {"correction", "inlineCorrectionRequest", K::Prompt, false},
        // Approval: decide.
        {"approvals", "approvalInboxList", K::Approval, false},
        {"approvals", "approvalInboxRationale", K::Approval, false},
        {"approvals", "approvalInboxApprove", K::Approval, false},
        {"approvals", "approvalInboxReject", K::Approval, false},
        {"proposal", "proposalDetailText", K::Approval, false},
        {"offline_fallback", "offlineFallbackContinue", K::Approval, false},
        {"offline_fallback", "offlineFallbackNotNow", K::Approval, false},
        // Progress: run and watch.
        {"run_controls", "sessionStart", K::Progress, false},
        {"run_controls", "sessionPause", K::Progress, false},
        {"run_controls", "sessionResume", K::Progress, false},
        {"run_controls", "sessionCancel", K::Progress, false},
        {"ai_song", "aiSongStatus", K::Progress, true},
        {"run_controls", "sessionCounts", K::Progress, true},
        {"next_step", "nextActionHeadline", K::Progress, true},
        {"variants", "variantGenerate", K::Progress, false},
        {"variants", "variantStatus", K::Progress, true},
        {"cost_tokens", "costCapTable", K::Progress, false},
        {"cost_tokens", "costTotals", K::Progress, true},
        {"song_factory", "factoryBuild", K::Prompt, false},
        {"song_factory", "factoryPoolState", K::Progress, true},
        // Error: understand what failed and recover.
        {"brief", "briefIssues", K::Error, true},
        {"offline_fallback", "offlineFallbackList", K::Error, false},
        {"offline_fallback", "offlineFallbackStatus", K::Error, true},
        {"approvals", "approvalInboxStatus", K::Error, true},
        {"run_controls", "sessionStatus", K::Error, true},
    };
    return k;
}

const ComposerTab* findComposerTab(std::string_view id) {
    for (const auto& t : composerTabs())
        if (t.id == id) return &t;
    return nullptr;
}

}  // namespace mg::shell
