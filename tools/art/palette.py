"""The colours of Layer 2 in the game: ramps of 8 from dark to light.

A colour is three digits of 0 to 7: red, green, blue."""
CLEAR = 227
RAMPS = {
    #          0      1      2      3      4      5      6      7
    'grey':  (0o000, 0o111, 0o222, 0o333, 0o444, 0o555, 0o666, 0o777),
    'road':  (0o001, 0o011, 0o012, 0o112, 0o123, 0o124, 0o235, 0o346),
    'earth': (0o000, 0o001, 0o101, 0o102, 0o112, 0o213, 0o223, 0o334),
    'steel': (0o011, 0o112, 0o123, 0o234, 0o345, 0o456, 0o567, 0o777),
    'red':   (0o100, 0o200, 0o300, 0o400, 0o510, 0o610, 0o731, 0o763),
    'gold':  (0o110, 0o210, 0o320, 0o430, 0o540, 0o650, 0o761, 0o774),
    'cyan':  (0o011, 0o022, 0o033, 0o144, 0o155, 0o266, 0o477, 0o677),
    'green': (0o010, 0o020, 0o030, 0o141, 0o151, 0o261, 0o472, 0o675),
    'pink':  (0o101, 0o202, 0o303, 0o404, 0o515, 0o616, 0o737, 0o757),
    'ice':   (0o112, 0o124, 0o235, 0o346, 0o356, 0o467, 0o567, 0o777),
    'blue':  (0o001, 0o002, 0o003, 0o014, 0o025, 0o136, 0o247, 0o467),
    'amber': (0o100, 0o210, 0o310, 0o420, 0o520, 0o631, 0o742, 0o764),
}
FIRST = {name: 8 * n for n, name in enumerate(RAMPS)}


def rgb(c):
    return tuple(((c >> s) & 7) * 255 // 7 for s in (6, 3, 0))


def colours():
    """256 colours as red, green, blue."""
    out = [(0, 0, 0)] * 256
    for name, ramp in RAMPS.items():
        for n, c in enumerate(ramp):
            out[FIRST[name] + n] = rgb(c)
    out[CLEAR] = (255, 0, 255)
    return out


def ix(name, level):
    return FIRST[name] + max(0, min(7, int(level)))
