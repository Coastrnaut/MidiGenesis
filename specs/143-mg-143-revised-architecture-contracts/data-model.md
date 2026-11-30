# Data model: MG-143
`dependency-rules.json`: {schema "midigenesis.dependency-rules", version 1,
 layers: {name: {paths: [...], targets: [...]}},
 include_rules: [{id, layer, forbid: [regex], adr}],
 link_rules: [{id, targets: [...], forbid: [regex], transitive: bool, adr}]}
