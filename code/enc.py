import sys
def triples(n,a=2):
    T=set()
    for x in range(1,n+1):
        for y in range(1,n+1):
            z=x+a*y
            if z>n: break
            T.add((x,y,z))
    return sorted(T)
def var(i,c,r): return (i-1)*r+c+1
def cnf(n,r,a=2,sb=True):
    cl=[]
    for i in range(1,n+1):
        cl.append([var(i,c,r) for c in range(r)])
    for (x,y,z) in triples(n,a):
        s=sorted(set((x,y,z)))
        for c in range(r):
            cl.append([-var(i,c,r) for i in s])
    if sb:
        cl.append([var(1,0,r)])
    return cl

def cnf_prec(n,r,a=2):
    """value-precedence symmetry breaking: colour c>0 may appear at i only if colour c-1 appeared before i."""
    cl=cnf(n,r,a,sb=False)
    base=n*r
    def m(i,c): return base+(i-1)*r+c+1   # m(i,c): colour c used on [1,i]
    for i in range(1,n+1):
        for c in range(r):
            # m(i,c) <-> m(i-1,c) or v(i,c)
            if i==1:
                cl.append([-m(i,c),var(i,c,r)]); cl.append([m(i,c),-var(i,c,r)])
            else:
                cl.append([-m(i,c),m(i-1,c),var(i,c,r)])
                cl.append([m(i,c),-m(i-1,c)]); cl.append([m(i,c),-var(i,c,r)])
            if c>0:
                if i==1: cl.append([-var(i,c,r)])
                else: cl.append([-var(i,c,r),m(i-1,c-1)])
    return cl
