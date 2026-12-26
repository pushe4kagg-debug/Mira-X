// Modal RGB picker. The draft stays separate from cfg until confirmation.
enum {TINT=510,SATVAL=511,OLDTINT=512};
static int hue,sat,val,hexOK,updatingHex;
static COLORREF draft;
static COLORREF hsv(int h,int s,int v){
    h%=360;int a=v*(255-s)/255,b=v*(255-s*(h%60)/60)/255,c=v*(255-s*(60-h%60)/60)/255;
    switch(h/60){
        case 0:return RGB(v,c,a);case 1:return RGB(b,v,a);case 2:return RGB(a,v,c);
        case 3:return RGB(a,b,v);case 4:return RGB(c,a,v);default:return RGB(v,a,b);
    }
}
static void fromRGB(COLORREF k){
    int r=GetRValue(k),g=GetGValue(k),b=GetBValue(k);
    val=max(r,max(g,b));int diff=val-min(r,min(g,b));sat=val?(255*diff+val/2)/val:0;
    if(diff)hue=(360+(val==r?60*(g-b)/diff:val==g?120+60*(b-r)/diff:240+60*(r-g)/diff))%360;
    draft=k;hexOK=1;
}
static int readHex(LPCWSTR s,COLORREF *c){
    while(*s==' '||*s=='\t')s++;
    if(*s=='#')s++;
    unsigned n=0;for(int i=0;i<6;i++){
        WCHAR k=*s++;if(k>='a'&&k<='f')k-=32;
        if(k>='0'&&k<='9')n=n*16+k-'0';else if(k>='A'&&k<='F')n=n*16+k-'A'+10;else return 0;
    }
    while(*s==' '||*s=='\t'||*s=='\n'||*s=='\r')s++;
    if(*s)return 0;
    *c=RGB(n>>16,(n>>8)&255,n&255);return 1;
}
static void hexChanged(void){
    if(updatingHex||!nameBox||nameKind!=4)return;
    WCHAR str[40];GetWindowTextW(nameBox,str,N(str));COLORREF c;
    hexOK=readHex(str,&c);if(hexOK)fromRGB(c);
    refresh();
}
static void writeHex(void){
    WCHAR s[10];fmt(s,L"#%02X%02X%02X",GetRValue(draft),GetGValue(draft),GetBValue(draft));
    updatingHex=hexOK=1;SetWindowTextW(nameBox,s);updatingHex=0;refresh();
}
static void moveColor(int id,int x,int y){
    if(id==TINT)hue=clampi((y-195)*359/202,0,359);
    else if(id==SATVAL){
        sat=clampi((x-168)*255/277,0,255);val=clampi((397-y)*255/202,0,255);
    }else if(id==OLDTINT){fromRGB(pickerSource());writeHex();return;}
    draft=hsv(hue,sat,val);writeHex();
}
static void pickerPaint(void){
    nh=0;
    BLENDFUNCTION blend={AC_SRC_OVER,0,165,0};
    HDC layer=CreateCompatibleDC(d);HBITMAP bm=CreateCompatibleBitmap(d,1,1);
    HGDIOBJ orig=SelectObject(layer,bm);SetPixelV(layer,0,0,RGB(7,10,14));
    GdiAlphaBlend(d,0,0,px(W),px(H),layer,0,0,1,1,blend);
    SelectObject(layer,orig);DeleteObject(bm);DeleteDC(layer);
    rect(143,122,578,354,16,PANEL,RGBX(0x46525e));
    left(167,135,333,39,pickingAccent?L"Акцентный цвет":L"Цвет прицела",3,TEXT1);
    area(CANCELNAME,665,132,42,42);mid(665,132,42,42,L"×",3,hot==CANCELNAME?MINT:SOFT);
    fill(168,180,526,1,EDGE);
    static DWORD field[203][278];static int cached=-1;
    if(cached!=hue){
        for(int y=0;y<203;y++)for(int x=0;x<278;x++){
            COLORREF c=hsv(hue,x*255/277,(202-y)*255/202);
            field[y][x]=(GetRValue(c)<<16)|(GetGValue(c)<<8)|GetBValue(c);
        }
        cached=hue;
    }
    BITMAPINFO bi={0};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth=278;bi.bmiHeader.biHeight=-203;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;
    StretchDIBits(d,px(168),px(195),px(278),px(203),0,0,278,203,field,&bi,DIB_RGB_COLORS,SRCCOPY);
    area(SATVAL,168,195,278,203);
    int sx=168+sat*277/255,sy=397-val*202/255;
    circle(sx,sy,8,CANVAS);circle(sx,sy,7,RGB(255,255,255));circle(sx,sy,5,draft);
    for(int i=0;i<203;i++)fill(461,195+i,20,1,hsv(i*359/202,255,255));
    int pos=195+hue*202/359;
    area(TINT,455,192,32,209);rect(457,pos-4,28,9,3,hsv(hue,255,255),TEXT1);
    left(506,193,96,23,L"Было",0,SOFT);left(606,193,90,23,L"Станет",0,SOFT);
    area(OLDTINT,505,220,90,49);rect(505,220,90,49,9,pickerSource(),hot==OLDTINT?TEXT1:EDGE);
    rect(605,220,90,49,9,draft,EDGE);
    left(505,277,187,25,L"HEX",1,TEXT1);
    rect(505,306,190,40,8,WELL,hexOK?MINT:RED);
    WCHAR info[64];fmt(info,L"RGB   %d   %d   %d",GetRValue(draft),GetGValue(draft),GetBValue(draft));
    left(505,351,192,29,hexOK?info:L"Пример  #59EFBE",0,hexOK?SOFT:RED);
    if(!pickingAccent&&cfg.shape==CUSTOM){
        area(PAINTALL,166,411,248,52);
        rect(168,416,17,17,4,recolorAll?MINT:WELL,hot==PAINTALL?MINT:SOFT);
        if(recolorAll){line(171,424,175,428,2,CANVAS);line(175,428,182,420,2,CANVAS);}
        left(193,410,214,27,L"Весь прицел",1,recolorAll?MINT:TEXT1);
        left(168,436,254,26,recolorAll?L"Один цвет для всех кадров":L"Сохранить разноцветные детали",5,SOFT);
    }else left(168,418,238,34,L"Enter — применить, Esc — отменить",5,SOFT);
    btn(CANCELNAME,425,416,123,38,L"Отмена",0);
    btn(ACCEPT,557,416,138,38,L"Применить",hexOK?2:0);
}
