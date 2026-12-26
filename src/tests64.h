// Input-level checks. Never use the real app's settings or install location.
static void click64(int x,int y,int tx,int ty,int right){
    SendMessageW(mainWin,right?WM_RBUTTONDOWN:WM_LBUTTONDOWN,right?MK_RBUTTON:MK_LBUTTON,MAKELPARAM(px(x),px(y)));
    SendMessageW(mainWin,WM_MOUSEMOVE,right?MK_RBUTTON:MK_LBUTTON,MAKELPARAM(px(tx),px(ty)));
    SendMessageW(mainWin,right?WM_RBUTTONUP:WM_LBUTTONUP,0,MAKELPARAM(px(tx),px(ty)));
}
#define CX64(a) (GX+CELL*(a)+3)
#define CY64(a) (GY+CELL*(a)+3)
static void features64(void){
    WCHAR old[P],code[CODEMAX],dest[288];copy(old,file);copy(file,L"test64.bin");
    profile=-1;page=0;defaults();scroll=0;hot=0;mirrorX=mirrorY=mirrorDiag=mirrorAnti=0;drag=0;
    SetWindowPos(mainWin,NULL,-32000,-32000,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE|SWP_SHOWWINDOW);
    notice[0]=0;action(DRAWMODE,1,0,0);snap(NULL);
    check(!extendedMode&&drawing&&hit(161,450)==BUCKET&&hit(107,451)==ERASE);
    action(ERASE,1,0,0);click64(CX64(21),CY64(16),CX64(21),CY64(16),0);
    raster();check(!mask[74][79]&&mask[74][80]&&EDITGRID[16][21]==CUTOUT);
    Sight a,b;snapshot(&a);encode(&a,code);
    check(!wcsncmp(code,L"MIRA7-",6)&&decode(code,&b)&&b.pixels[16][21]==CUTOUT&&b.anim.base==1);
    save();defaults();loadConfig();raster();check(!mask[74][79]&&mask[74][80]);
    action(DRAWMODE,1,0,0);action(CLEAR,1,0,0);raster();check(!mask[74][80]&&!anim.base);
    action(UNDO,1,0,0);raster();check(mask[74][80]&&anim.base==1);action(REDO,1,0,0);check(!anim.base);
    for(int q=0;q<N(formsUI);q++){
        defaults();action(SHAPE+formsUI[q],1,0,0);action(DRAWMODE,1,0,0);action(CLEAR,1,0,0);raster();
        check(!anim.base&&!hasArt()&&!memchr(mask,1,sizeof(mask)));
        stepHistory(-1);raster();check(anim.base==baseIndex(formsUI[q])&&memchr(mask,1,sizeof(mask)));
    }
    defaults();action(SHAPE+SOLIDPLUS,1,0,0);action(DRAWMODE,1,0,0);snap(NULL);
    SendMessageW(mainWin,WM_KEYDOWN,'L',0);check(editMode==LINE_MODE);
    click64(CX64(9),CY64(16),CX64(22),CY64(16),1);
    check(EDITGRID[16][16]==CUTOUT&&EDITGRID[16][10]==CUTOUT&&!EDITGRID[15][11]);
    action(UNDO,1,0,0);check(!EDITGRID[16][16]);
    action(LINEWIDTHUP,1,0,0);action(LINEWIDTHUP,1,0,0);check(lineWidth==3&&brushWidth==1);
    SendMessageW(mainWin,WM_RBUTTONDOWN,MK_RBUTTON,MAKELPARAM(CX64(9),CY64(16)));
    SendMessageW(mainWin,WM_MOUSEMOVE,MK_RBUTTON,MAKELPARAM(CX64(22),CY64(16)));
    check(previewPatch&&proposal[15][17]==CUTOUT&&EDITGRID[15][17]==0);
    SendMessageW(mainWin,WM_KEYDOWN,VK_ESCAPE,0);check(!previewPatch&&!drag&&!EDITGRID[16][16]);
    click64(CX64(9),CY64(16),CX64(22),CY64(16),1);
    raster();check(!mask[74][74]&&!mask[73][74]&&!mask[74][78]&&mask[72][74]);
    action(UNDO,1,0,0);action(FCOPY,1,0,0);action(CLEAR,1,0,0);
    shownFrame=1;raster();check(!memchr(mask,1,sizeof(mask)));shownFrame=0;raster();check(mask[74][74]);
    snapshot(&a);encode(&a,code);check(decode(code,&b)&&b.anim.extra[0][16][16]==CUTOUT);
    for(int j=0;j<FRAMES;j++)for(int k=0;k<GRID*GRID;k++)((BYTE*)gridAt(j))[k]=(k+j)%9;
    anim.count=FRAMES;snapshot(&a);encode(&a,code);check(lstrlenW(code)<CODEMAX&&decode(code,&b)&&!memcmp(a.anim.extra,b.anim.extra,sizeof(a.anim.extra)));
    defaults();action(BASE,1,0,0);action(BRUSHUP,1,0,0);action(BRUSHUP,1,0,0);action(LINEWIDTHUP,1,0,0);
    snap(NULL);check(hit(600,300)==BRUSHUP&&hit(810,300)==LINEWIDTHUP&&hit(730,251)==RECOLOR);
    click64(CX64(16),CY64(16),CX64(16),CY64(16),0);check(EDITGRID[15][15]==1&&EDITGRID[17][17]==1&&!EDITGRID[18][16]);
    action(COLOR+3,1,0,0);check(pigment(EDITGRID[15][15])==colors[3]);
    action(FCOPY,1,0,0);EDITGRID[4][8]=4;EDITGRID[9][9]=CUTOUT;
    action(RECOLOR,1,0,0);SetWindowTextW(nameBox,L"#519DD9");snap("recolor64.bmp");check(recolorAll&&hit(210,425)==PAINTALL);
    action(ACCEPT,1,0,0);check(!nameBox&&cfg.ink==RGB(81,157,217)&&EDITGRID[4][8]==1&&EDITGRID[9][9]==CUTOUT&&cfg.pixels[16][16]==1);
    save();defaults();loadConfig();check(brushWidth==3&&lineWidth==2&&anim.count==2&&anim.extra[0][9][9]==CUTOUT);
    defaults();action(BASE,1,0,0);EDITGRID[16][16]=4;action(COLOR+1,1,0,0);check(EDITGRID[16][16]==1&&cfg.ink==colors[1]);
    action(CLEAR,1,0,0);brushWidth=3;lineWidth=2;action(SEGMENT,1,0,0);dragCells(12,21,16,17);dragCells(16,17,20,21);
    dragCells(11,14,15,10);dragCells(17,10,21,14);
    action(PENCIL,1,0,0);click64(CX64(16),CY64(14),CX64(16),CY64(14),0);
    for(int i=0;i<9;i++){
        fmt(ex.items[i].name,L"Вариант %d",i+1);snapshot(&ex.items[i].sight);
        if(i>0)ex.items[i].sight.shape=formsUI[(i-1)%N(formsUI)];
    }
    copy(ex.items[0].name,L"Север");cfg.count=2;copy(cfg.games[0],L"C:\\A.exe");copy(cfg.games[1],L"C:\\B.exe");
    ex.profiles[0].slot=1;ex.profiles[1].slot=3;
    page=3;itemClick(ITEMUSE);action(COLOR+2,1,0,0);notice[0]=0;hot=0;snap("edit64.bmp");
    check(hit(515,566)==SAVESLOT&&hit(707,566)==SAVEAS&&editSlot==1&&!selected);
    action(SAVESLOT,1,0,0);check(itemCount()==9&&ex.items[0].sight.ink==colors[2]&&selectionMatches());
    page=3;notice[0]=0;snap("list64.bmp");check(hit(828,210)==LIBSCROLL&&hit(636,108)==IMPORT);
    click64(84,216,84,378,0);check(selected==3&&editSlot==3&&same(ex.items[2].name,L"Север"));
    check(ex.profiles[0].slot==3&&ex.profiles[1].slot==2&&selectionMatches());
    defaults();loadConfig();check(same(ex.items[2].name,L"Север")&&selected==3&&editSlot==3&&ex.profiles[0].slot==3);
    snap(NULL);SendMessageW(mainWin,WM_MOUSEWHEEL,MAKEWPARAM(0,-120),0);check(libTop==1&&itemAt(0)==1);
    SendMessageW(mainWin,WM_MOUSEWHEEL,MAKEWPARAM(0,120),0);check(libTop==0);
    click64(828,191,828,489,0);check(libTop==5&&itemAt(3)==8);
    snap(NULL);click64(828,480,828,182,0);check(!libTop);snap(NULL);
    SendMessageW(mainWin,WM_LBUTTONDOWN,1,MAKELPARAM(80,376));SendMessageW(mainWin,WM_MOUSEMOVE,1,MAKELPARAM(80,491));
    SendMessageW(mainWin,WM_TIMER,15,0);check(libTop==1&&libraryDrop==4);
    SendMessageW(mainWin,WM_LBUTTONUP,0,MAKELPARAM(80,490));check(editSlot==5&&ex.profiles[0].slot==5&&selected==5);
    snap(NULL);itemClick(ITEMUSE+3);action(COLOR+4,1,0,0);check(!selected&&editSlot==5);
    action(SAVESLOT,1,0,0);check(ex.items[4].sight.ink==colors[4]&&ex.profiles[0].slot==5);
    page=3;itemClick(ITEMDEL+3);action(ALERTYES,1,0,0);check(!editSlot&&!selected&&!ex.profiles[0].slot);
    moveEntry(1,6);check(ex.profiles[1].slot==slotAt(6)+1&&same(ex.items[slotAt(6)].name,L"Вариант 3"));
    notice[0]=0;page=2;action(UPDATES,1,0,0);snap(NULL);action(SOURCEBTN,1,0,0);snap("source64.bmp");
    WCHAR address[220];GetWindowTextW(nameBox,address,220);
    check(nameBox&&nameKind==6&&hit(196,386)==SOURCERESET&&same(address,MIRA_REPO));
    SetWindowTextW(nameBox,L"https://github.com.evil/a/b");endName(1);check(nameBox&&*alert&&same(repo,MIRA_REPO));
    action(ALERTYES,1,0,0);SetWindowTextW(nameBox,L"https://github.com/MyTeam/Mira-X.git/");endName(1);
    check(!nameBox&&same(repo,L"MyTeam/Mira-X")&&!available&&!options.checked);
    defaults();loadConfig();check(same(repo,L"MyTeam/Mira-X"));Manifest future={.major=6,.minor=5};
    releasePath(dest,&future,L"MiraX-Setup.exe");check(same(dest,L"/MyTeam/Mira-X/releases/download/v6.5/MiraX-Setup.exe"));
    action(SOURCEBTN,1,0,0);action(SOURCERESET,1,0,0);action(ACCEPT,1,0,0);check(same(repo,MIRA_REPO));
    check(!useRepository(L"o/r?token")&&!useRepository(L"a/..")&&!useRepository(L"file://path")&&!useRepository(L"o/r/exe"));
    KillTimer(mainWin,13);
    // Load a genuine v6.3 layout without touching the old save on disk.
    defaults();cfg.count=1;copy(cfg.games[0],L"C:\\Game.exe");copy(aliases[0],L"Игра");
    ex.global.keys[0].key[0]=VK_F9;cfg.shape=CHEVRON;ex.profiles[0].slot=17;
    selected=17;copy(ex.items[16].name,L"Стрела");snapshot(&ex.items[16].sight);
    options.manual=1;
    copy(v61file,L"previous63.bin");copy(file,L"missing64.bin");
    HANDLE fp=CreateFileW(v61file,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    BYTE tag=0x63;WCHAR emptyRepo[144]={0};
    check(stateIO(fp,1,0)&&arcadeIO(fp,1,0)&&blockIO(fp,aliases,sizeof(aliases[0]),1)&&prefIO(fp,1,0));
    check(blockIO(fp,&options.advanced,4,1)&&blockIO(fp,emptyRepo,sizeof(emptyRepo),1)&&blockIO(fp,&tag,1,1)&&blockIO(fp,&options.manual,12,1));
    CloseHandle(fp);defaults();loadConfig();
    check(dirty&&selected==17&&editSlot==17&&ex.profiles[0].slot==17&&options.manual&&cfg.shape==CHEVRON);
    check(same(aliases[0],L"Игра")&&ex.global.keys[0].key[0]==VK_F9&&same(ex.items[16].name,L"Стрела"));
    copy(file,L"test64.bin");save();defaults();loadConfig();check(!dirty&&editSlot==17&&selectionMatches());
    ShowWindow(mainWin,SW_HIDE);SetWindowPos(mainWin,NULL,0,0,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
    *v61file=0;
    defaults();profile=-1;page=0;notice[0]=0;hot=0;copy(file,old);dirty=0;arcadeSettings=0;
}
static void shellTests64(void){
    check((GetWindowLongPtrW(mainWin,GWL_EXSTYLE)&WS_EX_APPWINDOW)&&SendMessageW(mainWin,WM_GETICON,ICON_SMALL,0));
    tray(NIM_ADD);check(trayOK&&qaTrayIcon&&qaTrayAdds==1);
    qaTrayIcon=0;SendMessageW(mainWin,WM_TIMER,4,0);check(trayOK&&qaTrayAdds==2);
    qaTrayIcon=0;qaShellOffline=1;trayRestart=RegisterWindowMessageW(L"MiraX.QA.Restart");
    SendMessageW(mainWin,trayRestart,0,0);check(!trayOK);
    qaShellOffline=0;SendMessageW(mainWin,WM_TIMER,4,0);check(trayOK&&qaTrayAdds==3);
    action(MINIMIZE,1,0,0);check(IsIconic(mainWin)&&IsWindowVisible(mainWin));
    showMain();check(!IsIconic(mainWin)&&IsWindowVisible(mainWin));action(CLOSEWIN,1,0,0);check(!IsWindowVisible(mainWin)&&qaTrayIcon);
    tray(NIM_DELETE);trayRestart=0;check(!qaTrayIcon);scale=1;freeFonts();hot=0;
}
