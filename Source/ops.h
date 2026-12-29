// Create an independent snapshot. Never alter, move or delete a live game save.
static int snapCount;
static Path lastBackup;
static int copyTree(S src,S dest,int depth){
 Path from,to,glob;Find e;
 if(depth>12||!join(glob,src,L"*"))return fail(D("Save path too long. Back up this folder manually. ","Der Spielstandspfad ist zu lang. Sichere diesen Ordner manuell. "),src);
 H h=FindFirstFileW(glob,&e);
 if(h==BAD)return GetLastError()==2?1:winerr(D("Cannot read the save folder. ","Der Spielstandsordner ist nicht lesbar. "),src);
 int ok=1;
 for(;;){
  if(!eq(e.name,L".")&&!eq(e.name,L"..")&&!(depth==0&&eq(e.name,L".dbc-auto"))){
   if(!join(from,src,e.name)||!join(to,dest,e.name)){ok=fail(D("Backup path too long. ","Der Sicherungspfad ist zu lang. "),src);break;}
   if(e.attr&0x400){ok=fail(D("Save folder contains a link. Check it before backing up. ","Der Spielstandsordner enthält eine Verknüpfung. Prüfe sie vor der Sicherung. "),from);break;}
   if(e.attr&16){
    if(!CreateDirectoryW(to,0)){ok=winerr(D("Cannot create a backup folder. ","Der Sicherungsordner konnte nicht erstellt werden. "),to);break;}
    if(!copyTree(from,to,depth+1)){ok=0;break;}
   }else{
    if(!CopyFileW(from,to,1)){ok=winerr(D("Could not back up ","Sicherung fehlgeschlagen für "),from);break;}
    Info check;if(!GetFileAttributesExW(to,0,&check)||check.lo!=e.lo||check.hi!=e.hi){ok=fail(D("Backup size check failed for ","Die Dateigröße der Sicherung stimmt nicht überein bei "),from);break;}
    snapCount++;
   }
  }
  if(!FindNextFileW(h,&e)){if(GetLastError()!=18)ok=winerr(D("Could not finish reading ","Lesefehler bei "),src);break;}
 }
 FindClose(h);return ok;
}
static int snapshotAs(int manual){
 Path src,temp;W ts[100];snapCount=0;lastBackup[0]=0;
 join(src,roam,L"Nightreign");
 if(running(L"nightreign.exe"))return fail(D("Close Nightreign before backing up saves.","Schließe Nightreign, bevor du die Spielstände sicherst."),0);
 U a=attr(src);
 if(a==~0u){U e=GetLastError();return e==2||e==3?1:winerr(D("Cannot check the save folder. ","Der Spielstandsordner konnte nicht geprüft werden. "),src);}
 if(!(a&16)||(a&0x400))return fail(D("Check the Nightreign save directory. Linked folders require a manual backup.","Prüfe den Spielstandsordner von Nightreign. Verknüpfte Ordner müssen manuell gesichert werden."),0);
 stamp(ts);add(ts,manual?L"-Manual-":L"-Auto-");W id[2]={(W)(49+slot),0};add(ts,id);join(lastBackup,backups,ts);add(ts,L".partial");join(temp,backups,ts);
 if(!mkdir1(backups)||(attr(backups)&0x400)||!CreateDirectoryW(temp,0))return winerr(D("Cannot create the backup. ","Die Sicherung konnte nicht erstellt werden. "),temp);
 if(!copyTree(src,temp,0))return 0;
 if(!manual&&snapCount){
  Path m;if(!join(m,temp,L".dbc-auto")||!writeNew(m,leaf(lastBackup)))return 0;
 }
 if(!MoveFileW(temp,lastBackup))return winerr(D("Could not finish the backup. ","Die Sicherung konnte nicht abgeschlossen werden. "),temp);
 return 1;
}
static int snapshot(void){return snapshotAs(0);}
static H meProcess;
static int launch(Paths *p){
 Note args;Security sec={sizeof(Security),0,1};Startup si={0};Process pi;
 si.cb=sizeof si;si.flags=0x100;
 H out=CreateFileW(logname,0x40000000,3,&sec,2,128,0);
 if(out==BAD)return winerr(D("Could not open the launch log. ","Das Startprotokoll konnte nicht geöffnet werden. "),logname);
 H in=CreateFileW(L"NUL",0x80000000,3,&sec,3,0,0);
 if(in==BAD){CloseHandle(out);return fail(D("Could not open the Windows input device.","Das Windows-Eingabegerät konnte nicht geöffnet werden."),0);}
 si.in=in;si.out=si.err=out;
 set(args,L"\"");add(args,p->file[ME]);add(args,L"\" launch --game nightreign --exe \"");add(args,p->file[GAME]);
 add(args,L"\" --skip-steam-init --online=false -p \"");add(args,destination);add(args,L"\"");
 int ok=CreateProcessW(p->file[ME],args,0,0,1,0x08000000,0,root,&si,&pi);
 if(!ok)winerr(D("Windows could not start ME3. ","Windows konnte ME3 nicht starten. "),p->file[ME]);
 CloseHandle(out);CloseHandle(in);
 if(ok){meProcess=pi.process;CloseHandle(pi.thread);}
 return ok;
}
static int clipboard(S s){
 int size=(len(s)+1)*2;H h=GlobalAlloc(2,size);if(!h)return 0;
 W *p=GlobalLock(h);if(!p){GlobalFree(h);return 0;}put(p,size/2,s);GlobalUnlock(h);
 if(!OpenClipboard(window)){GlobalFree(h);return 0;}
 int ok=EmptyClipboard()&&SetClipboardData(13,h);
 CloseClipboard();if(!ok)GlobalFree(h);return ok;
}
