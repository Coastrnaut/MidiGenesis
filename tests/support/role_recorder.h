#pragma once
// MG-1313: a stand-in AI for runs of the roles, and the person's way to a role's settings. Nothing leaves the computer.
#include <QCoreApplication>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "mainwindow.h"
#include "midigenesis/ai/provider.h"
#include "role_config_panel.h"

namespace mgtest {

// Answers the first request with `first` when it is given (a plan), every other one with a role's short answer. It keeps the role
// and the limit of each request.
class RoleRecorder final : public mg::ai::ModelProvider {
public:
    struct Sent {
        std::string role;
        int maxTokens = 0;
    };
    explicit RoleRecorder(std::string first = {}) : first_(std::move(first)) {}
    std::string name() const override { return "recording-mock"; }
    bool isMock() const override { return true; }
    mg::ai::ProviderCapabilities capabilities() const override { return mg::ai::localCompatibleCapabilities(false); }
    void cancel() override {}
    mg::ai::StructuredResponse send(const mg::ai::StructuredRequest& req) override {
        std::lock_guard<std::mutex> l(m_);
        sent_.push_back({req.role, req.maxTokens});
        mg::ai::StructuredResponse r;
        r.isMock = true;
        r.providerName = name();
        r.ok = true;
        r.text = sent_.size() == 1 && !first_.empty() ? first_ : std::string(R"({"commentary":"Checked the song."})");
        r.stopReason = mg::ai::StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
        r.usage = {20, 7, 0, 0, true};
        return r;
    }
    std::vector<Sent> sent() const {
        std::lock_guard<std::mutex> l(m_);
        return sent_;
    }
    int of(const std::string& role) const {
        int n = 0;
        for (const auto& s : sent()) n += s.role == role ? 1 : 0;
        return n;
    }

private:
    mutable std::mutex m_;
    std::string first_;
    std::vector<Sent> sent_;
};

// The Role settings tab of the Roles panel: the role set to "Offline", Save.
inline bool saveOffline(mg::gui::MainWindow& w, const QString& role) {
    w.showPanel(QStringLiteral("dockRoles"));
    QCoreApplication::processEvents();
    auto* form = w.findChild<mg::gui::RoleConfigPanel*>();
    return form && form->selectRole(role) && form->selectProvider(QStringLiteral("offline")) && form->save();
}

}  // namespace mgtest
