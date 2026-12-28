static void updatePopup(void){
 Note msg;set(msg,T("Latest public versions","أحدث الإصدارات العامة","نوێترین وەشانەکان","Neueste veröffentlichte Versionen"));add(msg,L"\r\n\r\n");
 for(int i=0;i<3;i++){
  S v=i==0?meVersion:i==1?modVersion:L"2.3.1";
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
static void command(int id){
 if(busy){if(id==PLAY&&(busy==DEEP||busy==DETECT))__atomic_store_n(&interrupted,1,__ATOMIC_RELAXED);return;}
 if(editor){if(id==SAVEEDIT||id==DISCARD)editEnd(id==SAVEEDIT);return;}
 if(id>=TAB0&&id<=TAB3){tab=id;redraw();return;}
 if(id>=SEL0&&id<=SEL3){choose(id-SEL0,1);return;}
 switch(id){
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
 case DIAG:info(analysisText(),0x40);break;
 case EXPORT:run(REPORT);break;
 case LOGS:if(file(logname))openPath(logname);else info(T("The launch log will be available after ME3 starts.","يتوفر السجل بعد تشغيل ME3.","دوای دەستپێکردنی ME3 تۆمار دروست دەبێت.","Nach dem Start von ME3 ist ein lokales Protokoll verfügbar."),0x40);break;
 case CHECK:runOrRepair(COMPARE);break;
 case SNAP:run(BACKNOW);break;
 case BACK:mkdir1(backups);openPath(backups);break;
 case RESTORE:restoreMenu();break;
 case PARTY:partyEdit();break;
 case INI:editBegin(1);break;
 case ABOUT:editBegin(3);break;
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
 case HELP:info(T("1    Open Steam and choose Setup → Setup wizard. If a path is missing, try Deep scan or drag the file here.\r\n\r\n2    Full Daybreak keeps the original extra DLLs. The MMV method loads the mod folder and Seamless. Choose the same mode as your friends and compare setup codes.\r\n\r\n3    Click Play co-op to back up your saves and start ME3. Check the Daybreak title screen and invite a friend. Click Check session to record the results.\r\n\r\nThis combination is unofficial. Check your character before continuing. Keep modded saves out of official online play.","١    افتح Steam ثم معالج الإعداد. استخدم البحث العميق أو اسحب الملفات هنا.\r\n\r\n٢    الوضع الكامل يحافظ على الإضافات، وطريقة MMV تحمّل مجلد التعديل وSeamless. اختر نفس الوضع مع أصدقائك وقارن الرموز.\r\n\r\n٣    اضغط التشغيل لنسخ الحفظ وبدء اللعبة. تحقق من العنوان وادع صديقا. استخدم فحص الجلسة بعد التجربة.\r\n\r\nهذا الدمج غير رسمي. لا تستخدم الحفظ المعدل على الخوادم الرسمية.","١    Steam بکەرەوە. ڕێنمای دامەزراندن هەڵبژێرە. ئەگەر فایلێک کەمە پشکنینی قووڵ بەکاربهێنە.\r\n\r\n٢    دۆخی تەواو زیادکراوەکان دەپارێزێت. شێوازی MMV فۆڵدەری مۆد و Seamless بار دەکات. هەمان شێواز بەکاربهێنن و کۆدەکان بەراورد بکەن.\r\n\r\n٣    دەست بە یاری بکە و هاوڕێیەک بانگهێشت بکە. پاشان دانیشتن بپشکنە.\r\n\r\nئەم پێکەوەبەستنە نافەرمییە. پاشەکەوتی مۆد لە ڕاژەکاری فەرمی بەکارمەهێنە.","1    Öffne Steam und wähle „Einrichtung → Setup-Assistent“. Fehlt ein Pfad, nutze die Tiefensuche oder ziehe die Datei hierher.\r\n\r\n2    „Daybreak komplett“ behält die zusätzlichen DLLs bei. Die MMV-Methode lädt den Mod-Ordner und Seamless. Wählt denselben Modus und vergleicht eure Codes.\r\n\r\n3    „Koop starten“ sichert deine Spielstände und startet ME3. Prüfe den Daybreak-Titel und lade einen Freund ein. Halte das Ergebnis unter „Sitzung prüfen“ fest.\r\n\r\nDiese Kombination ist inoffiziell. Prüfe vor dem Spielen deinen Spielstand. Verwende modifizierte Spielstände niemals im offiziellen Online-Modus."),0x40);break;
 }
}
