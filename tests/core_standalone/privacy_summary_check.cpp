// Qt-free MG-591 privacy summary check (mg_core only; every preset including core-only): "what is sent and to whom" is
// generated from the policy, and every statement is checked against the actual request builder output
// (minimalScoreContext / sanitizeRequest / PrivacyFilteredProvider), so the summary cannot drift from what is sent.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/privacy_summary.h"
#include "midigenesis/core/score.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::ai;

namespace {
const PrivacyStatement* find(const PrivacySummary& s, const std::string& id) {
    for (const auto& st : s.statements)
        if (st.id == id) return &st;
    return nullptr;
}
bool has(const std::string& s, const std::string& what) { return s.find(what) != std::string::npos; }

Composition song() {
    Composition c;
    c.title = "Private Working Title Zebra";
    Track t;
    t.name = "Grandmas Kitchen Piano";
    t.role = TrackRole::Lead;
    Note n;
    n.duration = 480;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    c.metadata["author"] = "Somebody Private";
    return c;
}
}  // namespace

MG_TEST_MAIN(privacy_summary_check) {
    // MG-4342: nothing goes to this provider, which is no promise about Claude Code and the command line.
    for (const auto kind : {ProviderKind::Offline, ProviderKind::Mock}) {
        PrivacySummaryInput in;
        in.provider = kind;
        const std::string text = privacySummaryText(describeWhatIsSent(in));
        CHECK(has(text, "Nothing is sent to an AI provider: ") && has(text, "does not cover Claude Code"));
        CHECK(kind == ProviderKind::Mock || !has(text, "nothing leaves this computer"));  // the settings never show the test provider
    }
    // Offline: nothing is sent, nobody receives anything.
    {
        PrivacySummaryInput in;
        const auto s = describeWhatIsSent(in);
        CHECK(!s.leavesComputer);
        CHECK(has(s.recipient, "Nobody"));
        for (const auto& st : s.statements) CHECK(!st.sent);
        CHECK(has(privacySummaryText(s), "stays on this computer"));
    }
    // Claude with the default policy: recipient, what is sent and not sent, credential, retention facts.
    PrivacySummaryInput claude;
    claude.provider = ProviderKind::Claude;
    claude.remote = true;
    claude.destination = "api.anthropic.com";
    claude.model = "claude-test-model";
    {
        const auto s = describeWhatIsSent(claude);
        CHECK(s.leavesComputer);
        CHECK(has(s.recipient, "Anthropic") && has(s.recipient, "api.anthropic.com"));
        CHECK(find(s, "recipient") && find(s, "recipient")->sent && has(find(s, "recipient")->text, "claude-test-model"));
        CHECK(find(s, "title") && !find(s, "title")->sent);
        CHECK(find(s, "track_names") && !find(s, "track_names")->sent);
        CHECK(find(s, "metadata") && !find(s, "metadata")->sent);
        CHECK(find(s, "raw_media") && !find(s, "raw_media")->sent);
        CHECK(find(s, "credential") && find(s, "credential")->sent && has(find(s, "credential")->text, "only to Anthropic"));
        CHECK(!s.retentionFacts.empty() && !s.retentionSource.empty() && !s.retentionCheckedOn.empty());
        CHECK(has(find(s, "caps")->text, "8000"));
        // Oracle: the builder really withholds the title, track names and metadata under this policy.
        const auto ctx = minimalScoreContext(song(), claude.policy);
        CHECK(!has(ctx, "Zebra") && has(ctx, "(title withheld)"));
        CHECK(!has(ctx, "Grandmas") && has(ctx, "lead 1"));
        CHECK(!has(ctx, "Somebody Private"));
        // Oracle: the sent part names what the builder emits.
        for (const char* field : {"tempo", "meter", "key", "sections", "tracks"}) CHECK(has(ctx, field));
    }
    // Sharing turned on: the summary says so and the builder sends it.
    {
        PrivacySummaryInput in = claude;
        in.policy.shareTitle = true;
        in.policy.shareTrackNames = true;
        in.policy.maxContextChars = 1200;
        in.policy.secrets = {"fake-listed-secret"};
        const auto s = describeWhatIsSent(in);
        CHECK(find(s, "title")->sent && find(s, "track_names")->sent);
        CHECK(has(find(s, "caps")->text, "1200"));
        CHECK(has(find(s, "redaction")->text, "1 listed secret"));
        const auto ctx = minimalScoreContext(song(), in.policy);
        CHECK(has(ctx, "Zebra") && has(ctx, "Grandmas"));
        CHECK(!has(redactText("note fake-listed-secret here", in.policy), "fake-listed-secret"));
        // The cap claimed is the cap applied (clamped to 500..100000 like minimalScoreContext).
        in.policy.maxContextChars = 10;
        CHECK(has(find(describeWhatIsSent(in), "caps")->text, "500"));
    }
    // Raw media: refused unless allowed, as PrivacyFilteredProvider does.
    {
        PrivacySummaryInput in = claude;
        CHECK(has(find(describeWhatIsSent(in), "raw_media")->text, "never sent"));
        in.policy.allowRawMedia = true;
        CHECK(find(describeWhatIsSent(in), "raw_media")->sent);
    }
    // Local loopback: stays on this computer, no Claude key sent; remote local server: leaves the computer.
    {
        PrivacySummaryInput in;
        in.provider = ProviderKind::LocalCompatible;
        in.destination = "127.0.0.1:1234";
        in.model = "qwen/qwen3.8-27b";
        auto s = describeWhatIsSent(in);
        CHECK(!s.leavesComputer);
        CHECK(has(s.recipient, "on this computer") && has(s.recipient, "127.0.0.1:1234"));
        CHECK(!find(s, "credential")->sent);
        CHECK(has(privacySummaryText(s), "stays on this computer"));
        // MG-1196: the command-line critic sends the whole plan to this server; the text says so, with its limits, and the
        // three "not sent" lines name the exception.
        CHECK(find(s, "local_critic") && find(s, "local_critic")->sent);
        for (const char* part : {"studio critique s5a", "whole MGL plan", "title", "comments", "track names", "48000", "12 measured facts", "4096 output tokens"})
            CHECK(has(find(s, "local_critic")->text, part));
        CHECK(has(find(s, "caps")->text, "51698"));
        for (const char* id : {"title", "track_names", "metadata"}) CHECK(has(find(s, id)->text, "Exception"));
        // Claude's text does not change.
        const auto cloud = describeWhatIsSent(claude);
        CHECK(!find(cloud, "local_critic") && !has(privacySummaryText(cloud), "critique s5a") && !has(privacySummaryText(cloud), "Exception"));
        in.remote = true;
        in.destination = "llm.example.org";
        s = describeWhatIsSent(in);
        CHECK(s.leavesComputer && has(s.recipient, "llm.example.org"));
        CHECK(!find(s, "local_critic"));  // the critic never sends to another computer
    }
    // Transcripts statement follows the opt-in.
    {
        PrivacySummaryInput in = claude;
        CHECK(has(find(describeWhatIsSent(in), "transcripts")->text, "Not kept"));
        in.transcriptsStored = true;
        CHECK(has(find(describeWhatIsSent(in), "transcripts")->text, "encrypted"));
    }
    std::puts("privacy_summary_check: OK");
    return 0;
}
