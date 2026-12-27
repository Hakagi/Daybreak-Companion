static int language;
#define D(e,d) (language==3?L##d:L##e)
#define LEN(x) ((int)(sizeof(x)/sizeof((x)[0])))
#define P 1024
#define R 8192
typedef W Path[P];
typedef W Note[R];
enum {GAME,DAY,ME,COOP,COUNT};
typedef struct {Path file[COUNT];} Paths;
static Path home,local,base,folder,roam,backups,prefs,logname;
static Note error;
static H window;
static void zero(void *p,U n){BYTE *b=p;while(n--)*b++=0;}
static int len(S s){int n=0;while(s[n])n++;return n;}
static W lower(W c){return c>='A'&&c<='Z'?c+32:c;}
static int eq(S a,S b){while(*a&&lower(*a)==lower(*b)) a++,b++;return lower(*a)==lower(*b);}
static int begins(S a,S b){while(*b)if(lower(*a++)!=lower(*b++))return 0;return 1;}
static int ends(S a,S b){int n=len(a)-len(b);return n>=0&&eq(a+n,b);}
static S findstr(S s,S sub){for(;*s;s++)if(begins(s,sub))return s;return 0;}
static int put(W *d,int n,S s){if(n<=0)return 0;while(*s&&--n>0)*d++=*s++;*d=0;return !*s;}
static int plus(W *d,int n,S s){int k=len(d);return put(d+k,n-k,s);}
#define set(d,s) put(d,LEN(d),s)
#define add(d,s) plus(d,LEN(d),s)
static int slash(W c){return c=='\\'||c=='/';}
static S leaf(S s){S p=s;while(*s){if(slash(*s))p=s+1;s++;}return p;}
static int absolute(S s){return lower(s[0])>='a'&&lower(s[0])<='z'&&s[1]==':'&&slash(s[2]);}
static void parent(Path out,S f){int n=(int)(leaf(f)-f);if(n>3)n--;if(n>=P)n=0;for(int i=0;i<n;i++)out[i]=f[i];out[n]=0;}
static int join(Path out,S a,S b){
 if(!*a||len(a)+len(b)+2>=P){out[0]=0;return 0;}
 put(out,P,a);if(!slash(a[len(a)-1]))plus(out,P,L"\\");plus(out,P,b);
 for(W *s=out;*s;s++)if(*s=='/')*s='\\';
 return 1;
}
static int fail(S a,S b){set(error,a);if(b)add(error,b);return 0;}
static int winerr(S what,S where){
 U num=GetLastError();W msg[400]={0},id[80];wsprintfW(id,D("\r\nWindows error %u  ","\r\nWindows-Fehler %u  "),num);
 FormatMessageW(0x1200,0,num,0,msg,LEN(msg),0);
 fail(what,where);add(error,id);add(error,msg);return 0;
}
static U attr(S p){return *p?GetFileAttributesW(p):~0u;}
static int file(S p){U a=attr(p);return a!=~0u&&!(a&16);}
static int dir(S p){U a=attr(p);return a!=~0u&&(a&16);}
static int mkdir1(S p){return *p&&(dir(p)||CreateDirectoryW(p,0));}
static int env(Path out,S key){U n=GetEnvironmentVariableW(key,out,P);if(!n||n>=P){out[0]=0;return 0;}return 1;}
static int running(S target){
 H h=CreateToolhelp32Snapshot(2,0);if(h==BAD)return 0;
 Proc p={0};p.size=sizeof p;int yes=0;
 if(Process32FirstW(h,&p))do{if(eq(p.name,target)){yes=1;break;}}while(Process32NextW(h,&p));
 CloseHandle(h);return yes;
}
#define LIMIT 262144
static char bytebuf[4*LIMIT+16];
static int readtext(S path,W *out,int cap){
 out[0]=0;Info info;
 if(!GetFileAttributesExW(path,0,&info)||info.hi||info.lo>LIMIT||!info.lo)return 0;
 H h=CreateFileW(path,0x80000000u,7,0,3,128,0);if(h==BAD)return 0;
 U n=0;int ok=ReadFile(h,bytebuf,info.lo,&n,0);CloseHandle(h);if(!ok||n!=info.lo)return 0;
 int bom=n>=3&&(BYTE)bytebuf[0]==239&&(BYTE)bytebuf[1]==187&&(BYTE)bytebuf[2]==191?3:0;
 for(U i=0;i<n;i++)if(!bytebuf[i])return 0;
 int k=MultiByteToWideChar(65001,8,bytebuf+bom,n-bom,out,cap-1);out[k]=0;return k;
}
static int writeNew(S name,S text){
 int n=WideCharToMultiByte(65001,0,text,len(text),bytebuf,sizeof bytebuf,0,0);
 if(n<1)return fail(D("Could not encode the file. ","Die Datei konnte nicht kodiert werden. "),name);
 H h=CreateFileW(name,0x40000000,0,0,1,128,0);if(h==BAD)return winerr(D("Could not create ","Erstellen fehlgeschlagen: "),name);
 U written=0;int ok=WriteFile(h,bytebuf,n,&written,0)&&written==(U)n;
 CloseHandle(h);return ok?1:winerr(D("Could not complete ","Vorgang fehlgeschlagen: "),name);
}
static void stamp(W *dst){
 Time t;GetLocalTime(&t);wsprintfW(dst,L"%04u%02u%02u-%02u%02u%02u-%03u",t.year,t.month,t.day,t.hour,t.min,t.sec,t.ms);
}
static U hashBytes(U h,const BYTE*b,U n){while(n--)h=(h^*b++)*16777619u;return h;}
static W *trim(W *p){while(*p==' '||*p=='\t'||*p=='\r')p++;int n=len(p);while(n&&(p[n-1]==' '||p[n-1]=='\t'||p[n-1]=='\r'))p[--n]=0;return p;}
static W *line(W **next){W *s=*next,*e=s;while(*e&&*e!='\n')e++;if(*e)*e++=0;*next=e;return s;}
static int loadChoices(Paths *p){
 static W buf[COUNT*(P+5)];if(!readtext(prefs,buf,LEN(buf)))return 0;W *s=buf;
 for(int i=0;i<COUNT;i++){W *v=trim(line(&s));if(absolute(v)&&(file(v)||(i==DAY&&dir(v)))&&len(v)<P)set(p->file[i],v);}
 return 1;
}
static int saveChoices(Paths *p){
 Path tmp;Note text;W ts[64];text[0]=0;stamp(ts);add(ts,L".tmp");join(tmp,base,ts);
 for(int i=0;i<COUNT;i++){add(text,p->file[i]);add(text,L"\r\n");}
 if(!writeNew(tmp,text))return 0;
 return MoveFileExW(tmp,prefs,9)?1:winerr(D("Could not save these paths. ","Diese Pfade konnten nicht gespeichert werden. "),prefs);
}
