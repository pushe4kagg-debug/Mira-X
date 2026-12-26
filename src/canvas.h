
// The offscreen surface is shared by the preview and the click-through overlay.
static HDC boardDC,scaledDC;
static HBITMAP boardBitmap,scaledBitmap;
static HFONT boardFont;
static int scaledW,scaledH;
static const COLORREF accents[]={RGB(81,237,182),RGB(93,201,255),RGB(255,200,94),RGB(246,127,164),RGB(171,148,255),RGB(255,157,92)};
#define DARK RGB(14,19,30)
#define WHITEINK RGB(240,246,255)
#define DIMINK RGB(155,172,196)
#define GREEN RGB(89,239,190)
static void box(int x,int y,int w,int h,COLORREF c){
    RECT r={x,y,x+w,y+h};SetDCBrushColor(boardDC,c);FillRect(boardDC,&r,GetStockObject(DC_BRUSH));
}
static void caption(int x,int y,int w,LPCWSTR txt,COLORREF c,UINT align){
    RECT r={x,y,x+w,y+20};SetTextColor(boardDC,c);
    DrawTextW(boardDC,txt,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|align);
}
static void gem(int x,int y,int size,int tone){
    box(x,y,size,size,accents[tone%5]);box(x+2,y+2,size-4,2,WHITEINK);
    box(x+size-3,y+size-3,2,2,DARK);
}
static void releaseCanvas(void){
    if(boardDC)DeleteDC(boardDC);
    if(boardBitmap)DeleteObject(boardBitmap);
    if(boardFont)DeleteObject(boardFont);
    if(scaledDC)DeleteDC(scaledDC);
    if(scaledBitmap)DeleteObject(scaledBitmap);
    boardDC=scaledDC=NULL;boardBitmap=scaledBitmap=NULL;boardFont=NULL;scaledW=scaledH=0;
}
static BOOL drawBoard(void){
    ensureRound();
    if(!boardDC){
        HDC screen=GetDC(NULL);boardDC=CreateCompatibleDC(screen);
        boardBitmap=CreateCompatibleBitmap(screen,200,240);ReleaseDC(NULL,screen);
        if(!boardDC||!boardBitmap){releaseCanvas();return FALSE;}
        SelectObject(boardDC,boardBitmap);SetBkMode(boardDC,TRANSPARENT);
        boardFont=CreateFontW(-13,0,0,0,600,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,L"Segoe UI");
        SelectObject(boardDC,boardFont);
    }
    int g=ao.type;WCHAR buf[48];COLORREF a=accents[g];
    box(0,0,200,240,RGB(56,68,85));box(1,1,198,238,DARK);box(1,1,198,27,RGB(28,36,53));
    box(9,10,7,9,a);caption(22,4,91,titles[g],WHITEINK,DT_LEFT);
    if(g==MINES)fmt(buf,L"Ур. %d   ⚑ %d",stage(),mineCount()-run.flags);
    else if(stageGame())fmt(buf,L"Ур. %d   %d",stage(),run.score);
    else fmt(buf,L"%05d",run.score);
    caption(96,4,94,buf,a,DT_RIGHT);
    int saved=SaveDC(boardDC);IntersectClipRect(boardDC,2,29,198,238);
    if(g==FALL){
        for(int y=0;y<BH;y++)for(int x=0;x<BW;x++){
            int u=33+x*15,v=36+y*15,c=run.cells[y][x];
            if(c)gem(u,v,14,c-1);else box(u,v,14,14,RGB(26,35,49));
        }
        int ghost=run.y;
        while(!run.over&&clearAt(run.x,ghost+1,run.rot))ghost++;
        for(int i=0;i<5&&forms[run.form][i][0]!=9;i++){
            int dx,dy;part(i,run.rot,&dx,&dy);
            int x=33+15*(run.x+dx);
            if(!run.over)box(x+4,40+15*(ghost+dy),6,6,RGB(81,103,127));
        }
        for(int i=0;i<5&&forms[run.form][i][0]!=9;i++){
            int dx,dy;part(i,run.rot,&dx,&dy);
            gem(33+15*(run.x+dx),36+15*(run.y+dy),14,run.tone-1);
        }
        for(int j=0;j<BH;j++)box(17,41+j*15,6,3,j>=BH-run.lines%BH?GREEN:RGB(54,63,78));
    }else if(g==FLY){
        for(int i=0;i<32;i++){
            int x=(i*89+200-(run.steps/2)%200)%200;
            box(x,35+(i*47)%180,2,2,i%5?RGB(73,98,125):WHITEINK);
        }
        for(int j=0;j<3;j++){
            int x=run.gates[j],y=run.gap[j];
            box(x,29,17,y-65,RGB(52,85,154));box(x,y+36,17,240-y-36,RGB(52,85,154));
            box(x+4,29,2,y-65,a);box(x+4,y+36,2,240-y-36,a);
            box(x-2,y-41,21,5,a);box(x-2,y+36,21,5,a);
            box(x+6,y-4,4,8,RGB(51,76,108));
        }
        int y=(int)run.fy;
        box(31,y-1,12,3,accents[3]);box(38,y-4,8,8,accents[2]);
        box(44,y-6,9,13,WHITEINK);box(52,y-4,5,9,a);box(56,y-2,4,5,WHITEINK);
        box(47,y-3,4,4,DARK);box(42,y+5,6,4,accents[2]);box(42,y-8,6,4,accents[2]);
    }else if(g==MINES){
        for(int y=0;y<MS;y++)for(int x=0;x<MS;x++){
            int u=10+x*20,v=38+y*20;
            BOOL selected=x==run.x&&y==run.y;
            box(u,v,19,19,selected?a:run.open[y][x]?RGB(24,31,43):RGB(51,65,84));
            if(selected)box(u+2,v+2,15,15,RGB(49,44,41));
            if(run.over&&run.mine[y][x]){
                box(u+4,v+7,11,5,accents[3]);box(u+7,v+4,5,11,accents[3]);
            }else if(run.flag[y][x]){
                box(u+6,v+4,2,12,WHITEINK);box(u+7,v+4,7,6,accents[3]);
            }else if(run.open[y][x]&&nearby(x,y)){
                int n=nearby(x,y);fmt(buf,L"%d",n);caption(u,v,19,buf,accents[n%5],DT_CENTER);
            }
        }
        fmt(buf,L"Открыто   %d / %d",run.score,MS*MS-mineCount());caption(0,217,200,buf,DIMINK,DT_CENTER);
    }else if(g==SNAKE){
        for(int j=0;j<SN;j++)for(int i=0;i<SN;i++){
            int u=10+i*12,v=38+j*12;
            box(u,v,11,11,RGB(26,35,49));
        }
        box(6,123,3,9,a);box(190,123,3,9,a);box(95,34,9,3,a);box(95,218,9,3,a);
        for(int i=run.length-1;i>=0;i--){
            int u=10+run.body[i]%SN*12,v=38+run.body[i]/SN*12;
            box(u,v,11,11,i?(i%2?a:RGB(122,99,211)):GREEN);
            if(!i){box(u+4+3*run.dx,v+4+3*run.dy,3,3,DARK);}
        }
        if(run.over!=2)gem(11+run.apple%SN*12,39+run.apple/SN*12,9,2);
        caption(0,218,200,L"Рывок через ворота",DIMINK,DT_CENTER);
    }else if(g==TILES){
        for(int i=0;i<TW*TH;i++){
            int u=10+i%TW*45,v=34+i/TW*37,n=run.tiles[i];
            box(u,v,42,34,n?accents[(n-1)%6]:RGB(27,36,51));
            if(n){
                box(u+1,v+1,40,32,n>6?RGB(38,45,64):accents[n-1]);
                fmt(buf,L"%d",1<<n);caption(u,v+6,42,buf,n>6?WHITEINK:DARK,DT_CENTER);
                for(int j=0;j<n;j++)box(u+4+j*3,v+29,2,2,n>6?accents[(n-1)%6]:DARK);
            }
        }
        fmt(buf,L"Следующая плитка   %d",1<<run.nextTile);
        caption(0,216,200,buf,a,DT_CENTER);
    }else{
        for(int j=0;j<6;j++)for(int i=0;i<8;i++)if(run.bricks[j][i]){
            int x=9+i*23,y=41+j*13;
            box(x,y,21,11,accents[(j+i/4)%5]);box(x+2,y+2,8,1,WHITEINK);
        }
        for(int j=0;j<run.lives;j++)box(10+11*j,225,7,5,a);
        int p=paddle();box((int)run.bat-p,208,p*2,6,WHITEINK);box((int)run.bat-p+3,209,p*2-6,4,a);
        int x=(int)run.fx,y=(int)run.fy;
        box(x-4,y-2,8,5,WHITEINK);box(x-2,y-4,5,9,WHITEINK);
    }
    if(!run.started&&g!=MINES&&!run.paused&&!run.over){
        box(35,145,130,25,RGB(27,39,55));
        caption(36,147,128,g==SNAKE?L"Нажмите →":g==FALL?L"Сделайте ход":g==FLY?L"Взлететь":L"Запустить мяч",a,DT_CENTER);
    }
    if(run.over||run.paused){
        box(18,103,164,54,RGB(38,49,68));
        caption(18,108,164,run.over==2?L"Победа":run.over?L"Конец партии":L"Пауза",a,DT_CENTER);
        if(run.over==2&&stageGame()&&stage()<10)copy(buf,L"Пробел → дальше");else fmt(buf,L"Очки   %d",run.score);caption(18,130,164,buf,WHITEINK,DT_CENTER);
    }
    RestoreDC(boardDC,saved);
    return TRUE;
}
static void miniTimer(int ms){
    if(ms==miniMs)return;
    if(ms)SetTimer(mainWin,8,ms,NULL);else KillTimer(mainWin,8);
    miniMs=ms;
}
static int previewFocus(void){return extendedMode&&!*alert&&page==4&&!active&&!nameBox&&IsWindowVisible(mainWin)&&!IsIconic(mainWin)&&GetForegroundWindow()==mainWin;}
static BOOL canPlay(void){return extendedMode&&active&&arcadeOn&&active==GetForegroundWindow()&&IsWindowVisible(active)&&!IsIconic(active);}
static void syncMiniTimer(void){
    miniTimer((canPlay()||previewFocus())&&run.ready&&run.started&&!run.over&&!run.paused&&ao.type!=MINES&&ao.type!=TILES?(ao.type==FALL?50:ao.type==SNAKE?max(65,180-(run.length-4)*5):30):0);
}
static void hideBoard(void){
    if(mini&&IsWindowVisible(mini))ShowWindow(mini,SW_HIDE);
    syncMiniTimer();
}
static BOOL boardRect(HWND w,RECT *r){
    RECT c;POINT origin={0};
    if(!GetClientRect(w,&c)||c.right<=0||c.bottom<=0||!ClientToScreen(w,&origin))return FALSE;
    int width=min(ao.width,min(c.right,c.bottom*5/6)),height=width*6/5;
    if(width<1||height<1)return FALSE;
    r->left=origin.x+(c.right-width)*ao.px/100;r->top=origin.y+(c.bottom-height)*ao.py/100;
    r->right=r->left+width;r->bottom=r->top+height;return TRUE;
}
static void placeBoard(BOOL redraw){
    RECT target,cur;
    if(!canPlay()||!boardRect(active,&target)){hideBoard();return;}
    if(!mini)mini=CreateWindowExW(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TOPMOST,
        L"MiraSight_v1",L"",WS_POPUP,0,0,200,240,NULL,NULL,inst,NULL);
    if(!mini)return;
    int w=target.right-target.left,h=target.bottom-target.top;
    GetWindowRect(mini,&cur);
    BOOL visible=IsWindowVisible(mini);
    if(redraw||!visible||scaledW!=w||scaledH!=h){
        if(!drawBoard())return;
        if(!scaledDC||scaledW!=w||scaledH!=h){
            if(scaledDC)DeleteDC(scaledDC);
            if(scaledBitmap)DeleteObject(scaledBitmap);
            scaledDC=CreateCompatibleDC(boardDC);scaledBitmap=CreateCompatibleBitmap(boardDC,w,h);
            if(!scaledBitmap||!scaledDC){releaseCanvas();return;}
            SelectObject(scaledDC,scaledBitmap);scaledW=w;scaledH=h;
        }
        SetStretchBltMode(scaledDC,COLORONCOLOR);
        StretchBlt(scaledDC,0,0,w,h,boardDC,0,0,200,240,SRCCOPY);
        POINT pos={target.left,target.top},zero={0};SIZE dims={w,h};BLENDFUNCTION blend={AC_SRC_OVER,0,243,0};
        if(!UpdateLayeredWindow(mini,NULL,&pos,&dims,scaledDC,&zero,0,&blend,ULW_ALPHA))return;
    }
    if(!visible||!EqualRect(&cur,&target)){
        SetWindowPos(mini,HWND_TOPMOST,target.left,target.top,w,h,SWP_SHOWWINDOW|SWP_NOACTIVATE);
        if(IsWindowVisible(overlay))SetWindowPos(overlay,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
    }
    syncMiniTimer();
}
static void arcadeTick(void){
    if(!miniMs)return;
    if(canPlay()){
        advanceGame(actHeld);placeBoard(TRUE);
    }else if(previewFocus()){
        advanceGame(localHeld);refresh();syncMiniTimer();
    }else hideBoard();
}
