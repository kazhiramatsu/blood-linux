# hot.py ADDRESSES CODE BASE: where in translated code the time goes. ADDRESSES: a sampled address per line.
import collections, re, struct, subprocess, sys
code = open(sys.argv[2], 'rb').read(); base = int(sys.argv[3], 16)
h = collections.Counter(int(l.strip(), 16) for l in open(sys.argv[1]) if l.strip())
total = sum(h.values()); inside = {a - base: n for a, n in h.items() if base <= a < base + len(code)}
print('samples %d, in translated code %.1f%%, in its common part %.1f%%' % (total, 100 * sum(inside.values()) / total, 100 * sum(n for a, n in inside.items() if a < 0x240) / total))
text = {}
for l in subprocess.run(['objdump', '-D', '-b', 'binary', '-maarch64', sys.argv[2]], capture_output=True, text=True).stdout.splitlines():
    m = re.match(r'\s*([0-9a-f]+):\t[0-9a-f]+ \t(.*)', l)
    if m: text[int(m[1], 16)] = m[2].replace('\t', ' ')
kinds = collections.Counter()
for a, n in inside.items(): kinds[text.get(a, '?').split(' ')[0]] += n
print('by instruction:', ', '.join('%s %.1f%%' % (k, 100 * n / total) for k, n in kinds.most_common(24)))
# Runs of 32 instructions with the most samples.
runs = collections.Counter()
for a, n in inside.items(): runs[a // 128] += n
for r, n in runs.most_common(9):
    print('-- %x: %.1f%%' % (r * 128, 100 * n / total))
    for a in range(r * 128, r * 128 + 128, 4): print('  %5.2f%%  %x  %s' % (100 * inside.get(a, 0) / total, a, text.get(a, '?')))
