// MG-471 provenance badges: authorship from the shared proposal-detail provenance (read-only).
#include "midigenesis/orchestration/provenance_badges.h"

#include <algorithm>
#include <cctype>

#include "midigenesis/orchestration/agent_viz.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

namespace {

std::string lower(std::string_view s) {
    std::string o(s);
    std::transform(o.begin(), o.end(), o.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return o;
}

bool allDigits(std::string_view s) {
    return !s.empty() && std::all_of(s.begin(), s.end(), [](unsigned char c) { return std::isdigit(c) != 0; });
}

}  // namespace

std::string_view authorKindWord(AuthorKind k) {
    switch (k) {
        case AuthorKind::Person: return "person";
        case AuthorKind::Claude: return "Claude";
        case AuthorKind::Qwen: return "Qwen";
        case AuthorKind::LocalModel: return "local model";
        case AuthorKind::Algorithmic: return "algorithmic";
        case AuthorKind::Mock: return "mock";
        case AuthorKind::Replay: return "replay";
        case AuthorKind::UnknownProvider: return "unknown provider";
        case AuthorKind::System: return "system";
    }
    return "unknown provider";
}

std::pair<std::string, std::string> splitModelVersion(std::string_view label) {
    const std::string s(label);
    // Trailing -YYYYMMDD or -YYYY-MM-DD.
    if (s.size() > 9 && s[s.size() - 9] == '-' && allDigits(std::string_view(s).substr(s.size() - 8)))
        return {s.substr(0, s.size() - 9), s.substr(s.size() - 8)};
    if (s.size() > 11) {
        const std::string_view t = std::string_view(s).substr(s.size() - 10);
        if (s[s.size() - 11] == '-' && allDigits(t.substr(0, 4)) && t[4] == '-' && allDigits(t.substr(5, 2)) && t[7] == '-' && allDigits(t.substr(8, 2)))
            return {s.substr(0, s.size() - 11), std::string(t)};
    }
    const auto p = s.find_last_of("@:");
    if (p != std::string::npos && p > 0 && p + 1 < s.size()) return {s.substr(0, p), s.substr(p + 1)};
    return {s, ""};
}

std::string ProvenanceBadge::shortText() const { return std::string(authorKindWord(kind)); }

std::string ProvenanceBadge::text() const {
    const auto word = authorKindWord(kind);
    std::string s = std::string(vizCue(word).symbol) + " " + std::string(word);
    const std::string roleText = role.empty() ? std::string() : ", role " + role;
    switch (kind) {
        case AuthorKind::Mock: return s + " - scripted test result, not a real model" + roleText;
        case AuthorKind::Replay: return s + " - recorded answer replayed, not a new model call" + roleText;
        case AuthorKind::Algorithmic: return s + " - native algorithms (no model)" + roleText;
        case AuthorKind::Person: return s + " - written by the person";
        case AuthorKind::System: return s + " - recorded by the studio (no model)";
        default: break;
    }
    if (!model.empty())
        s += " - model " + model + (version.empty() ? std::string() : ", version " + version);
    else
        s += " - model not recorded";
    if (kind == AuthorKind::UnknownProvider && !profile.empty()) s += " (profile " + profile + ")";
    return s + roleText;
}

ProvenanceBadge badgeForCandidate(const ProposalDetail& d) {
    ProvenanceBadge b;
    b.role = d.role;
    b.profile = d.providerProfile;
    const auto& rows = d.auditRecords;
    b.evidence = "candidate provenance and " + std::to_string(rows.size()) + " linked audit row" + (rows.size() == 1 ? "" : "s");
    bool mock = d.mock, replay = false, claude = false, local = false, other = false;
    std::string rowModel;
    for (const auto& a : rows) {
        replay = replay || a.providerName.rfind("replay:", 0) == 0;
        mock = mock || a.mock || a.providerKind == "mock";
        if (a.providerKind == "claude")
            claude = true;
        else if (a.providerKind == "local-compatible")
            local = true;
        else if (a.providerKind != "mock")
            other = true;
        if (!a.model.empty()) rowModel = a.model;  // sequence order: the newest recorded label wins
    }
    if (replay) {
        b.kind = AuthorKind::Replay;  // a replayed recording is never a model call
        return b;
    }
    if (mock) {
        b.kind = AuthorKind::Mock;  // any mock flag downgrades; never upgraded to a model
        return b;
    }
    if (d.providerProfile == "offline" && rows.empty()) {
        b.kind = AuthorKind::Algorithmic;
        return b;
    }
    const std::string label = !d.model.empty() ? d.model : rowModel;
    if (claude && !local && !other)
        b.kind = AuthorKind::Claude;
    else if (local && !claude && !other)
        b.kind = lower(label).find("qwen") != std::string::npos ? AuthorKind::Qwen : AuthorKind::LocalModel;
    else
        b.kind = AuthorKind::UnknownProvider;  // no linked row, or rows of different kinds
    if (!label.empty()) {
        auto [name, version] = splitModelVersion(label);
        b.model = name;
        b.version = version;
    }
    return b;
}

ProvenanceBadge badgeForRevisionAuthor(std::string_view author) {
    ProvenanceBadge b;
    b.evidence = "version author '" + std::string(author) + "'";
    if (author == "user" || author == ws::kImportAuthor || author == ws::kLockOverrideAuthor) {  // MG-1392 import; RP-179 C07-R3: the person, with the CLI lock override
        b.kind = AuthorKind::Person;
    } else if (author == ws::kLockOverrideScriptAuthor) {  // MG-1226: a script cleared the lock with the override
        b.kind = AuthorKind::System;
    } else if (author == ws::kLockOverrideAgentSessionAuthor) {  // MG-1226: an agent session (model unknown to the record)
        b.kind = AuthorKind::UnknownProvider;
    } else if (author == "system") {
        b.kind = AuthorKind::System;
    } else {
        b.kind = AuthorKind::UnknownProvider;  // an agent version records only its role; its candidate names the provider
        if (author.rfind("agent:", 0) == 0) b.role = std::string(author.substr(6));
    }
    return b;
}

Result<ProvenanceBadge> candidateBadge(ws::WorkspaceService& service, std::string_view candidateRecordHash) {
    auto d = proposalDetail(service, candidateRecordHash);
    if (!d.ok()) return d.error();
    return badgeForCandidate(d.value());
}

}  // namespace mg::orch
