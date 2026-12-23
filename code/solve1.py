"""Solve one cube: CNF + unit clauses, write DIMACS + binary DRAT. usage: solve1.py n r a cubestr out_prefix
Author: AI Assistant."""
import sys,time
import os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from enc import cnf_prec
import pysolvers
from pysat._utils import MainThread
n,r,a,cube,out=int(sys.argv[1]),int(sys.argv[2]),int(sys.argv[3]),sys.argv[4],sys.argv[5]
F=cnf_prec(n,r,a)+[[ (i)*r+int(c)+1 ] for i,c in enumerate(cube)]
nv=max(abs(l) for c in F for l in c)
with open(out+'.cnf','w') as f:
    f.write(f'p cnf {nv} {len(F)}\n')
    for c in F: f.write(' '.join(map(str,c))+' 0\n')
pf=open(out+'.drat','w+b')
h=pysolvers.cadical195_new(); pp=pysolvers.cadical195_tracepr(h,pf)
for c in F: pysolvers.cadical195_add_cl(h,c)
t=time.time(); res=pysolvers.cadical195_solve(h,[],int(MainThread.check()))
pysolvers.flushpr(pp); pysolvers.cadical195_del(h,pf); pf.close()
print('SAT' if res else 'UNSAT', round(time.time()-t,2))
