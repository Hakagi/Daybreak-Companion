static void run(int task);
static void wizardNext(void);
static void refreshPaths(void){
 confirmed=0;team[0]=0;refreshFiles();summary();
}
static void showError(void){
 status(2,T("Action stopped","توقف الإجراء","کارەکە وەستا","Vorgang abgebrochen"),T("Review the message or use Setup → Diagnose.","راجع الرسالة أو استخدم التشخيص.","نامەکە بخوێنەوە یان هۆکارەکە بپشکنە.","Lies die Meldung oder öffne „Einrichtung → Diagnose“."));
 info(*error?error:D("Unable to complete the action.","Der Vorgang konnte nicht abgeschlossen werden."),0x10);
}
static void openPath(S p){
 if(!p||(!file(p)&&!dir(p))||ShellExecuteW(window,L"open",p,0,0,1)<=32)info(T("File unavailable. Check the selected paths.","تعذر فتح الملف. تحقق من المسارات.","فایل نەدۆزرایەوە. ڕێڕەوەکان بپشکنە.","Datei nicht verfügbar. Prüfe die ausgewählten Pfade."),0x30);
}
static H menu(void){return CreatePopupMenu();}
static void option(H h,int key,S s,int selected){
 W out[2100];int j=0;
 while(*s&&j<2096){if(*s=='&')out[j++]='&';out[j++]=*s++;}out[j]=0;
 AppendMenuW(h,selected?8:0,key,out);
}
static int pick(H h,int id){
 Rect r={0};if(!visible(id))id=TAB1;
 GetWindowRect(buttons[id],&r);
 int x=TrackPopupMenu(h,0x182,r.x,r.b,0,window,0);DestroyMenu(h);return x;
}
static int chooseLanguage(int id){
 H h=menu();
 option(h,1,L"English",language==0);option(h,4,L"Deutsch",language==3);
 option(h,2,L"العربية",language==1);option(h,3,L"کوردی • سۆرانی",language==2);
 return pick(h,id)-1;
}
static int triple(int id,S a,S b,S c,int active){
 H h=menu();option(h,1,a,active==0);option(h,2,b,active==1);option(h,3,c,active==2);
 return pick(h,id)-1;
}
static int browse(Path value,S filter,S titleText,S initial){
 value[0]=0;Open dlg={0};
 dlg.size=sizeof dlg;dlg.owner=window;dlg.file=value;dlg.max=P;dlg.title=titleText;dlg.index=1;
 dlg.dir=initial&&*initial?initial:0;dlg.flags=0x180c;dlg.filter=filter;
 return GetOpenFileNameW(&dlg);
}
static void assign(int i,S f){
 if(i==DAY&&(eq(leaf(f),L"regulation.bin")||dir(f)))loose=1;
 else if(i==DAY&&!validName(DAY,f)){info(D("Select the original Daybreak .me3 file or choose its mod folder in MMV mode.","Wähle die ursprüngliche .me3-Datei von Daybreak oder im MMV-Modus den Mod-Ordner."),0x30);return;}
 else if(i!=DAY&&!validName(i,f)){info(hint(i),0x30);return;}
 if(!absolute(f)||len(f)>=P-12||(!file(f)&&!dir(f))){info(D("Choose a local file on a drive letter.","Wähle eine lokale Datei auf einem Laufwerk mit Laufwerksbuchstaben."),0x30);return;}
 set(paths.file[i],f);ambiguous[i]=0;quality[i]=100;
 if(i==GAME){
  Path old;set(old,paths.file[COOP]);nextToGame(&paths,1);
  if(!*paths.file[COOP]&&file(old))set(paths.file[COOP],old);
  if(!eq(old,paths.file[COOP])){ambiguous[COOP]=0;quality[COOP]=85;}
 }
 collect(i,f);if(i==GAME)collect(COOP,paths.file[COOP]);refreshPaths();
}
static void dropped(S p){
 Path f;
 if(ends(p,L".zip")&&file(p)){set(importFile,p);if(confirm(T("Extract this trusted ZIP to a new local folder?","فك هذا الأرشيف الموثوق في مجلد جديد؟","ئەم ZIP ـە لە فۆڵدەرێکی نوێدا بکرێتەوە؟","Vertraust du dieser ZIP-Datei und möchtest du sie in einen neuen lokalen Ordner entpacken?")))run(IMPORT);return;}
 if(dir(p)){
  if(join(f,p,L"nightreign.exe")&&file(f)){assign(GAME,f);return;}
  if(join(f,p,L"Game\\nightreign.exe")&&file(f)){assign(GAME,f);return;}
  if(join(f,p,L"bin\\me3.exe")&&file(f)){assign(ME,f);return;}
  if(join(f,p,L"me3.exe")&&file(f)){assign(ME,f);return;}
  if(join(f,p,L"nrsc.dll")&&file(f)){assign(COOP,f);return;}
  if(looksMod(p)){assign(DAY,p);return;}
  if(join(f,p,L"mod")&&looksMod(f)){
   Find item;Path g;join(g,p,L"*.me3");H h=FindFirstFileW(g,&item);
   if(h!=BAD){do{if(validName(DAY,item.name)&&join(g,p,item.name)){FindClose(h);assign(DAY,g);return;}}while(FindNextFileW(h,&item));FindClose(h);}
   assign(DAY,f);return;
  }
 }else{
  for(int i=0;i<COUNT;i++)if(validName(i,p)){assign(i,p);return;}
  if(eq(leaf(p),L"regulation.bin")){assign(DAY,p);return;}
 }
 info(D("Drop nightreign.exe, the original Daybreak .me3, a complete mod folder, me3.exe or nrsc.dll.","Ziehe nightreign.exe, die ursprüngliche Daybreak-Datei (.me3), einen vollständigen Mod-Ordner, me3.exe oder nrsc.dll hierher."),0x30);
}
static int choose(int i,int ask){
 Path f,d;d[0]=0;
 if(ask&&hits[i]){
  H h=menu();option(h,1,T("Browse on this PC…","استعراض الملفات…","گەڕان لە کۆمپیوتەر…","Auf diesem PC suchen…"),0);
  for(int j=0;j<hits[i];j++)option(h,2+j,matches[i][j],eq(paths.file[i],matches[i][j]));
  int choice=pick(h,SEL0+i);if(!choice)return 0;
  if(choice>1){assign(i,matches[i][choice-2]);return 1;}
 }
 if(*paths.file[i])parent(d,paths.file[i]);
 else if(i==COOP&&*paths.file[GAME])parent(d,paths.file[GAME]);
 S filter=i==GAME?L"Nightreign\0nightreign.exe\0":i==ME?L"Mod Engine 3\0me3.exe\0":i==COOP?L"Seamless Co-op\0nrsc.dll\0":D("Daybreak launcher or mod\0*.me3;regulation.bin\0","Daybreak-Launcher oder Mod\0*.me3;regulation.bin\0");
 if(!browse(f,filter,hint(i),d))return 0;
 assign(i,f);return *paths.file[i]!=0;
}
static void editBegin(int which){
 if(which==1&&!iniRead()){info(D("First select the nrsc.dll file beside nrsc_settings.ini.","Wähle zuerst die Datei nrsc.dll im selben Ordner wie nrsc_settings.ini."),0x30);return;}
 editor=which;SendMessageW(editorBox,0xc5,editor==1?32765:editor==2?38:editor==3?24:125,0);
 SetWindowTextW(editorBox,editor==1?iniBefore:editor==2?profileLabel(slot):editor==3?brand:editor==5?L"":repoName);
 redraw();SetFocus(editorBox);SendMessageW(editorBox,0xb1,0,editor==1?0:-1);
}
static void runOrRepair(int task);
static void editEnd(int save){
 if(save){
  int size=GetWindowTextLengthW(editorBox);
  if(size>=LEN(iniBuffer)-1){info(D("This file is too large for the built-in editor.","Diese Datei ist zu groß für den integrierten Editor."),0x30);return;}
  GetWindowTextW(editorBox,iniBuffer,LEN(iniBuffer));
  if(editor==5){
   if(!validCode(trim(iniBuffer))){info(D("Use Compare setup > Copy detailed code on both PCs.","Auf beiden PCs den detaillierten DBC3-Code verwenden."),48);return;}
   set(friendCode,trim(iniBuffer));editor=0;SetWindowTextW(editorBox,L"");summary();compareAction=3;runOrRepair(COMPARE);return;
  }
  if(editor==1){
   if(!exact(iniBuffer,iniBefore)){
    if(!confirm(T("Back up and replace the selected nrsc_settings.ini?","حفظ نسخة وتحديث ملف الإعدادات؟","کۆپییەک بپارێزرێت و ڕێکخستنەکان بگۆڕدرێن؟","Die ausgewählte Datei nrsc_settings.ini sichern und ersetzen?")))return;
    if(!iniWrite(iniBuffer)){showError();return;}
   }
  }else{
   W *v=trim(iniBuffer);
   if((editor!=4&&!*v)||findstr(v,L"\n")||findstr(v,L"\r")||findstr(v,L"\t")||(editor==4&&*v&&!repoOK(v))){info(D("Use one line. Enter a GitHub repository in the format owner/repository.","Verwende eine einzige Zeile. Gib die GitHub-Quelle im Format „Inhaber/Repository“ an."),0x30);return;}
   if(editor==2&&!exact(profileLabel(slot),v))set(labels[slot],v);
   if(editor==3)set(brand,v);
   if(editor==4){
    if(!*v)v=L"Hakagi/Daybreak-Companion";
    if(!atomicText(feedFile,v)){showError();return;}
    set(repoName,v);latest[2][0]=0;updateSummary();
   }
   if(!prefsWrite()){showError();return;}
  }
 }
 editor=0;SetWindowTextW(editorBox,L"");summary();SetFocus(buttons[TAB0+tab]);
}
static void partyEdit(void){
 party=iniRead()?getParty(iniBefore,0):-2;
 if(!party){summary();return;}
 if(party<0){
  info(T("Expected exactly one valid player_count entry. Open Edit settings to check the selected INI file.","لم يتم العثور على خيار player_count واضح. تحقق من الملف.","هەڵبژاردەی player_count دیار نییە. فایلەکە بپشکنە.","Die INI muss genau einen gültigen Eintrag für player_count enthalten. Prüfe sie unter „INI bearbeiten“."),0x30);return;
 }
 H h=menu();for(int i=1;i<=6;i++){W v[90];wsprintfW(v,L"%d",i);option(h,i,v,party==i);}
 int n=pick(h,PARTY);if(!n)return;
 set(iniBuffer,iniBefore);W *target=0;if(getParty(iniBuffer,&target)<1||!target)return;
 if(n>=4&&!confirm(T("Groups of more than three players may require additional mods. Continue?","قد يلزم تثبيت تعديلات أخرى لأكثر من ثلاثة لاعبين. المتابعة؟","بۆ زیاتر لە سێ یاریزان مۆدی تر پێویست دەبێت. بەردەوام بیت؟","Für mehr als drei Spieler sind eventuell zusätzliche Mods erforderlich. Fortfahren?")))return;
 *target='0'+n;
 if(exact(iniBuffer,iniBefore)||!confirm(T("Back up the INI file and change the party size for this Seamless installation?","حفظ نسخة وتغيير حجم الفريق لهذه النسخة؟","کۆپی و گۆڕینی ژمارەی تیم بۆ ئەم وەشانە؟","Die INI sichern und die Gruppengröße für diese Seamless-Installation ändern?")))return;
 if(!iniWrite(iniBuffer))showError();else status(1,T("Party size saved","تم حفظ حجم الفريق","ژمارەی تیم پاشەکەوت کرا","Gruppengröße gespeichert"),T("Use the same player count on every PC.","استخدم نفس العدد على كل جهاز.","لە هەموو کۆمپیوتەرەکان هەمان ژمارە بەکاربهێنە.","Verwendet auf allen PCs dieselbe Spielerzahl."));
}
static Paths priorPaths;static int priorMode,restoringSetup;
static void profiles(int id){
 H h=menu();for(int i=0;i<5;i++)option(h,i+1,profileLabel(i),i==slot);
 option(h,6,T("Rename current profile…","تغيير اسم الملف…","گۆڕینی ناوی پرۆفایل…","Aktuelles Profil umbenennen…"),0);
 option(h,7,T("Save current selection","حفظ الاختيارات","هەڵبژاردەکان بپارێزە","Auswahl speichern"),0);
 option(h,8,D("Recheck last working setup…","Letztes funktionierendes Setup prüfen…"),0);
 int n=pick(h,id);if(!n)return;
 if(n==8){
  Paths tmp;int mode=0;
  if(!readWorking(&tmp,&mode)){info(D("No usable checkpoint. Confirm a title and expedition with Check session first. Files must still exist.","Kein verfügbarer Stand. Bestätige zuerst Titel und Expedition. Die Dateien müssen noch vorhanden sein."),48);return;}
  Note preview;set(preview,D("Recheck these paths and mode? On success they replace this profile’s selection. No save or INI changes.\r\n","Diese Auswahl prüfen und bei Erfolg übernehmen? Spielstände und INI bleiben unverändert.\r\n"));
  add(preview,mode?L"MMV":L"Full");for(int i=0;i<COUNT;i++){add(preview,L"\r\n");add(preview,tmp.file[i]);}
  if(confirm(preview)){priorPaths=paths;priorMode=loose;restoringSetup=1;paths=tmp;loose=mode;refreshPaths();run(VERIFY);}
  return;
 }
 if(n==6){editBegin(2);return;}
 if(!remember()){showError();return;}
 if(n==7||n==slot+1){status(1,T("Profile saved","تم حفظ الملف","پرۆفایل پاشەکەوت کرا","Profil gespeichert"),profileLabel(slot));return;}
 slot=n-1;loadSlot();prefsWrite();run(DETECT);
}
static void recoveryChecklist(void){
 Paths last;int previous=0,known=readWorking(&last,&previous);
 Note msg;set(msg,D("Recovery check   /   ","Wiederherstellung   /   "));add(msg,profileLabel(slot));
 for(int i=0;i<COUNT;i++){
  add(msg,L"\r\n");add(msg,title(i));add(msg,L"    ");
  if(!pathExists(i,paths.file[i],loose))add(msg,D("Missing","Fehlt"));
  else if(!known)add(msg,D("Found","Gefunden"));
  else add(msg,eq(paths.file[i],last.file[i])?D("Same path","Gleicher Pfad"):D("Path changed","Pfad geändert"));
 }
 if(known&&previous!=loose)add(msg,D("\r\nMode changed","\r\nModus geändert"));
 add(msg,D("\r\n\r\n1. Close the game. Back up before changing files.\r\n2. Select any missing files. Check versions even if paths match.\r\n3. Compare setups. If the character is wrong, stop and check the save selection.","\r\n\r\n1. Spiel schließen und sichern.\r\n2. Fehlende Dateien auswählen. Auch bei gleichen Pfaden Versionen prüfen.\r\n3. Setup vergleichen. Bei falschem Charakter die Auswahl prüfen."));
 if(!known)add(msg,D("\r\nNo usable checkpoint. Confirm an expedition in Check session.","\r\nKein verfügbarer Stand. Bestätige eine Expedition."));
 else add(msg,D("\r\nProfiles > Recheck last working setup restores only paths and mode.","\r\nProfile > Letztes funktionierendes Setup prüft nur Pfade und Modus."));
 info(msg,64);
}
static void restoreMenu(void){
 if(running(L"steam.exe")){info(T("Exit Steam completely before restoring your saves. Your current saves will be moved to a separate folder.","اخرج من Steam قبل الاستعادة. سنحتفظ بالملفات الحالية منفصلة.","پێش گەڕاندنەوە Steam دابخە. پاشەکەوتەکانت جیا دەهێڵینەوە.","Beende Steam vollständig, bevor du Spielstände wiederherstellst. Die aktuellen Spielstände werden in einen eigenen Ordner verschoben."),0x30);return;}
 history();if(!historyCount){info(T("No completed snapshots yet.","لا توجد نسخ مكتملة.","هێشتا هیچ کۆپییەک نییە.","Noch keine vollständigen Sicherungen vorhanden."),0x40);return;}
 int page=0;
 for(;;){
  H h=menu();if(page>0)option(h,1001,D("‹  Newer","‹  Neuere"),0);
  for(int i=page;i<historyCount&&i<page+18;i++)option(h,1+i,snapshots[i],0);
  if(page+18<historyCount)option(h,1002,D("Older  ›","Ältere  ›"),0);
  int c=pick(h,RESTORE);if(!c)return;if(c==1001){page-=18;continue;}if(c==1002){page+=18;continue;}
  join(restoreFrom,backups,snapshots[c-1]);
  Note msg;set(msg,T("Restore the entire Nightreign folder for ALL accounts? The current folder will be kept separately under %APPDATA%.","استعادة مجلد اللعبة لجميع الحسابات؟ سنحتفظ بالمجلد الحالي منفصلا.","فۆڵدەری یاری بۆ هەموو هەژمارەکان بگەڕێنینەوە؟ فۆڵدەری ئێستا جیا دەپارێزرێت.","Den gesamten Nightreign-Ordner für ALLE Konten wiederherstellen? Der aktuelle Ordner bleibt separat unter %APPDATA% erhalten."));
  add(msg,L"\r\n\r\n");add(msg,restoreFrom);if(confirm(msg))run(RECOVER);return;
 }
}
static int repairing;
static int beginDeep(int automatic){
 H h=menu();
 option(h,1,T("Fixed drives","الأقراص الثابتة","دیسکە جێگیرەکان","Feste Laufwerke"),0);
 option(h,2,T("Fixed + removable drives","الثابتة والقابلة للإزالة","جێگیر و دەرەکی","Feste Laufwerke und Wechseldatenträger"),0);
 option(h,3,T("Cancel","إلغاء","پاشگەزبوونەوە","Abbrechen"),0);
 int choice=pick(h,automatic?TAB1:DEEPSCAN);
 if(choice!=1&&choice!=2)return 0;
 includeUSB=choice==2;pending=paths;
 for(int i=0;i<COUNT;i++)if(ambiguous[i])pending.file[i][0]=0;
 run(DEEP);return busy==DEEP;
}
static int offerDeep(void){
 if(!missingPaths(&paths,loose)||gameLive||waiting||meProcess)return 0;
 Note msg;set(msg,T("The quick scan missed these components","تعذر العثور على","نەدۆزرایەوە","Bei der Schnellsuche nicht gefunden"));
 for(int i=0;i<COUNT;i++)if(!pathExists(i,paths.file[i],loose)){add(msg,L"\r\n  •  ");add(msg,title(i));}
 add(msg,T("\r\n\r\nRun a deep scan for nested or renamed folders? You can stop the scan at any time.","\r\n\r\nبحث عميق عن المجلدات المتداخلة أو المعاد تسميتها؟","\r\n\r\nپشکنینی قووڵ بۆ فۆڵدەرە ناوەوەکان ئەنجام بدرێت؟","\r\n\r\nAuch verschachtelte oder umbenannte Ordner durchsuchen? Du kannst die Tiefensuche jederzeit stoppen."));
 return confirm(msg)&&beginDeep(1);
}
static void runOrRepair(int task){
 if(!gameLive&&!waiting&&!meProcess&&missingPaths(&paths,loose)){
  repairing=1;pending=paths;run(DETECT);return;
 }
 run(task);
}
static void startWizard(void){
 tab=0;redraw();
 if(!confirm(T("Guided setup\r\n\r\nExtract Daybreak first and check that Nightreign works with Seamless. The wizard will find the four paths, ask for any missing files and check your selections. Your game files will stay unchanged.\r\n\r\nContinue?","معالج الإعداد\r\n\r\nفك ضغط Daybreak أولا. سنبحث عن الملفات ونطلب منك اختيار الملفات المفقودة ثم نفحصها. متابعة؟","ڕێنمای دامەزراندن\r\n\r\nسەرەتا Daybreak بکەرەوە. چوار ڕێڕەوەکە دەدۆزینەوە و داوای فایلە نەدۆزراوەکان دەکەین. بەردەوام بیت؟","Einrichtungsassistent\r\n\r\nEntpacke zuerst Daybreak und prüfe, ob Nightreign mit Seamless funktioniert. Der Assistent sucht die vier Pfade, fragt nach fehlenden Dateien und prüft die Auswahl. Die Spieldateien bleiben unverändert.\r\n\r\nFortfahren?")))return;
 wizard=1;pending=paths;for(int i=0;i<COUNT;i++)if(ambiguous[i])pending.file[i][0]=0;run(DETECT);
}
static int approveME(void){
 return confirm(T("Download the official ME3 ZIP for Windows from GitHub, verify its SHA-256 checksum and install ME3 in a new folder under Packages?","تنزيل ME3 من غيت هب والتحقق منه وتثبيته في مجلد جديد؟","ME3 لە GitHub دابگیرێت و دوای پشتڕاستکردنەوە لە فۆڵدەرێکی نوێ دامەزرێت؟","Die offizielle ME3-ZIP für Windows von GitHub herunterladen, die SHA-256-Prüfsumme prüfen und ME3 in einem neuen lokalen Unterordner von „Packages“ installieren?"));
}
static void wizardNext(void){
 int order[]={GAME,COOP,ME,DAY};
 while(wizard>=1&&wizard<=4){
  int i=order[wizard-1];wizard++;
  if(*paths.file[i]&&!ambiguous[i])continue;
  if(i==ME&&!*paths.file[i]&&approveME()){run(INSTALL);return;}
  Note msg;set(msg,T("Select a file for this component","اختر الملف","فایل هەڵبژێرە","Auswählen oder suchen"));add(msg,L"\r\n");add(msg,title(i));add(msg,L"   /   ");add(msg,hint(i));info(msg,0x40);
  if(!choose(i,1)){wizard=0;summary();return;}
 }
 wizard=0;
 Note review;set(review,D("Setup checklist","Einrichtung prüfen"));
 for(int i=0;i<COUNT;i++){
  add(review,pathExists(i,paths.file[i],loose)?L"\r\n[+]  ":L"\r\n[?]  ");add(review,title(i));add(review,L"    ");add(review,paths.file[i]);
 }
 add(review,L"\r\n\r\n");add(review,caption(loose?MMV:FULL));add(review,L"    /    ");add(review,cadence());
 add(review,D("\r\nCheck files now? Next compare with friends, then play and confirm the expedition.","\r\nJetzt prüfen? Danach Setup vergleichen, spielen und Expedition bestätigen."));
 if(confirm(review))run(VERIFY);else {tab=1;summary();}
}
static void sessionCheck(void){
 if(!gameLive)return;
 int prevConfirmed=userLobby&&userTitle;
 if(!userTitle)userTitle=confirm(T("Can you see the Daybreak title or version number in this session?","هل رأيت شعار Daybreak أو رقم إصداره في هذه الجلسة؟","ئایا ناو یان وەشانی Daybreak لەم دانیشتنەدا دیارە؟","Siehst du in dieser Sitzung den Daybreak-Titel oder die Versionsnummer von Daybreak? Bitte prüfe das im Spiel."));
 if(!userLobby)userLobby=confirm(T("Did a friend join you in the same expedition? Choose Yes only after testing together.","هل دخل صديقك معك نفس الرحلة؟ اختر نعم فقط بعد التجربة.","هاوڕێکەت لە هەمان گەشتدایە؟ تەنیا دوای تاقیکردنەوە بەڵێ هەڵبژێرە.","Ist ein Freund beigetreten und habt ihr dieselbe Expedition betreten? Wähle „Ja“ erst nach einem gemeinsamen Test."));
 if(!prevConfirmed&&userLobby&&userTitle&&haveStarted&&launchedPID==live.pid&&!live.other){
  logEvent(L"Expedition confirmed");
  if(!saveWorking()){showError();return;}
 }
 status(userLobby?1:0,T("Manual session check","فحص يدوي للجلسة","پشکنینی دەستی","Manuelle Sitzungsprüfung"),userLobby?T("You confirmed an expedition with a friend.","أكّدت الدخول في رحلة مع صديق.","گەشتێکت لەگەڵ هاوڕێکەت پشتڕاست کردەوە.","Du hast eine gemeinsame Expedition bestätigt."):analysisText());
}
