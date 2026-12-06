# Data model: MG-886

TempoPhrase {text: the matched span as written, value: the number read (double)}. tempoPhrasesNotUsed returns the
tempo-like phrases of the text in order when the text has no usable tempo (no phrase with a value in 20..300,
kMinBriefTempo..kMaxBriefTempo); when a usable tempo exists the plan uses it and the list is empty (spec Edge Cases).
