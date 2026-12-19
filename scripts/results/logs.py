"""The test logs: the test server stores them gzipped (local/work/autotest_*.csv.gz, since 2026-10-23: a log is ~7 times
smaller so), the player's own (play_*.csv) and a game's running log stay plain - the scripts read both through these."""
import glob, gzip, os


def open_log(path, encoding=None, errors='replace', newline=None):
    """a log as text, gzipped or not (the arguments as open()'s)"""
    if path.endswith('.gz'):
        return gzip.open(path, 'rt', encoding=encoding, errors=errors, newline=newline)
    return open(path, encoding=encoding, errors=errors, newline=newline)


def read_log(path, **kw):
    with open_log(path, **kw) as f:
        return f.read()


def variant_players(text):
    """the players of a '# variant: players ...' line: numbers joined by + (2+4; since 2026-12-18, base/players.h), before
    that a digit each (24). Read as digits, 2+4 was P2 alone and P4 counted with the others until 2026-12-19"""
    if '+' in text or len(text) < 2 or int(text) in range(10, 17):
        return {int(x) for x in text.split('+') if x}
    return {int(c) for c in text}


def log_paths(args):
    """the logs args name: a file as it is (x.csv: x.csv.gz when only that is there), a pattern (* ?) its matches in
    name order - one ending in .csv its .csv.gz too, so the patterns of the usage lines find both"""
    out = []
    for a in args:
        if not any(c in a for c in '*?'):
            out.append(a + '.gz' if not os.path.exists(a) and os.path.exists(a + '.gz') else a)
            continue
        out += sorted(set(glob.glob(a) + (glob.glob(a + '.gz') if a.endswith('.csv') else [])))
    return out
