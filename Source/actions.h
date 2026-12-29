static void offerUpdate(void){
 if(!eq(repoName,L"Hakagi/Daybreak-Companion")||!newer(latest[2],L"2.4.0")||gameLive||waiting||meProcess)return;
 Path question;set(question,D("Install Companion ","Companion installieren: "));add(question,latest[2]);
 add(question,D(" from the official repository in a new folder beside this copy? The ZIP digest is checked before extraction. This version stays available."," aus dem offiziellen Repository in einem neuen Nachbarordner? Die ZIP-Prüfsumme wird geprüft. Diese Version bleibt erhalten."));
 if(confirm(question))run(APPUPDATE);
}
static void updatePopup(void){
 Note msg;set(msg,T("Latest public versions","أحدث الإصدارات العامة","نوێترین وەشانەکان","Neueste veröffentlichte Versionen"));add(msg,L"\r\n\r\n");
 for(int i=0;i<3;i++){
  S v=i==0?meVersion:i==1?modVersion:L"2.4.0";
  add(msg,i==0?L"ME3    ":i==1?L"Daybreak    ":L"Companion    ");
  add(msg,*v?v:L"?");add(msg,L"     →     ");add(msg,*latest[i]?latest[i]:T("Unavailable","غير متاح","بەردەست نییە","Nicht verfügbar"));
  if(newer(latest[i],v))add(msg,T("   •   Update available","   •   تحديث متاح","   •   نوێکاری هەیە","   •   Update verfügbar"));
  add(msg,L"\r\n");
 }
 if(!*repoName)add(msg,T("\r\nNo source is set for launcher updates. Go to Settings → Auto-check to enter a public GitHub repository.","\r\nحدد مستودع غيت هب للمشغل من الإعدادات.","\r\nڕیپۆی GitHub لە ڕێکخستنەکان دیاری بکە.","\r\nFür Launcher-Updates fehlt noch die Quelle. Gib unter „Einstellungen → Updateprüfung“ ein öffentliches GitHub-Repository an."));
 if(*nearby){add(msg,D("\r\nLocal launcher ZIP (filename only)    ","\r\nLokale Launcher-ZIP (nur Dateiname)    "));add(msg,nearby);}
 add(msg,T("\r\n\r\nThe app estimates the Daybreak version from the folder or launcher name. Check unknown versions manually.","\r\n\r\nيُقدّر إصدار Daybreak من الاسم. تحقق يدويا من الإصدارات غير المعروفة.","\r\n\r\nوەشانی Daybreak لە ناوی فایلەوە دەستنیشان دەکرێت.","\r\n\r\nDie Daybreak-Version wird aus dem Ordner- oder Dateinamen abgeleitet. Prüfe unbekannte Versionen selbst."));
 info(msg,0x40);
}
static void updatesMenu(void){
 H h=menu();option(h,1,T("Check now","تحقق الآن","ئێستا بپشکنە","Jetzt prüfen"),0);
 option(h,2,L"Daybreak   /   Nexus Mods",0);option(h,3,L"Mod Engine 3   /   GitHub",0);option(h,4,L"Seamless   /   Nexus Mods",0);
 if(repoOK(repoName))option(h,5,L"Companion   /   GitHub",0);
 int c=pick(h,UPDATE);
 if(c==1){autoQuery=0;run(CHECKUP);return;}
 if(c>=2&&c<=5){
  Path url;if(c==5){set(url,L"https://github.com/");add(url,repoName);add(url,L"/releases/latest");}
  ShellExecuteW(window,L"open",c==2?L"https://www.nexusmods.com/eldenringnightreign/mods/578":c==3?L"https://github.com/garyttierney/me3/releases/latest":c==4?L"https://www.nexusmods.com/eldenringnightreign/mods/3":url,0,0,1);
 }
}
static void settingsMenu(int id){
 int n=-1;
 if(id==LANG){n=chooseLanguage(id);if(n>=0)language=n;}
 if(id==THEME){n=triple(id,D("Dawn","Morgengrauen"),D("Moonrise","Mondaufgang"),D("Aurora","Polarlicht"),theme);if(n>=0)theme=n;}
 if(id==TRAYOPT)trayOpt=!trayOpt;
 if(id==ANIM)noMotion=!noMotion;
 if(id==KEEP){
  H h=menu();int values[]={0,3,5,10,20,50};
  for(int i=0;i<6;i++){
   W buf[30];wsprintfW(buf,L"%d",values[i]);option(h,1+i,i?buf:T("Keep all","الكل","هەموو","Alle behalten"),retention==values[i]);
  }
  int pickN=pick(h,id);if(!pickN)return;
  if(pickN>1&&!confirm(T("After a successful backup, remove older automatic snapshots for this profile? Windows will be asked to recycle them. Removal can be permanent. Manual and v1 backups are protected.","إزالة النسخ التلقائية القديمة لهذا الملف بعد نجاح النسخ؟ قد يكون الحذف نهائيا. النسخ اليدوية محمية.","دوای کۆپیکردن کۆپییە خۆکارە کۆنەکان بسڕدرێنەوە؟ لەوانەیە هەمیشەیی بێت. کۆپیی دەستی دەپارێزرێت.","Nach erfolgreicher Sicherung ältere automatische Sicherungen dieses Profils entfernen? Windows versucht, sie in den Papierkorb zu verschieben. Sie können dabei endgültig gelöscht werden. Manuelle Sicherungen und Sicherungen aus v1 bleiben erhalten.")))return;
  retention=values[pickN-1];
 }
 if(id==AUTOUPDATE){
  H h=menu();option(h,1,T("Check on startup","فحص عند البدء","پشکنین لە دەستپێکردن","Beim Start prüfen"),autoCheck);
  option(h,2,T("Manual checks only","فحص يدوي فقط","تەنیا پشکنینی دەستی","Nur manuell prüfen"),!autoCheck);
  option(h,3,T("Launcher release source…","مصدر تحديث المشغّل…","سەرچاوەی نوێکردنەوە…","Quelle für Launcher-Updates…"),0);
  n=pick(h,id);if(n==3){editBegin(4);return;}if(!n)return;
  if(n==1&&!confirm(T("Check GitHub and Nexus Mods for updates at startup? The app will keep your paths private and ask before installing anything.","فحص الإصدارات عبر غيت هب ونيكسوس عند التشغيل؟ لا يتم إرسال المسارات أو التثبيت تلقائيا.","کاتی دەستپێکردن GitHub و Nexus Mods بپشکنرێن؟ ڕێڕەوەکان نانێردرێن.","Beim Start auf GitHub und Nexus Mods nach Updates suchen? Dabei werden keine Dateipfade gesendet und keine Updates automatisch installiert.")))return;
  autoCheck=n==1;
 }
 if(!prefsWrite())showError();else status(1,T("Preferences saved","تم حفظ التفضيلات","ڕێکخستنەکان پاشەکەوت کران","Einstellungen gespeichert"),T("These settings stay on this computer.","تبقى الإعدادات على هذا الجهاز.","ئەم ڕێکخستنانە تەنیا لەم کۆمپیوتەرە دەمێننەوە.","Diese Einstellungen bleiben auf diesem Computer."));
}
static void fpsOptions(void){
 H h=menu();option(h,1,D("Disable for this profile","Für dieses Profil deaktivieren"),!*fpsPath);
 option(h,2,D("Select trusted FPS unlocker DLL…","FPS-Unlocker-DLL auswählen…"),*fpsPath!=0);
 option(h,3,D("FPS mod page and instructions","FPS-Mod und Anleitung"),0);
 if(*fpsPath)option(h,4,D("Open mod folder for configuration","Ordner für Einstellungen öffnen"),0);
 int choice=pick(h,FPSMOD);if(!choice)return;
 if(choice==3){ShellExecuteW(window,L"open",L"https://www.nexusmods.com/eldenringnightreign/mods/78",0,0,1);return;}
 Path selected={0};if(choice==4){parent(selected,fpsPath);openPath(selected);return;}
 if(choice==2){
  if(!browse(selected,L"FPS unlocker DLL\0*.dll\0",L"FPS unlocker / ME3",0))return;
  if(!fpsAllowed(selected)){info(D("Choose the extracted Windows x64 FPS mod DLL.","Wähle die entpackte x64-DLL des FPS-Mods."),48);return;}
  Note msg;set(msg,D("Enable this external DLL for this profile? It can execute code. Only use a trusted ME3-compatible FPS mod, offline or in private Seamless sessions. Set the target FPS in its own configuration. Do not load it twice.\r\n\r\n","Externe DLL für dieses Profil aktivieren? Nur vertrauenswürdige ME3-Mods offline oder mit Seamless nutzen. FPS im Mod einstellen. Nicht doppelt laden.\r\n\r\n"));add(msg,selected);
  if(!confirm(msg))return;
 }
 W n[32];Path config;wsprintfW(n,L"fps-%d.txt",slot+1);join(config,base,n);
 if(!atomicText(config,*selected?selected:L"-")){showError();return;}
 set(fpsPath,selected);refreshPaths();status(1,caption(FPSMOD),*fpsPath?fpsPath:profileLabel(slot));
}
static void whatsNew(void){
 info(T("Daybreak Companion 2.4.0   /   Hakagi\r\n\r\n• Choose when to back up saves and check storage.\r\n• Compare DBC3 codes to spot setup differences.\r\n• Recover confirmed paths and mode. Review launch history.\r\n• Check for Companion updates or preview uninstall in Settings.\r\n• Optional external FPS mod in Setup.\r\n\r\nHelp opens the recovery checklist and Discord contact.  /  Hakav","الإصدار 2.4.0\r\nجدولة النسخ، مقارنة DBC3، السجل، استعادة الإعدادات، تحديث المشغل وإزالته ودعم تعديل FPS اختياري.\r\nHakagi  /  Discord: Hakav","وەشانی 2.4.0\r\nخشتەی کۆپی، بەراوردی DBC3، مێژوو، گەڕاندنەوە، نوێکردنەوە و سڕینەوەی بەرنامە و مۆدی FPS.\r\nHakagi  /  Discord: Hakav","Daybreak Companion 2.4.0   /   Hakagi\r\n\r\nSicherungsplan und Speicherbedarf, DBC3-Vergleich, bestätigte Pfade, Startverlauf und Wiederherstellung. Updates und Deinstallation unter Einstellungen. Optionaler FPS-Mod unter Einrichtung.\r\n\r\nDiscord: Hakav"),64);
}
static void noticeOnce(void){
 Path p;W tag[40];join(p,base,L"seen-version.txt");
 if(readtext(p,tag,LEN(tag))&&eq(tag,L"2.4.0"))return;
 if(!firstUse)whatsNew();
 atomicText(p,L"2.4.0");
}
static void command(int id){
 if(busy){if(id==PLAY&&(busy==DEEP||busy==DETECT))__atomic_store_n(&interrupted,1,__ATOMIC_RELAXED);return;}
 if(editor){if(id==SAVEEDIT||id==DISCARD)editEnd(id==SAVEEDIT);return;}
 if(id>=TAB0&&id<=TAB3){tab=id;redraw();return;}
 if(id>=SEL0&&id<=SEL3){choose(id-SEL0,1);return;}
 switch(id){
 case NEWS:whatsNew();break;
 case FPSMOD:fpsOptions();break;
 case SCAN:zero(&pending,sizeof pending);run(DETECT);break;
 case DEEPSCAN:beginDeep(0);break;
 case FULL:case MMV:
  loose=id==MMV;if(!loose&&!validName(DAY,paths.file[DAY])){paths.file[DAY][0]=0;ambiguous[DAY]=0;}
  refreshPaths();break;
 case GUIDE:startWizard();break;
 case AUTOME:if(approveME())run(INSTALL);break;
 case ARCHIVE:
  if(browse(importFile,D("ZIP archive\0*.zip\0","ZIP-Archiv\0*.zip\0"),D("Daybreak, ME3 or Seamless ZIP","ZIP-Datei für Daybreak, ME3 oder Seamless"),0))dropped(importFile);
  break;
 case DEPS:runOrRepair(VERIFY);break;
 case UPDATE:updatesMenu();break;
 case DIAG:{
  Note advice;set(advice,analysisText());add(advice,L"\r\n\r\n");add(advice,compatibility());
  if(gameLive||waiting||meProcess){info(advice,64);break;}
  int missing=missingPaths(&paths,loose);
  add(advice,missing?D("\r\nFiles missing. Run a deep scan?","\r\nDateien fehlen. Tiefensuche starten?"):oldBuild?D("\r\nCheck releases?","\r\nUpdates prüfen?"):D("\r\nValidate the files and profile now?","\r\nDateien und Profil jetzt prüfen?"));
  if(confirm(advice)){if(missing)beginDeep(0);else if(oldBuild){autoQuery=0;run(CHECKUP);}else run(VERIFY);}
  break;
 }
 case EXPORT:{
  H h=menu();option(h,1,D("Copy support summary","Kurzbericht kopieren"),0);option(h,2,D("Export local report","Bericht speichern"),0);
  int n=pick(h,id);if(n==2)run(REPORT);
  if(n==1){Note body;supportText(body);int ok=clipboard(body);status(ok?1:2,ok?D("Support summary copied","Kurzbericht kopiert"):D("Clipboard unavailable","Zwischenablage nicht verfügbar"),D("Review before sharing. No raw logs or paths.","Vor dem Teilen prüfen. Keine Pfade oder Protokolle."));}
  break;
 }
 case LOGS:{
  H h=menu();option(h,1,D("Latest launch log (private)","Startprotokoll (privat)"),0);option(h,2,D("Recent history","Verlauf"),0);
  int n=pick(h,id);if(n){Path p;join(p,base,n==1?L"last-launch.txt":L"history.txt");if(file(p))openPath(p);else info(D("No entries yet.","Noch keine Einträge."),64);}break;
 }
 case CHECK:{
  H h=menu();option(h,1,D("Copy short code (DBC2)","Kurzcode kopieren (DBC2)"),0);
  option(h,2,D("Copy detailed code (DBC3)","Detailcode kopieren (DBC3)"),0);
  option(h,3,D("Compare a friend’s DBC3 code…","DBC3-Code vergleichen…"),0);
  compareAction=pick(h,id);if(compareAction==3)editBegin(5);else if(compareAction)runOrRepair(COMPARE);break;
 }
 case SNAP:run(BACKNOW);break;
 case BACK:mkdir1(backups);openPath(backups);break;
 case RESTORE:restoreMenu();break;
 case PARTY:partyEdit();break;
 case INI:editBegin(1);break;
 case ABOUT:editBegin(3);break;
 case FREQ:{
  H h=menu();int old=schedule;
  for(int i=0;i<4;i++){schedule=i;option(h,i+1,cadence(),old==i);}
  schedule=old;int n=pick(h,id);if(!n||n-1==old)return;
  if(n>1&&!confirm(D("Apply to all profiles? Some launches will have no new backup. Back up now remains available. Existing snapshots stay in place.","Für alle Profile übernehmen? Manche Starts erfolgen ohne neue Sicherung. Manuelle Sicherungen bleiben möglich. Bestehende Kopien bleiben erhalten.")))return;
  schedule=n-1;
  if(!prefsWrite()){schedule=old;showError();}else status(1,caption(id),cadence());
  break;
 }
 case SPACE:run(USAGE);break;
 case APPVER:autoQuery=0;run(CHECKUP);break;
 case REMOVEAPP:
  if(!gameLive&&!waiting&&!meProcess&&!running(L"nightreign.exe")&&confirm(D("Close Companion and open the removal preview? Nothing is deleted until you confirm there.","Companion schließen und die Vorschau öffnen? Gelöscht wird erst nach der Bestätigung."))){
   if(startRemoval())PostQuitMessage(0);else showError();
  }
  break;
 case MANAGE:case PROFILES:profiles(id);break;
 case OPENLIVE:case OPENINI:{Path p;join(p,id==OPENLIVE?roam:base,id==OPENLIVE?L"Nightreign":L"SettingsBackups");if(id==OPENINI)mkdir1(p);openPath(p);break;}
 case KEEP:case THEME:case LANG:case TRAYOPT:case AUTOUPDATE:case ANIM:settingsMenu(id);break;
 case DESKTOP:run(SHORTCUT);break;
 case PLAY:if(gameLive)sessionCheck();else if(!waiting&&!meProcess)runOrRepair(PLAN);else info(D("Please wait for the previous launch to finish.","Warte, bis der vorherige Startvorgang abgeschlossen ist."),0x40);break;
 case BUGFORM:{
  S url=L"https://github.com/Hakagi/Daybreak-Companion/issues/new?template=windows.yml";
  if(ShellExecuteW(window,L"open",url,0,0,1)<=32){
   Path note;set(note,T("Open the Windows bug form manually","افتح نموذج ويندوز يدوياً","فۆڕمی ویندۆز بە دەست بکەرەوە","Windows-Fehlerformular manuell öffnen"));
   add(note,L"\r\n\r\n");add(note,url);info(note,64);
  }
  break;
 }
 case HELP:{
  H h=menu();option(h,1,D("Quick guide","Kurzanleitung"),0);
  option(h,2,D("Recovery checklist","Wiederherstellung prüfen"),0);
  option(h,3,D("Hakagi   /   Copy Discord handle (Hakav)","Hakagi   /   Discord-Namen kopieren (Hakav)"),0);
  option(h,4,caption(NEWS),0);
  int n=pick(h,id);if(n==4){whatsNew();break;}
  if(n==3){if(clipboard(L"Hakav"))status(1,D("Discord handle copied","Discord-Name kopiert"),L"Hakav");else info(L"Discord: Hakav",64);break;}
  if(n==2){recoveryChecklist();break;}
  if(n!=1)break;
  }
  info(T("1    Open Steam and choose Setup → Setup wizard. If a path is missing, try Deep scan or drag the file here.\r\n\r\n2    Full Daybreak keeps the original extra DLLs. The MMV method loads the mod folder and Seamless. Choose the same mode as your friends and compare setup codes.\r\n\r\n3    Click Play co-op to follow your backup schedule and start ME3. Check the Daybreak title screen and invite a friend. Click Check session to record the results.\r\n\r\nThis combination is unofficial. Check your character before continuing. Keep modded saves out of official online play.","١    افتح Steam ثم معالج الإعداد. استخدم البحث العميق أو اسحب الملفات هنا.\r\n\r\n٢    الوضع الكامل يحافظ على الإضافات، وطريقة MMV تحمّل مجلد التعديل وSeamless. اختر نفس الوضع مع أصدقائك وقارن الرموز.\r\n\r\n٣    اضغط التشغيل لبدء اللعبة حسب جدول النسخ. تحقق من العنوان وادع صديقا. استخدم فحص الجلسة بعد التجربة.\r\n\r\nهذا الدمج غير رسمي. لا تستخدم الحفظ المعدل على الخوادم الرسمية.","١    Steam بکەرەوە. ڕێنمای دامەزراندن هەڵبژێرە. ئەگەر فایلێک کەمە پشکنینی قووڵ بەکاربهێنە.\r\n\r\n٢    دۆخی تەواو زیادکراوەکان دەپارێزێت. شێوازی MMV فۆڵدەری مۆد و Seamless بار دەکات. هەمان شێواز بەکاربهێنن و کۆدەکان بەراورد بکەن.\r\n\r\n٣    دەست بە یاری بکە و هاوڕێیەک بانگهێشت بکە. پاشان دانیشتن بپشکنە.\r\n\r\nئەم پێکەوەبەستنە نافەرمییە. پاشەکەوتی مۆد لە ڕاژەکاری فەرمی بەکارمەهێنە.","1    Öffne Steam und wähle „Einrichtung → Setup-Assistent“. Fehlt ein Pfad, nutze die Tiefensuche oder ziehe die Datei hierher.\r\n\r\n2    „Daybreak komplett“ behält die zusätzlichen DLLs bei. Die MMV-Methode lädt den Mod-Ordner und Seamless. Wählt denselben Modus und vergleicht eure Codes.\r\n\r\n3    „Koop starten“ nutzt deinen Sicherungsplan und startet ME3. Prüfe den Daybreak-Titel und lade einen Freund ein. Halte das Ergebnis unter „Sitzung prüfen“ fest.\r\n\r\nDiese Kombination ist inoffiziell. Prüfe vor dem Spielen deinen Spielstand. Verwende modifizierte Spielstände niemals im offiziellen Online-Modus."),0x40);break;
 }
}
