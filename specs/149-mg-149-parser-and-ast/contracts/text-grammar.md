# MGL text grammar, version 1 (EBNF over MG-148 tokens)

> Superseded (MG-724): the authoritative generated grammar is `docs/mgl/grammar/mgl-1.ebnf` (JSON form
> `docs/mgl/grammar/mgl-1.grammar.json`, printed by `midigenesis mgl grammar`).

> Historical MG-149 contract. The complete current grammar (all lexer keywords) is [docs/mgl/grammar.md](../../../docs/mgl/grammar.md).

```text
document   = "MGL" Integer { [";"] statement } [";"] EOF ;
statement  = composition | ppq | pickup | tempo | key | meter | section | harmony | theme | track ;
composition= "COMPOSITION" String ;                       (singleton)
ppq        = "PPQ" Integer ;                              (singleton)
pickup     = "PICKUP" duration ;                          (singleton)
tempo      = "TEMPO" number [ "BPM" ] [ "AT" position ] ;
position   = "BAR" Integer [ "BEAT" beat ] ;
key        = "KEY" keyword_word ;                         (singleton; TONIC_MODE e.g. D_MINOR, F#_HARMONIC_MINOR)
meter      = "METER" Fraction(N/D only) [ "AT" "BAR" Integer ] ;
section    = "SECTION" name Integer ( "BARS" | "BAR" ) [ "{" { [";"] sitem } [";"] "}" ] ;
sitem      = "TYPE" word | "ENERGY" number | "TENSION" number | "HARMONY" name ;
harmony    = "HARMONY" [ Identifier ] "{" bars "}" ;      (default name "main")
bars       = elem { "|" elem } ;
elem       = chord { chord } | "[" bars "]" [ repeat ] ;  (repeat = Identifier x<N>, N >= 1; default 1)
theme      = "THEME" name [ "FROM" name ] "{" { [";"] titem } [";"] "}" ;
titem      = "MOTIF" ( pitch | "R" ) { pitch | "R" } | "RHYTHM" duration { duration } | "DEVELOPMENT" word ;
track      = "TRACK" name "{" { [";"] kitem } [";"] "}" ;
kitem      = "ENGINE" Identifier | "ROLE" word | "FOLLOW" ( "HARMONY" [ Identifier ] | "TRACK" name )
           | "REGISTER" pitch ".." pitch | "THEME" name | "VARIATION" number | "PARAM" Identifier "=" number
           | "SECTIONS" name { "," name } | "CHANNEL" Integer | "PROGRAM" Integer ;
name       = Identifier | Keyword ;      word = Identifier | Keyword (lowercased) ;
chord      = Identifier | Symbol ;       pitch = Identifier | Symbol ;   number = Integer | Decimal ;
duration   = Fraction (Duration::parse) ; beat = Integer | Fraction (parseBeat; no dots/tuplet) ;
```

Repeat groups nest at most 8 deep (`ParseLimits::maxDepth`); deeper groups are `mgl.parse.too_deep`
and skipped with an iterative bracket counter. Error recovery: statement errors resynchronize at the
next statement keyword or the first token on a later line at bracket depth 0; item errors at `;`, `}`,
an item keyword or a later line.

Singleton items in blocks (all except PARAM): duplicates are `mgl.parse.duplicate_item`.

Diagnostic codes: `mgl.parse.missing_header`, `mgl.parse.unsupported_version`,
`mgl.parse.unexpected_token`, `mgl.parse.expected` (message names what was expected),
`mgl.parse.duplicate_statement`, `mgl.parse.duplicate_item`, `mgl.parse.unclosed_block`,
`mgl.parse.too_deep`, `mgl.parse.bad_repeat`, `mgl.parse.bad_key`, `mgl.parse.bad_meter`,
`mgl.parse.bad_duration`, `mgl.parse.bad_beat`, `mgl.parse.bad_pitch`, `mgl.parse.bad_chord`,
`mgl.parse.bad_enum`, `mgl.parse.bad_identifier`, plus schema codes from the final re-validation and
all `mgl.lex.*` codes.

API (`include/midigenesis/mgl/parser.h`): `ParseResult parseText(std::string_view, const ParseLimits& = {})`,
`ParseResult parseAny(std::string_view, const ParseLimits& = {})` (JSON when first significant char is `{`).
