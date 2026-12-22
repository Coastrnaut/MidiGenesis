# Data model: MG-3474

## SurfaceText
name (desktop_transcript | cli_transcript | consent_preview, or a planted name), text (everything the surface stores or shows),
freeText (the part compared with the shared result).

## PlantedValue
kind (key | email | path | personal | session_secret), value (built at run time, at least 8 characters).

## Parity result (Json)
{surfaces: [{name, leaked: [kind...], equals_shared}], leaking: [name...], all_equal}.
A surface leaks a value when its text contains the value byte for byte.
