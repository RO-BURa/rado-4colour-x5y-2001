"""Cube-and-conquer driver with per-cube DRAT -> LRAT verification. Author: AI Assistant.
usage: driver.py n r a cubes.json timeout workers   (needs code/drat2lrat and code/lratcheck compiled;
writes results.jsonl in the current directory and resumes from it)"""
import sys,json,subprocess,os,hashlib,time
from multiprocessing import Pool
n,r,a=int(sys.argv[1]),int(sys.argv[2]),int(sys.argv[3]); C=json.load(open(sys.argv[4])); T=int(sys.argv[5]); W=int(sys.argv[6])
CODE=os.path.dirname(os.path.abspath(__file__)); TMP=os.path.join(os.getcwd(),'tmp'); os.makedirs(TMP,exist_ok=True)
def children(cube,s=2):
    out=[[]]
    mx=max(int(c) for c in cube)
    res=[]
    def rec(cur,m):
        if len(cur)==len(cube)+s: res.append(''.join(map(str,cur))); return
        for c in range(min(m+2,r)):
            cur.append(c)
            L=len(cur); ok=True
            x=L  # number = L
            # mono triple with z = L (largest so far): x' + a*y = L
            for y in range(1,L):
                xx=L-a*y
                if xx>=1 and cur[xx-1]==cur[y-1]==cur[L-1]: ok=False;break
            if ok: rec(cur,max(m,c))
            cur.pop()
    rec([int(c) for c in cube],mx)
    return res
def work(cube):
    pre=f'{TMP}/c{cube}'
    t0=time.time()
    try:
        out=subprocess.run(['timeout',str(T),'python3',f'{CODE}/solve1.py',str(n),str(r),str(a),cube,pre],capture_output=True,text=True)
    except Exception as e:
        return (cube,'error',str(e))
    st=out.stdout.strip()
    if not st.startswith('UNSAT'):
        for ext in ('.cnf','.drat'):
            try: os.remove(pre+ext)
            except: pass
        return (cube,'timeout' if out.returncode==124 else 'other:'+st,round(time.time()-t0,1))
    h=hashlib.sha256(open(pre+'.drat','rb').read()).hexdigest()
    p=subprocess.run(f'{CODE}/drat2lrat {pre}.cnf {pre}.drat /dev/stdout 2>/dev/null | {CODE}/lratcheck {pre}.cnf /dev/stdin',shell=True,capture_output=True,text=True)
    ok='VERIFIED UNSAT' in p.stdout
    os.remove(pre+'.cnf'); os.remove(pre+'.drat')
    return (cube,'verified' if ok else 'CHECKFAIL:'+p.stdout+p.stderr,st.split()[1],round(time.time()-t0,1),h)
if __name__=='__main__':
    queue=[''.join(map(str,c)) for c in C['cubes']]
    done=set()
    if os.path.exists('results.jsonl'):
        for line in open('results.jsonl'):
            d=json.loads(line); done.add(d[0])
    timed=[]
    if os.path.exists('results.jsonl'):
        for line in open('results.jsonl'):
            d=json.loads(line)
            if d[1]=='timeout': timed.append(d[0])
    queue=[q for q in queue if q not in done]
    # re-add children of cubes that timed out in an earlier run (resume)
    pending=list(timed)
    while pending:
        t=pending.pop()
        for ch in children(t):
            if ch not in done: queue.append(ch)
    with open('results.jsonl','a') as R, Pool(W) as P:
        while queue:
            nxt=[]
            for res in P.imap_unordered(work,queue):
                R.write(json.dumps(res)+'\n'); R.flush()
                if res[1]=='timeout':
                    nxt+= children(res[0])
                elif res[1]!='verified':
                    print('PROBLEM',res,flush=True)
            print('round done; split into',len(nxt),flush=True)
            queue=nxt
    print('ALL DONE',flush=True)
