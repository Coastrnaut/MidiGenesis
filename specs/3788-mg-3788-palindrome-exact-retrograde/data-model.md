# Data model: MG-3788

- **exact_retrograde** (parameter of `ra_reversible_palindrome`): whole number 0..1, default 0, opt-in.
- **Mirror of a note** (offsets from the span start, span = spanEnd - spanStart): start s, length d -> start
  span - s - d, same length, pitch, velocity.
- **First half**: notes with 2s + d <= span; a note with 2s + d == span is its own mirror.
