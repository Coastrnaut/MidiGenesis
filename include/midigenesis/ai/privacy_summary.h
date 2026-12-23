#pragma once
// "What is sent and to whom" (MG-591). Generated from the ACTUAL payload policy (mg::ai::PrivacyPolicy, MG-179/MG-488)
// and the selected provider, never hand-written: every statement is derived from a policy field or a fixed property of
// the request builder, and the MG-591 tests check each statement against sanitizeRequest/minimalScoreContext output.
// Part of mg_core: no Qt, no network, no key or prompt text.
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/local_server_log.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/provider.h"

namespace mg::ai {

// MG-1196: what `studio critique s5a` sends to a local server on this computer. The numbers are the command's own bounds
// (orchestration/prompt_kit.h kS5aPlanBound, kS5aMaxFacts, kS5aUserTextBound and kS5aMaxOutputTokens; src/cli/studio/studio_critique_s5a.cpp
// checks at compile time that they agree). The same sentence is used by the consent dialog, the summary and the command.
inline constexpr std::size_t kLocalCriticPlanChars = 48000;
inline constexpr std::size_t kLocalCriticMaxFacts = 12;
inline constexpr std::size_t kLocalCriticMessageChars = 51698;
inline constexpr int kLocalCriticMaxOutputTokens = 4096;
std::string localCriticContentText();

struct PrivacySummaryInput {
    ProviderKind provider = ProviderKind::Offline;
    bool remote = false;       // LocalCompatible on another computer (approved remote), Claude always remote
    std::string destination;   // host (and port) only, e.g. "api.anthropic.com" or "127.0.0.1:1234"; never a key
    std::string model;
    PrivacyPolicy policy;
    bool transcriptsStored = false;  // raw transcripts opt-in (Round 3 rule), encrypted, kept on this computer
    // LocalCompatible only: LM Studio's logSensitiveData as read by the caller's probe (local_server_log.h); the summary
    // then carries the "local_server_log" statement (LM Studio may keep its own prompt log, not covered by MidiGenesis).
    PromptLogSetting localServerLog = PromptLogSetting::Unknown;
    // MG-1227: the role task's tools run under the statistics-only content scope; the summary then carries the
    // "content_scope" statement (default false: no statement, the summary is unchanged).
    bool statisticsOnlyRoleTools = false;
    // MG-2356: the song is imported material (MG-3449 sendrights::Material::imported()); the summary then carries the
    // "send_rights" statement after score_context (default false: no statement, the summary is unchanged).
    bool importedMaterial = false;
};
// MG-4036: every way to a provider asks (the provider chain refuses an unconfirmed imported song, sendrights::checkRequest);
// the AI actions still ask per send (MG-3449). The line says no more than that: once per song and run, not every send.
// Reader 2026-12-23 (lead ruling C, round 3): it also names the gap that MG-4320 closes: plans and charts made from an imported
// file, and songs made from those. No window sets `importedMaterial` yet, so no window shows this line (MG-4336).
inline constexpr const char* kSendRightsStatement =
    "Before any AI request sends imported material (from a MIDI file, a MusicXML file or a song text), you confirm once per song and run that "
    "you may send it; without your confirmation such a song is not sent. Not covered yet: a song plan made from an imported file with "
    "`mgl decompile`, or a chart made from one with `chart-import`, no longer carries the note that it was imported, so MidiGenesis takes "
    "such a plan or chart, and a song made from it, as your own and does not ask. The same holds for the ways that read song plans "
    "(`studio critique s5a` and the midigenesis_mcp server).";
inline constexpr const char* kStatisticsOnlyStatement =
    "Role tools share statistics only: note events (song.notes), the plan text (song.plan), motifs (song.motifs) and the full score are not "
    "offered to the model.";

struct PrivacyStatement {
    std::string id;    // stable: recipient, score_context, title, track_names, metadata, redaction, caps, raw_media, credential, local_critic (local server on this computer only), local_server_log, retention, retention_control (MG-2355), transcripts
    std::string text;  // one sentence for the person
    bool sent = false; // true when the statement describes something that leaves this program
};

struct PrivacySummary {
    std::string recipient;   // "Nobody: offline" / "Anthropic (Claude) at api.anthropic.com" / "The local server at 127.0.0.1:1234 on this computer"
    bool leavesComputer = false;
    std::vector<PrivacyStatement> statements;
    std::vector<std::string> retentionFacts;  // from retentionDisclosure()
    std::string retentionSource;
    std::string retentionCheckedOn;
};

PrivacySummary describeWhatIsSent(const PrivacySummaryInput& in);
// Plain text (one line per statement) for the settings page and its accessible description.
std::string privacySummaryText(const PrivacySummary& s);

// MG-2356: the ids of the shown notice's lines that differ from the notice rebuilt from the current inputs (text or sent
// flag differs, line missing or extra), plus "recipient_header" when the recipient or the leaves-this-computer flag
// differs and "retention_facts" when the retention facts, source or date differ. Empty:
// the shown notice is current. Reads only.
std::vector<std::string> noticeStaleIds(const PrivacySummary& shown, const PrivacySummaryInput& current);
// MG-2356: the parts of the musical summary actually sent (MG-2480 summaryContextFields over the minimalScoreContext text)
// that the notice does not name: tempo, metre, key, sections, chords and track_summaries by the score_context line, title
// by the title line saying "Sent". Empty: the notice discloses every sent part.
std::vector<std::string> noticeDisclosureGaps(const PrivacySummary& notice, std::string_view summaryText);

}  // namespace mg::ai
