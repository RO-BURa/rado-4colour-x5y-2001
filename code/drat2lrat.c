/* drat2lrat.c -- forward DRAT checker that emits an LRAT proof.
 * Usage: drat2lrat formula.cnf proof.drat out.lrat
 * Proof may be binary DRAT (as written by CaDiCaL) or text DRAT (auto-detected).
 * Every lemma is checked to be RUP w.r.t. the current clause database (RAT is
 * not supported; any non-RUP lemma aborts).  Deletions of clauses that are
 * currently reasons of top-level literals are ignored (sound: keeping clauses
 * never makes a RUP check unsound).  The output LRAT file can be re-checked by
 * the independent program lratcheck.c.
 * Author: AI Assistant.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

typedef struct { int *a; int n, cap; } vec;
static void vpush(vec *v, int x){ if(v->n==v->cap){ v->cap=v->cap?2*v->cap:4; v->a=realloc(v->a,sizeof(int)*v->cap);} v->a[v->n++]=x; }

/* clause store */
static int **cls; static int *clen; static char *cdel; static long ncl=0, capcl=0;
static int nvars;
static vec *watch;          /* indexed by literal code: 2*v + (lit<0) */
static signed char *val;    /* per literal code: 1 true, -1 false, 0 unassigned */
static int *reason;         /* per var: clause id, 0 = assumption */
static int *tpos;           /* per var: trail position */
static int *trail; static int tn=0, qhead=0;
static int *mark; static int *inlem;

static inline int lc(int l){ return l>0 ? 2*l : 2*(-l)+1; }
static inline int neg(int c){ return c^1; }

static long addclause(int *lits, int n){
  if(ncl+1>=capcl){ capcl=capcl?2*capcl:1<<16; cls=realloc(cls,sizeof(int*)*capcl); clen=realloc(clen,sizeof(int)*capcl); cdel=realloc(cdel,capcl); }
  long id=++ncl; cls[id]=malloc(sizeof(int)*(n?n:1)); memcpy(cls[id],lits,sizeof(int)*n); clen[id]=n; cdel[id]=0;
  return id;
}

/* hash table: sorted clause -> list of ids */
typedef struct hnode { uint64_t h; long id; struct hnode *next; } hnode;
static hnode **ht; static uint64_t hsize=1<<22;
static uint64_t chash(int *l, int n){ uint64_t s=0,x=0,p=1; for(int i=0;i<n;i++){ uint64_t c=(uint64_t)(uint32_t)lc(l[i]); s+=c*0x9E3779B97F4A7C15ULL; x^=c*0xC2B2AE3D27D4EB4FULL; p*= (c|1);} return s^(x<<1)^p; }
static int cmpint(const void*a,const void*b){ return (*(int*)a)-(*(int*)b); }
static void hins(long id){ int n=clen[id]; int *t=malloc(sizeof(int)*(n?n:1)); memcpy(t,cls[id],sizeof(int)*n); qsort(t,n,sizeof(int),cmpint); uint64_t h=chash(t,n); free(t); hnode *e=malloc(sizeof(hnode)); e->h=h; e->id=id; e->next=ht[h&(hsize-1)]; ht[h&(hsize-1)]=e; }
static long hfind_remove(int *l, int n){
  int *t=malloc(sizeof(int)*(n?n:1)); memcpy(t,l,sizeof(int)*n); qsort(t,n,sizeof(int),cmpint); uint64_t h=chash(t,n);
  hnode **pp=&ht[h&(hsize-1)];
  while(*pp){ hnode *e=*pp; if(e->h==h && clen[e->id]==n){ int *u=malloc(sizeof(int)*(n?n:1)); memcpy(u,cls[e->id],sizeof(int)*n); qsort(u,n,sizeof(int),cmpint); int eq=!memcmp(t,u,sizeof(int)*n); free(u); if(eq){ long id=e->id; *pp=e->next; free(e); free(t); return id; } } pp=&e->next; }
  free(t); return 0;
}

static void assign(int l, int r){ int c=lc(l); val[c]=1; val[neg(c)]=-1; int v=abs(l); reason[v]=r; tpos[v]=tn; trail[tn++]=l; }
static void unassign_to(int k){ while(tn>k){ int l=trail[--tn]; val[lc(l)]=0; val[neg(lc(l))]=0; } if(qhead>tn) qhead=tn; }

