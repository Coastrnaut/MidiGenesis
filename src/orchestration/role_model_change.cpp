// Changed role model before sending (MG-2515). See role_model_change.h.
#include "midigenesis/orchestration/role_model_change.h"

namespace mg::orch {

bool sameModelSide(const ModelSide& a, const ModelSide& b) {
    if (a.profile == "offline" && b.profile == "offline" && !a.mock && !b.mock) return true;
    return a == b;
}

std::string modelSideText(const ModelSide& s) {
    if (s.profile == "offline" && !s.mock) return "offline";
    if (s.profile == "provider" && s.model == "provider" && !s.mock) return "a provider whose profile and model were not recorded";
    std::string out = (s.profile.empty() ? std::string("no profile recorded") : s.profile) + " (" +
                      (s.model.empty() ? std::string("no model recorded") : s.model);
    if (s.mock) out += ", scripted mock";
    return out + ")";
}

std::optional<RoleModelChange> roleModelChange(std::string_view role, const ModelSide& madeBy, const ModelSide& goesTo) {
    if (sameModelSide(madeBy, goesTo)) return std::nullopt;
    RoleModelChange c;
    c.role = std::string(role);
    c.from = madeBy;
    c.to = goesTo;
    c.text = "Model change for " + c.role + ": this proposal was made by " + modelSideText(madeBy) + "; this request goes to " +
             modelSideText(goesTo) + ".";
    return c;
}

std::string revisionSendPreviewText(const ProposalDetail& proposal, const RevisionRequestSpec& spec, const RevisionPayload& payload) {
    if (spec.route == RevisionRoute::Offline) return "Offline revision: nothing is sent.";
    const ModelSide madeBy{proposal.providerProfile, proposal.model, proposal.mock};
    const ModelSide goesTo{spec.providerProfile, spec.model, spec.mock};
    std::string out;
    if (auto c = roleModelChange(proposal.role, madeBy, goesTo)) out += c->text + "\n";
    out += "Sends " + std::to_string(payload.size) + " bytes to " + modelSideText(goesTo) + " for role " + proposal.role + "; payload sha256 " +
           payload.hash + ".";
    if (!payload.scopeText.empty()) out += " " + payload.scopeText;
    return out;
}

std::vector<RoleModelChange> announceRoleModelChanges(const std::vector<std::string>& roles, const std::vector<ProposalDetail>& proposals,
                                                      const std::vector<RoleConfiguration>& configured) {
    std::vector<RoleModelChange> out;
    for (const auto& role : roles) {
        const ProposalDetail* latest = nullptr;
        for (const auto& p : proposals) {
            if (p.role != role) continue;
            if (!latest || p.createdAt > latest->createdAt || (p.createdAt == latest->createdAt && p.candidate > latest->candidate)) latest = &p;
        }
        const RoleConfiguration* config = nullptr;
        for (const auto& c : configured)
            if (c.role == role) config = &c;
        if (!latest || !config) continue;
        // RoleConfiguration has no mock flag: compare profile and model only, and show the proposal's side as recorded.
        if (sameModelSide({latest->providerProfile, latest->model, false}, {config->providerProfile, config->model, false})) continue;
        RoleModelChange c;
        c.role = role;
        c.from = {latest->providerProfile, latest->model, latest->mock};
        c.to = {config->providerProfile, config->model, false};
        if (config->providerProfile == "offline")
            c.text = role + " now runs offline; nothing will be sent for it. Its latest proposal was made by " + modelSideText(c.from) + ".";
        else
            c.text = role + " now uses " + modelSideText(c.to) + "; its latest proposal was made by " + modelSideText(c.from) + ".";
        out.push_back(std::move(c));
    }
    return out;
}

}  // namespace mg::orch
