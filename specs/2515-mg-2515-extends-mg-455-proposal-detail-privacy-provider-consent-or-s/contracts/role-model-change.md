# Contract: role model change (include/midigenesis/orchestration/role_model_change.h)

```cpp
struct ModelSide { std::string profile, model; bool mock = false; };
struct RoleModelChange { std::string role; ModelSide from, to; std::string text; };
std::optional<RoleModelChange> roleModelChange(std::string_view role, const ModelSide& madeBy, const ModelSide& goesTo);
std::string revisionSendPreviewText(const ProposalDetail& p, const RevisionRequestSpec& spec, const RevisionPayload& payload);
std::vector<RoleModelChange> announceRoleModelChanges(const std::vector<std::string>& roles,
    const std::vector<ProposalDetail>& proposals, const std::vector<RoleConfiguration>& configured);
```

Preview: offline route → "Offline revision: nothing is sent." Provider route → [change line\n] "Sends <size> bytes to
<profile> (<model>) for role <role>; payload sha256 <hash>. <scopeText>". Tests: ac01 (US1 scenarios 1-5, planted
reverted preview) and ac02 (US2 scenarios 1-3, offline edge, planted empty announcement); each prints
`r8_242_role_model_change_check acNN: OK`.
