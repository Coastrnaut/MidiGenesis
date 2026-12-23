"""Row 14: a first table of style tags for every strategy, from two texts of main: the strategy catalogue and the genre profiles.
Run in the repository: python -I -X utf8 style_tags.py [--selftest] > style-tags.tsv
A tag comes from a genre word in the id, name or text, or from HAND (read by a person or agent, with the reason).
Which genre profiles pick the strategy is listed beside it. It gives no tag: a genre can pick a neutral strategy."""
import re, subprocess, sys

REF = 'c5a5429958'
WORDS = {  # genre word -> tag
    'jazz': 'jazz', 'bebop': 'jazz', 'bossa': 'latin', 'samba': 'latin', 'clave': 'latin', 'tresillo': 'latin', 'salsa': 'latin',
    'cumbia': 'latin', 'montuno': 'latin', 'tango': 'latin', 'reggae': 'reggae', 'dub': 'reggae', 'ska': 'reggae', 'blues': 'blues',
    'boogie': 'blues', 'rock': 'rock', 'metal': 'metal', 'punk': 'rock', 'funk': 'funk', 'disco': 'disco', 'house': 'house',
    'techno': 'techno', 'trance': 'trance', 'trap': 'trap', 'drill': 'trap', 'hip-hop': 'hip-hop', 'hip hop': 'hip-hop',
    'lo-fi': 'hip-hop', 'gospel': 'gospel', 'country': 'country', 'folk': 'folk', 'waltz': 'waltz', 'march': 'march',
    'alberti': 'classical', 'baroque': 'classical', 'ragtime': 'jazz', 'stride': 'jazz', 'afrobeat': 'afrobeat', 'gamelan': 'gamelan',
    'flamenco': 'flamenco', 'serial': 'serial', 'twelve-tone': 'serial', 'minimalis': 'minimalism', 'ambient': 'ambient',
    'swing': 'jazz', 'walking': 'jazz', 'fugue': 'classical', 'chorale': 'classical', 'breakbeat': 'breakbeat'}

HAND = {  # strategy -> (tag, reason)
    'pc_brush_accents': ('jazz', 'brushes and a ride on the beat; the complaint of RP-721 names it'),
    'drums_four_on_floor': ('dance', 'kick on every beat'),
    'drums_broken_beat': ('dance', 'picked by two-step garage, a club style'),
    'drums_half_time': ('neutral', 'half time is used in many styles'),
    'drums_ambient_pulse': ('neutral', 'the word misleads: jazz profiles pick it and no ambient profile does'),
    'ambient_texture': ('neutral', 'a held texture; also picked by drum and bass and film music'),
    'gv_swing_curve': ('neutral', 'swing is a feel of several styles'),
    'groove_swing_riff': ('neutral', 'swing is a feel of several styles'),
    'bass_walking': ('jazz', 'word "walking"; baroque fugue picks it too, so a warning must be mild'),
}


def show(path):
    return subprocess.run(['git', 'show', f'{REF}:{path}'], capture_output=True, check=True).stdout.decode('utf8')


def catalogue(text):
    rows, last = {}, None
    for line in text.splitlines():
        c = [x.strip() for x in line.strip().strip('|').split('|')]
        if re.match(r'\| \d+ \| `', line):
            last = c[1].strip('`')
            rows[last] = {'name': c[2], 'category': c[4], 'roles': c[5], 'source': c[7], 'text': ''}
        elif last and line.startswith('|  |  |'):
            rows[last]['text'] = c[2] if len(c) > 2 else ''
    return rows


def profiles(*texts):
    """strategy id -> set of genres whose profile picks it"""
    use = {}
    for text in texts:
        for part in re.split(r'(?=make\(\{"|\{"(?=[a-z_]+", "[A-Z]))', text):
            head = re.match(r'(?:make\()?\{"([a-z0-9_]+)", "', part)
            if head:
                for engine in re.findall(r'\{T(?:rackRole)?::\w+, "([a-z0-9_]+)"', part):
                    use.setdefault(engine, set()).add(head.group(1))
    return use


def words(row, ident):
    text = ' '.join([ident.replace('_', ' '), row['name'], row['text']]).lower()
    return sorted({t for w, t in WORDS.items() if re.search(r'\b' + re.escape(w), text)})


def main():
    if '--selftest' in sys.argv:
        r = {'name': 'Walking bass', 'text': '', 'source': ''}
        assert words(r, 'x') == ['jazz'] and words({'name': 'Arch', 'text': 'plain line', 'source': ''}, 'arch') == []
        assert set(HAND) <= set(catalogue(show('tests/resources/generated/reference/catalog/strategies.md'))), 'HAND names an unknown strategy'
        assert words({'name': 'Dubious', 'text': '', 'source': ''}, 'x') == ['reggae'], 'known weakness: word starts only'
        assert profiles('make({"a_b", "A", {{T::Bass, "e1", "", 0}}}) make({"c", "C", {{T::Bass, "e1", "", 0}}})')['e1'] == {'a_b', 'c'}
        print('selftest ok'); return
    cat = catalogue(show('tests/resources/generated/reference/catalog/strategies.md'))
    use = profiles(show('src/generators/genre_profiles.cpp'), show('src/generators/song.cpp'))
    print('strategy\tcategory\tgenre_words\tprofiles_that_pick_it\tproposed_tag\tbasis')
    for ident, row in cat.items():
        w, p = words(row, ident), sorted(use.get(ident, ()))
        tag, basis = HAND.get(ident) or ((','.join(w), 'genre word') if w else ('neutral', 'no genre word'))
        print('\t'.join([ident, row['category'], ','.join(w), ','.join(p), tag, basis]))
    missing = sorted(set(use) - set(cat))
    print(f'strategies {len(cat)}; picked by a profile {len(set(use) & set(cat))}; picked but not in the catalogue: {missing}', file=sys.stderr)


main()
