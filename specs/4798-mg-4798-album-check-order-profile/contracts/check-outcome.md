# Contract: rule outcomes in `album check` (MG-4798)

`result.order.rules[].outcome` (studio) and `arc.rules[].outcome` (midigenesis_ws) take one of `pass`, `fail`,
`not_applicable`, `not_chosen`. `not_chosen`: an order-dependent rule that ran, on an album without a chosen order
(`order_profile` absent and `arc_template` the default); its `failures` and `detail` are shown and it is not counted in
`violations` or in the outcome. Export bundles never contain `not_chosen`.
