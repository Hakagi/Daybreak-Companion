// Check the OS module list for the selected process. No memory reads or writes.
typedef struct {U pid;int observed,host,seamless,fix,redirect,extras,other;} Live;
static Live live;
static Path activeNative[48];
static int activeDLLs,userLobby,userTitle;
static U launchedPID;
static int modulePath(S a,S b){
 while(*a&&*b){if(!(slash(*a)&&slash(*b))&&lower(*a)!=lower(*b))return 0;a++;b++;}
 return !*a&&!*b;
}
static void observe(Live *v,S name,S path){
 if(eq(name,L"nightreign.exe")&&paths.file[GAME][0]&&!modulePath(path,paths.file[GAME]))v->other=1;
 // Preserve a conflicting path regardless of module enumeration order.
 if(v->seamless!=2&&eq(name,L"nrsc.dll"))v->seamless=modulePath(path,paths.file[COOP])?1:2;
 if(eq(name,L"me3_mod_host.dll"))v->host=1;
 if(eq(name,L"OnlineFix64.dll"))v->fix=1;
 if(isRedirect(name))v->redirect=1;
 for(int i=0;i<activeDLLs;i++)if(modulePath(path,activeNative[i]))v->extras++;
}
static Live inspect(void){
 Live v={0};H ph=CreateToolhelp32Snapshot(2,0);
 if(ph==BAD){v.observed=-1;return v;}
 Proc p={0};p.size=sizeof p;
 if(Process32FirstW(ph,&p))do{if(eq(p.name,L"nightreign.exe")){v.pid=p.pid;break;}}while(Process32NextW(ph,&p));
 CloseHandle(ph);if(!v.pid)return v;
 H mh=CreateToolhelp32Snapshot(8|16,v.pid);
 if(mh==BAD){v.observed=-1;return v;}
 Module m={0};m.size=sizeof m;
 if(Module32FirstW(mh,&m))do{
  v.observed=1;observe(&v,m.name,m.path);
 }while(Module32NextW(mh,&m));
 CloseHandle(mh);if(!v.observed)v.observed=-1;
 return v;
}
static int loadedState(int flag,int disk){
 if(!live.pid)return disk?1:0;
 if(live.observed!=1||live.other)return 2;
 return flag==1?3:flag==2?5:4;
}
static S stateName(int i){
 switch(i){
 case 1:return T("Detected","موجود","دۆزرایەوە","Erkannt");
 case 2:return T("Unverified","غير مؤكد","پشتڕاست نەکراوە","Unbestätigt");
 case 3:return T("Loaded","تم التحميل","بارکرا","Geladen");
 case 4:return T("Not seen","لم يظهر","نەبینرا","Nicht erkannt");
 case 5:return T("Other copy","نسخة أخرى","کۆپییەکی تر","Andere Kopie");
 default:return T("Missing","غير موجود","نەدۆزرایەوە","Fehlt");
 }
}
static S diagnosis(S s){
 if(live.other||live.seamless==2)return T("A different copy is running. Recheck the game and DLL paths.","النسخة المشغلة مختلفة. تحقق من المسارات.","کۆپییەکی تر کار دەکات. ڕێڕەوەکان بپشکنە.","Eine andere Kopie läuft. Prüfe die Pfade zum Spiel und zur DLL.");
 if(live.redirect)return T("Server Redirector is loaded. Close the game, check for other loaders and relaunch with Play co-op.","محوّل الخادم نشط. أغلق اللعبة وتحقق من أدوات التحميل الأخرى ثم أعد التشغيل من التطبيق.","ڕەوانەکەری سێرڤەر چالاکە. یارییەکە دابخە و بارکەرەکانی تر بپشکنە، پاشان لەم بەرنامەیەوە دەستی پێ بکەرەوە.","Server Redirector ist geladen. Schließe das Spiel, prüfe andere Mod-Loader und starte den Koop-Modus erneut über diese App.");
 if(live.pid&&live.observed!=1)return T("Loaded modules could not be verified. Wait for the title screen and check again.","تعذر التحقق من الوحدات المحملة. انتظر شاشة العنوان وأعد الفحص.","نەتوانرا مۆدیولە بارکراوەکان بپشکنرێن. چاوەڕێی شاشەی سەرەکی بە و دووبارە بپشکنە.","Geladene Module konnten nicht überprüft werden. Warte auf den Titelbildschirm und prüfe erneut.");
 if(live.pid&&live.observed==1&&!live.seamless)return T("Seamless has not been detected yet. Check nrsc.dll, nrsc_settings.ini and any entries in dlllist.txt.","تحقق من ملفات Seamless وإعداداتها.","فایلەکانی Seamless و ڕێکخستنەکان بپشکنە.","Seamless wurde bisher nicht erkannt. Prüfe nrsc.dll, nrsc_settings.ini und die Einträge in dlllist.txt.");
 if(live.pid&&live.observed==1&&!live.host)return T("The ME3 host was not detected. Check the ME3 bin folder and click Play co-op here.","تحقق من مجلد ME3 وشغل اللعبة من هنا.","فۆڵدەری ME3 بپشکنە و لێرەوە دەستی پێ بکە.","Der ME3-Host wurde nicht erkannt. Prüfe den Ordner „bin“ von ME3 und wähle hier „Koop starten“.");
 if(findstr(s,L"error 5)")||findstr(s,L"access is denied")||findstr(s,L"permission denied"))return T("Access denied. Choose writable folders and close other launchers.","لا يمكن الكتابة. اختر مجلدا قابلا للكتابة.","فۆڵدەرێک هەڵبژێرە کە بتوانیت تێیدا بنووسیت.","Zugriff verweigert. Wähle Ordner mit Schreibzugriff und schließe andere Launcher.");
 if(findstr(s,L"toml")||findstr(s,L"parse error"))return T("Profile syntax error. Select the unedited Daybreak .me3 or try MMV.","خطأ في ملف الإعدادات. اختر الملف الأصلي أو MMV.","فایلی ڕەسەن یان MMV هەڵبژێرە.","Syntaxfehler im Profil. Wähle die ursprüngliche .me3-Datei von Daybreak oder probiere die MMV-Methode.");
 if(findstr(s,L"no game installation")||findstr(s,L"game executable"))return T("Select the working nightreign.exe in the game folder.","اختر ملف nightreign.exe الصحيح.","فایلی دروستی nightreign.exe هەڵبژێرە.","Wähle die funktionierende nightreign.exe im Spielordner.");
 if(findstr(s,L"locale")||findstr(s,L"nrsc_settings"))return T("The Seamless folder is incomplete. Restore the INI file and the locale folder beside the DLL.","مجلد Seamless غير مكتمل.","فۆڵدەری Seamless تەواو نییە.","Der Seamless-Ordner ist unvollständig. Stelle die INI-Datei und den Ordner „locale“ neben der DLL wieder her.");
 if(findstr(s,L"steam is required")||findstr(s,L"failed to initialize steam"))return T("Start Steam, sign in, then test your usual co-op setup.","سجل الدخول إلى Steam وجرب اللعب التعاوني.","بچۆ ژوورەوە بۆ Steam و هاوبەشی تاقی بکەرەوە.","Starte Steam, melde dich an und teste deine bisherige Koop-Konfiguration.");
 if(findstr(s,L"error 126")||findstr(s,L"module could not be found")||findstr(s,L"error 2)"))return T("A file or DLL is missing. Check dependencies and extract the complete archive.","ملف مفقود. تحقق من المتطلبات وفك الأرشيف بالكامل.","فایلێک کەمە. پێداویستییەکان بپشکنە.","Eine Datei oder DLL fehlt. Prüfe die erforderlichen Komponenten und entpacke das gesamte Archiv.");
 if(findstr(s,L"error 193")||findstr(s,L"unsupported version")||findstr(s,L"deprecated"))return T("Check that you have the Windows x64 build and compatible versions of the game and mods.","تحقق من الإصدارات ونسخة ويندوز 64 بت.","وەشانی یاری و Windows x64 بپشکنە.","Prüfe die Windows-x64-Version sowie die Versionen des Spiels und der Mods.");
 if(live.pid&&live.host&&live.seamless==1)return T("ME3 and Seamless are loaded. Check the title and test an expedition with a friend.","تم تحميل المكونات. جرب رحلة مع صديق.","پێکهاتەکان بارکراون. لەگەڵ هاوڕێیەک تاقی بکەرەوە.","ME3 und Seamless sind geladen. Prüfe den Titelbildschirm und teste mit einem Freund eine Expedition.");
 return T("No specific cause found. Check the launch log and compare setups with your friends.","راجع سجل التشغيل وقارن الإعدادات مع أصدقائك.","تۆماری دەستپێکردن بپشکنە و ڕێکخستنەکان بەراورد بکە.","Keine eindeutige Ursache gefunden. Prüfe das Startprotokoll und vergleiche dein Setup mit dem deiner Freunde.");
}
static W logTail[60000];
static S analysisText(void){
 logTail[0]=0;Info details;
 if(GetFileAttributesExW(logname,0,&details)){
  H f=CreateFileW(logname,0x80000000u,7,0,3,128,0);
  if(f!=BAD){
   if(details.hi||details.lo>55000)SetFilePointerEx(f,-55000,0,2);
   U n=0;if(ReadFile(f,bytebuf,55000,&n,0)&&n)logTail[MultiByteToWideChar(65001,0,bytebuf,n,logTail,LEN(logTail)-1)]=0;
   CloseHandle(f);
  }
 }
 return diagnosis(logTail);
}
static void supportText(W *out){
 // Only literal status labels, parsed version digits and the check code may leave this function.
 W t[512];Note msg;set(msg,D("Daybreak Companion 2.4.0 | Windows x64\r\nMode: ","Daybreak Companion 2.4.0 | Windows x64\r\nModus: "));
 add(msg,loose?L"MMV":D("Full","Komplett"));add(msg,L"\r\n");
 for(int i=0;i<4;i++){
  S v=i==0?gameVersion:i==1?modVersion:i==2?meVersion:seamVersion;
  wsprintfW(t,L"%s  %s  %s\r\n",i==0?D("Game","Spiel"):i==1?L"Daybreak":i==2?L"ME3":L"Seamless",*paths.file[i]?D("selected","ausgewählt"):D("missing","fehlt"),*v?v:D("unknown","unbekannt"));add(msg,t);
 }
 wsprintfW(t,D("Steam running: %d | Game running: %d | Modules visible: %d\r\nME3: %d | Seamless: %d | Fix: %d | Redirector: %d | Extra DLLs: %d\r\n","Steam läuft: %d | Spiel läuft: %d | Module sichtbar: %d\r\nME3: %d | Seamless: %d | Fix: %d | Redirector: %d | Zusätzliche DLLs: %d\r\n"),steam,gameLive,live.observed==1,live.host,live.seamless==1,live.fix,live.redirect,live.extras);
 add(msg,t);add(msg,D("Party size: ","Gruppengröße: "));if(party>0){wsprintfW(t,L"%d",party);add(msg,t);}else add(msg,!party?D("Unavailable in INI","In dieser INI nicht verfügbar"):D("Unknown","Unbekannt"));
 add(msg,*fpsPath?L"\r\nFPS mod: on":L"\r\nFPS mod: off");
 add(msg,D("\r\nComparison: ","\r\nVergleich: "));add(msg,*team?team:D("not run","nicht durchgeführt"));add(msg,D("\r\nAdvice: ","\r\nHinweis: "));add(msg,analysisText());add(msg,L"\r\n");
 put(out,R,msg);
}
static int exportReport(void){
 W t[64];Note msg;supportText(msg);
 stamp(t);add(t,L"-Report.txt");if(!join(reportPath,base,t))return 0;
 return writeNew(reportPath,msg);
}