static void attach(long id){ int n=clen[id]; if(n>=2){ vpush(&watch[lc(cls[id][0])],(int)id); vpush(&watch[lc(cls[id][0])],cls[id][1]); vpush(&watch[lc(cls[id][1])],(int)id); vpush(&watch[lc(cls[id][1])],cls[id][0]);} }

/* propagate; returns conflicting clause id or 0 */
static long propagate(void){
  while(qhead<tn){
    int l=trail[qhead++]; int fc=neg(lc(l)); /* literal -l became false */
    vec *w=&watch[fc]; int j=0;
    for(int i=0;i<w->n;i+=2){
      long id=w->a[i]; int blk=w->a[i+1];
      if(val[lc(blk)]==1){ if(!cdel[id]){ w->a[j++]=(int)id; w->a[j++]=blk; } continue; }
      if(cdel[id]) continue; /* drop lazily */
      int *c=cls[id]; int n=clen[id];
      if(lc(c[0])==fc){ int t=c[0]; c[0]=c[1]; c[1]=t; }
      if(val[lc(c[0])]==1){ w->a[j++]=(int)id; w->a[j++]=c[0]; continue; }
      int found=0;
      for(int k=2;k<n;k++) if(val[lc(c[k])]!=-1){ int t=c[1]; c[1]=c[k]; c[k]=t; vpush(&watch[lc(c[1])],(int)id); vpush(&watch[lc(c[1])],c[0]); found=1; break; }
      if(found) continue;
      w->a[j++]=(int)id; w->a[j++]=c[0];
      if(val[lc(c[0])]==-1){ for(i=i+2;i<w->n;i++) w->a[j++]=w->a[i]; w->n=j; return id; }
      assign(c[0],(int)id);
    }
    w->n=j;
  }
  return 0;
}

static FILE *out; static long nextid; static vec hints;
static void analyze(long confl, int base){
  /* collect clauses involved; base = trail index where assumptions start */
  hints.n=0;
  for(int i=0;i<clen[confl];i++) mark[abs(cls[confl][i])]=1;
  for(int i=tn-1;i>=0;i--){ int v=abs(trail[i]); if(!mark[v]) continue; mark[v]=0; int r=reason[v]; if(r==0||inlem[v]) continue; vpush(&hints,r); for(int k=0;k<clen[r];k++){ int u=abs(cls[r][k]); if(u!=v) mark[u]=1; } }
  /* hints collected in reverse trail order; output ascending, then conflict */
}

static int toplevel_conflict=0; static long emptyid=0;

static int readlit_bin(FILE *f, int *lit){ unsigned long x=0; int sh=0; int ch; while(1){ ch=getc(f); if(ch==EOF) return -1; x|=(unsigned long)(ch&127)<<sh; sh+=7; if(!(ch&128)) break; } if(x==0){ *lit=0; return 0;} *lit=(x&1)? -(int)(x>>1) : (int)(x>>1); return 0; }

