import _common


def analyze(ctx):
    res = _common.contrast([0.4, 0.6, 0.3, 0.8, 0.5, 0.7, 0.2, 0.9, 0.45, 0.55, 0.35, 0.65], mde=0.83)
    res["primary"]["holm_p"] = min(1.0, res["primary"]["p_raw"] * 3)
    return res
