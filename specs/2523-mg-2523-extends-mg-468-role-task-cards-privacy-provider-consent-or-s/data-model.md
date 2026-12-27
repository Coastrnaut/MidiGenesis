# Data model: MG-2523
TaskCard (MG-468) + `std::optional<std::string> profileName` (label, or "<kind>, model <model>", cut to 60 chars with an
ellipsis) and `std::optional<bool> profileConfigured` (false when the id is not in the registry). Both absent when no
registry is passed or the task is offline. providerText: "<name> (<kind>, model <model>), profile <id>" (the bracket is left out when the name is the kind and model) |
"profile <id> is not configured on this computer" | MG-468 text.
