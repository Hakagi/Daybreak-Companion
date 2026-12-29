#include "win.h"
#include "util.h"
#include "profile.h"
#include "state.h"
#include "discovery.h"
#include "ops.h"
#include "saves.h"
#include "live.h"
#include "packages.h"
#include "extras.h"
#include "ui.h"
#include "interaction.h"
#include "actions.h"
static U worker(H arg){
 int task=(int)(Q)arg,ok=1;error[0]=0;
 switch(task){
 case DETECT:case DEEP:deepScan=(task==DEEP);detect(&pending,loose);deepScan=0;break;
 case START:
  ok=beforePlay()&&writeProfile(loose)&&remember();
  if(ok&&running(L"nightreign.exe"))ok=fail(D("Nightreign is already running. Close it first.","Nightreign läuft bereits. Schließe es zuerst."),0);
  if(ok&&snapCount)prune();
  if(ok)ok=launch(&paths);
  break;
 case USAGE:storage();break;
 case APPUPDATE:ok=shellJob(task);break;
 case BACKNOW:ok=snapshotAs(1);break;
 case RECOVER:ok=recover();break;
 case REPORT:ok=exportReport();break;
 case INSTALL:case IMPORT:case CHECKUP:case SHORTCUT:ok=shellJob(task);break;
 default:
  ok=prepare(&paths,loose,task==COMPARE)&&checkImages(&paths)&&addFps(task==COMPARE);
  if(ok&&task==COMPARE){BYTE size=(BYTE)(party>0?party:0);contentID=hashBytes(contentID,&size,1);}
  if(ok&&(task==COMPARE||task==VERIFY))ok=remember();
 }
 PostMessageW(window,FINISH,task,ok);return 0;
}
static void run(int task){
 if(busy)return;
 busy=task;
 if(task==DETECT||task==DEEP){startProgress();if(task==DETECT)includeUSB=0;}
 __atomic_store_n(&interrupted,0,__ATOMIC_RELAXED);__atomic_store_n(&visited,0,__ATOMIC_RELAXED);
 if(task==COMPARE||task==VERIFY||task==PLAN)refreshFiles();
 S label=task==DETECT?T("Looking for game files…","جارٍ البحث عن الملفات…","گەڕان بەدوای فایلەکان…","Spieldateien werden gesucht…"):
 task==DEEP?T("Searching drives…","فحص الأقراص…","پشکنینی دیسکەکان…","Laufwerke werden durchsucht…"):
 task==START?T("Preparing launch…","نسخ ملفات الحفظ وبدء ME3…","کۆپیکردن و دەستپێکردنی ME3…","Start wird vorbereitet…"):
 task==APPUPDATE?D("Verifying Companion update…","Companion-Update wird geprüft…"):
 task==COMPARE?T("Comparing game and mods…","مقارنة الملفات…","بەراوردکردنی مۆدەکان…","Spiel und Mods werden verglichen…"):
 task==CHECKUP?T("Checking releases…","فحص التحديثات…","پشکنینی نوێکاری…","Versionen werden geprüft…"):
 task==INSTALL?T("Downloading and verifying ME3…","تنزيل ME3 والتحقق منه…","داگرتن و پشکنینی ME3…","ME3 wird heruntergeladen und geprüft…"):
 task==IMPORT?T("Extracting ZIP…","فك الضغط…","کردنەوەی ZIP…","ZIP-Datei wird entpackt…"):
 task==RECOVER?T("Restoring snapshot…","استعادة الحفظ…","گەڕاندنەوەی پاشەکەوت…","Sicherung wird wiederhergestellt…"):
 task==BACKNOW?T("Copying saves…","نسخ الحفظ…","کۆپیکردنی پاشەکەوت…","Spielstände werden kopiert…"):T("Checking setup…","فحص الإعداد…","پشکنینی ڕێکخستن…","Einrichtung wird geprüft…");
 status(0,label,T("Please leave this window open.","اترك النافذة مفتوحة.","تکایە پەنجەرەکە مەداخە.","Lass dieses Fenster bitte geöffnet."));
 H h=CreateThread(0,0,worker,(H)(Q)task,0,0);
 if(!h){if(restoringSetup){paths=priorPaths;loose=priorMode;restoringSetup=0;refreshPaths();}busy=0;repairing=0;includeUSB=0;wizard=0;winerr(D("Windows could not start this task.","Windows konnte diesen Vorgang nicht starten."),0);showError();}else CloseHandle(h);
}
static void details(void){
 Note msg;set(msg,T("File checks passed","نجح فحص الملفات","فایلەکان پشکنران","Dateien erfolgreich geprüft"));
 for(int i=0;i<4;i++){
  S v=i==0?gameVersion:i==1?modVersion:i==2?meVersion:seamVersion;
  add(msg,L"\r\n");add(msg,title(i));add(msg,L"    ");add(msg,*v?v:T("Version unknown","الإصدار غير معروف","وەشان نەزانراوە","Version unbekannt"));
 }
 add(msg,L"\r\n\r\n");add(msg,fixSeen?D("Online-Fix   /   Detected","Online-Fix   /   Erkannt"):D("Online-Fix   /   No standard marker","Online-Fix   /   Keine üblichen Merkmale erkannt"));
 add(msg,externalList?L"\r\nnrsc.dll   /   dlllist.txt":L"\r\nnrsc.dll   /   ME3 • load_early");
 if(oldBuild)add(msg,T("\r\nOlder build detected. Check ME3 and Nightreign compatibility.","\r\nإصدار قديم. تحقق من التوافق.","\r\nوەشانی کۆن. گونجان بپشکنە.","\r\nÄltere Version erkannt. Prüfe, ob ME3 und Nightreign kompatibel sind."));
 add(msg,T("\r\n\r\nVersions are estimates. Check the DLC, title screen and Steam invitations in the game.","\r\n\r\nالإصدارات تقديرية. تحقق من المحتوى والدعوات داخل اللعبة.","\r\n\r\nوەشانەکان خەمڵێنراون. بانگهێشت لە یاریدا تاقی بکەرەوە.","\r\n\r\nDie Versionsangaben sind Schätzungen. Prüfe im Spiel den DLC, den Titelbildschirm und die Steam-Einladungen."));
 add(msg,L"\r\n");add(msg,compatibility());info(msg,0x40);
}
static void fallback(void){
 if(loose||gameLive||meProcess||waiting||busy||!paths.file[DAY][0])return;
 if(confirm(T("Switch to the MMV method and check the files? This skips extra Daybreak DLLs and may load a different save. The game will start only when you click Play co-op.","الانتقال إلى وضع MMV وفحصه؟ قد تظهر ملفات حفظ أخرى. لن يبدأ التشغيل تلقائيا.","بگۆڕدرێت بۆ MMV و بپشکنرێت؟ ڕەنگە پاشەکەوتی جیاواز پیشان بدات. خۆکارانە دەست پێ ناکات.","Zur MMV-Methode wechseln und die Dateien prüfen? Dabei entfallen zusätzliche Daybreak-DLLs und eventuell erscheint ein anderer Spielstand. Das Spiel startet erst, wenn du „Koop starten“ wählst."))){
  loose=1;tab=0;refreshPaths();run(VERIFY);
 }
}
static void finished(int task,int ok){
 busy=0;
 if(task==VERIFY&&restoringSetup){
  restoringSetup=0;
  if(!ok){paths=priorPaths;loose=priorMode;refreshPaths();}
  else {zero(ambiguous,sizeof ambiguous);zero(quality,sizeof quality);}
 }
 if(!ok){
  if(task==PLAN||task==START){Note reason;set(reason,error);logEvent(task==PLAN?L"Preflight failed":L"Start failed");set(error,reason);}
  wizard=0;autoQuery=0;showError();
  if((task==VERIFY||task==PLAN)&&(findstr(error,L"daybreak")||findstr(error,L"redirector")||findstr(error,L"profile")||findstr(error,L"profil")))fallback();
  return;
 }
 if(task==DETECT||task==DEEP){
  includeUSB=0;
  paths=pending;for(int i=0;i<COUNT;i++){ambiguous[i]=search.ambiguous[i];quality[i]=search.score[i];}
  if(dir(paths.file[DAY])||eq(leaf(paths.file[DAY]),L"regulation.bin"))loose=1;
  refreshPaths();
  if(task==DEEP){W msg[100];if(search.visited==1)set(msg,T("1 folder checked","تم فحص مجلد واحد","١ فۆڵدەر پشکنرا","1 Ordner geprüft"));else wsprintfW(msg,T("%d folders checked","عدد المجلدات التي تم فحصها: %d","%d فۆڵدەر پشکنرا","%d Ordner geprüft"),search.visited);tab=0;status(0,msg,shouldStop()?T("Stopped early. Showing partial results.","توقف البحث. النتائج جزئية.","گەڕان وەستا. ئەنجامەکان تەواو نین.","Suche vorzeitig beendet. Die Ergebnisse sind unvollständig."):T("Use Select to review the results for each file.","اختر المسارات من القائمة.","بۆ پشکنینی ئەنجامەکان هەڵبژاردن بەکاربهێنە.","Klicke für jede Datei auf „Auswählen“, um die Treffer zu prüfen."));}
  if(shouldStop()){
   wizard=0;repairing=0;tab=0;
   status(0,T("Scan stopped","توقف الفحص","پشکنین وەستا","Suche gestoppt"),T("These results are incomplete. Review the paths before playing.","نتائج جزئية. راجع المسارات.","ئەنجامی بەشەکی. ڕێڕەوەکان بپشکنە.","Unvollständige Ergebnisse. Prüfe vor dem Start die Pfade."));return;
  }
  if(task==DETECT&&!firstUse&&offerDeep())return;
  if(repairing){
   repairing=0;tab=0;
   if(!missingPaths(&paths,loose))status(1,T("Paths found","تم العثور على المسارات","ڕێڕەوەکان دۆزرانەوە","Pfade gefunden"),T("Review the matches, then retry your last action.","راجع المسارات ثم أعد المحاولة.","ڕێڕەوەکان بپشکنە و دووبارە هەوڵ بدە.","Prüfe die Treffer und wiederhole dann die letzte Aktion."));
   else summary();
   return;
  }
  if(wizard){wizardNext();return;}
  if(firstUse){
   firstUse=0;prefsWrite();
   int n=chooseLanguage(LANG);
   if(n>=0){language=n;prefsWrite();summary();}
   startWizard();if(!busy&&!wizard&&task==DETECT)offerDeep();
  }else if(*nearby)status(0,T("Newer launcher ZIP found locally","يوجد أرشيف أحدث","ZIP نوێتر دۆزرایەوە","Neuere Launcher-ZIP lokal gefunden"),nearby);
  return;
 }
 if(task==INSTALL||task==IMPORT){
  int found=0;
  for(int i=0;i<COUNT;i++){
   S value=search.result.file[i];
   if(!*value||i==GAME||(task==INSTALL&&i!=ME))continue;
   if(task==IMPORT&&*paths.file[i]&&!eq(value,paths.file[i])){
    Note msg;set(msg,T("Use the imported copy of this component?","استخدام النسخة المستوردة من هذا المكون؟","ئەم کۆپییە هاوردەکراوە بەکاربهێنرێت؟","Die importierte Kopie dieser Komponente verwenden?"));
    add(msg,L"\r\n\r\n");add(msg,title(i));add(msg,L"\r\n");add(msg,value);
    if(!confirm(msg))continue;
   }
   set(paths.file[i],value);quality[i]=search.score[i];ambiguous[i]=search.ambiguous[i];found++;
   if(i==DAY)loose=dir(value);
  }
  if(!found){wizard=0;openPath(toolResult);status(0,T("Archive extracted","تم فك الضغط","ئەرشیف کرایەوە","Archiv entpackt"),toolResult);return;}
  tab=0;refreshPaths();
  if(wizard){wizardNext();return;}
  status(1,T("Files added. Review your selection.","تمت الإضافة. راجع اختيارك.","فایل زیادکرا. هەڵبژاردنت بپشکنە.","Dateien hinzugefügt. Prüfe deine Auswahl."),toolResult);return;
 }
 if(task==USAGE){status(1,caption(SPACE),cadence());info(usageMessage,64);return;}
 if(task==APPUPDATE){status(1,D("Verified update installed. Quit and open the new EXE.","Update geprüft. Beende die App und öffne die neue EXE."),toolResult);openPath(toolResult);return;}
 if(task==CHECKUP){
  updateInfo();updateSummary();int found=newer(latest[2],L"2.4.0")||newer(latest[0],meVersion)||newer(latest[1],modVersion)||*nearby;
  status(found?1:0,found?T("Updates available","تتوفر تحديثات","نوێکاری هەیە","Updates verfügbar"):T("Latest versions  /  — means unavailable","أحدث الإصدارات / — غير متوفر","دوایین وەشان / — بەردەست نییە","Neueste Versionen  /  — bedeutet „nicht verfügbar“"),summaryVersion);
  if(!autoQuery)updatePopup();
  offerUpdate();
  autoQuery=0;return;
 }
 if(task==SHORTCUT){status(1,T("Desktop shortcut created","تم إنشاء الاختصار","کورتە دروست کرا","Desktopverknüpfung erstellt"),appExe);return;}
 if(task==REPORT){status(1,T("Report exported","تم حفظ التقرير","ڕاپۆرت هەنێردرا","Bericht exportiert"),reportPath);openPath(reportPath);return;}
 if(task==BACKNOW){status(snapCount?1:0,snapCount?T("Backup complete","اكتمل النسخ","کۆپیکردن تەواو بوو","Sicherung abgeschlossen"):T("No save files found","لا توجد ملفات حفظ","پاشەکەوت نەدۆزرایەوە","Keine Spielstände gefunden"),lastBackup);return;}
 if(task==RECOVER){status(1,T("Backup restored. The previous save folder is shown below.","تمت الاستعادة. المجلد السابق أدناه.","گەڕێندرایەوە. فۆڵدەری پێشوو لە خوارەوەیە.","Sicherung wiederhergestellt. Der bisherige Ordner steht unten."),savedPrevious);return;}
 if(task==VERIFY){status(oldBuild?0:1,T("File checks complete","اكتمل الفحص","پشکنین تەواو بوو","Dateiprüfung abgeschlossen"),oldBuild?D("Check version compatibility","Versionskompatibilität prüfen"):T("Profile saved. Click Play co-op when ready.","تم حفظ الاختيارات. يمكنك التشغيل.","پرۆفایل پاشەکەوت کرا. ئێستا یاری بکە.","Profil gespeichert. Klicke zum Spielen auf „Koop starten“."));details();return;}
 if(task==COMPARE){
  wsprintfW(team,L"DBC2-%s-%04X-%04X",loose?L"MMV":L"FULL",contentID>>16,contentID&65535);
  if(compareAction>=2){
   Path code;buildCode(code);
   if(compareAction==3){Note result;int differences=compareDetail(code,friendCode,result);if(differences>=0)info(result,differences?48:64);summary();}
   else if(clipboard(code))status(1,D("DBC3 copied","DBC3 kopiert"),D("Send to a friend. Choose Compare setup to paste their code.","Sende den Code und vergleiche unter Setup vergleichen."));
   else info(code,64);
   return;
  }
  int copied=clipboard(team);status(1,team,copied?T("Code copied. Compare it with your friends, then test the connection in the game.","تم النسخ. قارن الرمز مع أصدقائك. التطابق لا يضمن الاتصال.","کۆپی کرا. لەگەڵ هاوڕێکانت بەراورد بکە.","Code kopiert. Vergleicht eure Codes und testet die Verbindung im Spiel."):T("Compare this code with friends.","قارن الرمز مع أصدقائك.","کۆدەکە بەراورد بکە.","Vergleiche diesen Code mit deinen Freunden."));return;
 }
 if(task==PLAN){
  if(gameLive||meProcess){summary();return;}
  if(!running(L"steam.exe")){
   summary();if(confirm(T("Open Steam now? Sign in and click Play co-op again.","فتح Steam الآن؟ سجل الدخول ثم أعد التشغيل.","Steam بکرێتەوە؟ بچۆ ژوورەوە و دووبارە یاری بکە.","Steam jetzt öffnen? Melde dich an und klicke erneut auf „Koop starten“.")))ShellExecuteW(window,L"open",L"steam://open/main",0,0,1);
   return;
  }
  if(!confirmed||oldBuild){
   Note msg;set(msg,caption(loose?MMV:FULL));
   add(msg,L"\r\n\r\n");for(int i=0;i<4;i++){add(msg,title(i));add(msg,L"    ");add(msg,paths.file[i]);add(msg,L"\r\n");}
   if(*fpsPath){add(msg,L"\r\nFPS DLL    ");add(msg,fpsPath);add(msg,L"\r\n");}
   if(oldBuild)add(msg,D("\r\nOlder game or ME3 version. Check compatibility before playing.\r\n","\r\nÄltere Spiel- oder ME3-Version. Prüfe vor dem Spielen die Kompatibilität.\r\n"));
   if(!fixSeen)add(msg,D("\r\nOnline-Fix   /   No standard marker.\r\n","\r\nOnline-Fix   /   Keine üblichen Merkmale erkannt.\r\n"));
   if(externalList)add(msg,D("\r\nSeamless via dlllist.txt\r\n","\r\nSeamless über dlllist.txt\r\n"));
   add(msg,L"\r\n");add(msg,caption(FREQ));add(msg,L"    /    ");add(msg,cadence());
   add(msg,T("\r\nUse trusted files only. Saves can differ by mode. Create a separate profile and launch?","استخدم ملفات موثوقة. قد يختلف الحفظ. هل تريد التشغيل؟","فایلی متمانەپێکراو بەکاربهێنە. دەست پێ بکەیت؟","Nur vertrauenswürdige Dateien verwenden. Spielstände können abweichen. Separates Profil erstellen und starten?"));
   if(!confirm(msg)){summary();return;}
  }
  skipCopy=0;
  if(schedule==ASK){
   int answer=info(D("Back up saves before starting? Yes = back up, No = skip once, Cancel = stay here.","Vor dem Start sichern? Ja = sichern, Nein = einmal überspringen, Abbrechen = hier bleiben."),0x23);
   if(answer!=6&&answer!=7){summary();return;}skipCopy=answer==7;
  }
  run(START);return;
 }
 if(task==START){
  activeDLLs=originalDLLs<48?originalDLLs:48;
  for(int j=0;j<activeDLLs;j++)set(activeNative[j],enabledNative[j]);
  logEvent(skipCopy?L"Started / backup skipped":snapCount?L"Started / backed up":L"Started / no saves");
  confirmed=1;started=GetTickCount64();waiting=1;haveStarted=0;askFallback=0;
  status(1,T("ME3 started. Waiting for Nightreign…","بانتظار اللعبة…","چاوەڕێی یاری…","ME3 wurde gestartet. Warten auf Nightreign…"),skipCopy?D("Backup skipped by schedule.","Sicherung laut Plan übersprungen."):snapCount?T("Backup complete. Check the title before continuing.","اكتمل النسخ. تحقق من العنوان.","کۆپی کرا. ناونیشان بپشکنە.","Sicherung abgeschlossen. Prüfe zuerst den Titelbildschirm."):T("No existing save files found.","لا توجد ملفات حفظ سابقة.","هیچ پاشەکەوتێک نەدۆزرایەوە.","Keine vorhandenen Spielstände gefunden."));
 }
}
static int hidden,modal;
static int tray(int show){
 Tray t={0};t.size=sizeof t;t.window=window;t.id=1;t.flags=7;t.callback=TRAYMSG;
 t.icon=LoadIconW(GetModuleHandleW(0),(S)1);set(t.tip,brand);
 return Shell_NotifyIconW(show?0:2,&t);
}
static void tickLive(void){
 if(busy||editor||modal)return;
 Q now=GetTickCount64();int was=gameLive,prev=steam;
 Live old=live;live=inspect();steam=running(L"steam.exe");gameLive=live.pid!=0;
 if(live.pid!=old.pid){userLobby=0;userTitle=0;session=0;}
 if(gameLive&&!live.other&&live.observed==1&&*paths.file[GAME]){
  if(was&&old.pid==live.pid&&now>tick&&now-tick<120000){played+=now-tick;session+=now-tick;}
  if(now-saveTick>=60000){prefsWrite();saveTick=now;}
 }
 tick=now;
 if(gameLive&&waiting){waiting=0;haveStarted=1;launchedPID=live.pid;tab=0;status(1,T("Nightreign is running","اللعبة تعمل","یاری کار دەکات","Nightreign läuft"),T("Check the Daybreak title screen and invite a friend. Click Check session to record the result.","تحقق من العنوان وادع صديقا ثم اختر فحص الجلسة.","ناونیشان بپشکنە و هاوڕێکەت بانگهێشت بکە.","Prüfe den Daybreak-Titel und lade einen Freund ein. Halte das Ergebnis unter „Sitzung prüfen“ fest."));}
 if(was&&!gameLive){
  prefsWrite();activeDLLs=0;
  if(haveStarted&&launchedPID==old.pid){
   haveStarted=0;
   if(now-started<20000){logEvent(L"Game closed early");status(2,T("Game closed early","أغلقت اللعبة مبكرا","یاری زوو داخرا","Spiel vorzeitig beendet"),analysisText());askFallback=!loose;}
   else status(1,T("Nightreign closed","تم إغلاق اللعبة","یاری داخرا","Nightreign wurde beendet"),T("Your playtime has been saved.","تم حفظ مدة اللعب.","کاتی یاری پاشەکەوت کرا.","Deine Spielzeit wurde gespeichert."));
  }
 }
 if(meProcess&&WaitForSingleObject(meProcess,0)==0){
  U code=0;GetExitCodeProcess(meProcess,&code);CloseHandle(meProcess);meProcess=0;
  if(code&&!gameLive){W m[100];wsprintfW(m,L"ME3 error %u",code);logEvent(m);wsprintfW(m,D("ME3   /   Exit %u","ME3   /   Rückgabecode %u"),code);waiting=0;status(2,m,analysisText());askFallback=!loose;}
  redraw();
 }
 if(waiting&&now-started>45000){
  waiting=0;logEvent(L"Startup timeout");status(0,T("Still waiting for the game","لم تبدأ اللعبة بعد","هێشتا چاوەڕێی یارین","Warten auf den Spielstart…"),analysisText());
  if(!meProcess)askFallback=!loose;
 }
 if((was!=gameLive||prev!=steam))redraw();
 else if(gameLive&&!tab&&!hidden){Rect r=box(614,188,323,326);InvalidateRect(window,&r,0);}
 if(askFallback&&!gameLive&&!meProcess&&!hidden){askFallback=0;modal++;fallback();modal--;return;}
 if(autoPending&&!gameLive&&!waiting&&!meProcess&&!wizard&&!firstUse&&!hidden){autoPending=0;autoQuery=1;run(CHECKUP);}
}
static I wnd(H w,U m,Q a,I b){
 if(taskbar&&taskbar==m&&hidden){if(!tray(1)){hidden=0;ShowWindow(w,9);}return 0;}
 switch(m){
 case TRAYMSG:if(b==0x202||b==0x205||b==0x203){tray(0);hidden=0;ShowWindow(w,9);SetForegroundWindow(w);}return 0;
 case 5:if(a==1&&trayOpt&&!hidden&&tray(1)){hidden=1;ShowWindow(w,0);}return 0;
 case 0x14:return 1;
 case 0xf:{
  Paint ps;H dc=BeginPaint(w,&ps);H memory=CreateCompatibleDC(dc),bitmap=CreateCompatibleBitmap(dc,px(WIDE),px(TALL));
  if(memory&&bitmap){
   H old=SelectObject(memory,bitmap);
   if(ps.area.b<=px(119))banner(memory);else render(memory);
   BitBlt(dc,0,0,px(WIDE),px(TALL),memory,0,0,0x00cc0020);
   SelectObject(memory,old);
  }else render(dc);
  if(bitmap)DeleteObject(bitmap);
  if(memory)DeleteDC(memory);
  EndPaint(w,&ps);return 0;}
 case 0x2b:if(b){paintButton((Draw*)b);return 1;}break;
 case 0x111:if((a>>16)==0&&b&&(a&65535)>=100&&(a&65535)<100+NBT){modal++;command((int)(a&65535)-100);modal--;}return 0;
 case 0x113:
  if(busy==DEEP||busy==DETECT){
   progressText();Rect r=box(26,530,909,62);InvalidateRect(w,&r,0);
  }else if(a==2){
   if(!noMotion&&!hidden&&!IsIconic(window)&&!gameLive){phase=(phase+1)%60;Rect r=box(414,0,546,89);InvalidateRect(w,&r,0);}
  }else tickLive();
  return 0;
 case FINISH:modal++;finished((int)a,(int)b);modal--;return 0;
 case 0x233:{
  H drop=(H)a;U n=DragQueryFileW(drop,~0u,0,0);
  if(!busy&&!editor&&!gameLive&&!waiting&&!meProcess)for(U i=0;i<n&&i<10&&!busy;i++){Path p;if(DragQueryFileW(drop,i,0,0)<P&&DragQueryFileW(drop,i,p,P))dropped(p);}
  DragFinish(drop);return 0;}
 case 0x10:
  if(busy){if(busy==DEEP||busy==DETECT)__atomic_store_n(&interrupted,1,__ATOMIC_RELAXED);return 0;}
  if(editor&&!confirm(T("Discard your unsaved edits?","تجاهل التعديلات؟","دەستکارییەکان هەڵبوەشێنرێنەوە؟","Nicht gespeicherte Änderungen verwerfen?")))return 0;
  if(!gameLive&&!waiting&&!meProcess&&!editor)remember();else prefsWrite();
  break;
 case 2:if(hidden)tray(0);PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(w,m,a,b);
}
static int init(void){
 Path d;
 if(!env(home,L"USERPROFILE")||!env(local,L"LOCALAPPDATA")||!env(roam,L"APPDATA"))return 0;
 U n=GetModuleFileNameW(0,appExe,P);if(!n||n>=P)return 0;parent(folder,appExe);
 if(!join(base,local,L"DaybreakCompanion")||len(base)>P-128||!mkdir1(base)||(attr(base)&0x400))return 0;
 join(backups,base,L"Backups");join(toolDir,base,L"Packages");join(optionsFile,base,L"options-v2.txt");join(feedFile,base,L"releases.txt");join(logname,base,L"last-launch.txt");
 prefsRead();loadSlot();
 if(!readtext(feedFile,repoName,P))set(repoName,L"Hakagi/Daybreak-Companion");
 S clean=trim(repoName);if(repoOK(clean)){if(clean!=repoName)put(repoName,P,clean);}else set(repoName,L"Hakagi/Daybreak-Companion");
 join(d,home,L"Downloads");localReleases(d);localReleases(folder);updateSummary();autoPending=autoCheck;
 return 1;
}
void entry(void){
 H lock=CreateMutexW(0,0,L"Local\\DaybreakCompanion_1_0");
 if(lock&&GetLastError()==183){info(D("Daybreak Companion is already open.","Daybreak Companion ist bereits geöffnet."),0x40);ExitProcess(0);}
 if(!init()){info(D("Cannot open your local app data folder. Check your Windows user folders.","Der lokale App-Datenordner lässt sich nicht öffnen. Prüfe deine Windows-Benutzerordner."),0x10);ExitProcess(2);}
 SetProcessDPIAware();
 Rect area={0,0,1024,768};SystemParametersInfoW(48,0,&area,0);
 H screen=GetDC(0);scale=GetDeviceCaps(screen,88)*100/96;ReleaseDC(0,screen);
 if(scale<80)scale=100;
 while(scale>65&&(px(WIDE)+42>area.r-area.x||px(TALL)+80>area.b-area.y))scale-=5;
 H h=GetModuleHandleW(0);Class wc={0};wc.size=sizeof wc;wc.wnd=wnd;wc.instance=h;wc.cursor=LoadCursorW(0,(S)32512);wc.name=L"DBNightreignWindow";wc.icon=LoadIconW(h,(S)1);wc.small=wc.icon;
 if(!RegisterClassExW(&wc))ExitProcess(3);
 U style=0x02ca0000;Rect rect=box(0,0,WIDE,TALL);AdjustWindowRectEx(&rect,style,0,0);
 int w=rect.r-rect.x,t=rect.b-rect.y;
 window=CreateWindowExW(0,wc.name,L"Daybreak Companion  2.4.0   /   Nightreign",style,(area.x+area.r-w)/2,(area.y+area.b-t)/2,w,t,0,0,h,0);
 if(!window){info(D("The launcher window could not open.","Das Launcher-Fenster lässt sich nicht öffnen."),0x10);ExitProcess(4);}
 taskbar=RegisterWindowMessageW(L"TaskbarCreated");buildUI();DragAcceptFiles(window,1);steam=running(L"steam.exe");gameLive=running(L"nightreign.exe");
 ShowWindow(window,1);UpdateWindow(window);noticeOnce();SetTimer(window,1,1400,0);SetTimer(window,2,180,0);run(DETECT);
 Msg msg;while(GetMessageW(&msg,0,0,0)>0){if(!IsDialogMessageW(window,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}}
 ExitProcess(0);
}
