// MG-2355 (extends MG-178, backlog.r8_082.ac01): the privacy notice ("What is sent and to whom") states the recipient,
// the retention and who controls what the recipient keeps (statement retention_control, directly after retention, not
// sent), for the local Qwen / LM Studio server and with the same rule for an approved remote server, Claude, offline and
// the test provider. Planted: the notice of the passed MG-178 state (no role statement) must fail the same oracle.
// Qt-free, no network, no file read.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/ai/privacy_summary.h"

using namespace mg::ai;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        ++failures;
        std::fprintf(stderr, "FAIL: %s\n", what.c_str());
    }
}

// Empty when the notice holds one recipient, one retention and one role statement with the expected text, the role
// directly after retention and marked not sent; otherwise the first problem.
std::string checkNotice(const PrivacySummary& s, const std::string& role) {
    int recipient = 0, retention = 0, control = 0;
    std::size_t retentionAt = 0, controlAt = 0;
    for (std::size_t i = 0; i < s.statements.size(); ++i) {
        const auto& st = s.statements[i];
        if (st.id == "recipient") ++recipient;
        if (st.id == "retention") { ++retention; retentionAt = i; }
        if (st.id == "retention_control") { ++control; controlAt = i; }
    }
    if (recipient != 1) return "recipient statements: " + std::to_string(recipient);
    if (s.statements.front().id != "recipient") return "recipient is not first";
    if (retention != 1) return "retention statements: " + std::to_string(retention);
    if (control != 1) return "role statements: " + std::to_string(control);
    if (controlAt != retentionAt + 1) return "role statement not directly after retention";
    const auto& st = s.statements[controlAt];
    if (st.sent) return "role statement marked sent";
    if (st.text != role) return "role text '" + st.text + "' != '" + role + "'";
    if (privacySummaryText(s).find("- " + role + "\n") == std::string::npos) return "role line missing from the notice text";
    return {};
}

PrivacySummary withoutRole(PrivacySummary s) {
    for (auto it = s.statements.begin(); it != s.statements.end(); ++it)
        if (it->id == "retention_control") { s.statements.erase(it); break; }
    return s;
}

PrivacySummaryInput input(ProviderKind k, bool remote, const std::string& dest, const std::string& model) {
    PrivacySummaryInput in;
    in.provider = k;
    in.remote = remote;
    in.destination = dest;
    in.model = model;
    return in;
}
}  // namespace

MG_TEST_MAIN(mg2355_retention_role_check) {
    const std::string local = "Who controls what it keeps: you, through the local server's own settings; MidiGenesis does not operate it.";
    const std::string remote = "Who controls what it keeps: that server's operator, not MidiGenesis.";
    const std::string claude = "Who controls what it keeps: Anthropic, under your own agreement with it; MidiGenesis is not a party to it.";
    const std::string noProvider = "Who controls what it keeps: nobody; nothing is sent to a provider.";  // MG-4438
    const std::string nobody = "Who controls what it keeps: nobody; nothing leaves this computer.";

    // US1: the local Qwen / LM Studio server on this computer.
    const auto lm = describeWhatIsSent(input(ProviderKind::LocalCompatible, false, "127.0.0.1:1234", "qwen/qwen3.8-27b"));
    const std::string shipped = checkNotice(lm, local);
    check(shipped.empty(), "local server notice: " + shipped);
    check(lm.statements.front().text.find("127.0.0.1:1234 on this computer") != std::string::npos, "local recipient names the address");
    // Planted: MG-178's passed notice had no role statement.
    const std::string planted = checkNotice(withoutRole(lm), local);
    std::printf("planted notice without role statement: %s\n", planted.empty() ? "NOT caught" : planted.c_str());
    check(!planted.empty(), "planted notice without role statement not caught");

    // US2: the same rule for every recipient kind.
    struct Row { const char* name; PrivacySummaryInput in; std::string role; };
    const Row rows[] = {
        {"approved remote server", input(ProviderKind::LocalCompatible, true, "studio-box.lan:1234", "qwen"), remote},
        {"Claude", input(ProviderKind::Claude, true, "", "claude-opus"), claude},
        {"offline", input(ProviderKind::Offline, false, "", ""), noProvider},
        {"test provider", input(ProviderKind::Mock, false, "", ""), nobody},
    };
    for (const Row& r : rows) {
        const auto s = describeWhatIsSent(r.in);
        const std::string got = checkNotice(s, r.role);
        check(got.empty(), std::string(r.name) + ": " + got);
        check(retentionDisclosure(r.in.provider, r.in.remote).controlledBy == r.role, std::string(r.name) + ": disclosure role");
        std::printf("%s: %s\n", r.name, got.empty() ? "recipient, retention and role shown" : got.c_str());
    }
    check(retentionDisclosure(ProviderKind::LocalCompatible, false).controlledBy == local, "local disclosure role");
    check(claudeBatchRetention().controlledBy == claude, "batch disclosure role");

    // FR-004: every other statement keeps its text and relative order (the role statement is the only addition).
    const auto lmAgain = describeWhatIsSent(input(ProviderKind::LocalCompatible, false, "127.0.0.1:1234", "qwen/qwen3.8-27b"));
    const auto stripped = withoutRole(lmAgain);
    std::string ids;
    for (const auto& st : stripped.statements) ids += st.id + ",";
    check(ids.find("recipient,score_context,") == 0, "statement order starts recipient, score_context: " + ids);
    check(ids.find("retention,") != std::string::npos && ids.find("retention_control") == std::string::npos, "only the role statement removed");

    if (failures) return 1;
    std::printf("mg2355_retention_role_check: OK\n");
    return 0;
}
