#!/usr/bin/env python3
"""Writes tools/map/map.json and gfx/pictures.json: what is where on the tape."""
import json
import os

from orig import DATA, MEM, ROOT, SRC

ITEMS = []
GAME = [(0x5B00, 39000, 8905), (0xF358, 176, 47909)]


def word(a):
    return MEM[a] | MEM[a + 1] << 8


def item(name, what, start, length, **more):
    """An item at an address of the running game."""
    pieces = []
    for a, size, offset in GAME:
        first, last = max(a, start), min(a + size, start + length)
        if first < last:
            pieces.append({'file': 1, 'offset': offset + first - a, 'length': last - first})
    assert sum(p['length'] for p in pieces) == length, name
    ITEMS.append(dict({'id': name, 'kind': what, 'pieces': pieces, 'address': '0x%04X' % start}, **more))


def raw(name, what, offset, length, **more):
    ITEMS.append(dict({'id': name, 'kind': what, 'pieces': [{'file': 1, 'offset': offset, 'length': length}]}, **more))


def tape():
    at, n = 0, 0
    names = ('basic_header', 'basic', 'loader_header', 'loader', 'zone_block', 'loading', 'game1', 'game2')
    while at < len(DATA):
        size = word_of(at)
        raw('tape/%s_start' % names[n], 'tape', at, 3)
        if n in (0, 2):
            raw('tape/' + names[n], 'tape header', at + 3, size - 2)
        elif n < 5 and n != 5:
            raw('tape/' + names[n], 'loader', at + 3, size - 2)
        elif n == 5:
            raw('loading/screen', 'screen', at + 3, size - 2, width_bytes=32, height=192)
        raw('tape/%s_end' % names[n], 'tape', at + 1 + size, 1)
        at += 2 + size
        n += 1


def word_of(at):
    return DATA[at] | DATA[at + 1] << 8


def things():
    """The pictures that the table of frames points at, and the one that it does not."""
    out = sorted({word(a) for a in range(0x8500, 0x8600, 2)})
    return out


