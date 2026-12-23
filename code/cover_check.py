"""Independent coverage check for the cube split.
Argument: for a model M of the base CNF let S_i = {c : v(i,c) true}.  Choosing c_i = max S_i gives a
restricted-growth tuple (precedence clause: c in S_i, c>0  =>  c-1 in S_j for some j<i), and it has no
monochromatic x+a*y=z inside 1..d (else M violates that clause).  So it suffices that the cube list
contains every restricted-growth, mono-free tuple of length d (and, for a cube that was split, that its
children are exactly all such extensions).  This script enumerates them by brute force and compares.
usage: cover_check.py results.jsonl d a r     Author: AI Assistant."""
import sys,json,itertools
res,d,a,r=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),int(sys.argv[4])
def good(t):
    m=-1
    for c in t:
        if c>m+1: return False
        m=max(m,c)
    L=len(t)
    for y in range(1,L+1):
        for x in range(1,L+1-a*y):
            z=x+a*y
            if t[x-1]==t[y-1]==t[z-1]: return False
    return True
status={}
for line in open(res):
    e=json.loads(line); status[e[0]]=e[1]
def covered(prefix):
    """prefix is covered if verified, or timed out and all good children (len+2) are covered"""
    s=status.get(prefix)
    if s=='verified': return True
    if s=='timeout':
        kids=[prefix+''.join(map(str,ext)) for ext in itertools.product(range(r),repeat=2) if good(tuple(map(int,prefix))+ext)]
        return all(covered(k) for k in kids)
    return False
top=[''.join(map(str,t)) for t in itertools.product(range(r),repeat=d) if good(t)]
miss=[t for t in top if not covered(t)]
print('good tuples of length',d,':',len(top),' not covered:',len(miss))
print('verified leaves:',sum(1 for v in status.values() if v=='verified'),' timeouts (split):',sum(1 for v in status.values() if v=='timeout'),' other:',sum(1 for v in status.values() if v not in('verified','timeout')))
sys.exit(1 if miss else 0)
