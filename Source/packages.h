#include "builtin.h"
static Path toolResult,repoName,feedFile;
static int repoOK(S s){
 if(len(s)>125||!len(s)||*s=='/'||ends(s,L"/")||findstr(s,L".."))return 0;
 int slashCount=0;
 while(*s){W c=lower(*s++);if(c=='/')slashCount++;else if(!digit(c)&&(c<'a'||c>'z')&&c!='-'&&c!='_'&&c!='.')return 0;}
 return slashCount==1;
}
static int shellJob(int job){
 Path system,exe,tmp;W ts[96];U n=GetSystemDirectoryW(system,P);
 if(!n||n>=P||!join(exe,system,L"WindowsPowerShell\\v1.0\\powershell.exe")||!file(exe))
  return fail(D("This optional action uses Windows PowerShell. Use manual selection on systems without it.","Diese Funktion benötigt Windows PowerShell. Wähle die Dateien manuell, falls PowerShell fehlt."),0);
 if(!mkdir1(toolDir)||(attr(toolDir)&0x400))return fail(D("Packages folder unavailable.","Der Ordner „Packages“ ist nicht verfügbar."),0);
 stamp(ts);set(tmp,job==INSTALL?L"ME3-":job==IMPORT?L"Import-":L"Query-");add(tmp,ts);
 if(!join(toolResult,toolDir,tmp))return fail(D("Packages path too long.","Der Pfad zum Ordner „Packages“ ist zu lang."),0);
 if(job==APPUPDATE){
  Path name;set(name,L"DaybreakCompanion-v");add(name,latest[2]);
  if(!eq(repoName,L"Hakagi/Daybreak-Companion")||!newer(latest[2],L"2.4.0")||!join(toolResult,folder,name))return fail(L"Invalid Companion release.",0);
 }
 S action=job==APPUPDATE?L"companion":job==CHECKUP?L"updates":job==SHORTCUT?L"shortcut":job==IMPORT?L"import":L"install";
 S input=job==APPUPDATE?latest[2]:job==CHECKUP?(repoOK(repoName)?repoName:L""):job==SHORTCUT?appExe:job==IMPORT?importFile:L"";
 static W args[32500];set(args,L"\"");add(args,exe);add(args,L"\" -NoLogo -NoProfile -NonInteractive -Command \"");add(args,script);add(args,L"\"");
 Startup si={0};si.cb=sizeof si;Process p={0};
 int ok=SetEnvironmentVariableW(L"DBC_ACTION",action)&&SetEnvironmentVariableW(L"DBC_INPUT",input)&&SetEnvironmentVariableW(L"DBC_OUT",toolResult)
     &&CreateProcessW(exe,args,0,0,0,0x08000000,0,system,&si,&p);
 SetEnvironmentVariableW(L"DBC_ACTION",0);SetEnvironmentVariableW(L"DBC_INPUT",0);SetEnvironmentVariableW(L"DBC_OUT",0);
 if(!ok)return fail(D("Windows could not start its optional package helper. You can still browse to extracted files.","Windows konnte die Paketverwaltung nicht starten. Du kannst entpackte Dateien weiterhin manuell auswählen."),0);
 CloseHandle(p.thread);U code=1;
 if(WaitForSingleObject(p.process,job==CHECKUP?80000:job==SHORTCUT?30000:1800000)==0)GetExitCodeProcess(p.process,&code);
 else code=18;
 CloseHandle(p.process);
 if(code){
  if(job==APPUPDATE)return fail(code==21?D("No matching stable ZIP and SHA-256 digest. Use GitHub Releases.","Passende stabile ZIP oder SHA-256 fehlt. Prüfe GitHub Releases."):code==22?D("Update destination exists or is linked. Check the folder.","Ziel existiert oder ist verknüpft. Prüfe den Ordner."):code==23?D("Update verification failed. Keep your current copy.","Prüfung fehlgeschlagen. Behalte die aktuelle Version."):D("Update incomplete. Check the folder and GitHub releases.","Update unvollständig. Prüfe Ordner und GitHub Releases."),0);
  switch(code){
   case 11:return fail(D("Official portable ZIP or SHA-256 metadata unavailable. Install ME3 manually from its official release.","Die offizielle portable ZIP oder die SHA-256-Prüfsumme fehlt. Installiere ME3 manuell von der offiziellen Downloadseite."),0);
   case 13:return fail(D("The ME3 download did not match the official checksum. Nothing was installed. Do not use this ZIP.","Die Prüfsumme des ME3-Downloads stimmt nicht mit der offiziellen Prüfsumme überein. Es wurde nichts installiert. Verwende diese ZIP-Datei nicht."),0);
   case 14:return fail(D("Not enough free space on the local app data drive.","Auf dem Laufwerk für lokale App-Daten ist nicht genug Speicherplatz frei."),0);
   case 15:return fail(D("The archive contains an unsafe, duplicate or overly long path, or it exceeds the size limits.","Das Archiv enthält einen unsicheren, doppelten oder zu langen Pfad oder überschreitet die Größenbeschränkung."),0);
   case 17:return fail(D("A Daybreak Companion shortcut already exists on the desktop.","Auf dem Desktop gibt es bereits eine Verknüpfung zu Daybreak Companion."),0);
   case 18:return fail(D("Operation timed out. It may be finishing independently. Check the Packages folder before retrying.","Zeitüberschreitung. Der Vorgang läuft eventuell im Hintergrund weiter. Prüfe vor einem erneuten Versuch den Ordner „Packages“."),0);
   default:return fail(job==IMPORT?D("Could not extract the ZIP. Check the available space, path lengths and archive format, or extract it manually.","Die ZIP-Datei konnte nicht entpackt werden. Prüfe Speicherplatz, Pfadlänge und Archivformat oder entpacke sie manuell."):job==SHORTCUT?D("Windows could not make the shortcut. Create one from File Explorer.","Windows konnte die Verknüpfung nicht erstellen. Verwende dafür den Datei-Explorer."):D("Could not access the release service. Check your connection or use a local ZIP.","Der Updatedienst ist nicht erreichbar. Prüfe die Verbindung oder verwende eine lokale ZIP-Datei."),0);
  }
 }
 if(job==INSTALL||job==IMPORT){
  zero(&search,sizeof search);zero(hits,sizeof hits);
  search.deadline=GetTickCount64()+15000;
  deepScan=1;scanFolder(toolResult,10,1);deepScan=0;collapseDayHits();
  if(job==IMPORT&&!*search.result.file[DAY]&&looksMod(toolResult))candidate(DAY,toolResult,20);
  for(int i=0;i<COUNT;i++)if(hits[i]>1)search.ambiguous[i]=1;
  if(job==INSTALL&&!search.result.file[ME][0])return fail(D("ME3 archive extracted but no me3.exe was found. Check ","Das ME3-Archiv wurde entpackt, aber me3.exe fehlt. Prüfe diesen Ordner: "),toolResult);
 }
 return 1;
}
static W nearby[60];
static void localReleases(S d){
 Path glob;if(!join(glob,d,L"DaybreakCompanion-v*-win64.zip"))return;
 Find e;H h=FindFirstFileW(glob,&e);if(h==BAD)return;
 do{W v[60];if(!(e.attr&16)&&version(e.name,v)&&newer(v,L"2.4.0")&&(!*nearby||newer(v,nearby)))set(nearby,v);}while(FindNextFileW(h,&e));
 FindClose(h);
}
static void updateInfo(void){
 W out[512];zero(latest,sizeof latest);
 if(readtext(toolResult,out,LEN(out))){W *cursor=out;for(int i=0;i<3;i++)version(line(&cursor),latest[i]);}
}
static void updateSummary(void){
 set(summaryVersion,L"ME3 ");add(summaryVersion,*latest[0]?latest[0]:L"—");
 add(summaryVersion,L"   /   Daybreak ");add(summaryVersion,*latest[1]?latest[1]:L"—");
 add(summaryVersion,L"   /   App ");add(summaryVersion,*latest[2]?latest[2]:*nearby?nearby:L"—");
}

