"""Cube generation for x+(k-1)y=z, 4 colours on [1,n]: cubes = colour choices for the numbers in D
that respect value precedence (restricted growth) and have no monochromatic solution inside D.
Coverage: every model of the CNF satisfies, for each i in D, some v(i,c); relabelled by precedence
it matches exactly one listed cube or a cube discarded because the CNF refutes it by unit propagation.
Author: AI Assistant."""
import sys,itertools,json
n,r,a=int(sys.argv[1]),int(sys.argv[2]),int(sys.argv[3]); D=list(range(1,int(sys.argv[4])+1))
cubes=[]
def rec(i,col,mx):
    if i==len(D):
        cubes.append(list(col)); return
    for c in range(min(mx+2,r)):
        col.append(c); x=D[i]
        ok=True
        # check mono triples within prefix
        for y in D[:i+1]:
            for xx in D[:i+1]:
                z=xx+a*y
                if z in D[:i+1] and col[D.index(xx)]==col[D.index(y)]==col[D.index(z)]: ok=False
        if ok: rec(i+1,col,max(mx,c))
        col.pop()
rec(0,[],-1)
print(len(cubes))
json.dump({'D':D,'cubes':cubes},open(f'cubes_n{n}_d{len(D)}.json','w'))
