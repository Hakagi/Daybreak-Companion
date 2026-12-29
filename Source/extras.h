// Portable preferences and local state. The schedule applies to all five profiles.
enum { EACH, DAILY, ASK, MANUAL };
static int skipCopy,compareAction;
static Path friendCode;
static S cadence(void){
 switch(schedule){
 case DAILY:return T("Daily per profile","يومياً لكل ملف","ڕۆژانە بۆ هەر پرۆفایل","Täglich je Profil");
 case ASK:return T("Ask before launch","اسأل قبل التشغيل","پێش دەستپێکردن بپرسە","Vor Start fragen");
 case MANUAL:return T("Manual only","يدوي فقط","تەنیا دەستی","Nur manuell");
 default:return T("Every launch","عند كل تشغيل","هەر جارێک","Bei jedem Start");
 }
}
static int dailyDone(void){
 W today[40];stamp(today);today[8]=0;
 history();
 for(int i=0;i<historyCount;i++){
  S n=snapshots[i];Path p;
  if(snapshotKind(n)==2&&n[25]==49+slot&&begins(n,today)&&join(p,backups,n)&&marked(p,n))return 1;
 }
 return 0;
}
static int beforePlay(void){
 snapCount=cleaned=0;lastBackup[0]=0;
 skipCopy=schedule==MANUAL||(schedule==ASK&&skipCopy)||(schedule==DAILY&&dailyDone());
 return skipCopy||snapshot();
}
static Q backupBytes;
static int usageFiles;
static int measure(S p,int depth){
 Path pattern,a;Find f;if(depth>20||(attr(p)&0x410)!=16||!join(pattern,p,L"*"))return 0;
 H h=FindFirstFileW(pattern,&f);if(h==BAD)return GetLastError()==2;
 int ok=1;
 do{
  if(eq(f.name,L".")||eq(f.name,L".."))continue;
  if(f.attr&0x400){ok=0;continue;}
  if(f.attr&16){if(!join(a,p,f.name)||!measure(a,depth+1))ok=0;}
  else{usageFiles++;backupBytes+=((Q)f.hi<<32)+f.lo;}
 }while(FindNextFileW(h,&f));
 if(GetLastError()!=18)ok=0;
 FindClose(h);return ok;
}
static W usageMessage[320];
static void storage(void){
 backupBytes=0;usageFiles=0;
 int ok=measure(backups,0);
 if(!ok&&!dir(backups)){set(usageMessage,D("No accessible backups folder.","Kein zugänglicher Sicherungsordner."));return;}
 wsprintfW(usageMessage,D("Save backups on this PC\r\n\r\n%u files    %u.%02u MiB\r\n","Sicherungen auf diesem PC\r\n\r\n%u Dateien    %u.%02u MiB\r\n"),
 usageFiles,(U)(backupBytes>>20),(U)((backupBytes&1048575)*100/1048576));
 add(usageMessage,cadence());
 if(!ok)add(usageMessage,D("\r\nPartial total. Links and unreadable items skipped.","\r\nTeilwert ohne Links und unlesbare Dateien."));
}
// Optional, user-selected ME3 native. Do not change the original game or profile.
static int fpsAllowed(S p){
 if(!absolute(p)||len(p)>P-20||!ends(p,L".dll")||isRedirect(leaf(p))||
    eq(leaf(p),L"nrsc.dll")||eq(leaf(p),L"me3_mod_host.dll")||eq(leaf(p),L"OnlineFix64.dll"))return 0;
 for(S c=p+2;*c;c++)if(*c<32||*c=='"'||*c==':')return 0;
 return !(attr(p)&0x400)&&image64(p,1);
}
static int addFps(int digest){
 if(!*fpsPath)return 1;
 if(!fpsAllowed(fpsPath))return fail(D("FPS mod missing or invalid. Choose Setup > FPS mod to disable it or reselect the x64 DLL.","FPS-Mod fehlt oder ist ungültig. Unter Einrichtung deaktivieren oder neu auswählen."),0);
 if(findstr(product,leaf(fpsPath)))return fail(D("This DLL already appears in the profile. Disable the extra FPS mod.","Diese DLL ist im Profil vorhanden. Deaktiviere den zusätzlichen FPS-Mod."),0);
 Path dll;set(dll,fpsPath);for(W *p=dll;*p;p++)if(slash(*p))*p='/';
 if(!appendText(L"\r\n[[natives]]\r\npath = \"")||!appendText(dll)||!appendText(L"\"\r\n"))return 0;
 if(originalDLLs<LEN(enabledNative))set(enabledNative[originalDLLs],fpsPath);
 originalDLLs++;
 if(digest&&!fileID(fpsPath,&contentID,4))return fail(L"Cannot compare FPS mod.",0);
 return 1;
}
// Per-component fingerprints share the legacy DBC2 read pass. No paths or INI text.
static void buildCode(W *out){
 wsprintfW(out,L"DBC3-%u-%u-%u-%u-%08X-%08X-%08X-%08X-%08X-%08X",
 loose,party>0?party:0,externalList,fixSeen,parts[0],parts[1],parts[2],parts[3],parts[4],parts[5]);
}
static int validCode(S s){
 if(!begins(s,L"DBC3-")||len(s)!=66)return 0;
 for(int i=5;i<66;i++){
  if(i<13){if(i%2==0?s[i]!='-':(!digit(s[i])||s[i]>(i==7?'6':'1')))return 0;}
  else if((i-13)%9==8?s[i]!='-':(!digit(s[i])&&(lower(s[i])<'a'||lower(s[i])>'f')))return 0;
 }
 return 1;
}
static int compareDetail(S mine,S theirs,Note result){
 if(!validCode(mine)||!validCode(theirs))return -1;
 static const W names[][32]={L"Mode",L"Party",L"Seamless loader",L"Local integration",L"Nightreign",L"Daybreak / regulation.bin",L"ME3",L"Seamless",L"Extra DLLs",L"Integration DLL"};
 W a[80],b[80];set(a,mine+5);set(b,theirs+5);
 for(int j=0;a[j];j++){if(a[j]=='-')a[j]='\n';if(b[j]=='-')b[j]='\n';}
 W *x=a,*y=b;int diff=0;
 put(result,R,D("Component    /    You    /    Friend\r\n\r\n","Komponente    /    Du    /    Freund\r\n\r\n"));
 for(int i=0;i<10;i++){
  S l=line(&x),r=line(&y);
  int same=eq(l,r),unknown=i==1&&(*l=='0'||*r=='0');
  plus(result,R,unknown?L"?  ":same?L"=  ":L"!  ");plus(result,R,names[i]);plus(result,R,L"    ");
  if(!unknown&&!same)diff++;
  for(int j=0;j<2;j++){
   S v=j?r:l;int on=*v=='1';
   plus(result,R,i==0?(on?L"MMV":L"Full"):i==1?(*v=='0'?L"?":v):i==2?(on?L"dlllist":L"ME3"):i==3?(on?L"Yes":L"No"):v);
   plus(result,R,j?L"\r\n":L"    /    ");
  }
 }
 plus(result,R,diff?D("\r\nMatch the marked settings and file versions, then compare again.","\r\nGleicht die markierten Einstellungen und Dateien ab."):D("\r\nNo known differences in checked items.","\r\nKeine bekannten Unterschiede."));
 plus(result,R,D("\r\n? = unknown. File codes are fingerprints. Check DLC, assets and passwords separately.","\r\n? = unbekannt. Dateicodes sind Fingerabdrücke. DLC, Inhalte und Passwort separat prüfen."));
 return diff;
}
static void workingFile(W *out){
 W n[40];wsprintfW(n,L"working-%d.txt",slot+1);join(out,base,n);
}
static int saveWorking(void){
 Path p;Note buf;workingFile(p);set(buf,loose?L"MMV\n":L"Full\n");
 for(int i=0;i<COUNT;i++){add(buf,paths.file[i]);add(buf,L"\n");}
 return atomicText(p,buf);
}
static int readWorking(Paths *next,int *mode){
 Path p;Note buf;workingFile(p);
 if(!readtext(p,buf,LEN(buf)))return 0;
 W *cur=buf,*m=line(&cur);
 if(!eq(m,L"Full")&&!eq(m,L"MMV"))return 0;
 *mode=eq(m,L"MMV");
 for(int i=0;i<COUNT;i++){
  S v=line(&cur);
  if(!absolute(v)||!put(next->file[i],P,v))return 0;
 }
 return !*cur&&!missingPaths(next,*mode);
}
static void logEvent(S event){
 Path p;W date[48],n[64];Note old,buf;
 join(p,base,L"history.txt");stamp(date);wsprintfW(n,L"  P%d  ",slot+1);
 set(buf,date);add(buf,n);add(buf,loose?L"MMV   ":L"Full   ");add(buf,event);
 add(buf,L"   |   Game ");add(buf,*gameVersion?gameVersion:L"?");add(buf,L" / Mod ");add(buf,*modVersion?modVersion:L"?");add(buf,L"\r\n");
 if(readtext(p,old,LEN(old))){
  W *cur=old;
  for(int i=1;i<30&&*cur;i++){S row=line(&cur);if(len(row)>235)break;add(buf,row);add(buf,L"\n");}
 }
 atomicText(p,buf);
}
static S compatibility(void){
 if(*meVersion&&newer(L"0.10.1",meVersion))return D("ME3 predates 0.10.1. Check for an update before launch.","ME3 ist älter als 0.10.1. Bitte auf Updates prüfen.");
 if(oldBuild)return D("Daybreak 2.1.9 Hotfix 1 with Nightreign below 1.3.3. Verify the mod requirements.","Daybreak 2.1.9 Hotfix 1 und Nightreign vor 1.3.3. Voraussetzungen prüfen.");
 if(!*gameVersion||!*meVersion||!*modVersion||!*seamVersion)return D("Some versions are unknown. Check the original downloads with your party.","Unbekannte Versionen. Vergleicht die Originaldownloads.");
 return D("File checks cannot guarantee version compatibility.","Dateiprüfungen garantieren keine Kompatibilität.");
}
