import _common


def analyze(ctx):
    res = _common.contrast([0.1, -0.2, 0.05, -0.05, 0.15, -0.1, 0.02, -0.12], mde=0.9)
    del res["primary"]["mde"]
    return res
