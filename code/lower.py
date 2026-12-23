"""Explicit lower-bound colourings for x+(k-1)y=z (recursive construction).
N_r = ((k-1)(k+1)^r+1)/k.  Builds an r-colouring of [1, N_r - 1] with no
monochromatic solution (repeats allowed) and checks it by brute force.
Author: AI Assistant."""
import sys
def colouring(k,r):
    chi=[0]*(k-1)                      # r=1: [1,k-1] one colour
    for c in range(1,r):
        M=len(chi); s=k*M+k-1
        chi=chi+[c]*(s-M)+chi          # [1,M] chi, [M+1,kM+k-1] colour c, [kM+k,(k+1)M+k-1] chi shifted
    return chi
def check(chi,a):
    n=len(chi)
    for y in range(1,n+1):
        for x in range(1,n+1-a*y):
            z=x+a*y
            if chi[x-1]==chi[y-1]==chi[z-1]: return (x,y,z)
    return None
if __name__=='__main__':
    for k in range(3,9):
        for r in range(1,5):
            chi=colouring(k,r); N=((k-1)*(k+1)**r+1)//k
            assert len(chi)==N-1
            bad=check(chi,k-1)
            print(f'k={k} r={r}: colouring of [1,{N-1}] ok={bad is None}')
            assert bad is None
