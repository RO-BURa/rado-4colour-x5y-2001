/* lratcheck.c -- small, self-contained LRAT proof checker (RUP hints only).
 * Usage: lratcheck formula.cnf proof.lrat   (proof is read as a stream; '-' or /dev/stdin works)
 * Prints "s VERIFIED UNSAT" iff the proof derives the empty clause and every
 * added clause is justified by unit propagation along its hint list.
 * Author: AI Assistant.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int **cl; static int *len; static char *alive; static long cap=0;
static int nvars;
static signed char *asg; /* index var: 1 true, -1 false, 0 none */

static void ensure(long id){ if(id>=cap){ long nc=cap?cap:1024; while(nc<=id) nc*=2; cl=realloc(cl,sizeof(int*)*nc); len=realloc(len,sizeof(int)*nc); alive=realloc(alive,nc); memset(alive+cap,0,nc-cap); cap=nc; } }
static inline int value(int l){ int v=asg[abs(l)]; return l>0? v : -v; }

static FILE *pf; static int peekc=-2;
static int gc(void){ if(peekc!=-2){ int c=peekc; peekc=-2; return c;} return getc_unlocked(pf); }
static int peek(void){ if(peekc==-2) peekc=getc_unlocked(pf); return peekc; }
static int rd(long *x){ int c; do{ c=gc(); }while(c==' '||c=='\n'||c=='\r'||c=='\t'); if(c==EOF) return 0; int s=1; if(c=='-'){s=-1;c=gc();} if(c<'0'||c>'9'){ peekc=c; return -1; } long v=0; while(c>='0'&&c<='9'){ v=v*10+(c-'0'); c=gc(); } peekc=c; *x=s*v; return 1; }
int main(int argc,char**argv){
  if(argc<3){fprintf(stderr,"usage: lratcheck f.cnf p.lrat\n");return 2;}
  FILE *f=fopen(argv[1],"r"); if(!f){perror("cnf");return 2;}
  char line[1<<16]; long ncls=0;
  while(fgets(line,sizeof line,f)){ if(line[0]=='c') continue; if(line[0]=='p'){ if(sscanf(line,"p cnf %d %ld",&nvars,&ncls)!=2){fprintf(stderr,"bad header\n");return 2;} break; } }
  asg=calloc(nvars+2,1);
  long id=0; int tmp[1<<12]; int n=0; int x;
  while(fscanf(f,"%d",&x)==1){ if(x==0){ ensure(++id); cl[id]=malloc(sizeof(int)*(n?n:1)); memcpy(cl[id],tmp,sizeof(int)*n); len[id]=n; alive[id]=1; n=0; } else { if(abs(x)>nvars){fprintf(stderr,"bad var\n");return 2;} tmp[n++]=x; } }
  fclose(f);
  if(id!=ncls){ fprintf(stderr,"clause count mismatch\n"); return 2; }
  long last=id;
  pf=fopen(argv[2],"rb"); if(!pf){perror("lrat");return 2;}
  int *lits=malloc(sizeof(int)*(nvars+2)); int *assigned=malloc(sizeof(int)*(nvars+2));
  long nadd=0;
  while(1){
    long cid; int r=rd(&cid); if(r==0) break; if(r<0){fprintf(stderr,"parse error\n");return 1;}
    /* deletion line? */
    while(peek()==' ') gc();
    if(peek()=='d'){ gc(); long d; while(1){ if(rd(&d)!=1){fprintf(stderr,"parse\n");return 1;} if(d==0) break; if(d<1||d>=cap||!alive[d]){fprintf(stderr,"delete of unknown clause %ld\n",d);return 1;} alive[d]=0; free(cl[d]); } continue; }
    if(cid<=last){ fprintf(stderr,"non-increasing clause id %ld\n",cid); return 1; }
    int k=0; long l; while(1){ if(rd(&l)!=1){fprintf(stderr,"parse\n");return 1;} if(l==0) break; if(labs(l)>nvars){fprintf(stderr,"bad var\n");return 1;} lits[k++]=(int)l; }
    int na=0, conflict=0;
    for(int i=0;i<k;i++){ int lt=lits[i]; if(value(lt)==-1) continue; if(value(lt)==1){ conflict=1; continue; } /* tautology */ asg[abs(lt)]= lt>0? -1 : 1; assigned[na++]=abs(lt); }
    long h;
    while(1){ if(rd(&h)!=1){fprintf(stderr,"parse\n");return 1;} if(h==0) break;
      if(conflict) continue;
      if(h<0){ fprintf(stderr,"RAT hints not supported (clause %ld)\n",cid); return 1; }
      if(h>=cap||!alive[h]){ fprintf(stderr,"hint %ld unknown in clause %ld\n",h,cid); return 1; }
      int unit=0, nun=0, sat=0;
      for(int j=0;j<len[h];j++){ int v=value(cl[h][j]); if(v==1){sat=1;break;} if(v==0){ nun++; unit=cl[h][j]; } }
      if(sat){ fprintf(stderr,"hint %ld satisfied in clause %ld\n",h,cid); return 1; }
      if(nun==0){ conflict=1; continue; }
      if(nun>1){ fprintf(stderr,"hint %ld not unit in clause %ld\n",h,cid); return 1; }
      asg[abs(unit)]= unit>0? 1 : -1; assigned[na++]=abs(unit);
    }
    for(int i=0;i<na;i++) asg[assigned[i]]=0;
    if(!conflict){ fprintf(stderr,"clause %ld: hints do not reach a conflict\n",cid); return 1; }
    ensure(cid); cl[cid]=malloc(sizeof(int)*(k?k:1)); memcpy(cl[cid],lits,sizeof(int)*k); len[cid]=k; alive[cid]=1; last=cid; nadd++;
    if(k==0){ printf("s VERIFIED UNSAT (%ld clauses added; empty clause id %ld)\n",nadd,cid); return 0; }
  }
  printf("s NOT VERIFIED (no empty clause)\n"); return 1;
}
