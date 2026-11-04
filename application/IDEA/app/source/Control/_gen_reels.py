import random
random.seed(3985)

def scale(base, target):
    total = sum(base.values())
    counts = {s: base[s] * target // total for s in base}
    for s, c in base.items():
        if c > 0 and counts[s] == 0:
            counts[s] = 1
    diff = target - sum(counts.values())
    regs = [s for s in sorted(base) if s < 9]
    i = 0
    while diff > 0:
        counts[regs[i % len(regs)]] += 1
        diff -= 1
        i += 1
    while diff < 0:
        s = max(regs, key=lambda x: counts[x])
        if counts[s] <= 1:
            break
        counts[s] -= 1
        diff += 1
    assert sum(counts.values()) == target, (sum(counts.values()), target, counts)
    bag = []
    for s, c in counts.items():
        bag += [s] * c
    random.shuffle(bag)
    return bag

def blocks(symbols, length, block=8):
    assert length % block == 0
    n = length // block
    bags = []
    i = 0
    while len(bags) < n:
        bags.append(symbols[i % len(symbols)])
        i += 1
    random.shuffle(bags)
    out = []
    for s in bags:
        out += [s] * block
    return out

def emit(name, cols):
    lines = ['static const uint8_t %s[COL_MAX][ROLLTABEL_COL_MAX] = {' % name]
    for col in cols:
        body = ','.join(str(x) for x in col)
        lines.append('\t{%s},' % body)
    lines.append('};')
    return '\n'.join(lines)

b3985n = {0:4,1:4,2:4,3:4,4:4,5:4,6:4,7:4,8:3,9:3,10:1,13:2}
b3985f = {0:4,1:4,2:4,3:4,4:4,5:4,6:4,7:4,8:3,9:3,10:3}
b3986n = {0:4,1:4,2:4,3:4,4:4,5:4,6:4,7:4,8:3,9:3,10:1,11:2}
lens = {
    'n3985': [76, 84, 91, 73, 88],
    'f3985': [80, 69, 95, 77, 86],
    'n3986': [82, 74, 90, 67, 93],
    'f3986': [78, 80, 88, 72, 85],
}
parts = []
parts.append(emit('gMeiDuSha_3985_RollTable', [scale(b3985n, L) for L in lens['n3985']]))
parts.append(emit('gMeiDuSha_3985_Free_RollTable', [scale(b3985f, L) for L in lens['f3985']]))
parts.append(emit('gBoSaiDong_3986_RollTable', [scale(b3986n, L) for L in lens['n3986']]))
mid = [0, 4, 7, 8, 9]
free3986 = [
    scale({i: 4 for i in range(10)}, 78),
    blocks(mid, 80),
    blocks(mid, 88),
    blocks(mid, 72),
    scale({i: 4 for i in range(10)}, 85),
]
parts.append(emit('gBoSaiDong_3986_Free_RollTable', free3986))
text = '\n'.join(parts)
open(r'f:\Control\SlotStandAloneControl\cn\SlotStandAloneWestMyth\application\IDEA\app\source\Control\_gen_reels_out.txt', 'w', encoding='utf-8').write(text)
print('lens', lens)
print('rows', [len(scale(b3985n, L)) for L in lens['n3985']])
