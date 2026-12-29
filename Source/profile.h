// Convert the stock v1 Daybreak launcher. All original files stay read-only.
static W source[LIMIT+1],product[LIMIT+P+1200],compareText[LIMIT+P+1200];
static Path root,package,regulation,destination,gameDir,saveName;
static W work[8192],dllEntry[P+96];
static int originalDLLs,fixSeen,externalList;
static U contentID,parts[6];
static Path enabledNative[48];
static int existsUnder(S d,S f){Path p;return join(p,d,f)&&file(p);}
static int looksMod(S p){
 Path q;
 return existsUnder(p,L"regulation.bin")||(join(q,p,L"chr")&&dir(q)&&join(q,p,L"action")&&dir(q));
}
static int fileID(S p,U *id,int part){
 static BYTE buf[65536];
 H h=CreateFileW(p,0x80000000u,7,0,3,0x08000080,0);if(h==BAD)return 0;
 U n=0,v=*id;int ok=1;
 for(;;){if(!ReadFile(h,buf,sizeof buf,&n,0)){ok=0;break;}if(!n)break;v=hashBytes(v,buf,n);parts[part]=hashBytes(parts[part],buf,n);}
 CloseHandle(h);if(ok)*id=v;return ok;
}
static W *unquote(W *s){
 W q=*s;if(q!='\''&&q!='"')return 0;
 W *in=s+1,*out=s;
 while(*in&&*in!=q){
  if(q=='"'&&*in=='\\'){in++;if(*in!='\\'&&*in!='"')return 0;}
  *out++=*in++;
 }
 if(!*in)return 0;
 W *rem=trim(in+1);if(*rem&&*rem!='#')return 0;
 *out=0;return s;
}
static int isRedirect(S n){
 return eq(n,L"cl_server_redirector.dll")||eq(n,L"server_redirector.dll")||eq(n,L"ServerRedirector.dll")||eq(n,L"cl-server-redirector.dll")||eq(n,L"server-redirector.dll");
}
static int resolve(Path p,S name){
 if(!name||!*name||len(name)>P-4||findstr(name,L"\"")||slash(*name))return 0;
 if(absolute(name)){put(p,P,name);return 1;}
 return join(p,root,name);
}
static int appendText(S s){return add(product,s)||fail(D("Daybreak profile is too large.","Das Daybreak-Profil ist zu groß."),0);}
static int putSeamless(void){
 return externalList?1:appendText(dllEntry);
}
typedef struct {int type,enabled,optional;Path path;int haspath;} Section;
static int complete(Section *v,int start,int *replaced,int *mods,int digest){
 if(v->type!=1&&v->type!=2)return 1;
 if(!v->haspath)return fail(D("A package or native DLL is missing its path. Select the original Daybreak launcher.","Bei einem Paket oder einer DLL fehlt der Pfad. Wähle den ursprünglichen Daybreak-Launcher."),0);
 S name=leaf(v->path);
 if(v->type==1){
  if(isRedirect(name)){
   if(++*replaced!=1)return fail(D("Multiple Server Redirector entries found. Select a clean profile.","Mehrere Einträge für Server Redirector gefunden. Wähle ein unverändertes Profil."),0);
   product[start]=0;
   return putSeamless();
  }
  if(v->enabled&&(eq(name,L"nrsc.dll")||eq(name,L"nighter.dll")||findstr(name,L"redirector")))
   return fail(D("This profile includes another multiplayer DLL. Pick the original launcher or use MMV mode. ","Dieses Profil enthält eine weitere Mehrspieler-DLL. Wähle den ursprünglichen Launcher oder die MMV-Methode. "),name);
  if(!v->enabled)return 1;
  if(!file(v->path)){
   if(v->optional)return 1;
   return fail(D("Daybreak DLL missing. Re-extract Daybreak or select MMV mode.\r\n","Eine Daybreak-DLL fehlt. Entpacke Daybreak erneut oder wähle die MMV-Methode.\r\n"),v->path);
  }
  if(originalDLLs<LEN(enabledNative))set(enabledNative[originalDLLs],v->path);
  originalDLLs++;
  if(digest&&!fileID(v->path,&contentID,4))return fail(D("Cannot read ","Lesefehler bei "),v->path);
 }else if(v->enabled){
  if(!dir(v->path))return fail(D("Missing mod folder. Extract the entire Daybreak archive.\r\n","Der Mod-Ordner fehlt. Entpacke das gesamte Daybreak-Archiv.\r\n"),v->path);
  (*mods)++;
  if(!package[0]||looksMod(v->path))set(package,v->path);
 }
 return 1;
}
static int makeProfile(int loose,S dll,int digest){
 originalDLLs=0;product[0]=0;saveName[0]=0;
 set(dllEntry,L"[[natives]]\r\npath = \"");
 if(!absolute(dll)||len(dll)>=P||findstr(dll,L"\""))return fail(D("Choose a local nrsc.dll file.","Wähle eine lokale Kopie von nrsc.dll."),0);
 add(dllEntry,dll);add(dllEntry,L"\"\r\nload_early = true\r\n\r\n");
 for(W *p=dllEntry;*p;p++)if(*p=='\\')*p='/';
 if(loose){
  if(!looksMod(package))return fail(D("Select the Daybreak mod folder containing regulation.bin, or drag the folder here.","Wähle den Daybreak-Mod-Ordner mit der Datei regulation.bin aus oder ziehe ihn hierher."),0);
  set(product,L"profileVersion = \"v1\"\r\nstart_online = false\r\n\r\n[[supports]]\r\ngame = \"nightreign\"\r\n\r\n[[packages]]\r\npath = \"");
  if(!appendText(package)||!appendText(L"\"\r\n\r\n"))return 0;
  for(W *p=product;*p;p++)if(*p=='\\')*p='/';
  return putSeamless();
 }
 package[0]=0;
 if(findstr(source,L"\"\"\"")||findstr(source,L"'''"))return fail(D("Multiline TOML strings need manual review. Use MMV mode for a folder-only launch.","Mehrzeilige TOML-Zeichenfolgen müssen manuell geprüft werden. Nutze die MMV-Methode, um nur den Mod-Ordner zu laden."),0);
 int version=0,online=0,mods=0,replaced=0,offset=0;
 Section v={0};v.enabled=1;
 W *cursor=source;
 if(!appendText(L"start_online = false\r\n"))return 0;
 while(*cursor){
  W *raw=line(&cursor);int n=len(raw);if(n&&raw[n-1]=='\r')raw[n-1]=0;
  if(!set(work,raw))return fail(D("A line in this profile is too long.","Eine Zeile in diesem Profil ist zu lang."),0);
  W *s=trim(work);
  if(*s=='['){
   if(!complete(&v,offset,&replaced,&mods,digest))return 0;
   W h[80];int j=0;
   while(*s&&*s!='#'&&j<78){if(*s!=' '&&*s!='\t')h[j++]=*s;s++;}h[j]=0;
   zero(&v,sizeof v);v.enabled=1;offset=len(product);
   v.type=eq(h,L"[[natives]]")?1:eq(h,L"[[packages]]")?2:eq(h,L"[[supports]]")?3:4;
   if(v.type==4&&(findstr(h,L"native")||findstr(h,L"package")))return fail(D("Unsupported nested profile section. Try MMV mode.","Verschachtelter Profilabschnitt nicht unterstützt. Probiere die MMV-Methode."),0);
  }else if(*s&&*s!='#'){
   W *val=s;while(*val&&*val!='=')val++;
   if(*val){
    *val++=0;W *key=trim(s);val=trim(val);
    if(eq(key,L"start_online")){
     if(v.type||online++||(!begins(val,L"true")&&!begins(val,L"false")))return fail(D("Unclear start_online setting in the launcher.","Die Einstellung start_online im Launcher ist nicht eindeutig."),0);
     continue;
    }
    if(!v.type&&eq(key,L"profileVersion")){
     S a=unquote(val);if(!a||!eq(a,L"v1")||version++)return fail(D("Expected a v1 Mod Engine 3 profile.","Es wird ein v1-Profil für Mod Engine 3 benötigt."),0);
    }else if(!v.type&&eq(key,L"savefile")){
     S a=unquote(val);if(!a||!*a||saveName[0]||eq(a,L"NR0000.sl2")||leaf(a)!=a||findstr(a,L":")||!set(saveName,a))return fail(D("Unsafe or ambiguous save file. Select the original Daybreak .me3.","Unsichere oder mehrdeutige Spielstandsdatei. Wähle die ursprüngliche .me3-Datei von Daybreak."),0);
    }else if(!v.type&&(eq(key,L"natives")||eq(key,L"packages")))return fail(D("Inline TOML lists are unsupported. Use MMV mode.","Inline-Listen in TOML werden nicht unterstützt. Verwende die MMV-Methode."),0);
    else if((v.type==1||v.type==2)&&eq(key,L"path")){
     if(v.haspath++||!resolve(v.path,unquote(val)))return fail(D("Unrecognized mod path. Check the original .me3 file.","Unbekannter Mod-Pfad. Prüfe die ursprüngliche .me3-Datei."),0);
    }else if(eq(key,L"enabled"))v.enabled=!begins(val,L"false");
    else if(eq(key,L"optional"))v.optional=begins(val,L"true");
    else if(v.type==3&&eq(key,L"game")){
     S a=unquote(val);if(!a||(!eq(a,L"nightreign")&&!eq(a,L"nr")&&!eq(a,L"nightrein")))return fail(D("Select a profile for Nightreign.","Wähle ein Profil für Nightreign."),0);
     raw=L"game = \"nightreign\"";
    }
   }
  }
  if(!appendText(raw)||!appendText(L"\r\n"))return 0;
 }
 if(!complete(&v,offset,&replaced,&mods,digest))return 0;
 if(!version||!mods||!looksMod(package))return fail(D("Select the original Daybreak .me3 beside its complete mod folder.","Wähle die ursprüngliche .me3-Datei von Daybreak neben dem vollständigen Mod-Ordner."),0);
 if(!replaced)return fail(D("No recognized Server Redirector in this launcher. Select MMV mode to load the mod folder directly.","Dieser Launcher enthält keinen erkannten Server Redirector. Mit der MMV-Methode kannst du den Mod-Ordner direkt laden."),0);
 return 1;
}
// Resolve only a local, relative package named by a profile during discovery.
// Never follow a profile's external paths during a disk search.
static int findPackage(S profile,Path result){
 Path baseDir;parent(baseDir,profile);
 W *cur=source;int section=0;
 while(*cur){
  W *s=trim(line(&cur));
  if(*s=='['){section=begins(s,L"[[packages]]");continue;}
  if(!section||!begins(s,L"path"))continue;
  s=trim(s+4);if(*s!='=')continue;
  S a=unquote(trim(s+1));
  if(!a||!*a||slash(*a)||findstr(a,L":")||findstr(a,L".."))continue;
  Path p;set(p,baseDir);int safe=1;
  while(*a){
   S end=a;while(*end&&!slash(*end))end++;
   if(end>a&&!(end-a==1&&*a=='.')){
    W part[260];if(end-a>=LEN(part)){safe=0;break;}
    put(part,(int)(end-a)+1,a);
    if(!add(p,L"\\")||!add(p,part)||(attr(p)&0x410)!=16){safe=0;break;}
   }
   a=*end?end+1:end;
  }
  if(safe&&looksMod(p)&&!existsUnder(p,L"nightreign.exe")){put(result,P,p);return 1;}
 }
 return 0;
}
static int prepare(Paths *c,int loose,int digest){
 Path p,d;error[0]=0;contentID=2166136261u;externalList=0;fixSeen=0;
 for(int i=0;i<6;i++)parts[i]=2166136261u;
 for(int i=0;i<COUNT;i++){
  S f=c->file[i];
  if(!absolute(f)||len(f)>=P-12||findstr(f,L"\"")||(!file(f)&&!(i==DAY&&loose&&dir(f))))
   return fail(i==GAME?D("Choose nightreign.exe from your working co-op installation.","Wähle nightreign.exe aus deiner funktionierenden Koop-Installation."):i==ME?D("Choose bin\\me3.exe from Mod Engine 3.","Wähle bin\\me3.exe aus Mod Engine 3."):i==COOP?D("Choose SeamlessCoop\\nrsc.dll.","Wähle SeamlessCoop\\nrsc.dll."):D("Select the original Daybreak .me3 file or choose MMV mode.","Wähle die ursprüngliche .me3-Datei von Daybreak oder die MMV-Methode."),0);
 }
 if(!eq(leaf(c->file[GAME]),L"nightreign.exe")||!eq(leaf(c->file[ME]),L"me3.exe")||!eq(leaf(c->file[COOP]),L"nrsc.dll"))return fail(D("Expected nightreign.exe, me3.exe and nrsc.dll.","Erwartet werden nightreign.exe, me3.exe und nrsc.dll."),0);
 parent(gameDir,c->file[GAME]);parent(d,c->file[ME]);
 if(!existsUnder(d,L"me3-launcher.exe")||!existsUnder(d,L"me3_mod_host.dll"))return fail(D("Incomplete ME3 installation. Extract the full Windows package, including the bin folder.","ME3 ist unvollständig. Entpacke das gesamte Windows-Paket einschließlich des Ordners „bin“."),0);
 fixSeen=existsUnder(gameDir,L"OnlineFix64.dll")||existsUnder(gameDir,L"OnlineFix.ini");
 parent(d,c->file[COOP]);
 if(!existsUnder(d,L"nrsc_settings.ini"))return fail(D("nrsc_settings.ini is missing. Select the DLL in your complete SeamlessCoop folder.","nrsc_settings.ini fehlt. Wähle die DLL im vollständigen Ordner „SeamlessCoop“."),0);
 join(p,gameDir,L"dlllist.txt");
 if(file(p)){
  Info dl;
  if(!GetFileAttributesExW(p,0,&dl)||dl.hi||(dl.lo&&!readtext(p,source,LEN(source))))
   return fail(D("Could not check dlllist.txt for duplicate loaders. Check its encoding or permissions.","Die Datei dlllist.txt konnte nicht auf doppelte Loader geprüft werden. Prüfe die Zeichenkodierung und die Zugriffsrechte."),0);
  if(!dl.lo)source[0]=0;
  W *s=source;while(*s){
   W *a=trim(line(&s));if(*a=='#'||*a==';'||begins(a,L"//"))continue;
   for(W *s=a;*s;s++)if(*s==';'||*s=='#'||(s[0]=='/'&&s[1]=='/')){*s=0;break;}
   if(findstr(a,L"server_redirector.dll")||findstr(a,L"server-redirector.dll")||findstr(a,L"serverredirector.dll")||findstr(a,L"nighter.dll"))return fail(D("Another multiplayer loader is active in the game’s dlllist.txt. Use your clean working Seamless installation.","In der Datei dlllist.txt ist ein weiterer Mehrspieler-Loader aktiv. Verwende deine funktionierende Seamless-Installation."),0);
   if(findstr(a,L"nrsc.dll"))externalList=1;
  }
 }
 if(externalList){
  join(p,gameDir,L"SeamlessCoop\\nrsc.dll");
  if(!eq(p,c->file[COOP]))return fail(D("Your game’s dlllist.txt already lists Seamless. Select that game’s own SeamlessCoop folder to avoid a conflict.","In dlllist.txt ist Seamless bereits eingetragen. Wähle den Ordner „SeamlessCoop“ dieser Spielinstallation, um Konflikte zu vermeiden."),0);
 }
 S day=c->file[DAY];parent(root,day);
 if(loose){
  if(dir(day)){set(package,day);if(!looksMod(package)){set(root,day);join(package,root,L"mod");}}
  else if(eq(leaf(day),L"regulation.bin")){set(package,root);parent(root,package);}
  else if(!readtext(day,source,LEN(source))||!findPackage(day,package))join(package,root,L"mod");
 }else{
  if(!ends(day,L".me3")||!readtext(day,source,LEN(source)))return fail(D("Select the original UTF-8 Daybreak launcher (.me3).","Wähle die ursprüngliche UTF-8-Datei des Daybreak-Launchers (.me3)."),0);
 }
 if(!makeProfile(loose,c->file[COOP],digest))return 0;
 join(regulation,package,L"regulation.bin");
 if(digest){
  if(join(p,gameDir,L"OnlineFix64.dll")&&file(p)&&!fileID(p,&contentID,5))return fail(D("Could not compare the installed Online-Fix DLL.","Die installierte Online-Fix-DLL konnte nicht verglichen werden."),0);
  if(!fileID(c->file[COOP],&contentID,3)||!fileID(c->file[GAME],&contentID,0)||!fileID(c->file[ME],&contentID,2))return fail(D("Could not read the game, ME3 or Seamless file. Close the game and retry.","Eine Spiel-, ME3- oder Seamless-Datei konnte nicht gelesen werden. Schließe das Spiel und versuche es erneut."),0);
  if(!fileID(regulation,&contentID,1))return fail(D("Cannot compare this mod without its regulation.bin. Play is still available for a folder with action and chr.","Zum Vergleichen fehlt regulation.bin. Du kannst das Spiel trotzdem starten, wenn die Ordner „action“ und „chr“ vorhanden sind."),0);
  BYTE flags[]={(BYTE)loose,(BYTE)externalList,(BYTE)fixSeen};contentID=hashBytes(contentID,flags,3);
 }
 return 1;
}
static int writeProfile(int loose){
 W name[128];U code=hashBytes(2166136261u,(const BYTE*)product,len(product)*2);
 wsprintfW(name,L"DB-Companion-%s-%08X.me3",loose?L"MMV":L"Full",code);
 if(!join(destination,root,name))return fail(D("Move Daybreak to a shorter folder path.","Verschiebe Daybreak an einen Ort mit kürzerem Pfad."),0);
 if(file(destination)){
  if(!readtext(destination,compareText,LEN(compareText))||len(compareText)!=len(product))return fail(D("Existing output file differs. Move this generated file aside first.\r\n","Die vorhandene Ausgabedatei weicht ab. Verschiebe diese erzeugte Datei zuerst.\r\n"),destination);
  for(int i=0;product[i];i++)if(product[i]!=compareText[i])return fail(D("Generated file was edited. Move it aside first.\r\n","Die erzeugte Datei wurde bearbeitet. Verschiebe sie zuerst.\r\n"),destination);
  return 1;
 }
 return writeNew(destination,product);
}
