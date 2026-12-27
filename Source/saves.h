// Old snapshots and manual snapshots are never pruned. A completed v2
// automatic snapshot must have both a strict filename and its own marker.
#define HISTORY 600
static W snapshots[HISTORY][40];
static int historyCount;
static Path savedPrevious;
static int snapshotKind(S s){
 int n=len(s);if(n<19)return 0;
 for(int i=0;i<19;i++)if((i==8||i==15)?s[i]!='-':!digit(s[i]))return 0;
 if(n==19)return 1;
 if(s[n-1]<'1'||s[n-1]>'5')return 0;
 if(n==26&&begins(s+19,L"-Auto-"))return 2;
 if(n==28&&begins(s+19,L"-Manual-"))return 3;
 return 0;
}
static int after(S a,S b){while(*a&&*a==*b){a++;b++;}return *a>*b;}
static int marked(S p,S name){
 Path m;W key[50];
 return snapshotKind(name)==2&&join(m,p,L".dbc-auto")&&!(attr(m)&0x400)&&readtext(m,key,LEN(key))&&exact(key,name);
}
static void history(void){
 Path q;Find e;historyCount=0;
 if((attr(backups)&0x400)||!join(q,backups,L"*"))return;
 H h=FindFirstFileW(q,&e);if(h==BAD)return;
 do{
  if((e.attr&0x410)!=16||!snapshotKind(e.name))continue;
  int i=historyCount;
  if(i==HISTORY){if(!after(e.name,snapshots[i-1]))continue;i--;}
  else historyCount++;
  while(i&&after(e.name,snapshots[i-1])){set(snapshots[i],snapshots[i-1]);i--;}
  set(snapshots[i],e.name);
 }while(FindNextFileW(h,&e));FindClose(h);
}
static void prune(void){
 cleaned=0;if(retention<3||retention>50||(attr(backups)&0x400))return;
 history();int k=0;
 for(int i=0;i<historyCount;i++){
  S name=snapshots[i];Path path;
  if(snapshotKind(name)!=2||name[25]!=49+slot||!join(path,backups,name)||len(path)>245||(attr(path)&0x400))continue;
  if(!marked(path,name)||++k<=retention||eq(lastBackup,path))continue;
  path[len(path)+1]=0;
  ShellOp op={0};op.action=3;op.from=path;
  op.flags=0x40|0x10|0x4|0x400|0x1000;
  if(!SHFileOperationW(&op)&&!op.cancelled)cleaned++;
 }
}
static int recover(void){
 Path dst,stage;W name[90];
 if(running(L"nightreign.exe")||running(L"steam.exe"))return fail(D("Exit Nightreign and Steam before restoring to avoid a save conflict.","Beende Nightreign und Steam vor der Wiederherstellung, um Konflikte zu vermeiden."),0);
 Path par;parent(par,restoreFrom);
 if(!eq(par,backups)||!snapshotKind(leaf(restoreFrom))||(attr(restoreFrom)&0x410)!=16||(attr(backups)&0x400))
  return fail(D("Choose a completed local backup.","Wähle eine abgeschlossene lokale Sicherung."),0);
 join(dst,roam,L"Nightreign");U attributes=attr(dst);
 if(attributes!=~0u&&(attributes&0x410)!=16)return fail(D("Cannot restore over a linked or invalid save folder.","Der Spielstandsordner ist verknüpft oder ungültig. Die Wiederherstellung ist nicht möglich."),0);
 stamp(name);add(name,L"-Nightreign-staging");join(stage,roam,name);
 if(!CreateDirectoryW(stage,0))return winerr(D("Cannot stage the restore. ","Die Wiederherstellung konnte nicht vorbereitet werden. "),stage);
 snapCount=0;if(!copyTree(restoreFrom,stage,0)||!snapCount)return fail(D("The backup is empty, linked or unreadable. Your current saves are unchanged.","Die Sicherung ist leer, verknüpft oder unlesbar. Die aktuellen Spielstände sind unverändert."),0);
 if(running(L"steam.exe")||running(L"nightreign.exe"))return fail(D("Steam or the game opened during the restore. Your current saves are unchanged.","Steam oder das Spiel wurde während der Wiederherstellung gestartet. Die aktuellen Spielstände sind unverändert."),0);
 savedPrevious[0]=0;
 if(attributes!=~0u){
  stamp(name);add(name,L"-Nightreign-before-restore");join(savedPrevious,roam,name);
  if(!MoveFileW(dst,savedPrevious))return winerr(D("Cannot move the current saves. ","Die aktuellen Spielstände konnten nicht verschoben werden. "),dst);
 }
 if(!MoveFileW(stage,dst)){
  if(*savedPrevious&&!MoveFileW(savedPrevious,dst))return fail(D("Restore interrupted. Your previous saves are safe here. Move this folder back to Nightreign before starting the game.\r\n","Wiederherstellung unterbrochen. Hier liegen deine bisherigen Spielstände. Verschiebe den Ordner vor dem Spielstart zurück an den Speicherort „Nightreign“.\r\n"),savedPrevious);
  return fail(D("Restore failed. Previous saves are unchanged.","Wiederherstellung fehlgeschlagen. Die bisherigen Spielstände sind unverändert."),0);
 }
 return 1;
}
