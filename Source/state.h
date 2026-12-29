enum {DETECT=1,COMPARE,PLAN,START,DEEP,INSTALL,IMPORT,CHECKUP,BACKNOW,RECOVER,REPORT,SHORTCUT,VERIFY,USAGE,APPUPDATE,FINISH=0x8001,TRAYMSG};
enum {TAB0,TAB1,TAB2,TAB3,PROFILES,FULL,MMV,SEL0,SEL1,SEL2,SEL3,SCAN,HELP,CHECK,LOGS,PLAY,BUGFORM,GUIDE,DEEPSCAN,AUTOME,ARCHIVE,DEPS,UPDATE,DIAG,EXPORT,SNAP,RESTORE,KEEP,BACK,PARTY,INI,OPENLIVE,OPENINI,LANG,THEME,TRAYOPT,DESKTOP,ANIM,AUTOUPDATE,MANAGE,ABOUT,SAVEEDIT,DISCARD,FREQ,SPACE,REMOVEAPP,APPVER,FPSMOD,NEWS,NBT};
enum {WIDE=960,TALL=700};
static int scale=100,loose,busy,steam,gameLive,ambiguous[4],level;
static Paths paths,pending;
static Path heading,subline,modeFile,appExe,optionsFile,toolDir,importFile,restoreFrom,iniPath,reportPath;
static int schedule,slot;
static Path fpsPath;
static void loadFps(void){
 W name[32];Path config;wsprintfW(name,L"fps-%d.txt",slot+1);join(config,base,name);
 if(!readtext(config,fpsPath,P)||eq(fpsPath,L"-"))fpsPath[0]=0;
}
static int confirmed,waiting,haveStarted,tab,theme,trayOpt,retention,noMotion,autoCheck,firstUse;
static int wizard,party,editor,phase,askFallback,autoQuery,autoPending;
static Q started,played,tick,session,saveTick;
static U taskbar;
static H editorBox,font[6],buttons[NBT];
static W brand[32]=L"Daybreak Companion";
static W team[100],labels[5][44],gameVersion[60],modVersion[60],seamVersion[60],meVersion[60],latest[3][60],summaryVersion[180];
static W iniBefore[32768],iniBuffer[32768];
static int hasFix,iniBOM,oldBuild,cleaned;
static S tr(S en,S ar,S ku,S de){return language==1?ar:language==2?ku:language==3?de:en;}
#define T(e,a,k,d) tr(L##e,L##a,L##k,L##d)
static int info(S text,U flags){return MessageBoxW(window,text,L"Daybreak Companion  2.4.0",flags);}
static int confirm(S s){return info(s,0x124)==6;}
static int digit(W c){return c>='0'&&c<='9';}
static int exact(S a,S b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static S profileLabel(int i){
 static W display[5][44];W original[44];
 wsprintfW(original,L"Profile %d",i+1);
 if(language!=3||!exact(original,labels[i]))return labels[i];
 wsprintfW(display[i],L"Profil %d",i+1);return display[i];
}
static int number(S s,int limit){int n=0;while(digit(*s)){if(n>limit/10)return 0;n=n*10+(*s++-'0');}return n<=limit?n:0;}
static int atomicText(S target,S contents){
 Path p,t;W ts[64];parent(p,target);stamp(ts);add(ts,L".dbc-writing");
 if(!join(t,p,ts)||!writeNew(t,contents))return 0;
 return MoveFileExW(t,target,9)?1:winerr(D("Could not save ","Speichern fehlgeschlagen: "),target);
}
static void slotPaths(void){
 W k[60];wsprintfW(k,L"v2-%d-paths.txt",slot+1);join(prefs,base,k);
 wsprintfW(k,L"v2-%d-mode.txt",slot+1);join(modeFile,base,k);
}
static void loadSlot(void){
 W mode[32];loadFps();slotPaths();zero(&pending,sizeof pending);
 loadChoices(&pending);loose=readtext(modeFile,mode,LEN(mode))&&eq(mode,L"MMV");
 if(!slot&&!file(prefs)){
  Path legacy;set(legacy,prefs);join(prefs,base,L"paths.txt");loadChoices(&pending);set(prefs,legacy);
  join(legacy,base,L"mode.txt");loose=readtext(legacy,mode,LEN(mode))&&eq(mode,L"MMV");
 }
}
static int prefsWrite(void){
 W s[600];wsprintfW(s,L"%d\n%d\n%d\n%d\n%d\n%d\n%d\n%u\n",language,theme,slot,trayOpt,retention,noMotion,autoCheck,(U)(played/1000));
 for(int i=0;i<5;i++){add(s,labels[i]);add(s,L"\n");}
 add(s,brand);add(s,L"\n");W freq[8];wsprintfW(freq,L"%u\n",schedule);add(s,freq);return atomicText(optionsFile,s);
}
static void prefsRead(void){
 W s[600];for(int i=0;i<5;i++)wsprintfW(labels[i],L"Profile %d",i+1);
 firstUse=!readtext(optionsFile,s,LEN(s));if(firstUse)return;W *v=s;
 language=number(line(&v),3);theme=number(line(&v),2);slot=number(line(&v),4);
 trayOpt=number(line(&v),1);retention=number(line(&v),50);noMotion=number(line(&v),1);
 autoCheck=number(line(&v),1);played=(Q)number(line(&v),2000000000)*1000;
 for(int i=0;i<5;i++){S a=trim(line(&v));if(*a&&len(a)<40)set(labels[i],a);}
 S x=trim(line(&v));if(*x&&len(x)<25)set(brand,x);
 schedule=number(line(&v),3);
}
static int remember(void){
 return saveChoices(&paths)&&atomicText(modeFile,loose?L"MMV":L"Full")&&prefsWrite();
}
static int getParty(W *buf,W **at){
 int n=0;W *p=buf;
 while(*p){
  W *e=p;while(*e&&*e!='\r'&&*e!='\n')e++;
  while(p<e&&(*p==' '||*p=='\t'))p++;
  if(begins(p,L"player_count")){
   p+=12;while(p<e&&(*p==' '||*p=='\t'))p++;
   if(p<e&&*p=='='){
    p++;while(p<e&&(*p==' '||*p=='\t'))p++;
    if(n||p>=e||*p<'1'||*p>'6')return -1;
    if(at)*at=p;
    n=*p++-'0';while(p<e&&(*p==' '||*p=='\t'))p++;
    if(p<e&&*p!=';'&&*p!='#'&&*p!='/')return -1;
   }
  }
  p=e;while(*p=='\r'||*p=='\n')p++;
 }
 return n;
}
static int iniRead(void){
 Path d;parent(d,paths.file[COOP]);if(!join(iniPath,d,L"nrsc_settings.ini")||!readtext(iniPath,iniBefore,LEN(iniBefore)))return 0;
 iniBOM=(BYTE)bytebuf[0]==239&&(BYTE)bytebuf[1]==187&&(BYTE)bytebuf[2]==191;
 return 1;
}
static int iniWrite(S updated){
 static W now[32770];Path b,p;W t[64];
 if(running(L"nightreign.exe"))return fail(D("Close Nightreign to edit co-op settings.","Schließe Nightreign, um die Koop-Einstellungen zu ändern."),0);
 if(!*updated||getParty((W*)updated,0)<0||(getParty(iniBefore,0)>0&&!getParty((W*)updated,0)))return fail(D("Keep exactly one player_count entry with a value from 1 to 6.","Die INI muss genau einen Eintrag für player_count mit einem Wert von 1 bis 6 enthalten."),0);
 if(!readtext(iniPath,now,LEN(now))||!exact(now,iniBefore)||attr(iniPath)&0x400)return fail(D("The settings changed or the INI file is a link. Reopen it before saving.","Die Einstellungen wurden geändert oder die INI ist eine Verknüpfung. Öffne die Datei vor dem Speichern erneut."),0);
 join(b,base,L"SettingsBackups");stamp(t);add(t,L"-nrsc_settings.ini");join(p,b,t);
 if(!mkdir1(b)||!CopyFileW(iniPath,p,1))return winerr(D("Backup failed. No changes were made. ","Sicherung fehlgeschlagen. Es wurde nichts geändert. "),iniPath);
 set(now,iniBOM?L"\xfeff":L"");if(!add(now,updated))return fail(D("File too large.","Die Datei ist zu groß."),0);
 if(!atomicText(iniPath,now))return 0;
 party=getParty((W*)updated,0);team[0]=0;return 1;
}
// Expand dotted version or Hotfix-1 suffixes from filenames or remote tags.
static int version(S s,W *out){
 *out=0;
 while(*s){
  if(!digit(*s)){s++;continue;}
  S a=s;int parts=0,n=0;
  while(parts<4&&digit(*s)){
   S k=s;while(digit(*s))s++;if(s-k>5){parts=0;break;}
   if(parts++)out[n++]='.';
   while(k<s)out[n++]=*k++;
   if(*s!='.'||!digit(s[1]))break;
   s++;
  }
  if(parts>=2){
   S h=findstr(s,L"hotfix");
   if(parts==3&&h&&h-s<5){h+=6;while(*h=='-'||*h==' '||*h=='_')h++;
    if(digit(*h)){out[n++]='.';while(digit(*h)&&n<32)out[n++]=*h++;}}
   out[n]=0;return 1;
  }
  *out=0;if(s==a)s++;
 }
 return 0;
}
static int newer(S a,S b){
 if(!*a||!*b)return 0;
 for(int i=0;i<4;i++){int x=number(a,99999),y=number(b,99999);if(x!=y)return x>y;while(digit(*a))a++;while(digit(*b))b++;if(*a=='.')a++;if(*b=='.')b++;}
 return 0;
}
static void binaryVersion(S f,W *out){
 *out=0;if(!*f)return;
 static U data[65536];U dummy=0,n=GetFileVersionInfoSizeW(f,&dummy);
 if(n&&n<=sizeof data&&GetFileVersionInfoW(f,0,n,data)){
  U *v=0;U size=0;if(VerQueryValueW(data,L"\\",(void**)&v,&size)&&size>=16&&v[0]==0xfeef04bd)
   wsprintfW(out,L"%u.%u.%u.%u",v[2]>>16,v[2]&65535,v[3]>>16,v[3]&65535);
 }
}
static void refreshFiles(void){
 Path d;parent(d,paths.file[GAME]);hasFix=existsUnder(d,L"OnlineFix64.dll")||existsUnder(d,L"OnlineFix.ini");
 binaryVersion(paths.file[GAME],gameVersion);binaryVersion(paths.file[COOP],seamVersion);binaryVersion(paths.file[ME],meVersion);
 if(!version(leaf(paths.file[DAY]),modVersion)){parent(d,paths.file[DAY]);version(leaf(d),modVersion);}
 if(begins(leaf(paths.file[DAY]),L"Import-"))modVersion[0]=0;
 if(!meVersion[0]){Path q;parent(d,paths.file[ME]);parent(q,d);
  version(leaf(q),meVersion);
  for(int i=0;!*meVersion&&i<5&&len(q)>3;i++){
   if(begins(leaf(q),L"ME3-")){
    W fileName[110];Path meta;set(meta,q);
    if(add(meta,L".version")&&readtext(meta,fileName,LEN(fileName)))version(fileName,meVersion);
   }
   set(d,q);parent(q,d);
  }
 }
 oldBuild=(*meVersion&&newer(L"0.10.1",meVersion))||(*gameVersion&&newer(L"1.3.3",gameVersion)&&eq(modVersion,L"2.1.9.1"));
 party=iniRead()?getParty(iniBefore,0):-2;
}
// Check the DOS header, PE signature, architecture, image type and header class.
// Looking at the bytes does not execute or load a file.
static int image64(S path,int isDLL){
 BYTE head[64],sig[26];U n=0;
 H f=CreateFileW(path,0x80000000,7,0,3,128,0);if(f==BAD)return 0;
 int ok=ReadFile(f,head,64,&n,0)&&n==64&&head[0]=='M'&&head[1]=='Z';
 if(ok){
  U off=(U)head[60]|((U)head[61]<<8)|((U)head[62]<<16)|((U)head[63]<<24);
  ok=off>=64&&SetFilePointerEx(f,off,0,0)&&ReadFile(f,sig,26,&n,0)&&n==26&&
     sig[0]=='P'&&sig[1]=='E'&&!sig[2]&&!sig[3]&&sig[4]==0x64&&sig[5]==0x86&&
     sig[24]==11&&sig[25]==2&&(sig[22]&2)&&!!(sig[23]&32)==isDLL;
 }
 CloseHandle(f);return ok;
}
static int checkImages(Paths *p){
 Path d,f;parent(d,p->file[ME]);
 for(int i=0;i<5;i++){
  if(i<3)set(f,p->file[i==0?GAME:i==1?ME:COOP]);
  else if(!join(f,d,i==3?L"me3-launcher.exe":L"me3_mod_host.dll"))return fail(D("ME3 path is too long.","Der ME3-Pfad ist zu lang."),0);
  if(!image64(f,i==2||i==4))return fail(D("Not a readable Windows x64 image. Check the selected file or extract a fresh copy.\r\n","Keine lesbare Windows-x64-Datei. Prüfe die ausgewählte Datei oder entpacke eine neue Kopie.\r\n"),f);
 }
 return 1;
}
