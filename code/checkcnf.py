"""Independent audit of a CNF produced by enc.cnf_prec.
Soundness of 'UNSAT => every r-colouring of [1,n] has a monochromatic solution of x+a*y=z'
only needs: every clause of the file is satisfied by the assignment obtained from any good
colouring after renaming colours in order of first appearance.  We check that every clause
belongs to one of the allowed families below (built here from scratch).
Usage: checkcnf.py file.cnf n r a     Author: AI Assistant."""
import sys
f,n,r,a=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),int(sys.argv[4])
V=lambda i,c: (i-1)*r+c+1            # colour variable: i has colour c
M=lambda i,c: n*r+(i-1)*r+c+1        # colour c occurs in [1,i]
allowed=set()
for i in range(1,n+1):
    allowed.add(frozenset(V(i,c) for c in range(r)))                  # each number gets a colour
    for c in range(r):
        if i==1:
            allowed.add(frozenset([-M(1,c),V(1,c)])); allowed.add(frozenset([M(1,c),-V(1,c)]))
        else:
            allowed.add(frozenset([-M(i,c),M(i-1,c),V(i,c)]))            # M(i,c) -> M(i-1,c) or V(i,c)
            allowed.add(frozenset([M(i,c),-M(i-1,c)])); allowed.add(frozenset([M(i,c),-V(i,c)]))
        if c>0:
            allowed.add(frozenset([-V(1,c)]) if i==1 else frozenset([-V(i,c),M(i-1,c-1)]))  # precedence
mono=0
for y in range(1,n+1):
    for x in range(1,n+1):
        z=x+a*y
        if z>n: break
        for c in range(r): allowed.add(frozenset(-V(t,c) for t in (x,y,z))); mono+=1
cnt=0; bad=0
with open(f) as h:
    for line in h:
        if line[0] in 'cp': continue
        lits=list(map(int,line.split())); assert lits[-1]==0
        cnt+=1
        if frozenset(lits[:-1]) not in allowed: bad+=1; print('unexpected clause',lits)
print(f'{f}: {cnt} clauses, all in allowed families: {bad==0}')
sys.exit(1 if bad else 0)
