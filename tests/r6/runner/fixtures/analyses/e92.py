import _common


def analyze(ctx):
    if ctx.fallback_active:
        ctx.log(f"fallback analysis used for refused methods: {', '.join(ctx.methods_refused)}")
    return _common.contrast([0.4, 0.6, 0.3, 0.8, 0.5, 0.7, 0.2, 0.9, 0.45, 0.55], mde=0.9)
