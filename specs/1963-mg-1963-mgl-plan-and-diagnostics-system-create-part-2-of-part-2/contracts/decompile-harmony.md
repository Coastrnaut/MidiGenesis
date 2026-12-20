# Contract: decompiled harmony bars

- Equal split: unchanged (`F G`).
- Unequal, contiguous, N <= 16: N symbols, each repeated over its parts (`C C C G` for 3+1 beats in 4/4).
- Gap, more than 16 parts, or a bar not divisible into N whole ticks: harmony dropped with `mgl.decompile.chord`.
