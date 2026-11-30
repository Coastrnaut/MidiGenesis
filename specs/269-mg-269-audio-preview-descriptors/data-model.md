# Data model: MG-269

Family `audio`, category arrangement (render-level property of the whole mix), version 1, kind descriptor.
Signal: 16-bit PCM clip (1 or 2 channels, 8000..192000 Hz); sample value = int16 / 32768; mono m[i] = mean of
the channels. Windows: W = floor(rate / 100) frames, consecutive, last shorter window included. Silent
window: RMS < 10^(-60/20). Seconds T = frames / rate. "Silent clip" = every window silent.

| id | raw | units | normalized | unknown when | overlap | confidence |
|---|---|---|---|---|---|---|
| audio.rms_dbfs | 20 log10 sqrt(mean m^2) | dBFS | (raw + 60) / 60 | invalid/empty clip, silent clip | shared-input: audio.crest_factor_db | min(1, T/10) |
| audio.peak_dbfs | 20 log10 max abs(sample) over all channel samples; -120 floor for 0 | dBFS | (raw + 60) / 60 | invalid/empty clip | shared-input: audio.clipping_ratio, audio.crest_factor_db | min(1, T/10) |
| audio.clipping_ratio | samples with abs(int16) >= 32767 / all samples | ratio | min(1, 100 x raw) | invalid/empty clip | shared-input: audio.peak_dbfs | min(1, T/10) |
| audio.crest_factor_db | 20 log10(max abs m / RMS(m)) | dB | raw / 20 | invalid/empty clip, silent clip | shared-input: audio.rms_dbfs, audio.peak_dbfs | min(1, T/10) |
| audio.silence_fraction | silent windows / windows | ratio | raw | invalid/empty clip | independent | min(1, T/10) |
| audio.transient_density | count of windows k with e_k >= 10^(-40/20), e_k >= 2 e_(k-1) (e_(-1) = 0), k - last >= 5; / T | per second | min(1, raw/10) | invalid/empty clip, silent clip | shared-input: audio.silence_fraction | min(1, T/10) |
| audio.spectral_centroid_hz | mean over full 1024-frame blocks with unwindowed RMS >= -60 dBFS of sum f_k X_k / sum X_k, X_k = abs(DFT of Hann-windowed block), k = 0..512, f_k = k rate / 1024 | Hz | raw / (rate / 2) | invalid/empty clip, no qualifying block | independent | min(1, blocks/20) |

Composition path: `previewPcm(c)` = render(c, {22050 Hz, tail 1 s, gain 0.25, limiter, mute/solo, max 600 s})
quantized with clamp(-1, 1) and round(x * 32767) (identical to `encodeWav16`). Render failure -> all seven
unknown with the renderer's error code. Explanations end with "render of instrument set midigenesis-osc-v1;
describes the preview audio (timbre, mix, limiter), not the composition".
