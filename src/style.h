static const COLORREF styleColors[]={
    DEFAULT_ACCENT, RGBX(0x49cfff), RGBX(0x528bff), RGBX(0xa68bff),
    RGBX(0xf17bdc), RGBX(0xff637b), RGBX(0xff9b54), RGBX(0xffd350)
};
static void styleCard(int light,int x){
    int id=light?LIGHTMODE:DARKMODE,chosen=(int)theme.light==light;
    COLORREF back=light?RGBX(0xeff3f8):RGBX(0x12151c);
    COLORREF panel=light?RGBX(0xffffff):RGBX(0x222836);
    COLORREF ink=light?RGBX(0x4c5d73):RGBX(0x93a4bc);
    COLORREF accent=contrastAccent(theme.accent,light);
    area(id,x,181,376,126);
    rect(x,181,376,126,11,chosen?SUB:PANEL,chosen||hot==id?MINT:EDGE);
    rect(x+10,191,356,72,8,back,back);
    rect(x+20,201,126,52,5,panel,panel);
    crossIcon(x+83,227,CROSS,accent,panel);
    for(int j=0;j<3;j++){
        int y=208+18*j;
        rect(x+161,y,41,4,2,ink,ink);
        rect(x+216,y,126,4,2,panel,panel);
        int width=76-j*22;
        rect(x+216,y,width,4,2,accent,accent);circle(x+216+width,y+2,5,accent);
    }
    left(x+16,267,284,34,light?L"Светлая":L"Тёмная",2,TEXT1);
    circle(x+349,284,10,chosen?MINT:EDGE);circle(x+349,284,8,chosen?SUB:PANEL);
    if(chosen)circle(x+349,284,5,MINT);
}
static void styleView(void){
    rect(24,132,816,193,14,PANEL,EDGE);
    left(44,139,356,35,L"Тема приложения",2,TEXT1);
    styleCard(0,44);styleCard(1,444);
    rect(24,337,816,188,14,PANEL,EDGE);
    left(44,349,330,32,L"Акцентный цвет",2,TEXT1);
    left(44,381,744,26,L"Цвет кнопок, ползунков и выделения. Цвет самого прицела задаётся отдельно.",0,SOFT);
    for(int i=0;i<N(styleColors);i++){
        int cx=65+55*i,cy=443,id=SWATCH+i,selected=theme.accent==styleColors[i];
        area(id,cx-23,cy-24,46,48);
        if(selected||hot==id){circle(cx,cy,22,selected?MINT:EDGE);circle(cx,cy,20,PANEL);}
        circle(cx,cy,16,styleColors[i]);
        if(selected){COLORREF c=onColor(styleColors[i]);line(cx-7,cy,cx-2,cy+5,2,c);line(cx-2,cy+5,cx+7,cy-5,2,c);}
    }
    WCHAR hex[16];fmt(hex,L"#%02X%02X%02X",GetRValue(theme.accent),GetGValue(theme.accent),GetBValue(theme.accent));
    btn(ACCENTPICK,509,422,310,42,L"",0);
    rect(524,432,23,23,5,theme.accent,EDGE);
    left(561,422,103,42,hex,1,TEXT1);left(676,422,131,42,L"Свой цвет…",1,MINT);
    left(44,479,496,28,L"Для читаемости оттенок текста подстраивается под тему.",0,SOFT);
    btn(RESETSTYLE,604,475,215,35,L"Сбросить оформление",0);
}