int main(int argc, char **argv){
  if(argc<4){ fprintf(stderr,"usage: drat2lrat f.cnf p.drat out.lrat\n"); return 2; }
  FILE *f=fopen(argv[1],"r"); if(!f){perror("cnf");return 2;}
  char buf[1<<16]; int nc=0; long declared=0;
  while(fgets(buf,sizeof buf,f)){ if(buf[0]=='c') continue; if(buf[0]=='p'){ sscanf(buf,"p cnf %d %ld",&nvars,&declared); break; } }
  ht=calloc(hsize,sizeof(hnode*));
  int maxv=nvars+1;
  watch=calloc(2*maxv+2,sizeof(vec)); val=calloc(2*maxv+2,1); reason=calloc(maxv+1,sizeof(int)); tpos=calloc(maxv+1,sizeof(int)); trail=malloc(sizeof(int)*(maxv+1)); mark=calloc(maxv+1,sizeof(int)); inlem=calloc(maxv+1,sizeof(int));
  vec cur={0};
  int x;
  while(fscanf(f,"%d",&x)==1){ if(x==0){ long id=addclause(cur.a,cur.n); hins(id); nc++; cur.n=0; } else { if(abs(x)>nvars){fprintf(stderr,"var out of range\n");return 2;} vpush(&cur,x);} }
  fclose(f);
  if(nc!=declared){ fprintf(stderr,"clause count mismatch %d vs %ld\n",nc,declared); return 2; }
  out=fopen(argv[3],"w"); nextid=ncl;
  /* attach and top-level propagate */
  for(long id=1;id<=ncl;id++){ if(clen[id]==0){ toplevel_conflict=1; emptyid=id; } else if(clen[id]==1){ int l=cls[id][0]; if(val[lc(l)]==-1){ /* conflict between units */ fprintf(out,"%ld 0 %d %ld 0\n",++nextid,reason[abs(l)],id); toplevel_conflict=1; } else if(!val[lc(l)]) assign(l,(int)id); } else attach(id); }
  if(!toplevel_conflict){ long cf=propagate(); if(cf){ analyze(cf,tn); fprintf(out,"%ld 0",++nextid); for(int i=hints.n-1;i>=0;i--) fprintf(out," %d",hints.a[i]); fprintf(out," %ld 0\n",cf); toplevel_conflict=1; } }
  /* proof */
  FILE *p=fopen(argv[2],"rb"); if(!p){perror("proof");return 2;}
  int c0=getc(p); ungetc(c0,p);
  int binary=0; { long pos=ftell(p); for(int i=0;i<64;i++){ int ch=getc(p); if(ch==EOF) break; if(ch!=13&&ch!=10&&ch!=32&&ch!=9&&(ch<33||ch>126)&&ch!=0) { binary=1; } if(ch==0) binary=1; } fseek(p,pos,SEEK_SET); }
  long nlem=0, ndel=0, nigndel=0, nadd=0;
  vec L={0};
  while(!toplevel_conflict){
    int isdel=0;
    L.n=0;
    if(binary){ int ch=getc(p); if(ch==EOF) break; if(ch=='d') isdel=1; else if(ch!='a'){ fprintf(stderr,"bad binary proof byte %d\n",ch); return 1;} int lit; while(1){ if(readlit_bin(p,&lit)<0){ fprintf(stderr,"truncated\n"); return 1;} if(lit==0) break; if(abs(lit)>nvars){fprintf(stderr,"new variable in proof not supported\n");return 1;} vpush(&L,lit);} }
    else { int ch; do{ ch=getc(p);}while(ch==' '||ch=='\n'||ch=='\r'||ch=='\t'); if(ch==EOF) break; if(ch=='c'){ while(ch!='\n'&&ch!=EOF) ch=getc(p); continue;} if(ch=='d') isdel=1; else ungetc(ch,p); int lit; while(1){ if(fscanf(p,"%d",&lit)!=1){fprintf(stderr,"parse\n");return 1;} if(lit==0) break; if(abs(lit)>nvars){fprintf(stderr,"new variable not supported\n");return 1;} vpush(&L,lit);} }
    if(isdel){
      long id=hfind_remove(L.a,L.n); ndel++;
      if(!id){ continue; } /* deleting unknown clause: ignore */
      /* is it a reason? */
      int isreason=0; for(int i=0;i<clen[id];i++){ int v=abs(cls[id][i]); if(val[lc(cls[id][i])]==1 && reason[v]==id) isreason=1; }
      if(isreason){ nigndel++; hins(id); continue; }
      cdel[id]=1; fprintf(out,"%ld d %ld 0\n",nextid,id);
      continue;
    }
    nlem++;
    /* RUP check */
    int base=tn; long confl=0;
    /* remove duplicate literals */
    { int j=0; for(int i=0;i<L.n;i++){ int dup=0; for(int k=0;k<j;k++) if(L.a[k]==L.a[i]) dup=1; if(!dup) L.a[j++]=L.a[i]; } L.n=j; }
    for(int i=0;i<L.n;i++) inlem[abs(L.a[i])]=1;
    for(int i=0;i<L.n && !confl;i++){ int l=L.a[i]; if(val[lc(l)]==1){ /* already true: conflict with its reason */ confl=-1; break; } if(val[lc(l)]==0) assign(-l,0); }
    if(confl==-1){
      /* find a true literal; build hints from its reason chain (top-level) */
      int l=0; for(int i=0;i<L.n;i++) if(val[lc(L.a[i])]==1){ l=L.a[i]; break; }
      int v=abs(l); int r=reason[v];
      if(r==0){ /* l true as assumption only if -(-l)... tautology */ unassign_to(base); goto addlemma_taut; }
      /* treat clause r as conflict: all its lits false except l which is true at top level; instead analyse r with l's var marked */
      hints.n=0; for(int i=0;i<tn;i++) mark[abs(trail[i])]=0;
      mark[v]=1;
      for(int i=tn-1;i>=0;i--){ int u=abs(trail[i]); if(!mark[u]) continue; mark[u]=0; int rr=reason[u]; if(rr==0||(inlem[u]&&u!=v)) continue; vpush(&hints,rr); for(int k=0;k<clen[rr];k++){ int w=abs(cls[rr][k]); if(w!=u) mark[w]=1; } }
      unassign_to(base);
      long id=addclause(L.a,L.n); nextid++; if(nextid!=id){fprintf(stderr,"id desync\n");return 1;}
      fprintf(out,"%ld",id); for(int i=0;i<L.n;i++) fprintf(out," %d",L.a[i]); fprintf(out," 0"); for(int i=hints.n-1;i>=0;i--) fprintf(out," %d",hints.a[i]); fprintf(out," 0\n");
      goto attachlemma;
    }
    confl=propagate();
    if(!confl){ fprintf(stderr,"lemma %ld is not RUP (RAT unsupported)\n",nlem); return 1; }
    analyze(confl,base);
    unassign_to(base);
    { long id=addclause(L.a,L.n); nextid++; if(nextid!=id){fprintf(stderr,"id desync\n");return 1;}
      fprintf(out,"%ld",id); for(int i=0;i<L.n;i++) fprintf(out," %d",L.a[i]); fprintf(out," 0"); for(int i=hints.n-1;i>=0;i--) fprintf(out," %d",hints.a[i]); fprintf(out," %ld 0\n",confl); }
    attachlemma: for(int i=0;i<L.n;i++) inlem[abs(L.a[i])]=0;
    {
      long id=ncl; nadd++;
      hins(id);
      if(L.n==0){ toplevel_conflict=1; emptyid=id; break; }
      /* attach: put two non-false literals first if possible */
      int *c=cls[id]; int n=clen[id];
      int k=0; for(int i=0;i<n && k<2;i++) if(val[lc(c[i])]!=-1){ int t=c[k]; c[k]=c[i]; c[i]=t; k++; }
      if(n==1){ if(val[lc(c[0])]==0){ assign(c[0],(int)id); } else if(val[lc(c[0])]==-1){ /* immediate conflict */ } }
      else {
        attach(id);
        if(k==1 && val[lc(c[0])]==0) assign(c[0],(int)id);
      }
      if(k==0 && n>=1 && val[lc(c[0])]==-1){ /* lemma falsified at top level: top-level conflict */
        long cf=id; analyze(cf,tn); long eid=++nextid; long nid=addclause(NULL,0); (void)nid; fprintf(out,"%ld 0",eid); for(int i=hints.n-1;i>=0;i--) fprintf(out," %d",hints.a[i]); fprintf(out," %ld 0\n",cf); toplevel_conflict=1; break; }
      long cf=propagate();
      if(cf){ analyze(cf,tn); long eid=++nextid; addclause(NULL,0); fprintf(out,"%ld 0",eid); for(int i=hints.n-1;i>=0;i--) fprintf(out," %d",hints.a[i]); fprintf(out," %ld 0\n",cf); toplevel_conflict=1; break; }
    }
    continue;
    addlemma_taut: { long id=addclause(L.a,L.n); nextid++; (void)id; fprintf(stderr,"tautological lemma not supported\n"); return 1; }
  }
  fclose(out);
  fprintf(stderr,"lemmas %ld, deletions %ld (ignored reason-deletions %ld)\n",nlem,ndel,nigndel);
  if(toplevel_conflict){ fprintf(stderr,"s VERIFIED (empty clause derived; LRAT written)\n"); return 0; }
  fprintf(stderr,"s NOT VERIFIED (no empty clause derived)\n"); return 1;
}
