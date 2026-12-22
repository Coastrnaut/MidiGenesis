// "What is sent and to whom" (MG-591). Every statement is derived from the policy or the request builder's fixed
// behaviour (minimalScoreContext, sanitizeRequest, PrivacyFilteredProvider); tests check them against that output.
#include "midigenesis/ai/privacy_summary.h"

#include <algorithm>

namespace mg::ai {

namespace {
std::string recipientFor(const PrivacySummaryInput& in) {
    switch (in.provider) {
        case ProviderKind::Claude:
            return "Anthropic (Claude API)" + (in.destination.empty() ? std::string(" at api.anthropic.com") : " at " + in.destination);
        case ProviderKind::LocalCompatible:
            if (in.remote) return "The server you approved at " + (in.destination.empty() ? std::string("another host") : in.destination);
            return "The local server" + (in.destination.empty() ? std::string() : " at " + in.destination) + " on this computer";
        case ProviderKind::Mock: return "Nobody: test provider";
        default: return "Nobody: offline";
    }
}
}  // namespace

std::string localCriticContentText() {
    return "the whole MGL plan as written, with its title, comments and track names (up to " + std::to_string(kLocalCriticPlanChars) +
           " characters), and up to " + std::to_string(kLocalCriticMaxFacts) +
           " measured facts about the song, each time you run \"studio critique s5a\" on the command line; your user and computer name, "
           "file paths, e-mail addresses and key-like secrets are replaced first (names under 3 characters and general account names such as "
           "root or user are kept); the command asks for up to " + std::to_string(kLocalCriticMaxOutputTokens) +
           " output tokens each time, and the limits set in the studio window do not apply to it";
}

PrivacySummary describeWhatIsSent(const PrivacySummaryInput& in) {
    PrivacySummary s;
    const bool sends = in.provider == ProviderKind::Claude || in.provider == ProviderKind::LocalCompatible;
    s.recipient = recipientFor(in);
    s.leavesComputer = in.provider == ProviderKind::Claude || (in.provider == ProviderKind::LocalCompatible && in.remote);
    const auto& p = in.policy;
    auto add = [&s](std::string id, std::string text, bool sent) { s.statements.push_back({std::move(id), std::move(text), sent}); };
    if (!sends) {
        add("recipient", "Nothing is sent: AI requests are off, all composing runs offline on this computer.", false);
    } else {
        add("recipient", "AI requests go to " + s.recipient + (in.model.empty() ? std::string() : ", model " + in.model) + ", only when you ask for AI work.",
            true);
        add("score_context",
            "Sent: a musical summary of the song (tempo, meter, key, sections with bars, energy and chords, and per track its role, "
            "note count and pitch range) plus the instructions of the task.",
            true);
        if (in.statisticsOnlyRoleTools) add("content_scope", kStatisticsOnlyStatement, false);  // MG-1227
        // MG-1196: the command-line critic sends the plan itself, so the three "not sent" lines name that exception.
        const bool localServer = in.provider == ProviderKind::LocalCompatible && !in.remote;
        const std::string except = localServer ? " Exception: the plan sent by studio critique s5a (below)." : "";
        add("title", (p.shareTitle ? "Sent: the song title (after redaction)." : "Not sent: the song title (\"title withheld\").") + except, p.shareTitle);
        add("track_names",
            (p.shareTrackNames ? "Sent: track names (after redaction)." : "Not sent: track names; tracks are named by role and number.") + except,
            p.shareTrackNames);
        add("metadata", "Not sent: file names and locations, author and comment metadata." + except, false);
        if (localServer) add("local_critic", "Sent: " + localCriticContentText() + ".", true);
        add("redaction",
            "Removed before sending: file paths, e-mail addresses, key-like secrets" +
                std::string(p.secrets.empty() ? "" : ", " + std::to_string(p.secrets.size()) + " listed secret(s)") +
                (p.personalTerms.empty() ? "" : ", " + std::to_string(p.personalTerms.size()) + " listed personal term(s)") + ".",
            false);
        add("caps", "Limits: the song summary is cut at " + std::to_string(std::clamp<std::size_t>(p.maxContextChars, 500, 100000)) +
                        " characters and each message at " + std::to_string(p.maxTurnChars) + " characters" +
                        (localServer ? " (the studio critique s5a message at " + std::to_string(kLocalCriticMessageChars) + " characters)." : "."),
            false);
        add("raw_media", p.allowRawMedia ? "Allowed by your setting: raw audio or file content in requests."
                                         : "Refused: raw audio, MIDI or file content is never sent.",
            p.allowRawMedia);
        if (in.provider == ProviderKind::Claude)
            add("credential", "Your Claude API key is sent only to Anthropic, as the request's authentication header; it is never stored in songs.",
                true);
        else
            add("credential", "No Claude key is sent to this server; an optional local server token is sent only to it.", false);
        if (in.provider == ProviderKind::LocalCompatible) add("local_server_log", localServerLogNoticeWith(in.localServerLog), false);
    }
    add("transcripts",
        in.transcriptsStored ? "Kept on this computer: encrypted raw transcripts (your opt-in), excluded from portable archives."
                             : "Not kept: raw request transcripts are not stored (opt-in only).",
        false);
    const auto d = retentionDisclosure(in.provider, in.remote);
    add("retention", d.summary, false);
    add("retention_control", d.controlledBy, false);  // MG-2355: who controls what the recipient keeps
    s.retentionFacts = d.facts;
    s.retentionSource = d.sourceUrl;
    s.retentionCheckedOn = d.checkedOn;
    return s;
}

std::string privacySummaryText(const PrivacySummary& s) {
    std::string out = "To whom: " + s.recipient + (s.leavesComputer ? " (leaves this computer)" : " (stays on this computer)") + "\n";
    for (const auto& st : s.statements) out += "- " + st.text + "\n";
    if (!s.retentionFacts.empty()) {
        out += "Provider retention facts (read " + s.retentionCheckedOn + ", " + s.retentionSource + "):\n";
        for (const auto& f : s.retentionFacts) out += "  - " + f + "\n";
    }
    return out;
}

}  // namespace mg::ai