def main():
    tape()
    item('text/font', 'font', 0x5B00, 255, width_bytes=1, height=5, count=51, used_by='print; 7 rows on the screen, the first and the last are 0x7F')
    item('text/font_end', 'unknown', 0x5BFF, 1)
    item('road/strips', 'table', 0x5C00, 0x5D0, used_by='zone picture; 124 strips of 12 characters')
    item('road/zones', 'table', 0x61D0, 0x630, used_by='zone picture; 33 zones of 48 strips')
    item('tiles/low', 'bitmap', 0x6800, 1024, width_bytes=1, height=1024, used_by='road/strips, characters 0 to 127')
    item('tiles/high', 'bitmap', 0x6C00, 688, width_bytes=1, height=688, used_by='road/strips, characters 128 to 213')
    item('road/no_tiles', 'zero', 0x6EB0, 0x150)
    item('road/colours', 'attributes', 0x7000, 256, used_by='zone picture, one for each character')
    item('rules/things', 'table', 0x7100, 0xF00, used_by='240 records of 16 bytes, in 32 zones')
    item('rules/player', 'table', 0x8000, 16, used_by='start: the record of the player')
    item('rules/left_over', 'work', 0x8010, 0x3F0, used_by='records and lists that the game writes before it reads them')
    item('rules/steps', 'table', 0x8400, 256, used_by='move: 8 bytes for each speed and direction')
    item('rules/frames', 'table', 0x8500, 256, used_by='plot: addresses of pictures')
    item('rules/meetings', 'table', 0x8600, 0xF2, used_by='move: routines for a type that meets a type')
    item('rules/state1', 'work', 0x86F2, 14)
    item('rules/rows', 'table', 0x8700, 0x7F, used_by='copy: what part of each row changed')
    item('rules/types', 'table', 0x877F, 44, used_by='zones: the first picture and the row of meetings of each type')
    code = [('start', 0x87AB, 0x87E9), ('main', 0x885A, 0x89D9), ('zones', 0x89D9, 0x8ADE), ('shuffle', 0x8AE0, 0x8C42),
            ('picture', 0x8C42, 0x8CB3), ('picture2', 0x8CB8, 0x8EB4), ('erase', 0x8EB4, 0x8EEA), ('plot', 0x8EEA, 0x913D),
            ('copy', 0x913D, 0x91B1), ('sound', 0x91B2, 0x9246), ('near', 0x9246, 0x9292), ('move', 0x9292, 0x9458),
            ('move2', 0x945B, 0x96C2), ('meet', 0x96C4, 0x9A31), ('controls', 0x9A50, 0x9BEE), ('counters', 0x9BEE, 0x9C66),
            ('random', 0x9C66, 0x9C83), ('new_game', 0x9C89, 0x9D3A), ('score', 0x9D3C, 0x9DA7), ('pads', 0x9DEE, 0x9EFE),
            ('ending', 0x9F00, 0xA2B9), ('complex', 0xA2BB, 0xA301), ('menu', 0xA366, 0xA510), ('panel', 0xA5C1, 0xA646),
            ('logo', 0xA647, 0xA6CA), ('wipe', 0xA6EA, 0xA8FF), ('ready', 0xA91E, 0xAA49), ('shuffle2', 0xAA65, 0xAB26),
            ('complex2', 0xAB34, 0xAC0D), ('print', 0xAC97, 0xACF7), ('print2', 0xACF9, 0xAD87), ('title', 0xAE53, 0xAF2E),
            ('noise', 0xAFC9, 0xAFE6)]
    for name, a, b in code:
        item('code/' + name, 'code', a, b - a)
    tables = [('rules/blob_ways', 0x87E9, 16, 'move: two masks for each of 8 ways'), ('rules/state2', 0x87F9, 0x51, ''),
              ('rules/slides', 0x884A, 16, 'meet: how the Terratron slides'), ('rules/damage', 0x9A34, 5, 'meet: energy, by the type'),
              ('rules/points', 0x9A39, 4, 'meet: tens of points, by the type'), ('panel/diamonds', 0x9A3F, 16, 'the parts of the Terratron, empty and full'),
              ('panel/digits', 0x9DB5, 55, 'score: 11 pictures of 5 rows, the first with nothing on it'),
              ('scene/blocks', 0xA301, 0x4D, 'complex: where the parts of the towers go'), ('scene/tiles', 0xA34E, 24, 'complex'),
              ('text/menu', 0xA510, 175, 'menu'), ('text/logo', 0xA6CA, 32, 'logo: 8 rows of 32 bits, a pad for each'),
              ('text/ready', 0xAA49, 28, 'not used'), ('scene/edges', 0xAC0D, 80, 'complex: columns to draw'),
              ('scene/columns', 0xAC5F, 56, 'complex'), ('text/messages', 0xAD87, 204, 'print2: 12 messages'),
              ('text/ending', 0xAF30, 0x62, 'ending'), ('text/ending2', 0xAF92, 0x37, 'ending')]
    for name, a, n, used in tables:
        item(name, 'work' if not used else 'texts' if name.startswith('text/') and name != 'text/logo' else 'table', a, n, used_by=used)
    for a, n in ((0x885A, 0), (0x8ADE, 2), (0x8CB3, 5), (0x91B1, 1), (0x9458, 3), (0x96C2, 2), (0x9A31, 3), (0x9A3D, 2), (0x9A4F, 1),
                 (0x9C83, 6), (0x9D3A, 2), (0x9DA7, 14), (0x9DEC, 2), (0x9EFE, 2), (0xA2B9, 2), (0xA5BF, 2), (0xA646, 1), (0xA8FF, 31),
                 (0xAB26, 14), (0xACF7, 2), (0xAF2E, 2)):
        if n:
            item('work/w%04x' % a, 'work', a, n)
    item('scene/towers', 'bitmap', 0xB000, 0x2D0, width_bytes=6, height=120, used_by='scene/blocks')
    item('scene/half_towers', 'bitmap', 0xB2D0, 0x120, width_bytes=3, height=96, used_by='scene/blocks')
    item('panel/title', 'work', 0xB3F2, 60, used_by='the title of the box in the middle, kept while a message shows')
    item('panel/panel', 'packed', 0xB42E, 0x282, used_by='panel: 35 rows of 32 bytes from row 151')
    all_ = things()
    for a in all_ + [0xB8F0]:
        item('thing/x%04x' % a, 'bitmap', a, 144, width_bytes=6, height=24, rows='bottom-up',
             used_by='rules/frames' if a in all_ else 'nothing', masked='3 bytes of mask, then 3 of pixels')
    item('work/wd900', 'zero', 0xD900, 5)
    item('report/screen', 'screen', 0xD905, 6912, width_bytes=32, height=192, used_by='start')
    item('work/wf405', 'zero', 0xF405, 3)
    ITEMS.sort(key=lambda i: i['pieces'][0]['offset'])
    with open(os.path.join(ROOT, 'tools', 'map', 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(json.dumps(i) for i in ITEMS) + '\n]\n')

    pictures = []
    for i in ITEMS:
        group = i['id'].split('/')[0]
        if group in ('thing', 'tiles', 'report') and i.get('used_by') != 'nothing':
            p = {'id': i['id'], 'region': 'game', 'address': i['address'], 'kind': i['kind'], 'width_bytes': i['width_bytes'], 'height': i['height'],
                 'sets': [{'thing': 'things', 'tiles': 'road', 'report': 'report'}[group]]}
            if i.get('rows'):
                p['rows'] = i['rows']
            pictures.append(p)
    data = [{'id': i['id'].replace('/', '_'), 'region': 'game', 'address': i['address'], 'length': sum(p['length'] for p in i['pieces'])}
            for i in ITEMS if i['kind'] in ('table', 'texts', 'font', 'attributes', 'packed') or i['id'] in ('scene/towers', 'scene/half_towers')]
    tables = {
        'regions': [{'name': 'game', 'page': 48, 'first': '0x5B00', 'pieces': [{'file': 1, 'offset': o, 'length': n} for _, n, o in GAME]}],
        'groups': [{'name': 'game', 'region': 'game', 'page': 53, 'pages': 17, 'pictures': ['thing', 'tiles', 'report']}],
        'sets': [{'name': n, 'first': 0, 'count': 256} for n in ('things', 'road', 'report')],
        'pictures': pictures, 'data': data}
    with open(os.path.join(ROOT, 'gfx', 'pictures.json'), 'w') as f:
        f.write('{\n')
        f.write(',\n'.join(' "%s": [\n  %s\n ]' % (k, ',\n  '.join(json.dumps(x) for x in v)) for k, v in tables.items()))
        f.write('\n}\n')
    assert all(SRC[int(i['address'], 16)] == i['pieces'][0]['offset'] for i in ITEMS if 'address' in i)


if __name__ == '__main__':
    main()
