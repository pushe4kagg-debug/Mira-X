#define MIRA_TEST
#include <windows.h>
static HWND force;
static HWND current(void){return force?force:GetForegroundWindow();}
#define GetForegroundWindow current
// Test only: keep actual mouse and keyboard activity out of the scripted focus tests.
static SHORT testKeyState(int k){(void)k;return 0;}
#define GetAsyncKeyState testKeyState
static RECT qaMonitor;
static BOOL qaGetMonitorInfo(HMONITOR h,LPMONITORINFO info){
    if(!GetMonitorInfoW(h,info))return FALSE;
    if(!IsRectEmpty(&qaMonitor))info->rcMonitor=qaMonitor;
    return TRUE;
}
#define GetMonitorInfoW qaGetMonitorInfo
#include <shellapi.h>
// Simulate Explorer forgetting a registered icon. Do not touch the user's tray.
static int qaTrayIcon,qaShellOffline,qaTrayAdds;
static BOOL qaShellNotify(DWORD op,PNOTIFYICONDATAW ni){
    if(qaShellOffline)return FALSE;
    if(op==NIM_DELETE){qaTrayIcon=0;return TRUE;}
    if(op==NIM_MODIFY)return qaTrayIcon;
    if(op!=NIM_ADD||qaTrayIcon||!ni->hIcon)return FALSE;
    qaTrayAdds++;qaTrayIcon=1;return TRUE;
}
#define Shell_NotifyIconW qaShellNotify
static WCHAR qaOpened[512];
static HINSTANCE WINAPI qaShellExecute(HWND w,LPCWSTR action,LPCWSTR target,LPCWSTR params,LPCWSTR dir,int show){
    if(!action||lstrcmpW(action,L"open")||!target)return (HINSTANCE)31;
    lstrcpynW(qaOpened,target,512);return (HINSTANCE)33;
}
#define ShellExecuteW qaShellExecute
#include "mira.c"
#include <stdio.h>
#include <psapi.h>
static int fails;
#define check(e) do{int ok=!!(e);printf("%s  %s\n",ok?"PASS":"FAIL",#e);if(!ok)fails++;fflush(stdout);}while(0)
static void snap(const char* name){
    HDC dc=CreateCompatibleDC(NULL);void *bits=NULL;
    BITMAPINFO bi={0};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth=px(W);bi.bmiHeader.biHeight=-px(H);
    bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;
    HBITMAP bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,NULL,0);HGDIOBJ old=SelectObject(dc,bmp);
    drawUI(dc);
    if(nameBox){int old=SaveDC(dc);SetViewportOrgEx(dc,px(nameKind==6?157:517),px(nameKind==6?262:316),NULL);SendMessageW(nameBox,WM_PRINTCLIENT,(WPARAM)dc,PRF_CLIENT|PRF_ERASEBKGND);GdiFlush();RestoreDC(dc,old);}
    if(name){
        int size=px(W)*px(H)*4;
        BITMAPFILEHEADER hdr={0x4d42,size+54,0,0,54};
        FILE *f=fopen(name,"wb");fwrite(&hdr,14,1,f);fwrite(&bi.bmiHeader,40,1,f);fwrite(bits,size,1,f);fclose(f);
    }
    SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);
}
static void pump(int t){
    DWORD stop=GetTickCount()+t;MSG m;
    do{
        while(PeekMessageW(&m,NULL,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}
        Sleep(5);
    }while((int)(GetTickCount()-stop)<0);
}
static HWND child;
static BOOL CALLBACK findChild(HWND w,LPARAM p){
    DWORD pid;GetWindowThreadProcessId(w,&pid);
    if(pid==(DWORD)p&&IsWindowVisible(w)){child=w;return FALSE;}
    return TRUE;
}
static void dragCells(int x,int y,int u,int v){
    action(GRIDID,VK_LBUTTON,GX+CELL*x+3,GY+CELL*y+3);
    toolDrag(GX+CELL*u+3,GY+CELL*v+3);
    endGesture(1);drag=0;ReleaseCapture();
}
#include "tests64.h"
static void editorTests(void){
    WCHAR s[200];KeyCombo two={{VK_LCONTROL,VK_F10}},three={{VK_LCONTROL,VK_LMENU,VK_OEM_2}};
    chordText(two,s);check(!wcscmp(s,L"Левый Ctrl + F10"));
    chordText(three,s);check(!wcscmp(s,L"Левый Ctrl + Левый Alt + /"));
    page=2;arcadeSettings=2;ex.global.keys[0]=three;ex.global.keys[4]=two;snap("binds63.bmp");
    arcadeSettings=1;ao.keys[0]=three;ao.keys[1]=two;snap("miniBinds63.bmp");
    arcadeSettings=0;prefs.open=three;snap("open63.bmp");
    defaults();extendedMode=1;page=0;action(DRAWMODE,1,0,0);snap(NULL);
    for(int i=0;i<7;i++){
        int id=((int[]){PENCIL,ERASE,BUCKET,SAMPLE,SEGMENT,BOXTOOL,REGION})[i];
        check(hit(56+52*i,450)==id&&toolHint(id)!=NULL);
    }
    check(hit(273,490)==COMPARE&&hit(497,118)==BASE);
    for(int i=0;i<N(formsUI);i++)check(hit(569+i*46,118)==SHAPE+formsUI[i]);
    check(N(formsUI)==6&&hit(800,118)==SHAPE+CHEVRON);
    for(int q=SOLIDPLUS;q<=CHEVRON;q++){
        action(SHAPE+q,1,0,0);check(cfg.shape==q&&baseShape(baseIndex(q))==q);
        raster();if(q==SOLIDPLUS)check(mask[74][74]&&mask[74][73]&&mask[74][78]&&mask[79][74]&&!mask[78][78]);
        else if(q==CHECKMARK)check(mask[77][73]&&mask[75][71]&&mask[73][77]&&!mask[68][68]);
        else{
            check(mask[74][74]&&mask[81][67]&&mask[81][81]&&!mask[73][74]&&!mask[81][74]);
            snap("chevron.bmp");
            action(ROTATE,1,0,0);raster();check(mask[74][74]&&mask[81][67]&&mask[67][67]&&!mask[81][81]);
            action(ROTLEFT,1,0,0);raster();check(anim.turn==0);
        }
        Sight a,b;WCHAR buf[CODEMAX];snapshot(&a);encode(&a,buf);
        check(!wcsncmp(buf,L"MIRA6-",6)&&decode(buf,&b)&&b.shape==q);
        attachArt();EDITGRID[2][4]=3;anim.ping=1;snapshot(&a);encode(&a,buf);
        check(decode(buf,&b)&&b.shape==CUSTOM&&b.anim.ping&&b.anim.base==baseIndex(q)&&b.pixels[2][4]==3);
        copy(ex.items[0].name,L"Shape");ex.items[0].sight=a;dirty=1;save();defaults();loadConfig();
        check(cfg.shape==CUSTOM&&anim.base==baseIndex(q)&&prevShape==q&&ex.items[0].sight.anim.base==baseIndex(q));
        action(ARTLAYER,1,0,0);check(cfg.shape==q);dirty=1;save();defaults();loadConfig();check(cfg.shape==q);
        page=3;snapshot(&ex.items[0].sight);snap(NULL);check(hit(409,219)==ITEMUSE);page=0;
        defaults();extendedMode=1;setView(1);
    }
    check(toolHint(SHAPE+RING)&&toolHint(BUCKET)&&toolHint(SAMPLE));
    action(SHAPE+TEE,1,0,0);snap(NULL);check(!mask[69][74]&&mask[74][79]);
    SendMessageW(mainWin,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(218,490));
    SendMessageW(mainWin,WM_LBUTTONUP,0,MAKELPARAM(218,490));
    snap("rotated63.bmp");check(anim.turn==1&&mask[69][74]&&!mask[74][79]);
    action(UNDO,1,0,0);snap(NULL);check(anim.turn==0&&!mask[69][74]&&mask[74][79]);
    action(REDO,1,0,0);check(anim.turn==1);action(ROTLEFT,1,0,0);check(!anim.turn);
    action(SHAPE+CHECKMARK,1,0,0);action(ROTLEFT,1,0,0);raster();check(anim.turn==3&&mask[75][77]);
    Sight turned,again;WCHAR turnCode[CODEMAX];snapshot(&turned);encode(&turned,turnCode);
    check(decode(turnCode,&again)&&again.shape==CHECKMARK&&again.anim.turn==3);
    attachArt();EDITGRID[2][4]=2;action(ROTLEFT,1,0,0);
    check(anim.turn==2&&EDITGRID[28][2]==2);snapshot(&turned);encode(&turned,turnCode);
    check(decode(turnCode,&again)&&again.anim.turn==2&&again.anim.base==6&&again.pixels[28][2]==2);
    copy(ex.items[0].name,L"Rot");ex.items[0].sight=turned;dirty=1;save();defaults();loadConfig();
    check(anim.turn==2&&ex.items[0].sight.anim.turn==2&&ex.items[0].sight.anim.base==6);
    defaults();extendedMode=1;setView(1);
    action(SHAPE+RING,1,0,0);cfg.v[LEN]=7;cfg.v[THICK]=2;
    action(COLOR+1,1,0,0);check(cfg.ink==colors[1]&&brush==1);snap("baseColor.bmp");
    check(hit(666,159)==COLOR&&hit(459,159)==ONLYBRUSH);
    action(ONLYBRUSH,1,0,0);action(BUCKET,1,0,0);action(COLOR+3,1,0,0);check(editMode==FILL_MODE&&brush==5&&cfg.ink==colors[1]);
    action(GRIDID,1,GX+16*CELL,GY+16*CELL);
    check(cfg.shape==CUSTOM&&anim.base==RING+1&&EDITGRID[16][16]==5&&!EDITGRID[16][22]&&!EDITGRID[0][0]);
    action(SAMPLE,1,0,0);action(GRIDID,1,GX+22*CELL,GY+16*CELL);check(editMode==PEN_MODE&&brush==1);
    action(SAMPLE,1,0,0);action(GRIDID,1,GX,GY);check(editMode==SAMPLE_MODE);
    action(GRIDID,1,GX+16*CELL,GY+16*CELL);check(brush==5&&historyPos==1);
    action(SHAPE+RING,1,0,0);action(COLOR+2,1,0,0);check(cfg.ink==colors[2]&&EDITGRID[16][16]==5&&!brushOnly);
    action(ONLYBRUSH,1,0,0);action(COLOR+1,1,0,0);check(brush==3&&cfg.ink==colors[2]);snap("inkOnly.bmp");
    action(COMPARE,1,0,0);snap(NULL);check(!mask[74][74]&&EDITGRID[16][16]==5);
    SendMessageW(mainWin,WM_LBUTTONUP,0,0);snap(NULL);check(mask[74][74]==5&&!drag);
    action(UNDO,1,0,0);check(!EDITGRID[16][16]);action(REDO,1,0,0);check(EDITGRID[16][16]==5);
    action(BASE,1,0,0);action(CLEAR,1,0,0);brush=3;flood(0,0);
    check(EDITGRID[32][32]==3&&EDITGRID[0][0]==3);int pos=historyPos;flood(32,32);check(historyPos==pos);
    action(CLEAR,1,0,0);EDITGRID[0][1]=EDITGRID[1][0]=1;flood(0,0);
    check(EDITGRID[0][0]==3&&!EDITGRID[1][1]);action(CLEAR,1,0,0);
    action(BOXTOOL,1,0,0);brush=1;dragCells(12,13,7,9);check(EDITGRID[9][7]==1&&EDITGRID[13][12]==1&&!EDITGRID[10][9]);
    action(BUCKET,1,0,0);brush=5;flood(8,10);check(EDITGRID[10][8]==5&&!EDITGRID[10][6]);
    action(SEGMENT,1,0,0);brush=3;dragCells(2,2,6,6);check(EDITGRID[2][2]==3&&EDITGRID[4][4]==3&&EDITGRID[6][6]==3);
    action(REGION,1,0,0);dragCells(6,8,13,14);check(sel.w==8&&sel.h==7&&sel.x==6&&sel.y==8);
    action(PARTCOPY,1,0,0);dragCells(9,10,19,17);check(!EDITGRID[10][8]&&EDITGRID[17][18]==5);
    action(PARTPASTE,1,0,0);check(EDITGRID[17][18]==5);action(PARTDONE,1,0,0);action(PARTPASTE,1,0,0);check(EDITGRID[10][8]==5);
    action(PARTCOPY,1,0,0);action(PARTPASTE,1,0,0);
    dragCells(9,10,9,20);check(EDITGRID[10][8]==5&&EDITGRID[20][8]==5);
    dragCells(9,20,9,10);check(EDITGRID[10][8]==5&&!EDITGRID[20][8]);
    action(CLEAR,1,0,0);check(!EDITGRID[10][8]&&EDITGRID[17][18]);action(UNDO,1,0,0);check(EDITGRID[10][8]&&!sel.w);
    dragCells(2,2,6,6);action(PARTFLIPX,1,0,0);check(EDITGRID[2][6]==3&&!EDITGRID[2][2]);
    action(PARTFLIPY,1,0,0);check(EDITGRID[2][2]==3&&!EDITGRID[2][6]);
    action(ROTATE,1,0,0);check(EDITGRID[2][6]==3&&EDITGRID[17][18]==5);
    toolShortcut(VK_RIGHT,0);check(EDITGRID[2][7]==3&&sel.x==3);toolShortcut('C',1);int h0=historyPos;
    frameAction(FBLANK);check(!historyPos&&!sel.w);toolShortcut('V',1);check(EDITGRID[2][7]==3&&historyPos==1);
    frameAction(FPREV);check(historyPos==h0);action(UNDO,1,0,0);check(EDITGRID[2][6]==3);
    frameAction(FNEXT);check(EDITGRID[2][7]==3&&historyPos==1);reorderFrame(0);check(historyPos==1);
    action(UNDO,1,0,0);check(!EDITGRID[2][7]);frameAction(FNEXT);check(historyPos==h0-1&&EDITGRID[2][6]==3);
    action(REDO,1,0,0);check(EDITGRID[2][7]==3);
    action(SEGMENT,1,0,0);action(GRIDID,1,GX,GY);toolDrag(GX+50,GY);check(previewPatch&&!EDITGRID[0][0]);
    toolShortcut(VK_ESCAPE,0);check(!previewPatch&&!drag&&!EDITGRID[0][0]);
    defaults();page=0;extendedMode=1;setView(1);action(BASE,1,0,0);cfg.v[BORDER]=0;
    action(BOXTOOL,1,0,0);brush=1;mirrorX=mirrorY=1;dragCells(13,5,14,9);dragCells(5,13,9,14);
    mirrorX=mirrorY=0;dragCells(14,14,18,18);brush=4;action(BUCKET,1,0,0);flood(16,16);
    action(SEGMENT,1,0,0);brush=3;mirrorX=mirrorY=1;dragCells(10,8,8,10);mirrorX=mirrorY=0;
    action(BUCKET,1,0,0);brush=4;notice[0]=0;hot=BUCKET;snap("paint63.bmp");
    action(REGION,1,0,0);dragCells(12,12,20,20);hot=GRIDID;snap("part63.bmp");
    theme.light=1;scale=1.25;freeFonts();snap("partLight63.bmp");scale=1;freeFonts();theme.light=0;hot=0;
}
int main(void){
    inst=GetModuleHandleW(NULL);defaults();
    copy(file,L"__fresh_mira_x_6_missing.bin");loadConfig();
    check(cfg.enabled&&cfg.count==0&&!cfg.hidden&&cfg.shape==CROSS&&!hasArt()&&!arcadeOn);
    check(cfg.ink==RGB(82,255,177)&&cfg.v[LEN]==7&&cfg.v[GAP]==3&&cfg.v[THICK]==2&&cfg.v[BORDER]==1&&cfg.v[ALPHA]==100);
    check(!theme.light&&theme.accent==DEFAULT_ACCENT&&itemCount()==0&&!selected&&!prefs.open.key[0]&&!ex.global.cursor);
    for(int q=0;q<AK;q++)check(!ao.keys[q].key[0]);
    for(int q=0;q<=HOLDS;q++)check(!ex.global.keys[q].key[0]);
    check(!openId&&!binding&&!rawMask);
    copy(file,L"test_settings.bin");copy(tempfile,L"test_settings.tmp");
    Bindings empty={0};check(!memcmp(&empty,&ex.global,sizeof(empty))&&!cfg.hold&&!cfg.toggle);
    copy(legacy,L"legacy.bin");
    HANDLE old=CreateFileW(legacy,GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
    cfg.toggle=VK_F9;cfg.hold=VK_XBUTTON2;cfg.count=1;copy(cfg.games[0],L"C:\\test\\old.exe");
    DWORD wrote;WriteFile(old,&cfg,configSize(),&wrote,0);CloseHandle(old);
    copy(file,L"absent.bin");loadConfig();check(ex.global.keys[0].key[0]==VK_XBUTTON2&&ex.global.keys[4].key[0]==VK_F9&&cfg.count==1);defaults();
    copy(v2file,L"v2old.bin");old=CreateFileW(v2file,GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
    ex.magic=MAGIC2;ex.global.keys[0]=(KeyCombo){{VK_XBUTTON1,'B'}};ex.global.cursor=1;
    cfg.count=1;cfg.hidden=1;cfg.ink=RGB(32,44,55);copy(cfg.games[0],L"C:\\Games\\example.exe");
    ex.profiles[0].slot=32;ex.profiles[0].own=1;ex.profiles[0].initialized=1;ex.profiles[0].bind.keys[4]=(KeyCombo){{VK_F4}};
    copy(ex.items[31].name,L"Старый");cfg.shape=CUSTOM;snapshot(&ex.items[31].sight);
    blockIO(old,&ex.magic,4,1);bindingIO(old,&ex.global,1,1);profileIO(old,GAMES,1,1);
    for(int q=0;q<32;q++){blockIO(old,ex.items[q].name,sizeof(ex.items[q].name),1);blockIO(old,&ex.items[q].sight,sizeof(Sight2),1);}
    blockIO(old,&cfg,configSize(),1);CloseHandle(old);loadConfig();
    check(cfg.hidden&&cfg.shape==CUSTOM&&cfg.ink==RGB(32,44,55)&&ex.global.keys[0].key[1]=='B'&&ex.global.cursor);
    check(ex.profiles[0].slot==32&&bindingsFor(0)->keys[4].key[0]==VK_F4&&ex.items[31].sight.anim.size==1&&same(ex.items[31].name,L"Старый"));
    defaults();copy(v3file,L"previous3.bin");
    old=CreateFileW(v3file,GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
    cfg.shape=SPARK;cfg.hidden=1;cfg.count=1;copy(cfg.games[0],L"C:\\example\\live.exe");ex.global.cursor=1;ex.global.keys[0].key[0]=VK_LBUTTON;
    check(stateIO(old,1,1));CloseHandle(old);loadConfig();check(cfg.hidden&&cfg.shape==DOT&&cfg.count==1&&ex.global.cursor&&ex.global.keys[0].key[0]==VK_LBUTTON);
    defaults();copy(v4file,L"previous4.bin");
    old=CreateFileW(v4file,GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
    cfg.count=1;copy(cfg.games[0],L"C:\\example\\live.exe");cfg.shape=CUSTOM;anim.count=2;anim.extra[0][7][13]=5;
    copy(aliases[0],L"Игра");copy(ex.items[2].name,L"Чертёж");snapshot(&ex.items[2].sight);
    ex.profiles[0].slot=3;ex.global.cursor=1;ao.type=BREAKOUT;ao.keys[1].key[0]=VK_F8;
    check(stateIO(old,1,1)&&arcadeIO(old,1,1)&&blockIO(old,aliases,sizeof(aliases[0]),1));CloseHandle(old);
    loadConfig();check(cfg.count==1&&same(aliases[0],L"Игра")&&anim.extra[0][7][13]==5&&ex.profiles[0].slot==3&&ex.global.cursor&&ao.keys[1].key[0]==VK_F8);
    check(!prefs.open.key[0]&&stage()==1&&difficulty()==1&&!anim.ping&&!anim.base);
    if(GetFileAttributesW(L"qa-saved.bin")!=INVALID_FILE_ATTRIBUTES){
        copy(v4file,L"qa-saved.bin");loadConfig();check(cfg.v[GAP]==13&&dirty&&valid());
    }
    if(GetFileAttributesW(L"qa-saved50.bin")!=INVALID_FILE_ATTRIBUTES){
        copy(v5file,L"qa-saved50.bin");loadConfig();
        check(cfg.v[GAP]==13&&cfg.shape==CUSTOM&&anim.base==TEE+1&&anim.count==2&&anim.ping);
        check(anim.extra[0][13][3]==6&&ex.global.cursor&&selected==2&&selectionMatches()&&same(ex.items[1].name,L"Мой рисунок"));
        check(!drawing&&playing);setView(1);check(!playing&&selectionMatches());setView(0);check(playing&&selectionMatches());
    }
    if(GetFileAttributesW(L"qa-saved51.bin")!=INVALID_FILE_ATTRIBUTES){
        copy(v5file,L"qa-saved51.bin");loadConfig();
        check(cfg.v[GAP]==17&&cfg.shape==CUSTOM&&anim.base==TEE+1&&anim.count==2&&anim.ping);
        check(ex.global.keys[0].key[1]==VK_HOME&&ex.global.cursor&&selected==2&&selectionMatches());
        check(ao.keys[A_SHOW].key[0]==VK_F8&&prefs.open.key[1]=='M'&&prefs.difficulty[BREAKOUT]==2);
        check(theme.accent==DEFAULT_ACCENT&&!theme.light&&dirty);
    }
    defaults();zoom=4;copy(file,L"test_settings61.bin");
    check(windowsInit());raster();
    check(!IsWindowVisible(mainWin)&&!IsWindowVisible(overlay));
    check(icon!=NULL);
    check(cfg.count==0);check(valid());
    check(GetWindowLongPtrW(overlay,GWL_EXSTYLE)&WS_EX_TRANSPARENT);
    check(GetWindowLongPtrW(overlay,GWL_EXSTYLE)&WS_EX_NOACTIVATE);
    check(!mask[74][74] && mask[74][78] && rim[75][78]);
    check(!extendedMode&&!options.manual&&same(MIRA_REPO,L"pushe4kagg-debug/Mira-X"));
    snap("normal.bmp");check(hit(190,115)==DRAWMODE&&hit(475,33)!=TAB+4);
    features64();
    shellTests64();
    page=2;arcadeSettings=0;snap("general.bmp");
    check(hit(780,165)==ADVANCED&&hit(781,248)==HIDECURSOR&&hit(712,98)==UPDATES);
    check(!mini&&!measuring);action(PERFORMANCE,1,0,0);check(arcadeSettings==5);measure();check(resident>0);snap("meter.bmp");action(GENERAL,1,0,0);
    HANDLE oldOptions=CreateFileW(L"oldOptions.bin",GENERIC_READ|GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_TEMPORARY|FILE_FLAG_DELETE_ON_CLOSE,0);
    WCHAR oldRepo[144]={0};BYTE oldTag=0x62;
    check(blockIO(oldOptions,&options.advanced,4,1)&&blockIO(oldOptions,oldRepo,sizeof(oldRepo),1));SetFilePointer(oldOptions,0,0,FILE_BEGIN);
    check(optionsIO(oldOptions,0)&&!options.manual);
    check(blockIO(oldOptions,&oldTag,1,1));SetFilePointer(oldOptions,0,0,FILE_BEGIN);
    check(optionsIO(oldOptions,0)&&options.manual);
    SetFilePointer(oldOptions,4,0,FILE_BEGIN);copy(oldRepo,L"other/project");check(blockIO(oldOptions,oldRepo,sizeof(oldRepo),1));
    SetFilePointer(oldOptions,0,0,FILE_BEGIN);check(optionsIO(oldOptions,0)&&!options.manual&&same(MIRA_REPO,L"pushe4kagg-debug/Mira-X"));CloseHandle(oldOptions);
    action(UPDATES,1,0,0);snap("update.bmp");check(hit(715,172)==UPDATEBTN&&hit(712,562)==GITHUBBTN);
    check(hit(472,568)==WEBSITEBTN&&hit(541,568)==WEBSITEBTN&&hit(604,568)==GITHUBBTN);
    action(WEBSITEBTN,1,0,0);check(same(qaOpened,L"https://pushe4kagg-debug.github.io/Mira-X/"));
    action(GITHUBBTN,1,0,0);check(same(qaOpened,L"https://github.com/pushe4kagg-debug/Mira-X/issues"));
    hot=WEBSITEBTN;snap("web65.bmp");hot=0;
    check(!newer(&(Manifest){.major=6,.minor=4})&&!newer(&(Manifest){.major=6,.minor=5}));
    check(hit(290,482)==NOTIFYBTN&&hit(782,482)==SOURCEBTN&&hit(735,404)!=INSTALLBTN);
    action(INSTALLBTN,1,0,0);check(!updateThread&&!installer);
    action(NOTIFYBTN,1,0,0);save();defaults();loadConfig();check(options.manual);action(NOTIFYBTN,1,0,0);check(!options.manual);
    Notes ns={0};
    check(readNotes(&ns,(BYTE*)"one\r\ntwo",8)&&same(ns.line[1],L"two"));
    check(!readNotes(&ns,(BYTE*)"x\0z",3)&&!readNotes(&ns,(BYTE*)"\xff",1)&&!readNotes(&ns,(BYTE*)"1\n2\n3\n4\n5",9));
    check(readNotes(&ns,(BYTE*)"1 \xe2\x80\x94 9",7)&&!readNotes(&ns,(BYTE*)"1\xe2\x80\xae",4));
    if(GetFileAttributesW(L"MiraX-news.txt")!=INVALID_FILE_ATTRIBUTES){
        BYTE releaseText[1536];FILE *stream=fopen("MiraX-news.txt","rb");
        int bytes=(int)fread(releaseText,1,sizeof(releaseText),stream);fclose(stream);
        check(readNotes(&ns,releaseText,bytes)&&!memcmp(&ns,&currentNews,sizeof(Notes)));
    }
    pendingOffer.version=(Manifest){.major=6,.minor=6};pendingOffer.notes=currentNews;
    job=CHECK_NOW;checkedResult(UP_NEW);canInstall=1;check(available&&!lockedSetup&&!installer&&!updateThread);
    copy(updateMsg,L"При установке Mira X сохранит настройки и перезапустится.");
    snap("offer.bmp");check(hit(722,407)==INSTALLBTN&&hit(585,407)==LATERBTN&&hit(700,262)==NEWSBTN);
    theme.light=1;scale=1.25;freeFonts();snap("offerLight.bmp");theme.light=0;scale=1;freeFonts();
    WCHAR path[288];releasePath(path,&offered.version,L"MiraX-Setup.exe");
    check(same(path,L"/pushe4kagg-debug/Mira-X/releases/download/v6.6/MiraX-Setup.exe"));
    action(LATERBTN,1,0,0);check(!available&&!updateThread&&!installer&&options.snoozed==versionId());
    job=CHECK_AUTO;checkedResult(UP_NEW);check(!available);
    job=CHECK_NOW;checkedResult(UP_NEW);check(available);checkedResult(UP_CURRENT);check(!available);
    updateMsg[0]=0;KillTimer(mainWin,13);
    check(stagedName(L"MiraX-0123456789ABCDEF0123456789ABCDEF.exe")&&!stagedName(L"MiraX-0123456789ABCDE/0123456789ABCDEF.exe"));
    check(!stagedName(L"..\\MiraX-0123456789ABCDEF0123456789ABCDEF.exe")&&!stagedName(L"Other.exe"));
    afterUpdate(L"unexpected.exe");check(!cleanupTries);

    action(GENERAL,1,0,0);action(ADVANCED,1,0,0);
    check(extendedMode);snap("extended.bmp");
    check(hit(407,94)==AOPTIONS);page=0;snap("extendedMain.bmp");
    anim.count=2;anim.extra[0][1][2]=4;ao.keys[A_SHOW].key[0]=VK_F9;
    action(TAB+2,1,0,0);arcadeOn=TRUE;action(ADVANCED,1,0,0);
    check(!extendedMode&&!arcadeOn&&!boardDC&&!miniMs&&ao.keys[A_SHOW].key[0]==VK_F9&&anim.extra[0][1][2]==4);
    action(TAB+4,1,0,0);check(page==2);
    save();defaults();loadConfig();check(!extendedMode&&!options.manual&&options.snoozed==versionId()&&ao.keys[A_SHOW].key[0]==VK_F9);
    action(ADVANCED,1,0,0);check(extendedMode&&anim.extra[0][1][2]==4);
    save();defaults();loadConfig();check(extendedMode&&!options.manual&&options.snoozed==versionId());
    copy(v6file,L"previous6.bin");HANDLE f6=CreateFileW(v6file,GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
    ex.global.keys[0]=(KeyCombo){{VK_HOME}};theme.light=1;
    check(stateIO(f6,1,0)&&arcadeIO(f6,1,0)&&blockIO(f6,aliases,0,1)&&prefIO(f6,1,0));CloseHandle(f6);
    copy(file,L"__missing61.bin");defaults();loadConfig();
    check(extendedMode&&dirty&&theme.light&&ex.global.keys[0].key[0]==VK_HOME&&anim.extra[0][1][2]==4&&ao.keys[A_SHOW].key[0]==VK_F9);
    copy(file,L"test_settings61.bin");defaults();extendedMode=1;arcadeSettings=2;page=2;profile=-1;
    KeyCombo f8={{VK_F8}},ctrl8={{VK_LCONTROL,VK_F8}};
    assignBinding(0,-1,f8);assignBinding(HOLDS,-1,f8);check(*alert&&!pendingId&&!ex.global.keys[HOLDS].key[0]);
    action(ALERTYES,1,0,0);assignBinding(HOLDS,-1,ctrl8);
    check(*alert&&pendingId==ALLOWOVERLAP);snap("conflict.bmp");action(ALERTNO,1,0,0);
    check(!*alert&&!ex.global.keys[HOLDS].key[0]);assignBinding(HOLDS,-1,ctrl8);action(ALERTYES,1,0,0);
    check(sameKeyCombo(ex.global.keys[HOLDS],ctrl8));action(AUDIT,1,0,0);check(*alert);action(ALERTYES,1,0,0);
    ex.global.keys[0]=(KeyCombo){0};assignBinding(29,-1,(KeyCombo){{VK_F8,VK_LCONTROL}});
    check(*alert&&!prefs.open.key[0]);action(ALERTYES,1,0,0);
    cfg.count=2;ex.profiles[0].own=ex.profiles[1].own=1;copy(aliases[0],L"GameA");
    assignBinding(0,0,f8);assignBinding(0,1,f8);
    check(!*alert&&bindingsFor(0)->keys[0].key[0]==VK_F8&&bindingsFor(1)->keys[0].key[0]==VK_F8);
    assignBinding(10,-1,f8);check(*alert&&wcsstr(alert,L"GameA")&&!ao.keys[A_SHOW].key[0]);action(ALERTYES,1,0,0);
    assignBinding(10,-1,(KeyCombo){{VK_F10}});assignBinding(1,1,(KeyCombo){{VK_F10}});check(*alert&&!bindingsFor(1)->keys[1].key[0]);action(ALERTYES,1,0,0);
    extendedMode=0;assignBinding(1,1,(KeyCombo){{VK_F10}});check(!*alert&&bindingsFor(1)->keys[1].key[0]==VK_F10);
    action(ADVANCED,1,0,0);check(*alert);action(ALERTYES,1,0,0);
    if(GetFileAttributesW(L"MiraX-update.bin")!=INVALID_FILE_ATTRIBUTES){
        Manifest m;FILE *signature=fopen("MiraX-update.bin","rb");
        check(signature&&fread(&m,1,sizeof(m),signature)==112&&fgetc(signature)==EOF);fclose(signature);
        check(authentic(&m)&&!newer(&m));
        FILE *setup=fopen("MiraX-Setup.exe","rb");BYTE *buf=malloc(m.size);
        check(setup&&buf&&fread(buf,1,m.size,setup)==m.size&&fgetc(setup)==EOF);fclose(setup);
        check(checkSetup(&m,buf,m.size));check(stageSetup(&m,buf)&&lockedSetup);discardSetup();
        buf[m.size/2]^=1;check(!checkSetup(&m,buf,m.size));free(buf);
        m.sig[3]^=1;check(!authentic(&m));m.sig[3]^=1;
        m.minor++;check(newer(&m)&&!authentic(&m));m.major--;check(!newer(&m));
    }
    defaults();extendedMode=1;notice[0]=0;page=0;arcadeSettings=0;editorTests();
    defaults();extendedMode=1;notice[0]=0;page=0;arcadeSettings=0;
    snap("appearance.bmp");
    check(hit(190,40)==TAB&&hit(756,120)==SHAPE+TEE&&hit(475,33)==TAB+4&&hit(240,36)==TAB+3);
    check(hit(190,115)==DRAWMODE&&hit(60,115)==VIEWMODE);
    action(DRAWMODE,1,0,0);snap("editor.bmp");
    check(drawing&&cfg.shape==CROSS&&!hasArt()&&hit(220,280)==GRIDID);
    action(GRIDID,1,GX+1,GY+1);ReleaseCapture();check(cfg.shape==CUSTOM&&anim.base==1&&cfg.pixels[0][0]);
    action(VIEWMODE,1,0,0);check(!drawing&&cfg.shape==CUSTOM&&anim.base==1);
    action(SHAPE+RING,1,0,0);check(anim.base==RING+1&&cfg.pixels[0][0]);
    action(TAB+3,1,0,0);action(TAB,1,0,0);check(cfg.shape==CUSTOM&&anim.base==RING+1);
    action(ARTLAYER,1,0,0);check(cfg.shape==RING&&cfg.pixels[0][0]);
    action(DRAWMODE,1,0,0);snap("hidden.bmp");check(hit(220,280)!=GRIDID);
    action(NEWART,1,0,0);check(pendingId==NEWART);action(ALERTNO,1,0,0);check(hasArt());
    action(ARTLAYER,1,0,0);check(cfg.shape==CUSTOM&&anim.base==RING+1);
    action(ARTLAYER,1,0,0);action(BASE,1,0,0);check(!anim.base&&cfg.shape==CUSTOM&&cfg.pixels[0][0]);
    action(SHAPE+CROSS,1,0,0);action(BASE,1,0,0);
    action(CLEAR,1,0,0);lastX=-1;paintValue=1;pixelLine(GX,GY);pixelLine(GX+256,GY+256);
    raster();check(mask[74][74]&&mask[90][90]);
    action(UNDO,1,0,0);raster();check(!mask[74][74]);
    action(REDO,1,0,0);raster();check(mask[74][74]);
    action(CLEAR,1,0,0);mirrorX=mirrorY=1;lastX=-1;paintValue=4;pixelLine(GX+8,GY+24);
    check(cfg.pixels[3][1]==4&&cfg.pixels[29][31]==4&&cfg.pixels[3][31]==4&&cfg.pixels[29][1]==4);
    action(ROTATE,1,0,0);check(cfg.pixels[1][29]==4);
    action(CLEAR,1,0,0);mirrorX=mirrorY=0;EDITGRID[2][4]=5;snap(NULL);
    check(hit(200,490)==ROTATE&&hit(130,490)==ROTLEFT);
    action(hit(200,490),1,0,0);check(EDITGRID[4][30]==5&&!EDITGRID[2][4]);action(UNDO,1,0,0);check(EDITGRID[2][4]==5);
    action(REDO,1,0,0);action(ROTLEFT,1,0,0);check(EDITGRID[2][4]==5);
    frameAction(FBLANK);EDITGRID[6][8]=2;action(ROTATE,1,0,0);check(EDITGRID[8][26]==2&&cfg.pixels[2][4]==5);
    frameAction(FDROP);check(*alert&&pendingId==FDROP);action(ALERTYES,1,0,0);check(anim.count==1&&editing==0);
    action(SHAPE+CROSS,1,0,0);raster();check(mask[74][78]&&mask[60][62]==5);action(BASE,1,0,0);
    action(ONLYBRUSH,1,0,0);action(COLOR+3,1,0,0);check(brush==5&&cfg.ink==colors[0]);brush=1;
    action(PIVOT,1,0,0);action(GRIDID,1,GX+8*6,GY+8*8);check(pivotX==6&&pivotY==8);
    mirrorDiag=1;paintValue=3;reflectPixel(7,11);check(EDITGRID[9][9]==3);mirrorDiag=0;mirrorX=mirrorY=1;
    reflectPixel(7,11);check(EDITGRID[5][5]==3);reflectPixel(32,32);action(RECENTER,1,0,0);
    for(int i=0;i<42;i++){remember();cfg.pixels[0][0]=i%8;}
    for(int i=0;i<32;i++)stepHistory(-1);
    check(historyPos==0&&cfg.pixels[0][0]==1);
    for(int i=0;i<32;i++)stepHistory(1);check(historyPos==32&&cfg.pixels[0][0]==1);
    Sight src,out;WCHAR code[CODEMAX];
    snapshot(&src);
    for(int i=0;i<GRID*GRID;i++)((BYTE*)src.pixels)[i]=(BYTE)(i%8);
    encode(&src,code);check(decode(code,&out)&&!memcmp(src.pixels,out.pixels,sizeof(Grid)));
    check(out.ink==src.ink&&out.shape==CUSTOM&&!memcmp(out.v,src.v,sizeof(src.v)));
    code[33]=code[33]=='A'?'B':'A';check(!decode(code,&out));check(!decode(L"MIRA2-abcdef9",&out));check(!decode(L"MIRA2-%%!",&out));
    src.shape=DOT;src.ink=RGB(216,99,195);encode(&src,code);
    check(decode(code,&out)&&out.shape==DOT&&out.ink==src.ink&&lstrlenW(code)==25);
    defaults();extendedMode=1;page=0;cfg.shape=CUSTOM;setView(1);mirrorX=mirrorY=1;cfg.pixels[16][16]=4;snap("editor.bmp");
    frameAction(BIGGER);frameAction(FCOPY);check(anim.size==2&&anim.count==2&&editing==1&&EDITGRID[16][16]==4);
    EDITGRID[17][18]=5;frameAction(FBLANK);check(editing==2&&!EDITGRID[16][16]);
    frameAction(FPREV);check(EDITGRID[17][18]==5);frameAction(FPREV);check(EDITGRID[17][18]!=5);
    for(int f=0;f<3;f++){
        Grid *g=gridAt(f);ZeroMemory(*g,sizeof(Grid));(*g)[16][16]=4;
        for(int i=0;i<6;i++)for(int k=0;k<2;k++){
            int u=i+4+f;(*g)[16+k][16+u]=(*g)[16+k][16-u]=(*g)[16+u][16+k]=(*g)[16-u][16+k]=1;
        }
    }
    anim.fps=8;snapshot(&src);encode(&src,code);
    check(decode(code,&out)&&out.anim.size==2&&out.anim.count==3&&out.anim.fps==8&&!memcmp(src.anim.extra,out.anim.extra,2*sizeof(Grid)));
    FILE *sample=fopen("pulse.txt","wb");if(sample){for(int i=0;code[i];i++)fputc((int)code[i],sample);fclose(sample);}
    editing=1;Grid beforeMove;CopyMemory(beforeMove,EDITGRID,sizeof(Grid));reorderFrame(0);
    check(editing==0&&!memcmp(beforeMove,cfg.pixels,sizeof(Grid)));reorderFrame(1);check(editing==1&&!memcmp(EDITGRID,beforeMove,sizeof(Grid)));
    editing=0;
    action(SHAPE+CROSS,1,0,0);action(PING,1,0,0);action(ONION,1,0,0);snapshot(&src);encode(&src,code);
    check(!wcsncmp(code,L"MIRA5-",6)&&decode(code,&out)&&out.anim.ping&&out.anim.base==1);
    int direction=1;check(nextFrame(2,3,1,&direction)==1&&nextFrame(1,3,1,&direction)==0&&nextFrame(0,3,1,&direction)==1);
    snapshot(&ex.items[0].sight);copy(ex.items[0].name,L"Test");dirty=1;save();defaults();loadConfig();check(anim.base==1&&anim.ping&&ex.items[0].sight.anim.ping);
    notice[0]=0;setView(1);hot=SHARE;snap("share.bmp");hot=0;
    snap("frames.bmp");
    static BYTE inGrid[sizeof(mask)],inGridRim[sizeof(rim)];
    for(int k=1;k<=4;k++){
        anim.size=k;setView(1);snap(NULL);CopyMemory(inGrid,mask,sizeof(mask));CopyMemory(inGridRim,rim,sizeof(rim));
        setView(0);snap(NULL);check(!memcmp(mask,inGrid,sizeof(mask))&&!memcmp(rim,inGridRim,sizeof(rim)));
    }
    anim.size=2;setView(1);
    action(TAB+2,1,0,0);action(TAB,1,0,0);check(drawing&&anim.count==3&&anim.ping&&anim.base==1);
    action(VIEWMODE,1,0,0);zoom=4;snap("combined.bmp");
    action(ARTLAYER,1,0,0);check(cfg.shape==CROSS&&anim.count==3);
    dirty=1;save();defaults();loadConfig();check(cfg.shape==CROSS&&anim.count==3&&hasArt());
    action(ARTLAYER,1,0,0);check(playing&&cfg.shape==CUSTOM&&anim.ping&&anim.count==3);
    action(DRAWMODE,1,0,0);frameAction(PLAY);snap("motion.bmp");check(!drawing&&playing&&zoom==1);frameAction(PLAY);snap(NULL);check(drawing&&!playing);
    check(hit(452,479)==FBLANK&&hit(725,405)==PLAY);
    COLORREF hc;check(readHex(L"#59efbe",&hc)&&hc==MINT);
    check(readHex(L"FF0080",&hc)&&hc==RGB(255,0,128));check(!readHex(L"#12345Z",&hc)&&!readHex(L"0000000",&hc));
    COLORREF before=cfg.ink;beginColor();check(nameBox&&nameKind==4);SetWindowTextW(nameBox,L"#9230fa");snap("hex.bmp");
    WCHAR hexText[32];GetWindowTextW(nameBox,hexText,32);check(!wcscmp(hexText,L"#9230fa"));
    check(draft==RGB(146,48,250)&&cfg.ink==before);endName(0);check(cfg.ink==before);
    beginColor();SetWindowTextW(nameBox,L"BAD");endName(1);check(nameBox&&!hexOK);
    SetWindowTextW(nameBox,L"012b8A");endName(1);check(!nameBox&&cfg.ink==RGB(1,43,138));
    beginColor();moveColor(TINT,460,195);moveColor(SATVAL,445,195);endName(1);check(cfg.ink==RGB(255,0,0));
    defaults();extendedMode=1;check(!ao.keys[A_SHOW].key[0]&&!ao.keys[A_NEXT].key[0]);page=4;
    ao.type=FALL;startRound();check(clearAt(run.x,run.y,run.rot));gameAction(A_UP);check(run.rot==1);
    gameAction(A_ACT);check(run.started);startRound();
    memset(run.cells[BH-1],1,BW);run.cells[1][1]=3;cascade();check(run.lines==1&&run.cells[BH-1][1]==3);
    for(int q=0;q<10000;q++){if(run.over)startRound();gameAction(A_LEFT+rand()%5);advanceGame(localHeld);}
    check(run.ready);startRound();gameAction(A_ACT);gameAction(A_RIGHT);gameAction(A_ACT);snap("blocks.bmp");
    ao.type=FLY;startRound();gameAction(A_ACT);advanceGame(localHeld);check(run.fy<129);
    run.gates[0]=29;run.gap[0]=125;advanceGame(localHeld);check(run.score==1);
    run.fy=38;run.vy=-4;advanceGame(localHeld);check(run.over==1);
    startRound();gameAction(A_ACT);snap("fly.bmp");
    ao.type=MINES;startRound();gameAction(A_ALT);check(run.flags==1&&!run.planted);gameAction(A_ALT);gameAction(A_ACT);
    check(run.open[4][4]&&!nearby(4,4)&&!run.over);
    int bombs=0;for(int y=0;y<MS;y++)for(int x=0;x<MS;x++)bombs+=run.mine[y][x];check(bombs==mineCount());
    snap("mines.bmp");
    for(int y=0;y<MS;y++)for(int x=0;x<MS;x++)if(!run.mine[y][x])uncover(x,y);
    check(run.over==2);startRound();sweep(0,0);for(int y=0;y<MS;y++)for(int x=0;x<MS;x++)if(run.mine[y][x])uncover(x,y);check(run.over==1);
    ao.type=BREAKOUT;startRound();gameAction(A_ACT);run.fx=15;run.fy=121;run.vx=0;run.vy=-4;bounce();check(run.score==10&&run.vy>0);
    run.fx=run.bat;run.fy=203;run.vy=4;bounce();check(run.vy<0);
    run.fy=233;run.vy=4;bounce();check(run.lives==2&&!run.started);gameAction(A_ACT);snap("ricochet.bmp");
    gameAction(A_PAUSE);check(run.paused);gameAction(A_RESET);check(!run.paused&&run.lives==3&&run.score==0);
    ao.type=SNAKE;startRound();check(run.length==4);gameAction(A_LEFT);check(!run.started);
    run.apple=run.body[0]+1;gameAction(A_RIGHT);advanceGame(localHeld);check(run.length==5&&run.score==10);
    gameAction(A_UP);advanceGame(localHeld);gameAction(A_RIGHT);advanceGame(localHeld);snap("snake.bmp");
    run.body[0]=SN*8-1;run.dx=run.tx=1;run.ty=0;crawl();check(run.body[0]==SN*7);
    run.body[0]=SN-1;crawl();check(run.over==1);
    ao.type=TILES;startRound();memset(run.tiles,0,20);memset(run.tiles,1,4);gameAction(A_LEFT);check(run.tiles[0]==2&&run.tiles[1]==2&&run.score==8);
    memset(run.tiles,0,20);run.tiles[4]=1;gameAction(A_LEFT);int ntiles=0;for(int u=0;u<20;u++)ntiles+=!!run.tiles[u];check(ntiles==1);
    memset(run.tiles,0,20);run.tiles[0]=run.tiles[8]=10;gameAction(A_DOWN);check(run.tiles[16]==11&&run.over==2);
    for(int u=0;u<20;u++)run.tiles[u]=1+(u+u/4)%2;check(!tilePossible());
    startRound();for(int i=0;i<18;i++)gameAction(A_LEFT+rand()%4);snap("tiles.bmp");
    ao.type=FALL;startRound();int initial=dropInterval();action(LEVELUP,1,0,0);action(MODE+2,1,0,0);check(stage()==2&&difficulty()==2&&dropInterval()<initial);
    run.lines=3;memset(run.cells[BH-1],1,BW);cascade();check(stage()==3);
    ao.type=MINES;startRound();action(LEVELUP,1,0,0);check(mineCount()==12);run.over=2;gameAction(A_ACT);check(stage()==3&&!run.over);
    prefs.levels[MINES]=10;prefs.difficulty[MINES]=2;startRound();sweep(4,4);bombs=0;
    for(int y=0;y<MS;y++)for(int x=0;x<MS;x++)bombs+=run.mine[y][x];check(bombs==25&&!nearby(4,4));
    ao.type=BREAKOUT;startRound();int standardPaddle=paddle();action(MODE+2,1,0,0);check(run.lives==2&&paddle()<standardPaddle);
    gameAction(A_ACT);action(LEVELUP,1,0,0);check(*alert&&pendingId==LEVELUP);action(ALERTYES,1,0,0);check(stage()==2);
    action(ACENTER,1,0,0);check(ao.px==50&&ao.py==50);
    moveMini(AMAP,495,348);check(ao.px==100&&ao.py==0);
    moveMini(ASIZE+50,822,320);check(ao.width==500);
    action(AKPAGE,1,0,0);check(page==2&&arcadeSettings);
    action(APICK+A_SHOW,1,0,0);bindKey(VK_F9);finishBinding(VK_F9);
    action(APICK+A_NEXT,1,0,0);bindKey(VK_LCONTROL);bindKey('J');finishBinding('J');
    check(ao.keys[A_SHOW].key[0]==VK_F9&&ao.keys[A_NEXT].key[1]=='J');
    snap("gamekeys.bmp");dirty=1;save();defaults();loadConfig();
    check(prefs.levels[MINES]==10&&prefs.difficulty[BREAKOUT]==2&&prefs.levels[FALL]==3);
    check(ao.type==BREAKOUT&&ao.px==100&&ao.width==500&&ao.keys[A_SHOW].key[0]==VK_F9);
    arcadeSettings=0;defaults();extendedMode=1;page=0;cfg.shape=CUSTOM;
    cfg.shape=CUSTOM;anim.count=FRAMES;anim.size=4;anim.fps=16;
    for(int f=0;f<FRAMES;f++)for(int j=0;j<GRID*GRID;j++)((BYTE*)gridAt(f))[j]=(BYTE)((j+f)%8);
    snapshot(&src);encode(&src,code);check(lstrlenW(code)<CODEMAX&&decode(code,&out)&&out.anim.size==4&&out.anim.count==12&&out.anim.fps==16);
    check(!memcmp(src.anim.extra,out.anim.extra,sizeof(src.anim.extra)));code[400]=L'*';check(!decode(code,&out));
    cfg.pixels[0][0]=5;cfg.pixels[32][32]=4;raster();check(mask[8][8]==5&&mask[139][139]==4);
    copy(ex.items[7].name,L"Фазы");snapshot(&ex.items[7].sight);
    dirty=1;save();defaults();loadConfig();check(anim.count==FRAMES&&anim.size==4&&ex.items[7].sight.anim.fps==16&&!memcmp(ex.items[7].sight.anim.extra,src.anim.extra,sizeof(src.anim.extra)));
    defaults();extendedMode=1;page=1;snap("games.bmp");page=2;snap("controls.bmp");check(hit(788,251)==HIDECURSOR&&hit(608,331)==OPENKEY);
    check(!theme.light&&theme.accent==DEFAULT_ACCENT&&MINT==DEFAULT_ACCENT);
    check(hit(562,98)==THEMEPAGE);action(THEMEPAGE,1,0,0);snap("mx_dark.bmp");
    COLORREF oldInk=cfg.ink;
    action(LIGHTMODE,1,0,0);action(SWATCH+3,1,0,0);check(theme.light&&theme.accent==styleColors[3]&&cfg.ink==oldInk);
    snap("mx_light.bmp");action(ACCENTPICK,1,0,0);SetWindowTextW(nameBox,L"#CA3388");snap("mx_color.bmp");endName(1);
    check(theme.accent==RGB(202,51,136)&&cfg.ink==oldInk);
    action(ACCENTPICK,1,0,0);SetWindowTextW(nameBox,L"#ff0000");endName(0);check(theme.accent==RGB(202,51,136));
    save();defaults();loadConfig();check(theme.light&&theme.accent==RGB(202,51,136)&&cfg.ink==oldInk);
    page=0;snap("mx_main.bmp");page=2;action(RESETSTYLE,1,0,0);check(theme.accent==DEFAULT_ACCENT&&!theme.light);
    action(ABACK,1,0,0);force=mainWin;
    int codes[]={0x47,0x48,0x49,0x4b,0x4d,0x4f,0x50,0x51,0x52,0x53};
    int nav[]={VK_HOME,VK_UP,VK_PRIOR,VK_LEFT,VK_RIGHT,VK_END,VK_DOWN,VK_NEXT,VK_INSERT,VK_DELETE};
    int pad[]={VK_NUMPAD7,VK_NUMPAD8,VK_NUMPAD9,VK_NUMPAD4,VK_NUMPAD6,VK_NUMPAD1,VK_NUMPAD2,VK_NUMPAD3,VK_NUMPAD0,VK_DECIMAL};
    for(int i=0;i<N(codes);i++){
        check(physicalKey(nav[i],codes[i],1,0)==nav[i]);
        check(physicalKey(nav[i],codes[i],0,0)==pad[i]);
        check(physicalKey(pad[i],codes[i],0,0)==pad[i]);
        WCHAR one[64],two[64];check(!same(keyName(nav[i],one),keyName(pad[i],two)));
    }
    check(physicalKey(VK_RETURN,28,1,0)==NUM_ENTER&&physicalKey(VK_RETURN,28,0,0)==VK_RETURN);
    check(physicalKey(VK_SHIFT,54,0,0)==VK_RSHIFT&&physicalKey(VK_SHIFT,42,1,0)==0);
    check(physicalKey(VK_CONTROL,29,1,0)==VK_RCONTROL&&physicalKey(VK_MENU,56,1,0)==VK_RMENU);
    check(wheelKey(0,120)==WHEEL_UP&&wheelKey(1,-120)==WHEEL_LEFT);
    for(int i=0;i<4;i++){
        int scan=i==1?0x49:i==2?0x51:0x47,v=i==1?VK_PRIOR:i==2?VK_NEXT:VK_HOME;
        action(CHORD+i,1,0,0);check(binding==i+1);
        RAWKEYBOARD e={.VKey=v,.MakeCode=scan,.Flags=i==3?0:RI_KEY_E0};
        keyboardEvent(e);e.Flags|=RI_KEY_BREAK;keyboardEvent(e);
        check(!binding&&ex.global.keys[i].key[0]==(i==3?VK_NUMPAD7:v));
    }
    action(CHORD+4,1,0,0);bindKey(VK_LCONTROL);bindKey(VK_RSHIFT);bindKey(NUM_ENTER);finishBinding(NUM_ENTER);
    snap("mx_binds.bmp");
    action(CHORD+4,1,0,0);bindKey(VK_ESCAPE);finishBinding(VK_ESCAPE);check(ex.global.keys[4].key[0]==VK_ESCAPE);
    action(CHORD+4,1,0,0);bindKey('J');action(STOPBIND,1,0,0);check(!binding&&ex.global.keys[4].key[0]==VK_ESCAPE);
    action(CHORD+4,1,0,0);
    for(int i=0;i<KEYS;i++)bindKey(VK_F1+i);
    snap("mx_long.bmp");finishBinding(VK_F1);
    check(ex.global.keys[4].key[KEYS-1]==VK_F16);
    action(CHORD+4,1,0,0);keyboardEvent((RAWKEYBOARD){.VKey=VK_SNAPSHOT,.MakeCode=0x37,.Flags=RI_KEY_E0|RI_KEY_BREAK});
    check(ex.global.keys[4].key[0]==VK_SNAPSHOT);
    action(CHORD+4,1,0,0);keyboardEvent((RAWKEYBOARD){.VKey=VK_PAUSE,.MakeCode=0x45,.Flags=RI_KEY_E1});
    check(ex.global.keys[4].key[0]==VK_PAUSE&&!binding);
    action(CHORD+4,1,0,0);bindKey(VK_LCONTROL);SendMessageW(mainWin,WM_MOUSEWHEEL,MAKEWPARAM(0,-120),0);
    check(ex.global.keys[4].key[0]==VK_LCONTROL&&ex.global.keys[4].key[1]==WHEEL_DOWN);
    action(CHORD+4,1,0,0);bindKey(VK_F12);snap(NULL);action(hit(746,569),1,746,569);
    check(!binding&&ex.global.keys[4].key[1]==WHEEL_DOWN);
    action(CHORD+4,1,0,0);bindKey(VK_RMENU);bindKey(VK_LSHIFT);bindKey('X');bindKey(VK_XBUTTON1);bindKey(NUM_ENTER);bindKey(WHEEL_UP);finishBinding(WHEEL_UP);
    check(ex.global.keys[4].key[5]==WHEEL_UP);
    action(APICK+A_NEXT,1,0,0);bindKey(VK_LCONTROL);bindKey(VK_NEXT);finishBinding(VK_NEXT);
    check(*alert&&pendingId==ALLOWOVERLAP&&!ao.keys[A_NEXT].key[0]);action(ALERTYES,1,0,0);
    check(ao.keys[A_NEXT].key[1]==VK_NEXT);
    action(OPENKEY,1,0,0);bindKey('M');bindKey(VK_XBUTTON1);bindKey(NUM_ENTER);finishBinding(NUM_ENTER);
    check(openId&&rawMask==3&&prefs.open.key[2]==NUM_ENTER);
    force=(HWND)(UINT_PTR)999;MSG probe;
    dispatchKey(VK_XBUTTON1,1);dispatchKey('M',1);dispatchKey(VK_RETURN,1);check(!PeekMessageW(&probe,mainWin,WM_REOPEN,WM_REOPEN,PM_REMOVE));
    dispatchKey(NUM_ENTER,1);dispatchKey(NUM_ENTER,1);
    check(PeekMessageW(&probe,mainWin,WM_REOPEN,WM_REOPEN,PM_REMOVE));check(!PeekMessageW(&probe,mainWin,WM_REOPEN,WM_REOPEN,PM_REMOVE));
    dispatchKey(NUM_ENTER,0);dispatchKey(VK_RETURN,0);dispatchKey('M',0);dispatchKey(VK_XBUTTON1,0);force=mainWin;
    dirty=1;save();defaults();loadConfig();check(ex.global.keys[4].key[5]==WHEEL_UP&&prefs.open.key[2]==NUM_ENTER&&ao.keys[A_NEXT].key[1]==VK_NEXT);
    action(OPENRESET,1,0,0);check(rawMask==0);
    force=NULL;defaults();arcadeSettings=0;page=2;
    action(HIDECURSOR,1,0,0);check(ex.global.cursor);action(OPENKEY,1,0,0);bindKey(VK_LCONTROL);bindKey(VK_LMENU);bindKey(VK_F23);finishBinding(VK_F23);
    check(openId&&prefs.open.key[2]==VK_F23);snap("bound.bmp");dirty=1;save();defaults();loadConfig();check(ex.global.cursor&&prefs.open.key[2]==VK_F23);
    action(OPENRESET,1,0,0);check(!openId&&!prefs.open.key[0]);action(HIDECURSOR,1,0,0);action(ABACK,1,0,0);snap("aimkeys.bmp");arcadeSettings=0;page=3;snap("libempty.bmp");
    for(int i=0;i<5;i++){
        cfg.shape=i;snapshot(&ex.items[i].sight);
        fmt(ex.items[i].name,L"Мой прицел %d",i+1);
    }
    cfg.count=1;copy(cfg.games[0],L"C:\\Games\\Example\\Game.exe");
    ex.profiles[0].slot=2;page=3;snap("collect.bmp");
    action(ITEMDEL+1,1,0,0);snap("delete.bmp");check(pendingId==ITEMDEL+1&&*alert);action(ALERTNO,1,0,0);check(!*alert&&!pendingId&&ex.items[1].name[0]);
    hot=ITEMCODE+1;snap("sharelist.bmp");hot=0;snap(NULL);
    check(hit(76,218)==APPLY&&hit(170,298)==ITEMNAME+1&&hit(301,298)==APPLY+1);
    action(hit(170,298),VK_LBUTTON,170,298);
    check(nameBox!=NULL&&nameKind==2&&nameSlot==1&&selected==0);
    SetWindowTextW(nameBox,L"Мятная точка");endName(1);
    check(same(ex.items[1].name,L"Мятная точка")&&selected==0);
    snap(NULL);action(hit(78,298),VK_LBUTTON,78,298);
    check(page==3&&selected==2&&cfg.shape==DOT);notice[0]=0;snap("chosen.bmp");
    check(hit(403,298)==ITEMUSE+1);scale=1.25;freeFonts();hot=ITEMNAME+1;snap("chosen125.bmp");
    scale=1.5;freeFonts();hot=0;snap("chosen150.bmp");scale=1;freeFonts();snap(NULL);
    action(hit(170,298),VK_LBUTTON,170,298);
    check(nameBox&&selected==2);endName(0);snap(NULL);
    action(hit(405,298),VK_LBUTTON,405,298);check(page==0&&cfg.shape==DOT&&selected==2);
    page=3;
    dirty=1;save();defaults();loadConfig();check(selected==2&&selectionMatches());
    action(SHAPE+CROSS,VK_LBUTTON,0,0);check(selected==0&&ex.items[1].sight.shape==DOT);
    page=1;GetFullPathNameW(GetFileAttributesW(L"MiraX.exe")==INVALID_FILE_ATTRIBUTES?L"v6\\MiraX.exe":L"MiraX.exe",P,cfg.games[0],NULL);snap(NULL);check(infoCache[0].icon!=NULL);check(hit(145,198)==RENAMEGAME);
    action(RENAMEGAME,1,0,0);check(nameKind==5&&nameBox);SetWindowTextW(nameBox,L"Тестовое окно Mira");endName(1);check(same(aliases[0],L"Тестовое окно Mira"));
    snap("listed.bmp");profile=0;snap("prbasic.bmp");
    action(OWN,1,0,0);action(HIDECURSOR,1,0,0);check(ex.profiles[0].bind.cursor&&!ex.global.cursor);
    action(CHORD+1,1,0,0);bindKey(VK_LCONTROL);bindKey(VK_RBUTTON);finishBinding(VK_RBUTTON);
    check(ex.profiles[0].bind.keys[1].key[0]==VK_LCONTROL&&ex.profiles[0].bind.keys[1].key[1]==VK_RBUTTON);
    snap("prfull.bmp");action(OWN,1,0,0);action(OWN,1,0,0);check(ex.profiles[0].bind.cursor);check(!sameKeyCombo((KeyCombo){{1}},(KeyCombo){{1,2}}));check(sameKeyCombo((KeyCombo){{1,2}},(KeyCombo){{2,1}}));
    dirty=1;save();defaults();loadConfig();check(ex.profiles[0].slot==2&&ex.profiles[0].bind.cursor&&ex.items[1].sight.shape==DOT);
    check(same(aliases[0],L"Тестовое окно Mira"));profile=-1;page=3;action(NEXT,1,0,0);check(itemAt(0)==1&&itemAt(3)==4);
    beginName(1,-1);check(nameBox!=NULL);SetWindowTextW(nameBox,L"Мой образец");endName(1);check(same(ex.items[5].name,L"Мой образец"));
    beginName(2,5);SetWindowTextW(nameBox,L"Проверка");endName(1);check(same(ex.items[5].name,L"Проверка"));
    page=1;action(ROW,1,0,0);check(pendingId==ROW);action(ALERTYES,1,0,0);check(cfg.count==0&&!ex.profiles[0].slot&&!aliases[0][0]);
    gameInfo(0,L"C:\\Fake\\Alpha-Game-Win64-Shipping.exe",NULL);check(same(infoCache[0].title,L"Alpha-Game"));
    clearInfo();check(!infoCache[0].icon&&!infoCache[0].path[0]);
    scale=1.25;freeFonts();page=0;cfg.shape=CROSS;snap("scaled.bmp");
    DWORD gdi=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    for(int i=0;i<60;i++){page=i%3;snap(NULL);}
    check(gdi==GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS));
    action(CHORD,1,0,0);bindKey(VK_XBUTTON1);finishBinding(VK_XBUTTON1);check(ex.global.keys[0].key[0]==VK_XBUTTON1);
    action(CHORD+4,1,0,0);bindKey('J');finishBinding('J');check(ex.global.keys[4].key[0]=='J');
    defaults();extendedMode=1;upload();
    WCHAR exe[P];GetFullPathNameW(L"dummy.exe",P,exe,NULL);
    STARTUPINFOW si={.cb=sizeof(si)};PROCESS_INFORMATION pi={0};
    focusHook=SetWinEventHook(EVENT_SYSTEM_FOREGROUND,EVENT_SYSTEM_FOREGROUND,NULL,eventProc,0,0,WINEVENT_OUTOFCONTEXT);
    check(focusHook!=NULL);
    if(!CreateProcessW(exe,NULL,NULL,NULL,FALSE,0,NULL,NULL,&si,&pi))return 2;
    for(int i=0;i<50&&!child;i++){pump(20);EnumWindows(findChild,pi.dwProcessId);}
    check(child!=NULL);
    SetForegroundWindow(child);pump(100);
    int model=1;
    printf("Foreground test: %s\n",model?"controlled window handles":"system foreground");
    if(model)force=child;
    check(GetForegroundWindow()==child);check(!IsWindowVisible(overlay));
    WCHAR name[P]={0};POINT cp;
    check(targetRect(child,&cp));check(imageName(child,name));check(same(name,exe));
    printf("name=%ls exe=%ls iconic=%d visible=%d\n",name,exe,IsIconic(child),IsWindowVisible(child));
    ex.global.keys[0]=(KeyCombo){{VK_LBUTTON}};ex.global.keys[4]=(KeyCombo){{VK_F8}};
    ex.global.keys[1]=(KeyCombo){{VK_RBUTTON}};ex.global.keys[2]=(KeyCombo){{VK_LCONTROL,'Q'}};
    addGame(exe);check(cfg.count==1);check(gameIndex(name)==0);check(active==child);pump(60);
    check(GetForegroundWindow()==child);check(active==child);check(raw);check(IsWindowVisible(overlay));
    RECT r;GetWindowRect(overlay,&r);POINT pos;targetRect(child,&pos);check(pos.x==r.left&&pos.y==r.top);
    ex.global.keys[3]=(KeyCombo){{VK_HOME}};setupInput();
    RAWKEYBOARD navKey={.VKey=VK_HOME,.MakeCode=0x47,.Flags=0};
    keyboardEvent(navKey);check(IsWindowVisible(overlay));navKey.Flags=RI_KEY_BREAK;keyboardEvent(navKey);
    navKey.Flags=RI_KEY_E0;keyboardEvent(navKey);check(!IsWindowVisible(overlay));reconcile();check(!IsWindowVisible(overlay));
    navKey.Flags|=RI_KEY_BREAK;keyboardEvent(navKey);check(IsWindowVisible(overlay));
    ex.global.keys[3]=(KeyCombo){{VK_NUMPAD7}};setupInput();navKey.Flags=0;keyboardEvent(navKey);check(!IsWindowVisible(overlay));
    navKey.Flags=RI_KEY_BREAK;keyboardEvent(navKey);check(IsWindowVisible(overlay));
    ex.global.keys[3]=(KeyCombo){{0}};setupInput();
    buttons(VK_LBUTTON,1);check(!IsWindowVisible(overlay));
    buttons(VK_RBUTTON,1);buttons(VK_LBUTTON,0);check(!IsWindowVisible(overlay));buttons(VK_RBUTTON,0);check(IsWindowVisible(overlay));
    buttons(VK_LCONTROL,1);check(IsWindowVisible(overlay));buttons('Q',1);check(!IsWindowVisible(overlay));
    buttons(VK_LCONTROL,0);buttons('Q',0);check(IsWindowVisible(overlay));
    ex.global.cursor=1;position();check((!IsWindowVisible(overlay))==cursorShowing());
    ex.global.cursor=0;position();check(IsWindowVisible(overlay));
    ex.global.keys[4]=(KeyCombo){{VK_LCONTROL,VK_F8}};
    buttons(VK_F8,1);check(cfg.enabled);buttons(VK_LCONTROL,1);check(!cfg.enabled);
    buttons(VK_F8,0);buttons(VK_F8,1);check(cfg.enabled);buttons(VK_LCONTROL,0);buttons(VK_F8,0);
    ex.global.keys[4]=(KeyCombo){{VK_F8}};
    deactivate();ao.type=FALL;ao.width=120;ao.px=ao.py=50;startRound();
    ao.keys[A_SHOW]=(KeyCombo){{VK_F9}};ao.keys[A_NEXT]=(KeyCombo){{VK_F10}};ao.keys[A_PAUSE]=(KeyCombo){{VK_F11}};
    extendedMode=0;syncTarget();check(!usedKeys[VK_F9]&&!usedKeys[VK_LEFT]);deactivate();
    extendedMode=1;
    syncTarget();check(!IsWindowVisible(mini)&&!miniMs);
    check(!usedKeys[VK_LEFT]&&usedKeys[VK_F9]);
    buttons(VK_F9,1);buttons(VK_F9,0);check(arcadeOn&&IsWindowVisible(mini)&&IsWindowVisible(overlay));
    RECT target,actual;check(boardRect(child,&target));GetWindowRect(mini,&actual);check(EqualRect(&actual,&target));
    check(GetWindowLongPtrW(mini,GWL_EXSTYLE)&WS_EX_TRANSPARENT);
    buttons(VK_LEFT,1);buttons(VK_LEFT,0);check(run.x==3&&miniMs);
    buttons(VK_F11,1);buttons(VK_F11,0);check(!miniMs&&run.paused);
    buttons(VK_F11,1);buttons(VK_F11,0);check(miniMs&&!run.paused);
    buttons(VK_F10,1);buttons(VK_F10,1);buttons(VK_F10,0);check(ao.type==FLY);
    buttons(VK_SPACE,1);buttons(VK_SPACE,0);check(miniMs&&run.started);
    buttons(VK_LBUTTON,1);check(!IsWindowVisible(overlay)&&IsWindowVisible(mini));buttons(VK_LBUTTON,0);
    buttons(VK_F9,1);buttons(VK_F9,0);check(!IsWindowVisible(mini)&&!miniMs&&IsWindowVisible(overlay));
    buttons(VK_F9,1);buttons(VK_F9,0);check(arcadeOn);

    deactivate();check(!liveMs);cfg.shape=CUSTOM;anim.count=2;anim.size=2;cfg.pixels[16][16]=3;anim.extra[0][16][16]=6;syncTarget();
    check(liveMs&&mask[74][74]==3);HDC cachedSight=sightDC;SendMessageW(mainWin,WM_TIMER,6,0);check(liveFrame==1&&mask[74][74]==6);check(cachedSight&&sightDC==cachedSight);
    check(cache[0]&&cache[1]);SendMessageW(mainWin,WM_TIMER,6,0);check(liveFrame==0&&!memcmp(sightBits,cache[0]->pixels,sizeof(rgba)));
    cfg.shape=CROSS;deactivate();check(sightDC==NULL);ex.profiles[0].slot=1;copy(ex.items[0].name,L"Точка");snapshot(&ex.items[0].sight);ex.items[0].sight.shape=DOT;
    check(!cache[0]&&!cache[1]);
    syncTarget();check(mask[74][74]&&cfg.shape==CROSS&&liveGame==0);

    buttons(VK_LBUTTON,0);check(IsWindowVisible(overlay));
    buttons(VK_F8,1);buttons(VK_F8,1);check(!IsWindowVisible(overlay)&&!cfg.enabled);
    buttons(VK_F8,0);buttons(VK_F8,1);buttons(VK_F8,0);check(IsWindowVisible(overlay)&&cfg.enabled);
    buttons(VK_LBUTTON,1);buttons(VK_F8,1);buttons(VK_F8,0);buttons(VK_LBUTTON,0);
    check(!IsWindowVisible(overlay)&&!cfg.enabled);
    buttons(VK_F8,1);buttons(VK_F8,0);
    SetWindowPos(child,0,80,40,402,302,SWP_NOZORDER|SWP_NOACTIVATE);pump(100);
    GetWindowRect(overlay,&r);targetRect(child,&pos);check(pos.x==r.left&&pos.y==r.top);
    // Exercise a fullscreen transition in a bounded window, without changing the desktop's resolution.
    check(!fullClient);qaMonitor=lastClient;SetRectEmpty(&lastClient);syncTarget();check(fullClient);
    SetWindowPos(child,HWND_TOPMOST,0,0,0,0,SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE);
    SetWindowPos(overlay,HWND_NOTOPMOST,0,0,0,0,SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE);
    check(!aboveGame(overlay,child));syncTarget();check(aboveGame(overlay,child)&&IsWindowVisible(overlay));
    ShowWindow(overlay,SW_HIDE);SendMessageW(mainWin,WM_TIMER,2,0);check(IsWindowVisible(overlay));
    SendMessageW(mainWin,WM_DISPLAYCHANGE,32,0);check(active==child&&layerReady&&IsWindowVisible(overlay)&&fullClient);
    ShowWindow(child,SW_HIDE);syncTarget();check(!active&&!IsWindowVisible(overlay));
    ShowWindow(child,SW_SHOWNOACTIVATE);
    for(int t=0;t<40&&!IsWindowVisible(child);t++)pump(10);
    check(IsWindowVisible(child));SendMessageW(mainWin,WM_TIMER,12,0);
    for(int t=0;t<30&&!IsWindowVisible(overlay);t++)pump(20);
    check(active==child&&layerReady&&IsWindowVisible(overlay));
    SetWindowPos(child,HWND_NOTOPMOST,0,0,0,0,SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE);
    SetRectEmpty(&qaMonitor);SetRectEmpty(&lastClient);syncTarget();check(!fullClient);
    HWND other=CreateWindowExW(WS_EX_TOOLWINDOW,L"STATIC",L"",WS_POPUP|WS_VISIBLE,200,180,50,50,NULL,NULL,inst,NULL);
    if(model){force=other;eventProc(NULL,EVENT_SYSTEM_FOREGROUND,other,0,0,0,0);}
    else PostMessageW(child,WM_APP,(WPARAM)other,0);
    pump(120);check(GetForegroundWindow()==other);check(!active&&!IsWindowVisible(overlay)&&!raw);check(!IsWindowVisible(mini)&&!miniMs);
    if(model){force=child;eventProc(NULL,EVENT_SYSTEM_FOREGROUND,child,0,0,0,0);}
    else SetForegroundWindow(child);
    for(int t=0;t<30&&active!=child;t++)pump(20);
    check(IsWindow(child));check(targetRect(child,&cp));check(imageName(child,name));check(gameIndex(name)==0);check(active==child&&IsWindowVisible(overlay));
    DestroyWindow(other);
    PostMessageW(child,WM_CLOSE,0,0);force=NULL;for(int t=0;t<50&&IsWindowVisible(overlay);t++)pump(20);
    check(!IsWindowVisible(overlay));
    CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
    cfg.v[GAP]=9;cfg.hidden=1;dirty=1;save();defaults();loadConfig();
    check(cfg.count==1&&same(cfg.games[0],exe)&&cfg.v[GAP]==9&&cfg.hidden);
    DestroyWindow(mainWin);printf("Failures %d\n",fails);return fails?1:0;
}
