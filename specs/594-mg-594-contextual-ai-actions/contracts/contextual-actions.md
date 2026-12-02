# Contract: contextual actions (mg_core, `midigenesis/orchestration/contextual_actions.h`)

```cpp
namespace mg::orch {
enum class ContextSurface { LayeredRoll, ClassicRoll, Timeline };      // layered_roll | classic_roll | timeline
enum class ContextTargetKind { Selection, Section, Track };           // selection | section | track
enum class ContextActionKind { Regenerate, Vary, Revise };            // regenerate | vary | revise
enum class ContextRoute { Offline, Provider };                        // offline | provider

struct EditorContext { ContextSurface surface; std::vector<StableId> notes, tracks; StableId activeTrack; int fromBar, toBar; };
struct ContextTarget { ContextTargetKind kind; int fromBar, toBar; std::vector<std::string> tracks, lockedTracks;
                       std::vector<StableId> notes; std::string label; };
struct TargetAvailability { ContextTargetKind kind; bool available; std::string code, reason; };

std::vector<TargetAvailability> contextTargets(const Composition&, const EditorContext&);      // all three, in order
Result<ContextTarget> resolveContextTarget(const Composition&, const EditorContext&, ContextTargetKind);

struct ContextActionRequest { ContextActionKind action; ContextTargetKind target; EditorContext context; std::string text;
                              std::uint64_t seed; int count; std::optional<NativeCorrection> edit; ContextRoute route;
                              std::string providerProfile, model; bool mock; };
Status validateContextRequest(const ContextActionRequest&);
Json contextRequestToJson(const ContextActionRequest&);

struct ContextProviderCall { std::string action, role, providerProfile, model; bool mock; std::string payload, payloadHash;
                             int count; std::uint64_t seed; };
struct ContextProviderReply { std::vector<Json> roleResults; std::int64_t requests; std::optional<std::int64_t> tokens; };
using ContextProviderSeam = std::function<Result<ContextProviderReply>(const ContextProviderCall&)>;

class ContextActionService {
public:
    ContextActionService(ws::WorkspaceService&, SessionService&, ws::IdGenerator& = ws::processIdGenerator(), Clock = {});
    Result<ContextActionPreview> preview(std::string_view branch, const ContextActionRequest&, bool providerAvailable);
    Result<ContextActionView> create(std::string_view branch, const ContextActionRequest&, std::string_view digest,
                                     const TaskActor&, const ContextProviderSeam& seam = {});
    Result<std::vector<ContextActionView>> list();
    Result<ContextActionView> load(std::string_view actionId);
};
}
```

## Rules

- `preview` writes nothing. Errors: validation, target errors, `ctx.provider_unavailable`, `ws.service.*`.
- `create`: `ctx.not_permitted` (not the person), `ws.service.read_only`, `ctx.stale` (digest differs), `ctx.no_change`
  (offline: no alternative changes anything), `ctx.provider_unavailable` (provider route without a seam) - all before
  anything is stored. Then: instruction, session, `context.action`, task to running, results, staging, `context.result`.
- Provider route: `context.dispatch` + dispatch intent before the seam is called; a seam error -> result `failed`
  (code of the error); replies are ingested on the base (scope = target bars and tracks; revise also the chosen-note
  rule); accepted replies -> candidates (provenance: profile, model, mock); none accepted -> `refused` with the first
  issue code.
- Every stored candidate is on its own draft branch; the branch head is never moved by `create`.
- `list` replays records; actions without a result are `interrupted` (no dispatch) or `uncertain` (dispatch).

# Contract: Qt host (`src/gui/context_ai_actions.h`)

- `ContextAiActions(QObject* parent, WorkspaceGetter, SelectionGetter)`; `attach(QWidget*, ContextSurface, ContextReader)`
  installs an event filter for QEvent::ContextMenu; `menuFor(QWidget*)` builds the menu (object names
  `aiActionRegenerateSelection`, `aiActionVarySection`, ... ; disabled entries carry the reason in text and status tip).
- `toolbar()` (`toolbarAiActions`): `actionAiRegenerate` (Ctrl+Alt+G), `actionAiVary` (Ctrl+Alt+Y),
  `actionAiRevise` (Ctrl+Alt+E), acting on the most specific available target of the focused (or last) editor. The
  actions are also added to the window so the shortcuts work while the toolbar is hidden; the Studio 2.0 shell shows
  the toolbar, the classic studio starts with it hidden (its layout and the MG-314 usability baseline stay unchanged)
  and offers it in the window's toolbar menu.
- `setProviderSeam(ContextProviderSeam, profile, model, mock)`; without a seam the provider route is unavailable.
- `ContextActionDialog`: preview text (`contextActionPreview`), count, edit kind and amount, words, route, buttons
  `contextActionRefresh`, `contextActionCreate` (enabled only for a current, valid preview), status label; emits
  `created(actionId)`.
