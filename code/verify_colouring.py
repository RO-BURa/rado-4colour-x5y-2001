"""Check that a colouring file has no monochromatic solution of x + a*y = z.
Usage: python3 verify_colouring.py colourings/k3_r4_n170.txt 2
(x, y, z need not be distinct.)  Author: AI Assistant."""
import sys
lines = [l.strip() for l in open(sys.argv[1]) if l.strip() and not l.startswith('#')]
chi = [int(ch) for ch in lines[0]]
a = int(sys.argv[2])
n = len(chi)
bad = None
for y in range(1, n + 1):
    for x in range(1, n + 1 - a * y):
        z = x + a * y
        if chi[x - 1] == chi[y - 1] == chi[z - 1]:
            bad = (x, y, z)
            break
    if bad:
        break
print(f'{sys.argv[1]}: n = {n}, colours = {len(set(chi))}, a = {a}:',
      'no monochromatic solution' if bad is None else f'monochromatic solution {bad}')
sys.exit(0 if bad is None else 1)
