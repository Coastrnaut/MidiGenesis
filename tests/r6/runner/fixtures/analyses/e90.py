import _common


def analyze(ctx):
    diffs = [0.1, -0.2, 0.05, -0.05, 0.15, -0.1, 0.02, -0.12, 0.08, -0.03, 0.04, -0.09]
    return _common.contrast(diffs, mde=0.83)