static int startRemoval(void){
 Path dir,exe;W id[32];static W cmd[32500];U size=GetSystemDirectoryW(dir,P);
 if(!size||size>=P||!join(exe,dir,L"WindowsPowerShell\\v1.0\\powershell.exe")||!file(exe))
  return fail(D("Windows PowerShell is required for the removal preview.","Für die Vorschau ist Windows PowerShell erforderlich."),0);
 wsprintfW(id,L"%u",GetCurrentProcessId());
 set(cmd,L"\"");add(cmd,exe);add(cmd,L"\" -NoLogo -NoProfile -STA -Command \"");
 if(!add(cmd,maintenance)||!add(cmd,L"\""))return fail(L"Removal preview too large.",0);
 Startup si={0};si.cb=sizeof si;Process proc={0};
 int ok=SetEnvironmentVariableW(L"DBC_PARENT",id)&&SetEnvironmentVariableW(L"DBC_EXE",appExe)&&
  CreateProcessW(exe,cmd,0,0,0,0x08000000,0,dir,&si,&proc);
 SetEnvironmentVariableW(L"DBC_PARENT",0);SetEnvironmentVariableW(L"DBC_EXE",0);
 if(!ok)return winerr(L"Could not open removal preview. ",exe);
 CloseHandle(proc.thread);CloseHandle(proc.process);return 1;
}
