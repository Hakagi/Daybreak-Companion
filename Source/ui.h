static int px(int x){return (x*scale+50)/100;}
static U rgb(U hex){
 if(theme==1){
  if(hex==0xefcb8d||hex==0xffe4ae||hex==0xe6c58d||hex==0xffda93||hex==0xefd197)hex=0xbcb2ff;
  else if(hex==0x373128)hex=0x33294b;
  else if(hex==0x0e151f)hex=0x181524;
  else if(hex==0x15212e)hex=0x241f35;
  else if(hex==0x202f41)hex=0x37304c;
  else if(hex==0xc9a366)hex=0x977bea;
 }else if(theme==2){
  if(hex==0xefcb8d||hex==0xffe4ae||hex==0xe6c58d||hex==0xffda93||hex==0xefd197)hex=0x9bedd4;
  else if(hex==0x373128)hex=0x1d403b;
  else if(hex==0x0e151f)hex=0x091b20;
  else if(hex==0x15212e)hex=0x10282e;
  else if(hex==0x202f41)hex=0x204147;
  else if(hex==0xc9a366)hex=0x63c7b6;
 }
 return ((hex&255)<<16)|(hex&0xff00)|(hex>>16);}
static Rect box(int x,int y,int w,int h){Rect r={px(x),px(y),px(x+w),px(y+h)};return r;}
static void fill(H dc,int x,int y,int w,int h,U c){
 Rect r=box(x,y,w,h);H b=CreateSolidBrush(rgb(c));FillRect(dc,&r,b);DeleteObject(b);
}
static void shape(H dc,int x,int y,int w,int h,int radius,U fg,U border){
 H b=CreateSolidBrush(rgb(fg)),p=CreatePen(0,1,rgb(border));
 H ob=SelectObject(dc,b),op=SelectObject(dc,p);
 Rect r=box(x,y,w,h);
 if(radius<0)Ellipse(dc,r.x,r.y,r.r,r.b);
 else RoundRect(dc,r.x,r.y,r.r,r.b,px(radius),px(radius));
 SelectObject(dc,op);SelectObject(dc,ob);DeleteObject(b);DeleteObject(p);
}
static void seg(H dc,int x,int y,int r,int b,U c,int width){
 H pen=CreatePen(0,px(width),rgb(c)),old=SelectObject(dc,pen);
 MoveToEx(dc,px(x),px(y),0);LineTo(dc,px(r),px(b));SelectObject(dc,old);DeleteObject(pen);
}
static void label(H dc,Rect r,int face,S str,U col,U flags){
 H f=SelectObject(dc,font[face]);SetBkMode(dc,1);SetTextColor(dc,rgb(col));
 DrawTextW(dc,str,-1,&r,0x800|0x20|0x4|flags);SelectObject(dc,f);
}
static void text(H dc,int x,int y,int w,int h,int face,S s,U col){
 label(dc,box(x,y,w,h),face,s,col,0x8000);
}
static U mix(U a,U b,int n,int d){
 U result=0;for(int i=0;i<24;i+=8){int x=(a>>i)&255,y=(b>>i)&255;result|=(U)(x+(y-x)*n/d)<<i;}
 return result;
}
static void ridge(H dc,const int *xy,int count,U col){
 int points[160];for(int i=0;i<count;i++)points[i]=px(xy[i]);
 H b=CreateSolidBrush(rgb(col)),p=CreatePen(0,1,rgb(col)),ob=SelectObject(dc,b),op=SelectObject(dc,p);
 Polygon(dc,points,count/2);SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(p);DeleteObject(b);
}
static void banner(H dc){
 for(int i=0;i<120;i++)fill(dc,0,i,WIDE,1,mix(0x101b30,theme==1?0x584776:theme==2?0x286364:0x344563,i,120));
 // Distant sun, narrow crescent, high mountain passes and a ruined watchtower.
 for(int i=58;i>=31;i-=2)shape(dc,717-i,61-i,2*i,2*i,-1,mix(0x2b3a55,theme==1?0x665795:theme==2?0x4c9080:0x996b4c,58-i,30),mix(0x2b3a55,theme==1?0x665795:theme==2?0x4c9080:0x996b4c,58-i,30));
 shape(dc,683,27,68,68,-1,0xffda93,0xffedbd);
 shape(dc,684,23,62,62,-1,0x202c42,0xffe0a0);
 seg(dc,717,14,717,106,0xe5c88b,1);seg(dc,710,35,725,35,0xe5c88b,1);
 for(int i=1;i<=63;i++){int x=415+i*157%541,y=(i*i*31)%61+7;if(x>650&&x<780)continue;int n=i%9==0?2:1;int f=(i*13+phase)%60;fill(dc,x,y,n,n,mix(0x485577,0xffefc8,f>30?60-f:f,30));}
 static const int far[]={276,116,345,88,377,94,401,86,453,79,480,58,494,65,508,55,517,63,541,69,582,91,607,77,636,96,649,90,672,91,700,66,709,74,725,57,756,76,788,56,801,59,821,46,960,52,960,122,276,122};
 static const int mid[]={280,122,400,90,424,92,449,87,453,81,478,77,501,82,517,78,543,92,577,98,590,90,600,94,631,102,657,100,702,90,728,86,748,78,759,79,803,69,960,65,960,122};
 static const int near[]={0,96,148,100,300,104,396,99,448,106,473,98,506,97,535,101,554,110,602,117,690,111,724,98,738,98,741,92,753,92,769,85,801,86,818,78,960,68,960,125,0,125};
 ridge(dc,far,LEN(far),0x283549);ridge(dc,mid,LEN(mid),0x192539);
 for(int j=0;j<4;j++){
  int x=804+12*j,y=j==1?29:48+j*4;
  fill(dc,x,y,9,44,0x101923);fill(dc,x-1,y,11,4,0x101923);
  seg(dc,x+4,y-12,x+4,y,0x101923,2);fill(dc,x+3,y+8,2,4,0xc7a66f);
 }
 ridge(dc,near,LEN(near),0x0e151f);
 text(dc,29,11,550,23,0,L"N I G H T R E I G N     /     C O - O P      •      2.4.0",0xe6c58d);
 text(dc,27,32,515,53,4,brand,0xfff4de);
 text(dc,30,83,450,22,5,L"By Hakagi    /    Discord · Hakav",0xe2cfad);
}
static S title(int i){
 return i==GAME?L"Nightreign":i==DAY?L"Daybreak":i==ME?L"Mod Engine 3":L"Seamless Co-op";
}
static S hint(int i){
 return i==GAME?L"nightreign.exe":i==DAY?(loose?L"mod / regulation.bin / .me3":L"Daybreak Launcher.me3"):i==ME?L"bin\\me3.exe":L"SeamlessCoop\\nrsc.dll";
}
static S yesno(int v){return v?T("On","مفعّل","چالاک","Ein"):T("Off","معطّل","ناچالاک","Aus");}
static S caption(int id){
 switch(id){
 case TAB0:return T("Launch","التشغيل","دەستپێکردن","Start");
 case TAB1:return T("Setup","الإعداد","دامەزراندن","Einrichtung");
 case TAB2:return T("Saves & party","الحفظ والفريق","پاشەکەوت و تیم","Saves & Koop");
 case TAB3:return T("Settings","الإعدادات","ڕێکخستن","Einstellungen");
 case PROFILES:return profileLabel(slot);
 case FULL:return T("Full Daybreak","دايبريك الكامل","دایبرەیکی تەواو","Daybreak komplett");
 case MMV:return T("MMV method","طريقة MMV","شێوازی MMV","MMV-Methode");
 case SCAN:return T("Rescan","إعادة البحث","پشکنینەوە","Neu suchen");
 case BUGFORM:return T("Report a bug","إبلاغ عن خلل","ڕاپۆرتی هەڵە","Fehler melden");
 case HELP:return T("Help","مساعدة","یارمەتی","Hilfe");
 case CHECK:return T("Compare setup","مقارنة الإعدادات","بەراوردکردن","Setup vergleichen");
 case LOGS:return T("Logs & history","سجل التشغيل","تۆمار","Startprotokoll");
 case PLAY:return (busy==DEEP||busy==DETECT)?T("Stop scan","إيقاف البحث","وەستاندن","Suche stoppen"):busy?T("Working…","جارٍ التنفيذ…","چاوەڕێ بە…","In Arbeit…"):gameLive?T("Check session","فحص الجلسة","پشکنینی دانیشتن","Sitzung prüfen"):waiting?T("Starting…","جارٍ التشغيل…","دەست پێ دەکات…","Start läuft…"):T("Play co-op    ›","العب مع أصدقائك","یاری بە هاوبەشی","Koop starten    ›");
 case GUIDE:return T("Setup wizard","معالج الإعداد","ڕێبەری دامەزراندن","Setup-Assistent");
 case DEEPSCAN:return T("Deep scan","بحث عميق","پشکنینی قووڵ","Tiefensuche");
 case AUTOME:return T("Install ME3","تثبيت ME3","دامەزراندنی ME3","ME3 installieren");
 case ARCHIVE:return T("Import ZIP","استيراد ZIP","هاوردەی ZIP","ZIP importieren");
 case DEPS:return T("Check files","فحص الملفات","پشکنینی فایلەکان","Dateien prüfen");
 case UPDATE:return T("Check for updates","فحص التحديثات","پشکنینی نوێکاری","Updates suchen");
 case DIAG:return T("Diagnose","تشخيص","دۆزینەوەی کێشە","Diagnose");
 case EXPORT:return T("Support report","تصدير تقرير","هەناردەی ڕاپۆرت","Bericht exportieren");
 case SNAP:return T("Back up now","نسخة احتياطية","کۆپیی پارێزراو","Jetzt sichern");
 case RESTORE:return T("Restore…","استعادة…","گەڕاندنەوە…","Wiederherstellen…");
 case KEEP:return T("Retention","الاحتفاظ","ماوەی هێشتنەوە","Aufbewahrung");
 case BACK:return T("Open backups","فتح النسخ","کردنەوەی کۆپی","Sicherungen");
 case PARTY:return T("Party size","عدد اللاعبين","ژمارەی یاریزانان","Gruppengröße");
 case INI:return T("Edit settings","تعديل الإعدادات","دەستکاریی ڕێکخستنەکان","INI bearbeiten");
 case OPENLIVE:return T("Open saves","ملفات الحفظ","پاشەکەوتەکان","Spielstände öffnen");
 case OPENINI:return T("INI backups","نسخ الإعدادات","کۆپی ڕێکخستن","INI-Sicherungen");
 case LANG:return T("Language","اللغة","زمان","Sprache");
 case THEME:return T("Theme","المظهر","ڕووکار","Design");
 case TRAYOPT:return T("Minimize to tray","تصغير إلى الدرج","بۆ تەنیشت کاتژمێر","Minimieren");
 case DESKTOP:return T("Add shortcut","إنشاء اختصار","دروستکردنی کورتەڕێ","Verknüpfung");
 case ANIM:return T("Animation","الحركة","جوڵە","Animation");
 case AUTOUPDATE:return T("Auto-check","فحص تلقائي","پشکنینی خۆکار","Updateprüfung");
 case MANAGE:return T("Profiles","الملفات الشخصية","پرۆفایلەکان","Profile");
 case ABOUT:return T("Branding","اسم المشغّل","ناوی بەرنامە","Titel ändern");
 case FPSMOD:return *fpsPath?T("FPS mod · On","تعديل FPS مفعل","FPS چالاک","FPS-Mod · Ein"):T("FPS mod · Off","تعديل FPS متوقف","FPS ناچالاک","FPS-Mod · Aus");
 case NEWS:return T("What’s new","ما الجديد","نوێکارییەکان","Neuigkeiten");
 case FREQ:return T("Backup schedule","جدول النسخ","خشتەی کۆپی","Sicherungsplan");
 case SPACE:return T("Backup storage","مساحة النسخ","قەبارەی کۆپی","Speicherbedarf");
 case REMOVEAPP:return T("Uninstall Companion…","إزالة البرنامج","سڕینەوەی بەرنامە","Deinstallieren…");
 case APPVER:return T("Check Companion updates","تحديثات المشغّل","نوێکردنەوەی بەرنامە","Companion-Updates prüfen");
 case SAVEEDIT:if(editor==5)return D("Compare","Vergleichen");return T("Save changes","حفظ التغييرات","پاشەکەوتکردن","Änderungen speichern");
 case DISCARD:return T("Cancel","إلغاء","پاشگەزبوونەوە","Abbrechen");
 default:return T("Select","اختيار","هەڵبژاردن","Auswählen");
 }
}
static S description(int i,W *buf){
 switch(i){
 case GUIDE:return T("Find and check all four paths","البحث عن المسارات الأربعة وفحصها","دۆزینەوە و پشکنینی هەر چوار ڕێڕەو","Alle vier Pfade suchen und prüfen");
 case DEEPSCAN:return T("Fixed or removable drives","أقراص ثابتة أو قابلة للإزالة","دیسکی ناوخۆیی یان دەرەکی","Auch Wechseldatenträger");
 case AUTOME:return T("Official portable Windows build","نسخة ويندوز المحمولة الرسمية","وەشانی فەرمی ویندۆز","Portable Windows-Version");
 case ARCHIVE:return T("Extract into a new folder","فك الضغط في مجلد جديد","کردنەوە لە فۆڵدەرێکی نوێ","In neuen Ordner entpacken");
 case DEPS:return T("Dependencies and versions","المتطلبات والإصدارات","پێداویستی و وەشانەکان","Komponenten und Versionen");
 case UPDATE:return T("GitHub and Nexus Mods","غيت هب ونيكسوس","گیت هەب و نێکسس","GitHub und Nexus Mods");
 case DIAG:return T("Review errors and live status","قراءة الأخطاء والحالة","هەڵە و دۆخی ئێستا","Fehler und Live-Status prüfen");
 case EXPORT:return T("No paths, logs or passwords","بلا مسارات أو كلمات مرور","بەبێ ڕێڕەو و وشەی نهێنی","Ohne Pfade, Logs oder Passwörter");
 case SNAP:return T("Create a manual backup","إنشاء نسخة يدوية دائمة","کۆپی دەستی بهێڵەوە","Manuelle Sicherung erstellen");
 case RESTORE:return T("Keep your current saves","تُحفظ النسخة الحالية أيضا","پاشەکەوتی ئێستا دەپارێزرێت","Aktuelle Spielstände behalten");
 case KEEP:if(!retention)return T("Keep all automatic backups","الاحتفاظ بكل النسخ","هەموو کۆپییەکان","Alle Sicherungen behalten");wsprintfW(buf,T("Keep the latest %d per profile","آخر %d لكل ملف","دوایین %d بۆ هەر پرۆفایل","Die letzten %d pro Profil"),retention);return buf;
 case BACK:return T("Manual and automatic copies","النسخ اليدوية والتلقائية","کۆپیی دەستی و خۆکار","Manuell und automatisch");
 case PARTY:if(!party)return T("Unavailable in this INI","غير متاح في هذا الملف","لەو فایلەدا بەردەست نییە","In dieser INI nicht verfügbar");
 if(party==-2)return T("Check INI path","تحقق من مسار الملف","ڕێڕەوی فایل بپشکنە","INI-Pfad prüfen");
 if(party<0)return T("Check player_count","تحقق من player_count","player_count بپشکنە","player_count prüfen");
 if(party==1)return T("1 player","لاعب واحد","١ یاریزان","1 Spieler");
 if(party==2&&language==1)return L"لاعبان";
 wsprintfW(buf,T("%d players","%d لاعبين","%d یاریزان","%d Spieler"),party);return buf;
 case INI:return L"nrsc_settings.ini";
 case OPENLIVE:return L"%APPDATA%\\Nightreign";
 case OPENINI:return T("Before each INI edit","قبل كل تعديل للإعدادات","پێش هەر دەستکارییەک","Vor jeder Änderung der INI");
 case LANG:return tr(L"English",L"العربية",L"کوردی • سۆرانی",L"Deutsch");
 case THEME:return theme==1?T("Moonrise","القمر","مانگەشەو","Mondaufgang"):theme==2?T("Aurora","الشفق","شەفەق","Polarlicht"):T("Dawn","الفجر","بەرەبەیان","Morgengrauen");
 case TRAYOPT:return language==3?(trayOpt?L"In den Infobereich":L"In die Taskleiste"):yesno(trayOpt);
 case DESKTOP:return T("Windows desktop","سطح المكتب","ڕوومێز","Windows-Desktop");
 case ANIM:return yesno(!noMotion);
 case AUTOUPDATE:return yesno(autoCheck);
 case MANAGE:return profileLabel(slot);
 default:return brand;
 }
}
static S headline(int i){
 switch(i){
 case 1:return T("INSTALLATION","التثبيت","دامەزراندن","INSTALLATION");
 case 2:return T("SAVE MANAGER","إدارة الحفظ","پاشەکەوتەکان","SPIELSTÄNDE");
 case 3:return T("APPEARANCE","المظهر","دیمەن","DARSTELLUNG");
 case 4:return T("MAINTENANCE","الصيانة","چاکسازی","WARTUNG");
 case 5:return T("SEAMLESS CO-OP","اللعب التعاوني","هاوبەشی","SEAMLESS CO-OP");
 default:return T("PREFERENCES","التفضيلات","هەڵبژاردەکان","OPTIONEN");
 }
}
static void statusRow(H dc,int row,S key,S val,int quality){
 int y=249+row*34;
 U color=quality==1?0x8cddc5:quality==2?0xffab92:quality==3?0xefcb8d:0xabbdd1;
 text(dc,636,y,146,28,1,key,0xbdd0e5);
 label(dc,box(768,y,131,28),0,val,color,2|0x8000);
 shape(dc,910,y+11,7,7,-1,color,color);
}
static void modRow(H dc,int row,S key,int flag,int available){
 int k=loadedState(flag,available);
 statusRow(dc,row,key,stateName(k),k==3?1:k==5?2:k==1?3:0);
}
static void homePage(H dc){
 shape(dc,24,187,574,327,18,0x15212e,0x29384a);
 shape(dc,614,187,322,327,18,0x15212e,0x29384a);
 for(int i=0;i<COUNT;i++){
  int y=247+i*65;S path=paths.file[i];int has=*path!=0;
  fill(dc,44,y,534,1,0x2c3949);
  U c=has?(ambiguous[i]?0xf1c782:0x84ddc2):0x8397af;
  shape(dc,45,y+23,20,20,-1,has?0x1e353a:0x192737,c);
  if(has&&!ambiguous[i]){seg(dc,50,y+33,54,y+37,c,2);seg(dc,54,y+37,61,y+29,c,2);}
  else label(dc,box(45,y+22,20,20),2,has?L"!":L"–",c,1);
  text(dc,78,y+7,160,25,2,title(i),0xf5f3ee);
  S v=i==0?gameVersion:i==1?modVersion:i==2?meVersion:seamVersion;
  S badge=ambiguous[i]?T("Review","راجع","بپشکنە","Prüfen"):!has?T("Missing","مفقود","نەدۆزرایەوە","Fehlt"):
   quality[i]==100?T("Selected","محدد","هەڵبژێردراو","Gewählt"):quality[i]>=60?T("Strong","قوي","بەهێز","Stark"):T("Likely","محتمل","ئەگەردار","Plausibel");
  label(dc,box(238,y+7,111,25),5,v,0x89a8bd,2|0x8000);
  label(dc,box(352,y+7,110,25),5,badge,ambiguous[i]?0xf2c981:!has?0x93a8bd:0x84ddc2,2|0x8000);
  label(dc,box(78,y+31,385,24),5,has?path:hint(i),has?0xb8cbe0:0x93a8bd,0x4000|0x8000);
 }
 text(dc,636,201,250,30,2,T("Session status","حالة الجلسة","دۆخی دانیشتن","Sitzungsstatus"),0xfbf3df);
 fill(dc,636,247,280,1,0x2c3949);
 statusRow(dc,0,L"Steam",steam?T("Running","يعمل","کار دەکات","Läuft"):T("Closed","مغلق","داخراو","Beendet"),steam?1:0);
 modRow(dc,1,L"ME3",live.host,*paths.file[ME]);
 modRow(dc,2,L"Seamless",live.seamless,*paths.file[COOP]);
 modRow(dc,3,L"Online-Fix",live.fix,hasFix);
 statusRow(dc,4,L"Daybreak",userTitle?T("Confirmed","تم التأكيد","پشتڕاستکرا","Bestätigt"):live.extras?T("DLL detected","تم رصد DLL","DLL دیارە","DLL erkannt"):gameLive?T("Check title","افحص العنوان","ناونیشان بپشکنە","Titel prüfen"):stateName(*paths.file[DAY]?1:0),userTitle?1:0);
 statusRow(dc,5,T("Multiplayer","اللعب الجماعي","فرەیاریزان","Mehrspieler"),userLobby?T("Confirmed","تم التأكيد","پشتڕاستکرا","Bestätigt"):gameLive?T("Test invite","جرّب دعوة","بانگهێشت","Einladen"):T("Untested","غير مختبر","تاقی نەکراوە","Ungeprüft"),userLobby?1:0);
 fill(dc,636,460,280,1,0x2c3949);
 W duration[64];wsprintfW(duration,D("%uh %02um","%u Std. %02u Min."),(U)(played/3600000),(U)(played/60000%60));
 text(dc,636,468,154,31,1,T("Time played","وقت اللعب","کاتی یاری","Spielzeit"),0xb0c5dc);
 label(dc,box(792,468,124,31),2,duration,0xffe4ae,2);
}
static void render(H dc){
 fill(dc,0,0,WIDE,TALL,0x0e151f);banner(dc);
 if(editor){
  text(dc,26,125,910,39,3,editor==5?D("Paste your friend’s DBC3 code","DBC3-Code eines Freundes einfügen"):editor==1?L"Seamless Co-op    /    nrsc_settings.ini":editor==2?T("Profile name","اسم الملف الشخصي","ناوی پرۆفایل","Profilname"):editor==3?T("Launcher title","اسم المشغّل","ناوی بەرنامە","Fenstertitel"):L"GitHub    /    owner/repository",0xffe4ae);
  text(dc,28,528,892,29,1,editor==5?D("Only paste a DBC3 code. Never paste a password.","Nur einen DBC3-Code eingeben. Kein Passwort."):editor==1?T("The app will back up the current INI file before saving your changes.","سيتم الاحتفاظ بنسخة من الإعدادات الحالية.","کۆپییەکی ڕێکخستنەکانی ئێستا دەپارێزرێت.","Vor dem Speichern wird eine Sicherungskopie der aktuellen INI-Datei angelegt."):editor==4?T("Enter a public GitHub repository or leave this field blank to check for launcher updates locally.","مستودع عام اختياري. اتركه فارغا للفحص المحلي.","ڕیپۆی گشتی ئارەزوومەندانەیە.","Öffentliches GitHub-Repository. Für die lokale Updatesuche lässt du dieses Feld leer."):T("Names are stored only on this PC.","يحفظ الاسم على هذا الجهاز فقط.","ناوەکان تەنیا لێرە پاشەکەوت دەکرێن.","Die Namen werden nur auf diesem PC gespeichert."),0xc6d2e1);
  return;
 }
 fill(dc,26,171,908,1,0x283547);
 text(dc,595,124,112,36,0,T("PROFILE","الملف","پرۆفایل","PROFIL"),0x96a9c0);
 if(!tab)homePage(dc);
 else for(int col=0;col<2;col++){
  int x=24+466*col;
  shape(dc,x,187,446,327,18,0x15212e,0x29384a);
  text(dc,x+21,203,393,30,0,headline(tab+3*col),0xefcb8d);
  for(int r=0;r<4;r++){
   int y=246+r*65,i=GUIDE+(tab-1)*8+col*4+r;
   fill(dc,x+20,y,406,1,0x2c3949);
   W temp[160];label(dc,box(x+199,y+5,234,53),5,description(i,temp),0xb7c8da,0x8000|((language==1||language==2)?2:0));
  }
 }
 U color=level==2?0xffaf9b:level==1?0x8addbe:0xefd197;
 fill(dc,29,535,3,44,color);
 text(dc,45,530,883,25,2,heading,color);label(dc,box(45,555,884,27),1,subline,0xb7c6d7,(busy==DEEP||busy==DETECT)?0x4000:0x8000);
 fill(dc,25,596,911,1,0x283547);
 W foot[180];set(foot,caption(FREQ));add(foot,L"   /   ");add(foot,cadence());
 text(dc,27,657,tab?400:907,35,5,tab>=2?foot:*team?team:tab==1?summaryVersion:foot,0x9aafc7);
}
static int visible(int id){
 if(editor)return id==SAVEEDIT||id==DISCARD;
 if(id>=FPSMOD)return tab==1;
 if(id>=FREQ)return tab==(id<=SPACE?2:3);
 if(id>=SAVEEDIT)return 0;
 if(id>=GUIDE)return tab==1+(id-GUIDE)/8;
 if(id>=FULL&&id<=SCAN)return !tab;
 return 1;
}
static void paintButton(Draw *d){
 int id=(int)d->id-100;if(id<0||id>=NBT)return;
 H dc=d->dc;int main=id==PLAY||id==SAVEEDIT,on=(id<=TAB3&&id==tab)||id==(loose?MMV:FULL);
 int panel=(id>=FULL&&id<=SCAN)||(id>=GUIDE&&id<=ABOUT);
 U fg=main?0x162031:on?0xffe4ae:0xd9e3ee,bg=main?0xefcb8d:on?0x373128:0x202f41,stroke=main?0xf8dba9:on?0xc9a366:0x384b61;
 if(id==REMOVEAPP)fg=0xffae96;
 if(d->state&4){fg=0x9caec2;bg=0x243243;stroke=0x324254;}
 if(d->state&1)bg=main?0xd0ad76:0x35465a;
 H b=CreateSolidBrush(rgb(panel?0x15212e:0x0e151f));FillRect(dc,&d->rect,b);DeleteObject(b);
 int w=d->rect.r,h=d->rect.b;
 shape(dc,0,0,(w*100+scale/2)/scale,(h*100+scale/2)/scale,13,bg,stroke);
 Rect r=d->rect;r.x+=4;r.r-=4;label(dc,r,main?3:(language==1||language==2)?1:0,caption(id),fg,1|0x8000);
 if(d->state&16){Rect f={4,4,w-4,h-4};DrawFocusRect(dc,&f);}
}
static Rect placement[NBT];
static void button(int id,int x,int y,int w,int h){
 placement[id]=box(x,y,w,h);
 buttons[id]=CreateWindowExW(0,L"BUTTON",caption(id),0x4001000b,px(x),px(y),px(w),px(h),window,(H)(Q)(id+100),GetModuleHandleW(0),0);
}
static void buildUI(void){
 font[0]=CreateFontW(-px(14),0,0,0,600,0,0,0,1,0,0,5,0,L"Segoe UI");
 font[1]=CreateFontW(-px(15),0,0,0,400,0,0,0,1,0,0,5,0,L"Segoe UI");
 font[2]=CreateFontW(-px(17),0,0,0,600,0,0,0,1,0,0,5,0,L"Segoe UI");
 font[3]=CreateFontW(-px(19),0,0,0,650,0,0,0,1,0,0,5,0,L"Segoe UI");
 font[4]=CreateFontW(-px(41),0,0,0,400,0,0,0,1,0,0,5,0,L"Georgia");
 font[5]=CreateFontW(-px(13),0,0,0,400,0,0,0,1,0,0,5,0,L"Segoe UI");
 for(int i=0;i<4;i++)button(i,25+131*i,124,123,36);
 button(PROFILES,703,124,232,36);
 button(FULL,43,201,198,34);button(MMV,249,201,190,34);button(SCAN,451,201,127,34);
 for(int i=0;i<4;i++)button(SEL0+i,475,264+i*65,104,33);
 button(CHECK,25,613,180,42);button(LOGS,216,613,156,42);button(HELP,383,613,96,42);button(BUGFORM,490,613,155,42);button(PLAY,656,610,280,47);
 for(int i=GUIDE;i<=ABOUT;i++)button(i,42+466*((i-GUIDE)%8/4),259+65*((i-GUIDE)%4),168,38);
 button(FPSMOD,435,662,245,32);button(NEWS,690,662,245,32);
 button(FREQ,435,662,245,32);button(SPACE,690,662,245,32);
 button(APPVER,435,662,245,32);button(REMOVEAPP,690,662,245,32);
 button(SAVEEDIT,625,608,311,47);button(DISCARD,26,610,169,44);
 editorBox=CreateWindowExW(0x200,L"EDIT",L"",0x40b110c4,px(26),px(174),px(908),px(342),window,(H)5000,GetModuleHandleW(0),0);
 SendMessageW(editorBox,0x30,(Q)font[1],0);
}
static void redraw(void){
 InvalidateRect(window,0,0);
 for(int i=0;i<NBT;i++){
  int show=visible(i);ShowWindow(buttons[i],show?5:0);
  if(show){
   int enabled=!busy||((busy==DEEP||busy==DETECT)&&i==PLAY);
   if((waiting||gameLive||meProcess)&&((i>=FULL&&i<=SCAN)||i==FPSMOD||i==REMOVEAPP||i==PROFILES||i==MANAGE||i==GUIDE||i==AUTOME||i==ARCHIVE||i==DEEPSCAN||i==INI||i==PARTY||i==RESTORE||i==SNAP))enabled=0;
   if(i==PARTY&&party<1)enabled=0;
   EnableWindow(buttons[i],enabled);SetWindowTextW(buttons[i],caption(i));InvalidateRect(buttons[i],0,0);
  }
 }
 ShowWindow(editorBox,editor?5:0);
}
static void status(int col,S a,S b){level=col;set(heading,a);set(subline,b);redraw();}
static void summary(void){
 int count=0,multi=0;
 for(int i=0;i<COUNT;i++){if(paths.file[i][0])count++;if(ambiguous[i])multi++;}
 if(count<4){
  W msg[80];wsprintfW(msg,T("%d of 4 paths selected","المسارات المحددة: %d من 4","%d لە ٤ ڕێڕەو هەڵبژێردراون","%d von 4 Pfaden ausgewählt"),count);
  status(0,msg,T("Use the setup wizard, select the missing files or drag them here.","استخدم معالج الإعداد أو اسحب الملفات المفقودة هنا.","ڕێبەری دامەزراندن بەکاربهێنە یان فایلەکان ڕابکێشە ئێرە.","Starte den Einrichtungsassistenten, wähle fehlende Dateien aus oder ziehe sie hierher."));
 }else if(multi)status(0,T("Review the highlighted matches","راجع المطابقات المحددة","ئەنجامەکان بپشکنە","Markierte Treffer prüfen"),T("Click Select to review each highlighted path before playing.","راجع المسارات المميزة قبل التشغيل.","پێش دەستپێکردن ڕێڕەوەکان بپشکنە.","Klicke vor dem Start bei den markierten Pfaden auf „Auswählen“ und prüfe die Treffer."));
 else status(1,T("All four paths selected","تم اختيار المسارات الأربعة","هەر چوار ڕێڕەو هەڵبژێردران","Alle vier Pfade ausgewählt"),T("Compare your setup with friends. Review backup options under Saves & party.","قارن الإعدادات مع الأصدقاء وراجع جدول النسخ الاحتياطي.","ڕێکخستنەکان بەراورد بکە و خشتەی کۆپی بپشکنە.","Vergleicht eure Einstellungen. Den Sicherungsplan findest du unter „Saves & Koop“."));
}
