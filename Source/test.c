// Run on x86-64 Linux with a temporary filesystem, not a Windows game.
// Exercises production routines using a small test implementation of the I/O boundary.
#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>
#include <string.h>
#include <sys/stat.h>
#include <stdarg.h>
#include <assert.h>
#include <unistd.h>
#include <pthread.h>
#include "main.c"
static char *narrow(S s){
 static _Thread_local char b[20][40000];static _Thread_local int index;char *a=b[(index++)%20];int i=0;
 while(*s){W c=*s++;assert(i<39995);if(c<128)a[i++]=c;
 else if(c<2048){a[i++]=192|(c>>6);a[i++]=128|(c&63);}
 else{a[i++]=224|(c>>12);a[i++]=128|((c>>6)&63);a[i++]=128|(c&63);}}
 a[i]=0;return a;
}
static char *fs(S s){char *a=narrow(s);for(char *p=a;*p;p++)if(*p=='\\')*p='/';return a;}
static int widen(W *d,const char *s,int n){int i=0;while(*s&&i<n-1)d[i++]=(unsigned char)*s++;d[i]=0;return i;}
U GetLastError(void){return 18;}
U FormatMessageW(U a,H b,U c,U d,W* e,U f,H g){return 0;}
int GetFileAttributesExW(S path,int x,Info *i){struct stat st;if(lstat(fs(path),&st))return 0;i->attr=S_ISDIR(st.st_mode)?16:S_ISLNK(st.st_mode)?0x400:128;i->lo=st.st_size;i->hi=0;return 1;}
U GetFileAttributesW(S path){Info i;return GetFileAttributesExW(path,0,&i)?i.attr:~0u;}
typedef struct {DIR *d;char name[2048];} Folder;
int FindNextFileW(H handle,Find* result){
 Folder *cursor=handle;struct dirent *e=readdir(cursor->d);if(!e)return 0;
 widen(result->name,e->d_name,260);
 char p[3000];snprintf(p,sizeof p,"%s%s",cursor->name,e->d_name);
 struct stat st;assert(!lstat(p,&st));
 result->attr=S_ISDIR(st.st_mode)?16:S_ISLNK(st.st_mode)?0x400:128;result->lo=st.st_size;result->hi=0;return 1;
}
H FindFirstFileW(S pattern,Find* entry){
 Folder *cursor=calloc(1,sizeof(Folder));strcpy(cursor->name,fs(pattern));
 char *q=strrchr(cursor->name,'/');assert(q);q[1]=0;cursor->d=opendir(cursor->name);
 if(!cursor->d){free(cursor);return BAD;}
 if(!FindNextFileW(cursor,entry)){closedir(cursor->d);free(cursor);return BAD;}return cursor;
}
int FindClose(H h){Folder *d=h;closedir(d->d);free(d);return 1;}
int wsprintfW(W* dest,S fmt,...){
 char tmp[2048];va_list args;va_start(args,fmt);
 if(findstr(fmt,L"%s  %s  %s")){S a=va_arg(args,S),b=va_arg(args,S),c=va_arg(args,S);snprintf(tmp,sizeof tmp,narrow(fmt),narrow(a),narrow(b),narrow(c));}
 else if(findstr(fmt,L"%s")){S mode=va_arg(args,S);U id=va_arg(args,U);snprintf(tmp,sizeof tmp,narrow(fmt),narrow(mode),id);}
 else vsnprintf(tmp,sizeof tmp,narrow(fmt),args);
 va_end(args);return widen(dest,tmp,2048);
}
H CreateFileW(S p,U a,U b,Security*c,U disposition,U d,H h){
 FILE *f=fopen(fs(p),disposition==3?"rb":disposition==1?"wbx":"wb");return f?(H)f:BAD;
}
int ReadFile(H h,void *out,U sz,U *n,H o){*n=fread(out,1,sz,h);return !ferror(h);}
int WriteFile(H h,const void *p,U sz,U *n,H o){*n=fwrite(p,1,sz,h);return *n==sz;}
static pthread_mutex_t lists=PTHREAD_MUTEX_INITIALIZER,progress=PTHREAD_MUTEX_INITIALIZER,profilesMu=PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t *lockAt(H *p){return p==&matchLock?&lists:p==&profileLock?&profilesMu:&progress;}
void AcquireSRWLockExclusive(H *p){assert(!pthread_mutex_lock(lockAt(p)));}
void ReleaseSRWLockExclusive(H *p){assert(!pthread_mutex_unlock(lockAt(p)));}
typedef struct {pthread_t thread;U(*fn)(H);H data;} Job;
static int launches,serial;
static _Thread_local H joined;
static void *threadMain(void *p){Job *j=p;j->fn(j->data);return NULL;}
H CreateThread(H a,Q stack,U(*fn)(H),H data,U flags,U*id){
 if(serial)return NULL;
 Job *j=calloc(1,sizeof *j);j->fn=fn;j->data=data;launches++;
 assert(!pthread_create(&j->thread,NULL,threadMain,j));return j;
}
U WaitForSingleObject(H j,U timeout){assert(!pthread_join(((Job*)j)->thread,NULL));joined=j;return 0;}
int CloseHandle(H h){if(h&&h==joined){free(h);joined=0;return 1;}if(h==(H)1||h==(H)2)return 1;return fclose(h)==0;}
static int failSwap;
int SetFilePointerEx(H h,I offset,I*out,U origin){return !fseek(h,offset,origin);}
int MoveFileW(S a,S b){if(failSwap&&ends(a,L"-staging")){failSwap=0;return 0;}return !rename(fs(a),fs(b));}
int SHFileOperationW(ShellOp *op){
 static int recycle;assert((op->flags&64)&&op->action==3&&marked(op->from,leaf(op->from)));
 char name[80];snprintf(name,sizeof name,"recycled-%d",++recycle);return rename(fs(op->from),name);
}
int MoveFileExW(S a,S b,U c){return MoveFileW(a,b);}
int CopyFileW(S a,S b,int exclusive){FILE *r=fopen(fs(a),"rb"),*w=fopen(fs(b),"wbx");assert(r&&w);int c;while((c=getc(r))!=EOF)putc(c,w);fclose(r);fclose(w);return 1;}
int CreateDirectoryW(S d,H u){return !mkdir(fs(d),0700);}
int MultiByteToWideChar(U a,U b,const char *data,int count,W *out,int size){
 int i=0,n=0;while(i<count&&n<size){int c=(BYTE)data[i++];if(c>=192){int extra=c>=224?2:1;c&=extra==2?15:31;while(extra--&&i<count)c=c*64+((BYTE)data[i++]&63);}out[n++]=c;}return n;
}
int WideCharToMultiByte(U a,U b,S s,int count,char *out,int n,const char *x,int *y){char *str=narrow(s);assert(strlen(str)<(U)n);strcpy(out,str);return strlen(str);}
int RegGetValueW(H a,S b,S c,U d,U *e,void*f,U*g){return 1;}
static U drivesMask=0x14;
U GetLogicalDrives(void){return drivesMask;}
U GetDriveTypeW(S d){return d[0]=='G'?2:d[0]=='H'?4:3;}
U GetEnvironmentVariableW(S s,W*out,U n){*out=0;return 0;}
Q GetTickCount64(void){return 1;}
void GetLocalTime(Time *t){static int ms;*t=(Time){2026,12,0,27,15,12,35,ms++};}
H CreateToolhelp32Snapshot(U u,U v){return BAD;}
int Process32FirstW(H h,Proc* p){return 0;}
int Process32NextW(H h,Proc* p){return 0;}
static Note cmd;
int CreateProcessW(S app,W *args,H a,H b,int c,U d,H e,S f,Startup*s,Process*p){
 assert(eq(app,L"E:\\me3-windows-amd64\\bin\\me3.exe"));assert(dir(f));assert(s->in!=BAD&&s->out!=BAD);assert(file(destination));set(cmd,args);p->process=(H)2;p->thread=(H)1;return 1;
}
static void create(const char *p,const char *text){
 char tmp[3000];strcpy(tmp,p);for(char *a=tmp;*a;a++)if(*a=='/'){*a=0;mkdir(tmp,0700);*a='/';}
 FILE *f=fopen(tmp,"wb");assert(f);fputs(text,f);fclose(f);
}
static void v2tests(void){
 Path firstAuto,manual,other,old,original;W testversion[60];
 assert(snapshotKind(L"20261227-151235-000")==1);
 assert(!snapshotKind(L"20261227-151235-000-Auto-1.partial"));
 assert(!snapshotKind(L"20261227-151235-000-Auto-0"));
 set(firstAuto,lastBackup);assert(marked(firstAuto,leaf(firstAuto)));
 assert(snapshotAs(1));set(manual,lastBackup);assert(snapshotKind(leaf(manual))==3);
 slot=1;assert(snapshot());set(other,lastBackup);
 slot=0;for(int i=0;i<4;i++)assert(snapshot());
 history();assert(historyCount==8);retention=0;prune();assert(cleaned==0);
 retention=3;prune();assert(cleaned==3&&!dir(firstAuto)&&dir(manual)&&dir(other));
 history();assert(historyCount==5);set(restoreFrom,manual);
 set(original,L"C:\\Roaming\\Nightreign\\12345\\NR0000.co2");
 create(fs(original),"newer progress");assert(recover());
 assert(readtext(original,work,LEN(work))&&eq(work,L"save contents"));
 join(old,savedPrevious,L"12345\\NR0000.co2");
 assert(readtext(old,work,LEN(work))&&eq(work,L"newer progress"));
 set(restoreFrom,other);assert(recover()&&!file(L"C:\\Roaming\\Nightreign\\.dbc-auto"));
 create(fs(original),"fresh data");failSwap=1;assert(!recover()&&!failSwap);
 assert(readtext(original,work,LEN(work))&&eq(work,L"fresh data"));
 set(restoreFrom,L"C:\\Roaming\\Nightreign");assert(!recover());
 assert(readtext(original,work,LEN(work))&&eq(work,L"fresh data"));
 puts("PASS  Local backups, cross-profile retention, staged restore and simulated swap failure");
 assert(version(L"Daybreak Launcher - 2.1.9 Hotfix-1.me3",testversion)&&exact(testversion,L"2.1.9.1"));
 assert(newer(L"2.1.9.1",L"2.1.9")&&!newer(L"1.0",L"1.0.0")&&!newer(L"1.03.3",L"1.3.4"));
 assert(!version(L"unversioned",testversion));assert(version(L"v0.14.0",testversion));
 assert(repoOK(L"user/launcher")&&!repoOK(L"user/../launcher")&&!repoOK(L"path/;blah"));
 set(toolResult,L"C:\\Data\\releases-test");create(fs(toolResult),"v0.14.0\n-\n2.1.0\n");updateInfo();
 assert(eq(latest[0],L"0.14.0")&&!*latest[1]&&eq(latest[2],L"2.1.0"));
 slot=0;slotPaths();loose=0;assert(remember());slot=2;slotPaths();loose=1;
 language=2;theme=1;played=9956000;set(brand,L"Weekend squad");set(labels[slot],L"تاقیکردنەوە");
 assert(remember());slot=0;language=0;theme=0;played=0;set(brand,L"Default");
 prefsRead();assert(language==2&&theme==1&&slot==2&&played==9956000);
 assert(eq(brand,L"Weekend squad")&&eq(labels[slot],L"تاقیکردنەوە"));loadSlot();assert(loose);
 slot=0;loadSlot();assert(!loose&&eq(pending.file[COOP],paths.file[COOP]));language=0;
 language=3;assert(prefsWrite());language=0;prefsRead();
 assert(language==3&&eq(caption(TAB3),L"Einstellungen")&&eq(caption(LANG),L"Sprache"));
 W translated[180];assert(eq(description(LANG,translated),L"Deutsch"));
 assert(eq(profileLabel(0),L"Profil 1")&&eq(profileLabel(2),L"تاقیکردنەوە"));
 party=0;assert(eq(description(PARTY,translated),L"In dieser INI nicht verfügbar"));
 party=1;assert(eq(description(PARTY,translated),L"1 Spieler"));
 party=3;assert(eq(description(PARTY,translated),L"3 Spieler"));
 assert(findstr(diagnosis(L"parse error"),L"Syntaxfehler"));
 assert(exportReport()&&readtext(reportPath,work,LEN(work))&&findstr(work,L"Gruppengröße: 3"));
 for(int lang=0;lang<4;lang++){
  language=lang;for(int i=0;i<NBT;i++)assert(*caption(i));
  for(int i=GUIDE;i<=ABOUT;i++)assert(*description(i,translated));
 }
 language=0;party=1;assert(eq(description(PARTY,translated),L"1 player"));
 party=2;assert(eq(description(PARTY,translated),L"2 players"));
 party=0;assert(eq(profileLabel(0),L"Profile 1"));
 puts("PASS  Four languages, German preferences and reports, custom names, singular and plural labels");
 puts("PASS  Dotted and hotfix versions, release metadata, profile slots, preferences and UTF-8");
 assert(getParty(L"[GAMEPLAY]\r\n[SCALING]\r\nhealth_scaling = 100\r\n[SAVE]\r\nsave_file_extension = co2",0)==0);
 assert(getParty(L"#player_count=6\nplayer_count = 3 ; party\n",0)==3);
 assert(getParty(L"player_count = 1\r\nplayer_count=2",0)==-1);
 assert(getParty(L"player_count = 12",0)==-1);
 assert(getParty(L"player_count=0",0)==-1&&getParty(L"no players",0)==0);
 Path co;parent(co,paths.file[COOP]);join(iniPath,co,L"nrsc_settings.ini");
 create(fs(iniPath),"\xef\xbb\xbf[General]\r\nplayer_count=2 ; ok\r\npassword=secret\r\n");
 assert(iniRead()&&iniBOM);set(iniBuffer,iniBefore);W *pos=0;assert(getParty(iniBuffer,&pos)==2);
 *pos='3';assert(iniWrite(iniBuffer));assert(iniRead()&&iniBOM&&getParty(iniBefore,0)==3&&findstr(iniBefore,L"secret"));
 assert(!iniWrite(L"player_count=7"));assert(!iniWrite(L"empty"));
 create(fs(iniPath),"player_count=4\r\n");assert(!iniWrite(L"player_count=5"));
 assert(iniRead()&&getParty(iniBefore,0)==4);
 live=(Live){.pid=222,.observed=1};observe(&live,L"nrsc.dll",paths.file[COOP]);
 observe(&live,L"me3_mod_host.dll",L"C:\\DLL");assert(live.host&&live.seamless==1);
 assert(loadedState(live.seamless,0)==3);observe(&live,L"nrsc.dll",L"C:\\another\\nrsc.dll");
 assert(loadedState(live.seamless,0)==5&&findstr(diagnosis(L""),L"different copy"));
 observe(&live,L"nrsc.dll",paths.file[COOP]);
 assert(live.seamless==2);
 live.redirect=1;
 assert(findstr(diagnosis(L""),L"different copy"));
 live.seamless=1;
 assert(findstr(diagnosis(L""),L"Server Redirector")&&!findstr(diagnosis(L""),L"MMV"));
 live=(Live){.pid=222,.observed=-1};
 assert(loadedState(0,1)==2&&findstr(diagnosis(L""),L"could not be verified"));
 live=(Live){0};assert(loadedState(0,1)==1&&loadedState(0,0)==0);
 create(fs(logname),"secret password=veryprivate E:\\myaccount\\name.toml parse error");
 assert(exportReport()&&readtext(reportPath,work,LEN(work))&&findstr(work,L"syntax error")&&!findstr(work,L"private")&&!findstr(work,L"secret")&&!findstr(work,L"E:\\")&&!findstr(work,L"myaccount"));
 puts("PASS  INI editing, conflicting writes, module states and redacted reports");
 assert(!checkImages(&paths));assert(!image64(paths.file[GAME],0));
 BYTE fake[90]={0};fake[0]='M';fake[1]='Z';fake[60]=64;fake[64]='P';fake[65]='E';
 fake[68]=0x64;fake[69]=0x86;fake[86]=2;fake[88]=11;fake[89]=2;
 for(int j=0;j<2;j++){
  fake[87]=j?32:0;FILE *f=fopen("fakePE","wb");assert(f);fwrite(fake,1,sizeof fake,f);fclose(f);
  assert(image64(L"fakePE",j)&&!image64(L"fakePE",!j));
 }
 puts("PASS  x64 header and DLL/EXE checks");
}
static void test(void){
 set(base,L"C:\\Data");set(roam,L"C:\\Roaming");set(folder,L"E:\\Daybreak");set(home,L"C:\\User");set(local,L"C:\\User\\Local");
 join(logname,base,L"last-launch.txt");join(backups,base,L"Backups");join(prefs,base,L"paths.txt");join(modeFile,base,L"mode.txt");
 join(optionsFile,base,L"options-v2.txt");join(toolDir,base,L"Packages");prefsRead();
 create("C:/Data/placeholder","");create("NUL","");
 create("E:/me3-windows-amd64/bin/me3.exe","test");
 create("E:/me3-windows-amd64/bin/me3-launcher.exe","test");
 create("E:/me3-windows-amd64/bin/me3_mod_host.dll","test");
 create("E:/Games/NIGHTREIGN (1) & Test/Game/nightreign.exe","test");
 create("E:/Games/NIGHTREIGN (1) & Test/Game/OnlineFix64.dll","test");
 create("E:/Games/NIGHTREIGN (1) & Test/Game/SeamlessCoop/nrsc.dll","test");
 create("E:/Games/NIGHTREIGN (1) & Test/Game/SeamlessCoop/nrsc_settings.ini","test");
 create("E:/Daybreak/mod/regulation.bin","test");
 create("E:/Daybreak/mod/dll/custom.dll","test");
 create("E:/Daybreak/Daybreak Launcher - 2.1.9 Hotfix-1.me3",
 "\xef\xbb\xbfprofileVersion = \"v1\"\r\nsavefile = \"NR0000.db2\"\r\nstart_online = true  # remove me\r\n[[supports]]\r\ngame='nightreign'\r\n[[packages]]\r\npath = 'mod'\r\n[[natives]]\r\npath = 'mod/Server Redirector/cl_server_redirector.dll'\r\nload_early = true\r\n[[natives]]\r\npath = 'mod/dll/custom.dll'\r\n# Kept comment\r\n");
 detect(&paths,0);
 for(int i=0;i<4;i++){printf("Selected %s\n",narrow(paths.file[i]));assert(file(paths.file[i]));}
 assert(hits[DAY]==1&&!search.ambiguous[DAY]);
 assert(prepare(&paths,0,1));assert(originalDLLs==1&&fixSeen&&!externalList);U id=contentID;
 assert(findstr(product,L"start_online = false")&&!findstr(product,L"redirector.dll")&&findstr(product,L"nrsc.dll")&&findstr(product,L"custom.dll")&&findstr(product,L"Kept comment"));
 assert(writeProfile(0));assert(writeProfile(0));assert(CopyFileW(destination,L"full.me3",1));Path full;set(full,destination);
 assert(remember());Paths recovered={0};assert(loadChoices(&recovered));for(int i=0;i<4;i++)assert(eq(paths.file[i],recovered.file[i]));
 assert(prepare(&paths,0,1)&&contentID==id);
 create("E:/Daybreak/mod/regulation.bin","changed");
 assert(prepare(&paths,0,1)&&contentID!=id);
 assert(prepare(&paths,1,1)&&!findstr(product,L"custom.dll")&&findstr(product,L"nrsc.dll")&&findstr(product,L"load_early = true"));
 assert(writeProfile(1));assert(!eq(destination,full));
 assert(launch(&paths));printf("ME3 command %s\n",narrow(cmd));assert(findstr(cmd,L"nightreign.exe\" --skip-steam-init --online=false -p \"")&&!findstr(cmd,L"nrsc_launcher"));
 create("C:/Roaming/Nightreign/12345/NR0000.co2","save contents");create("C:/Roaming/Nightreign/12345/NR0000.db2","test2");create("C:/Roaming/Nightreign/GraphicsConfig.xml","test3");
 assert(snapshot()&&snapCount==3);Path p;join(p,lastBackup,L"12345\\NR0000.co2");assert(readtext(p,work,LEN(work))&&eq(work,L"save contents"));
 assert(snapshot()&&snapCount==3&&file(p));
 v2tests();
 // New policy applies only to automatic snapshots, never manual backups or restore.
 slot=0;slotPaths();retention=0;language=0;
 history();int count24=historyCount;
 schedule=MANUAL;assert(beforePlay()&&skipCopy&&!snapCount&&!*lastBackup);
 schedule=ASK;skipCopy=1;assert(beforePlay()&&skipCopy&&!snapCount);
 history();assert(historyCount==count24);
 assert(snapshotAs(1)&&snapCount==3);
 schedule=DAILY;assert(beforePlay()&&skipCopy&&!snapCount);
 slot=4;assert(!dailyDone());assert(beforePlay()&&!skipCopy&&snapCount==3);
 assert(beforePlay()&&skipCopy&&!snapCount);slot=0;
 schedule=ASK;skipCopy=0;assert(beforePlay()&&!skipCopy&&snapCount==3);
 schedule=EACH;assert(beforePlay()&&!skipCopy&&snapCount==3);
 storage();assert(usageFiles>=12&&backupBytes>0);
 for(int s=0;s<4;s++){schedule=s;assert(prefsWrite());schedule=9;prefsRead();assert(schedule==s&&*cadence());}
 assert(readtext(optionsFile,work,LEN(work)));work[len(work)-2]=0;
 assert(atomicText(optionsFile,work));prefsRead();assert(!schedule);
 puts("PASS  Schedule migration, skip, manual, daily deduplication by profile, every launch and storage");
 loose=0;slot=0;Paths restore24;int mode24=1;
 assert(saveWorking()&&readWorking(&restore24,&mode24)&&!mode24&&eq(restore24.file[GAME],paths.file[GAME]));
 slot=4;assert(!readWorking(&restore24,&mode24));slot=0;
 for(int i=0;i<38;i++)logEvent(L"Started");
 Path rec;Note text24;join(rec,base,L"history.txt");assert(readtext(rec,text24,R));
 int nrows=0;for(S l=text24;*l;l++)if(*l=='\n')nrows++;
 assert(nrows==30&&!findstr(text24,L"Games"));
 puts("PASS  Per-profile checkpoints and bounded launch history");
 assert(CopyFileW(L"fakePE",L"E:\\Daybreak\\limit.dll",1));
 set(fpsPath,L"E:\\Daybreak\\limit.dll");assert(fpsAllowed(fpsPath));
 assert(!fpsAllowed(L"E:\\Daybreak\\nrsc.dll")&&!fpsAllowed(L"E:\\Daybreak\\missing.dll"));
 for(int mode=0;mode<=1;mode++){
  assert(prepare(&paths,mode,1)&&addFps(1)&&findstr(product,L"E:/Daybreak/limit.dll"));
  assert(!addFps(1));assert(writeNew(mode?L"fps-mmv.me3":L"fps-full.me3",product));
 }
 fpsPath[0]=0;assert(prepare(&paths,0,1)&&addFps(1)&&!findstr(product,L"limit.dll"));
 puts("PASS  Explicit FPS DLL, duplicate refusal, full and MMV, disabled default");
 Path mine,theirs;party=3;
 assert(prepare(&paths,0,1));buildCode(mine);assert(validCode(mine));
 assert(compareDetail(mine,mine,text24)==0&&compareDetail(mine,L"bad",text24)==-1);
 create("E:/Daybreak/mod/regulation.bin","new hotfix");
 assert(prepare(&paths,0,1));buildCode(theirs);
 assert(compareDetail(mine,theirs,text24)==1&&findstr(text24,L"!  Daybreak"));
 theirs[7]='4';assert(compareDetail(mine,theirs,text24)==2);
 theirs[7]='0';assert(compareDetail(mine,theirs,text24)==1&&findstr(text24,L"?  Party"));
 for(int j=0;j<66;j++){W original=theirs[j];theirs[j]='@';assert(!validCode(theirs));theirs[j]=original;}
 assert(!validCode(L"DBC3-")&&!validCode(L"DBC2-FULL-0000-0000"));
 supportText(text24);assert(!findstr(text24,L"Games")&&!findstr(text24,L"C:")&&!findstr(text24,L"steam_id"));
 for(int lang=0;lang<4;lang++){language=lang;for(int t=0;t<=3;t++){tab=t;assert(visible(FREQ)==(t==2)&&visible(REMOVEAPP)==(t==3));}}
 language=tab=0;
 puts("PASS  DBC3 component isolation, malformed codes, unknown party, support privacy and controls");
 create("E:/Games/NIGHTREIGN (1) & Test/Game/dlllist.txt","OnlineFix64.dll\nSeamlessCoop\\nrsc.dll\n");
 assert(prepare(&paths,0,0)&&externalList&&!findstr(product,L"nrsc.dll"));
 create("E:/Games/NIGHTREIGN (1) & Test/Game/dlllist.txt","OnlineFix64.dll  ; nrsc.dll\n# nrsc.dll\n");
 assert(prepare(&paths,0,0)&&!externalList);
 create(fs(full),"edited by user");assert(!writeProfile(0));assert(readtext(full,work,LEN(work))&&eq(work,L"edited by user"));
 create("E:/Daybreak/Unsafe.me3","profileVersion='v1'\nsavefile='NR0000.sl2'\n[[packages]]\npath='mod'\n");
 set(recovered.file[DAY],L"E:\\Daybreak\\Unsafe.me3");assert(!prepare(&recovered,0,0)&&findstr(error,L"unsafe"));
 set(recovered.file[DAY],L"E:\\Daybreak\\mod\\regulation.bin");assert(prepare(&recovered,1,0));assert(!prepare(&recovered,0,0));
 set(recovered.file[DAY],L"E:\\Daybreak\\mod");assert(prepare(&recovered,1,0));
 set(recovered.file[COOP],L"E:\\Games\\Missing\\nrsc.dll");assert(!prepare(&recovered,1,0));
 create("E:/Daybreak/Unsafe.me3","profileVersion='v1'\n[[packages]]\npath='mod'\n[[natives]]\npath='nrsc.dll'\n");
 set(recovered.file[DAY],L"E:\\Daybreak\\Unsafe.me3");set(recovered.file[COOP],paths.file[COOP]);assert(!prepare(&recovered,0,0));
 create("C:/Steam/steamapps/libraryfolders.vdf","\"path\"  \"E:\\\\Elsewhere\"\n");create("E:/Elsewhere/steamapps/common/ELDEN RING NIGHTREIGN/Game/nightreign.exe","data");
 Paths raw={0};
 assert(MoveFileW(paths.file[DAY],L"E:\\Daybreak\\disabled.txt"));
 detect(&raw,0);assert(eq(raw.file[DAY],L"E:\\Daybreak\\mod"));
 zero(&search,sizeof search);libraries(L"C:\\Steam");assert(findstr(search.result.file[GAME],L"Elsewhere"));
 create("E:/Unknown folder/Deep/Layout/Game/nightreign.exe","game");
 create("C:/Data/Packages/Import-123/mod/regulation.bin","reg");
 create("C:/Data/Packages/Import-666.partial/Game/nightreign.exe","ignored");
 deepScan=1;detect(&raw,1);deepScan=0;assert(hits[GAME]==3&&hits[DAY]>=2);
 int foundDeep=0;for(int i=0;i<hits[GAME];i++){if(findstr(matches[GAME][i],L"Unknown folder"))foundDeep++;assert(!findstr(matches[GAME][i],L".partial"));}
 assert(foundDeep==1);interrupted=1;zero(&search,sizeof search);scanFolder(L"E:\\",6,1);assert(!search.visited);interrupted=0;
 puts("PASS  Deep search, multiple game folders, incomplete imports and cancellation");
 drivesMask=0xfc;
 create("D:/Elden Ring nightreign/elden ring nighteign/nightreign.exe","moved");
 create("D:/Elden Ring nightreign/elden ring nighteign/regulation.bin","game");
 create("D:/Elden Ring nightreign/elden ring nighteign/SeamlessCoop/nrsc.dll","seam");
 create("D:/Elden Ring nightreign/elden ring nighteign/SeamlessCoop/nrsc_settings.ini","[GAMEPLAY]");
 create("F:/all over the place/temp/renamed/data/regulation.bin","file");
 create("F:/all over the place/temp/renamed/my setup.me3","profileVersion='v1'\nsavefile='NR0000.db2'\n[[supports]]\ngame='nightreign'\n[[packages]]\npath='./data'\n[[natives]]\npath='data/cl_server_redirector.dll'\n");
 create("G:/odd/usb/me3.exe","usb");create("H:/odd/net/me3.exe","network");
 create("F:/odd/some mod/chr/dummy","1");create("F:/odd/some mod/action/dummy","2");create("F:/odd/some mod/regulation.bin","3");
 create("F:/odd/some mod/unrelated.me3","profileVersion='v1'\n[[packages]]\npath='.'\n");
 Paths mix={0};startProgress();detect(&mix,0);
 assert(findstr(mix.file[GAME],L"nighteign")&&mix.file[COOP][0]=='D'&&mix.file[ME][0]=='E');
 assert(rootCount==4&&launches>0&&search.ambiguous[GAME]);
 assert(MoveFileW(mix.file[GAME],L"D:\\Elden Ring nightreign\\nightreign.exe"));
 assert(missingPaths(&mix,0));mix.file[DAY][0]=0;
 deepScan=1;detect(&mix,0);assert(!missingPaths(&mix,0));assert(mix.file[GAME][0]=='E'&&mix.file[COOP][0]=='D');
 assert(hits[ME]==1&&eq(leaf(mix.file[DAY]),L"my setup.me3")&&search.ambiguous[DAY]);
 assert(prepare(&mix,0,0)&&ends(package,L"data"));assert(prepare(&mix,1,0)&&ends(package,L"renamed\\data"));
 assert(!findstr(mix.file[DAY],L"unrelated"));progressText();assert(*subline&&*heading);
 includeUSB=1;
 for(int pass=0;pass<8;pass++){
  Paths fresh={0};detect(&fresh,0);
  assert(rootCount==5&&hits[ME]==2&&fresh.file[ME][0]=='E'&&fresh.file[DAY][0]=='F');
  assert(fresh.file[GAME][0]=='E'&&fresh.file[COOP][0]=='E');
  for(int i=0;i<hits[ME];i++)assert(matches[ME][i][0]!='H');
 }
 serial=1;detect(&mix,0);assert(hits[ME]==2);serial=0;
 includeUSB=0;deepScan=0;
 puts("PASS  Repeated and misspelled nested folders, parallel discovery, progress, moved install, renamed packages, removable opt-in, network exclusion and thread fallback");
 drivesMask=0xf00;deepScan=1;
 create("I:/folder/001/Sub/final/game/nightreign.exe","test");create("I:/folder/001/Sub/final/game/regulation.bin","base");
 create("J:/empty/other/New folder (3)/files/mod/regulation.bin","test");
 create("J:/empty/other/New folder (3)/files/set.me3","profileVersion='v1'\n[[supports]]\ngame='nightreign'\n[[packages]]\npath='mod'\n[[natives]]\npath='mod/cl_server_redirector.dll'\n");
 create("K:/else/box/one/me3.exe","test");create("K:/else/box/one/me3-launcher.exe","test");create("K:/else/box/one/me3_mod_host.dll","test");
 create("L:/one/two/three/four/nrsc.dll","test");create("L:/one/two/three/four/nrsc_settings.ini","[GAMEPLAY]");
 Paths split={0};detect(&split,0);
 for(int i=0;i<COUNT;i++)assert(split.file[i][0]=='I'+i);
 assert(prepare(&split,0,1));
 create("I:/somewhere/new/.placeholder","");assert(MoveFileW(split.file[GAME],L"I:\\somewhere\\new\\nightreign.exe"));
 assert(missingPaths(&split,0));detect(&split,0);
 assert(eq(split.file[GAME],L"I:\\somewhere\\new\\nightreign.exe")&&!missingPaths(&split,0));
 for(int i=1;i<COUNT;i++)assert(search.score[i]==100);
 puts("PASS  Four components on four separate drives, moved executable and three retained selections");
 deepScan=0;
 assert(symlink("/tmp","C:/Roaming/Nightreign/Link")==0);assert(!snapshot());
 puts("Detection, conversion, comparison, snapshots, launch arguments and refusal tests passed");
}
int main(void){test();return 0;}
