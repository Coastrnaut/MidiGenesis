# Data model: MG-2965
- RenderFingerprint: sha256 (64 lowercase hex), sampleRate, channels, frames.
- RenderEvidence: backend, optional SoundFontUse (name, sha256, licence), first, second, reproducible, reason.
- Rule: reproducible == (first.sha256 == second.sha256 && first.frames == second.frames).
