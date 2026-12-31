// MG-2523 (backlog.r8_250.ac01), Qt-free, planted records only: the task card names the configured provider profile, with
// its kind, model and id; an unknown profile is called not configured, never guessed; a label the redaction rules would
// change is not shown; without the configured profiles the card is the MG-468 card.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/ai/provider_profile.h"
#include "midigenesis/orchestration/role_task_cards.h"
#include "midigenesis/orchestration/task_dag.h"

namespace {
using namespace mg;
using namespace mg::orch;

int failures = 0;
void check(bool ok, const char* what) {
    if (ok) return;
    std::printf("FAIL %s\n", what);
    ++failures;
}
bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

ai::ProviderProfile profile(const std::string& model, const std::string& label, ai::ProviderKind kind = ai::ProviderKind::LocalCompatible) {
    return ai::makeProviderProfile(kind, kind == ai::ProviderKind::Claude ? "https://api.anthropic.com" : "http://127.0.0.1:1234/v1", model, {}, label).value();
}
TaskCard cardFor(const std::string& id, const ai::ProviderProfileRegistry* profiles) {
    SessionTaskView t;
    t.key = "bass@s01";
    t.record.role = "bass_specialist";
    t.record.providerProfile = id;
    t.region.song = true;
    return buildTaskCard(t, {}, {}, profiles);
}
// AC-1: what the person must be able to read on the card.
bool names(const TaskCard& c, const std::string& name, const std::string& model, const std::string& id) {
    const std::string line = c.lines().at(3);
    return has(line, "Provider: ") && has(line, name) && has(line, model) && has(line, id);
}
}  // namespace

MG_TEST_MAIN(task_card_profile_name_check) {
    ai::ProviderProfileRegistry reg;
    const auto labelled = profile("qwen-test", "Living room Qwen");
    const auto plain = profile("claude-test", "", ai::ProviderKind::Claude);
    const auto lengthy = profile("long-test", std::string(59, 'a') + " b" + std::string(19, 'c'));
    for (const auto& p : {labelled, plain, lengthy}) check(reg.add(p).ok(), "configured");

    const TaskCard card = cardFor(labelled.id, &reg);
    check(names(card, "Living room Qwen", "qwen-test", labelled.id), "the card names the profile");
    check(card.profileName == "Living room Qwen" && card.profileConfigured == true, "the card fields");
    check(!names(cardFor(labelled.id, nullptr), "Living room Qwen", "qwen-test", labelled.id), "PLANT the MG-468 card is noticed");

    const TaskCard unnamed = cardFor(plain.id, &reg);
    check(unnamed.profileName == "Claude API, model claude-test" && names(unnamed, "Claude API", "claude-test", plain.id), "no label: kind and model");
    const TaskCard cut = cardFor(lengthy.id, &reg);
    check(cut.profileName == std::string(59, 'a') + " ..." && has(cut.lines().at(3), lengthy.id), "a long label shows 60 characters");
    // 80 characters, cut inside a word: the first 60, then "...".
    const std::string label80 = "The Qwen on the big computer in the music room upstairs, warm in the evening hours";
    const auto eighty = profile("eighty-test", label80.substr(0, 80));
    check(label80.size() > 80 && reg.add(eighty).ok() && cardFor(eighty.id, &reg).profileName == label80.substr(0, 60) + "...", "80 characters: the first 60 and \"...\"");

    // The last request went to another model than the profile names today: the card shows both.
    SessionTaskView task;
    task.key = "bass@s01";
    task.record.role = "bass_specialist";
    task.record.providerProfile = labelled.id;
    task.region.song = true;
    TaskAttemptView earlier;
    earlier.provider.emplace();
    earlier.provider->model = "qwen-earlier";
    const TaskCard both = buildTaskCard(task, {earlier}, {}, &reg);
    check(names(both, "Living room Qwen", "model qwen-test", labelled.id) && has(both.lines().at(3), "; model qwen-earlier"),
          "the configured and the recorded model are both shown");

    const auto stranger = profile("elsewhere", "Never shown");
    const TaskCard unknown = cardFor(stranger.id, &reg);
    check(unknown.profileConfigured == false && !unknown.profileName &&
              has(unknown.lines().at(3), "profile " + stranger.id + " is not configured on this computer") && !has(unknown.text(), "Never shown") &&
              !has(unknown.text(), "Living room"),
          "an unknown profile is not guessed");

    // A key can not get into a configured label; a label from elsewhere is still screened.
    const std::string key = "sk-ant-api03-FAKEPLANTEDPLANTEDPLANTED0000";
    ai::ProviderProfile leaky = labelled;
    leaky.label = "mine " + key;
    check(!ai::ProviderProfileRegistry(reg).add(leaky).ok(), "a label with a key is refused when it is configured");
    check(profileDisplayName(leaky) == "OpenAI-compatible server, model qwen-test", "a label with a key is not shown");

    // Without the configured profiles, and for offline work, nothing changes.
    const TaskCard old = cardFor(labelled.id, nullptr);
    check(old.providerText == "provider profile " + labelled.id && !old.profileName && !old.profileConfigured, "the MG-468 text");
    const std::string offline(kOfflineProfile);
    check(cardFor(offline, &reg).text() == cardFor(offline, nullptr).text() && !cardFor(offline, &reg).profileConfigured, "offline is unchanged");
    TaskCard same = card;
    same.providerText = old.providerText;
    check(same.text() == old.text(), "only the provider words differ");

    if (failures) return 1;
    std::printf("task_card_profile_name_check: OK\n");
    return 0;
}
