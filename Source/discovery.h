// Bounded local search. Skip directory links and never open a discovered executable here.
typedef struct {Paths result;int score[COUNT],ambiguous[COUNT],visited;Q deadline;} Scan;
static Scan search;
#define MAXHITS 40
static Path matches[COUNT][MAXHITS];
static int hits[COUNT],deepScan;
static U interrupted,visited;
static H matchLock,profileLock,progressLock;
static int includeUSB,quality[COUNT],activeRoot[26],rootQueue[26],rootCount;
static U nextRoot;
static Q scanStart;
static Path currentFolder;
static void startProgress(void){
 scanStart=GetTickCount64();currentFolder[0]=0;zero(activeRoot,sizeof activeRoot);
}
static void progressText(void){
 W letters[100]={0};Path path;
 AcquireSRWLockExclusive(&progressLock);
 for(int i=0;i<26;i++)if(activeRoot[i]){W drive[]={(W)('A'+i),':',' ',0};add(letters,drive);}
 set(path,currentFolder);
 ReleaseSRWLockExclusive(&progressLock);
 U secs=(U)((GetTickCount64()-scanStart)/1000);
 wsprintfW(heading,T("Folders %u   /   %u:%02u   /   ","المجلدات %u   /   %u:%02u   /   ","فۆڵدەرەکان %u   /   %u:%02u   /   ","Ordner %u   /   %u:%02u   /   "),__atomic_load_n(&visited,__ATOMIC_RELAXED),secs/60,secs%60);
 add(heading,letters);set(subline,path);
}
static int allowedDrive(S rootDir){
 U kind=GetDriveTypeW(rootDir);
 return kind==3||(includeUSB&&kind==2);
}
static int allowedLocation(S path){
 return absolute(path)&&allowedDrive((W[]){path[0],':','\\',0});
}
static int betterName(S a,S b){
 while(*a&&lower(*a)==lower(*b)){a++;b++;}
 return lower(*a)<lower(*b);
}
static int shouldStop(void){return __atomic_load_n(&interrupted,__ATOMIC_RELAXED)!=0;}
static void collect(int i,S p){
 if(!*p||len(p)>=P-12)return;
 for(int j=0;j<hits[i];j++)if(eq(p,matches[i][j]))return;
 if(hits[i]<MAXHITS)set(matches[i][hits[i]++],p);
}
static int validName(int i,S p){
 S n=leaf(p);
 if(i==GAME)return eq(n,L"nightreign.exe");
 if(i==ME)return eq(n,L"me3.exe");
 if(i==COOP)return eq(n,L"nrsc.dll");
 return ends(n,L".me3")&&!begins(n,L"DB-Companion-")&&!begins(n,L"Daybreak-Seamless")&&!begins(n,L"nightreign-default");
}
static void ranked(int i,S p,int rank){
 collect(i,p);
 if(!*p||len(p)>=P-12||search.score[i]>rank)return;
 if(search.score[i]==rank&&!eq(p,search.result.file[i])){search.ambiguous[i]=1;if(betterName(p,search.result.file[i]))set(search.result.file[i],p);return;}
 if(rank>search.score[i])search.ambiguous[i]=0;
 search.score[i]=rank;set(search.result.file[i],p);
}
static void candidate(int i,S p,int rank){
 AcquireSRWLockExclusive(&matchLock);ranked(i,p,rank);ReleaseSRWLockExclusive(&matchLock);
}
static void gameAt(S f,int bonus){
 Path d,p;parent(d,f);join(p,d,L"SeamlessCoop\\nrsc.dll");
 int rank=10+bonus+(existsUnder(d,L"regulation.bin")?22:0)+(file(p)?50:0)+(existsUnder(d,L"OnlineFix64.dll")?10:0);
 candidate(GAME,f,rank);
}
static void dayAt(S p){
 if(!validName(DAY,p))return;
 // The small UTF-8 decoder buffers are shared. Only profile reads serialize.
 AcquireSRWLockExclusive(&profileLock);
 if(readtext(p,source,LEN(source))&&findstr(source,L"[[packages]]")){
  int named=findstr(leaf(p),L"daybreak")||findstr(leaf(p),L"more map")||findstr(leaf(p),L"mmv");
  int db=findstr(source,L"daybreak")||findstr(source,L"nr0000.db2");
  int redirect=findstr(source,L"redirector.dll")!=0;
  int nr=findstr(source,L"nightreign")||findstr(source,L"nightrein");
  Path packageDir;
  if((named||db||(nr&&redirect))&&findPackage(p,packageDir))
   candidate(DAY,p,45+15*named+15*db+15*redirect);
 }
 ReleaseSRWLockExclusive(&profileLock);
}
static void checkME(S d,S f){
 int complete=existsUnder(d,L"me3-launcher.exe")&&existsUnder(d,L"me3_mod_host.dll");
 candidate(ME,f,complete?70:10);
}
static int useful(S n){
 return findstr(n,L"nightreign")||findstr(n,L"night reign")||findstr(n,L"daybreak")||findstr(n,L"me3")||findstr(n,L"modengine")||findstr(n,L"mod engine")||findstr(n,L"more map")||findstr(n,L"more_map")||begins(n,L"mmv")||begins(n,L"elden ring")||eq(n,L"game")||eq(n,L"games")||eq(n,L"seamlesscoop")||eq(n,L"mods")||eq(n,L"modding")||eq(n,L"bin")||eq(n,L"tools")||eq(n,L"nr")||eq(n,L"steam")||eq(n,L"steamlibrary")||eq(n,L"steamapps")||eq(n,L"common");
}
static void walk(S d,int depth,int broad,int *budget){
 if(shouldStop()||(!deepScan&&(*budget<=0||GetTickCount64()>search.deadline))||!absolute(d))return;
 U a=attr(d);if(a==~0u||!(a&16)||(a&0x400))return;
 (*budget)--;
 __atomic_add_fetch(&visited,1,__ATOMIC_RELAXED);
 AcquireSRWLockExclusive(&progressLock);set(currentFolder,d);ReleaseSRWLockExclusive(&progressLock);
 Path glob,p;
 if(((deepScan&&findstr(d,L"Import-"))||begins(leaf(d),L"Import-")||findstr(leaf(d),L"daybreak")||findstr(leaf(d),L"more map")||begins(leaf(d),L"mmv"))&&join(p,d,L"mod")&&looksMod(p))
  candidate(DAY,p,20);
 Find entry;if(!join(glob,d,L"*"))return;
 H h=FindFirstFileW(glob,&entry);if(h==BAD)return;
 int seen=0;
 do{
  S n=entry.name;if(n[0]=='.'||(entry.attr&0x406)||!join(p,d,n))continue;
  if(shouldStop()||(!deepScan&&(*budget<0||++seen>6000||GetTickCount64()>search.deadline)))break;
  if(entry.attr&16){
   if(ends(n,L".partial")||eq(n,L"Windows")||eq(n,L"$Recycle.Bin")||eq(n,L"System Volume Information")||eq(n,L"WinSxS"))continue;
   if(depth>0&&(deepScan||begins(n,L"Import-")||begins(n,L"ME3-")||useful(n)||(broad&& !eq(n,L"mod")&&!eq(n,L"node_modules")&&!eq(n,L"appdata")&&!eq(n,L"windows"))))
    walk(p,depth-1,eq(n,L"games")||eq(n,L"mods")||findstr(n,L"nightreign")||findstr(n,L"night reign"),budget);
  }else if(validName(GAME,p))gameAt(p,0);
  else if(validName(ME,p))checkME(d,p);
  else if(validName(COOP,p))candidate(COOP,p,existsUnder(d,L"nrsc_settings.ini")?65:10);
  else if(ends(n,L".me3"))dayAt(p);
  else if(deepScan&&eq(n,L"regulation.bin")&&!existsUnder(d,L"nightreign.exe")){
   Path a,b;
   if(join(a,d,L"action")&&join(b,d,L"chr")&&dir(a)&&dir(b)){
    if(findstr(d,L"daybreak")||findstr(d,L"more map")||findstr(d,L"mmv"))candidate(DAY,d,25);
    else {AcquireSRWLockExclusive(&matchLock);collect(DAY,d);ReleaseSRWLockExclusive(&matchLock);}
   }
  }
 }while(FindNextFileW(h,&entry));
 FindClose(h);
}
static void scanFolder(S d,int depth,int broad){
 if(!allowedLocation(d))return;
 int budget=1200;walk(d,depth,broad,&budget);
}
static void steamAt(S library){
 Path p,q;
 if(!absolute(library))return;
 join(p,library,L"steamapps\\common\\ELDEN RING NIGHTREIGN\\Game");
 join(q,p,L"nightreign.exe");if(file(q))gameAt(q,1);
}
static void libraries(S steam){
 static W vdf[LIMIT+1];Path p;
 if(!allowedLocation(steam))return;
 steamAt(steam);join(p,steam,L"steamapps\\libraryfolders.vdf");
 if(!readtext(p,vdf,LEN(vdf)))return;
 W *cur=vdf;
 while(*cur){
  W *a=trim(line(&cur));if(!begins(a,L"\"path\""))continue;
  a=trim(a+6);if(*a++!='"')continue;
  int i=0;while(*a&&*a!='"'&&i<P-1){if(a[0]=='\\'&&a[1]=='\\')a++;p[i++]=*a++;}
  p[i]=0;if(absolute(p)&&allowedDrive((W[]){p[0],':','\\',0}))steamAt(p);
 }
}
static void nextToGame(Paths *paths,int force){
 Path d,q;if(!paths->file[GAME][0])return;
 parent(d,paths->file[GAME]);join(q,d,L"SeamlessCoop\\nrsc.dll");
 if(file(q)&&(force||!file(paths->file[COOP])))set(paths->file[COOP],q);
 else if(force)paths->file[COOP][0]=0;
}
// Count a Daybreak launcher and its own mod folder as one installation.
static void collapseDayHits(void){
 for(int i=hits[DAY]-1;i>=0;i--){
  S name=matches[DAY][i];if(!eq(leaf(name),L"mod")||eq(name,search.result.file[DAY]))continue;
  Path baseDir;parent(baseDir,name);
  for(int j=0;j<hits[DAY];j++){
   if(!ends(matches[DAY][j],L".me3"))continue;
   Path parentDir;parent(parentDir,matches[DAY][j]);
   if(!eq(parentDir,baseDir))continue;
   hits[DAY]--;for(int k=i;k<hits[DAY];k++)set(matches[DAY][k],matches[DAY][k+1]);break;
  }
 }
}
static U driveWorker(H unused){
 (void)unused;
 while(!shouldStop()){
  U j=__atomic_fetch_add(&nextRoot,1,__ATOMIC_RELAXED);if(j>=(U)rootCount)break;
  int i=rootQueue[j];W drive[]={(W)('A'+i),':','\\',0};Path p;
  AcquireSRWLockExclusive(&progressLock);activeRoot[i]=1;ReleaseSRWLockExclusive(&progressLock);
  join(p,drive,L"SteamLibrary");steamAt(p);
  scanFolder(drive,deepScan?48:5,0);
  AcquireSRWLockExclusive(&progressLock);activeRoot[i]=0;ReleaseSRWLockExclusive(&progressLock);
 }
 return 0;
}
static void drivePool(void){
 U drives=GetLogicalDrives();rootCount=0;nextRoot=0;
 for(int i=0;i<26;i++)if(drives&(1u<<i)){
  W drive[]={(W)('A'+i),':','\\',0};
  if(allowedDrive(drive))rootQueue[rootCount++]=i;
 }
 H th[3];int n=0;
 for(int i=1;i<rootCount&&i<=3&&!shouldStop();i++){
  H h=CreateThread(0,0,driveWorker,0,0,0);
  if(h)th[n++]=h;
 }
 driveWorker(0);
 for(int i=0;i<n;i++){WaitForSingleObject(th[i],~0u);CloseHandle(th[i]);}
}
static int pathExists(int i,S f,int mode){
 if(!absolute(f))return 0;
 if(i==DAY&&mode){
  if(dir(f)){Path sub;return looksMod(f)||(join(sub,f,L"mod")&&looksMod(sub));}
  if(eq(leaf(f),L"regulation.bin"))return file(f);
 }
 return validName(i,f)&&file(f);
}
static int missingPaths(Paths *c,int mode){
 for(int i=0;i<COUNT;i++)if(!pathExists(i,c->file[i],mode))return 1;
 return 0;
}
static void detect(Paths *current,int loose){
 zero(hits,sizeof hits);zero(&search,sizeof search);search.deadline=GetTickCount64()+8500;
 __atomic_store_n(&visited,0,__ATOMIC_RELAXED);
 for(int i=0;i<COUNT;i++)if(pathExists(i,current->file[i],loose))candidate(i,current->file[i],100);
 Path t,p;U cb=sizeof t;
 if(RegGetValueW((H)(I)-2147483647,L"Software\\Valve\\Steam",L"SteamPath",2,0,t,&cb)==0)libraries(t);
 if(env(t,L"ProgramFiles(x86)")){join(p,t,L"Steam");libraries(p);}
 join(p,local,L"Programs\\garyttierney\\me3");scanFolder(p,2,0);
 scanFolder(toolDir,6,1);
 if(!deepScan){scanFolder(folder,3,0);parent(p,folder);scanFolder(p,2,0);
 join(p,home,L"Desktop");scanFolder(p,4,0);join(p,home,L"Downloads");scanFolder(p,4,0);
 join(p,home,L"Documents");scanFolder(p,3,0);join(p,home,L"Games");scanFolder(p,4,1);
 }
 search.deadline=GetTickCount64()+8500;
 drivePool();
 search.visited=__atomic_load_n(&visited,__ATOMIC_RELAXED);
 collapseDayHits();
 Paths *r=&search.result;
 if(search.score[GAME]&&search.score[COOP]<100){
  Path old;set(old,r->file[COOP]);nextToGame(r,1);if(!*r->file[COOP])set(r->file[COOP],old);else {
   collect(COOP,r->file[COOP]);search.ambiguous[COOP]=0;
   parent(p,r->file[COOP]);search.score[COOP]=existsUnder(p,L"nrsc_settings.ini")?85:10;
  }
 }
 for(int i=0;i<COUNT;i++){
  if(hits[i]>1&&search.score[i]<100&&!(i==COOP&&search.score[i]==85))search.ambiguous[i]=1;
  if(!search.score[i]&&hits[i])search.ambiguous[i]=1;
  if(hits[i]==MAXHITS&&search.score[i]){
   int seen=0;for(int j=0;j<MAXHITS;j++)if(eq(matches[i][j],r->file[i]))seen=1;
   if(!seen)set(matches[i][MAXHITS-1],r->file[i]);
  }
  if(search.score[i]>0&&search.score[i]<30)search.ambiguous[i]=1;
 }
 *current=*r;
}
