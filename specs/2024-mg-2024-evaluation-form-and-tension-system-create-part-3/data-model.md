# Data model: MG-2024

| Item | Type | Rule |
|------|------|------|
| `ComposeRequest::shareLabelMaterial` | bool, default false | opt-in; off = existing route |
| share plan | per section index: the earlier section index it shares with, or none | first earlier section with equal type, bars, energy, tension (both absent or equal), template part list |
| unshared reason | text | "length differs", "energy differs", "tension differs", "parts differ" |
| package key `shareLabelMaterial` | bool | written only when true; read with default false |
