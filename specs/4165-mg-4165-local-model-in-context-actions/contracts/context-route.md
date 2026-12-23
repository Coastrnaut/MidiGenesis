# Contract: the route of Vary, Regenerate and Revise (MG-4165)

1. The route is the person's chosen provider (Claude or a local model); no other provider is used in its place.
2. With a local model chosen and usable, the action window offers "Connected model: <model>"; candidates name its profile.
3. With no usable route, the route item reads "Connected model (none: <reason>)" and the status line names the reason
   (with no model connected, also the way to connect one: Compose with AI on the start screen or File > Connect AI...);
   the offline engine stays available and its results are marked offline. A local server that does not answer is not
   checked before sending: the route is offered and the reason comes with the failed request.
4. A failed answer ends the action with its reason; nothing is resent and no other route is tried (MG-4048).
5. In local-only network mode a loopback local model works and nothing goes elsewhere.
