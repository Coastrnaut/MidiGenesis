# Contract: the route of Vary, Regenerate and Revise (MG-4165)

1. The route is the person's chosen provider (Claude or a local model); no other provider is used in its place.
2. With a local model chosen and usable, the action window offers "Connected model: <model>"; candidates name its profile.
3. With no usable route, the route item reads "Connected model (none: <reason>)" and the status line names the reason;
   the offline engine stays available and its results are marked offline.
4. A failed answer ends the action with its reason; nothing is resent and no other route is tried (MG-4048).
5. In local-only network mode a loopback local model works and nothing goes elsewhere.
