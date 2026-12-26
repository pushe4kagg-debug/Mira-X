// Pixel editor controls. History, selections and the local clipboard never enter sight codes.
enum {BUCKET=360,SAMPLE,REGION,SEGMENT,BOXTOOL,COMPARE,PARTCOPY,PARTPASTE,PARTFLIPX,PARTFLIPY,PARTDONE,PARTALL,ONLYBRUSH,MAININK};
enum {PEN_MODE,RUB_MODE,FILL_MODE,SAMPLE_MODE,SELECT_MODE,LINE_MODE,RECT_MODE};
typedef struct {int x,y,w,h;} PatchRect;
static PatchRect sel,sourceRect,clipRect;
static Grid clipPixels,proposal,pasteUnder,pasteShape;
static int floatingPaste;
static int previewPatch,gesture,anchorX,anchorY,clonePart;
static void resetSelection(void){
    sel=(PatchRect){0};gesture=previewPatch=floatingPaste=0;
}
static void shapeButton(int id,int x,int w,int shape,int selected){
    int cx=x+w/2,cy=117;
    COLORREF bgc=selected?SUB:hot==id?EDGE:WELL,c=selected?MINT:TEXT1;
    area(id,x,99,w,36);rect(x,99,w,36,8,bgc,selected?MINT:hot==id?SOFT:EDGE);
    crossIcon(cx,cy,shape,c,bgc);
}

#include "symbols.h"
static int coverage(int i,int x,int y){
    int q=symbols[i][20*y+x/2];return (q>>(4*(x&1)))&15;
}
static void symbolAt(int i,int x,int y,int side,COLORREF fg,COLORREF bg){
    int size=min(80,max(1,px(side)));
    DWORD bits[80*80],palette[61];
    for(int k=0;k<=60;k++){
        COLORREF c=blendColor(fg,bg,(100*k+30)/60);
        palette[k]=RGB(GetBValue(c),GetGValue(c),GetRValue(c));
    }
    for(int j=0;j<size;j++){
        int y1=(4*j+1)*10/size,y2=(4*j+3)*10/size;
        for(int k=0;k<size;k++){
            int x1=(4*k+1)*10/size,x2=(4*k+3)*10/size;
            bits[j*size+k]=palette[coverage(i,x1,y1)+coverage(i,x2,y1)+coverage(i,x1,y2)+coverage(i,x2,y2)];
        }
    }
    BITMAPINFO bi={.bmiHeader={.biSize=sizeof(BITMAPINFOHEADER),.biWidth=size,.biHeight=-size,.biPlanes=1,.biBitCount=32}};
    SetDIBitsToDevice(d,px(x)-size/2,px(y)-size/2,size,size,0,0,0,size,bits,&bi,DIB_RGB_COLORS);
}
static void glyph(int i,int x,int y,COLORREF fg,COLORREF bg){symbolAt(i,x,y,20,fg,bg);}
static void toolRow(void){
    static const int ids[]={PENCIL,ERASE,BUCKET,SAMPLE,SEGMENT,BOXTOOL,REGION};
    static const int modes[]={PEN_MODE,RUB_MODE,FILL_MODE,SAMPLE_MODE,LINE_MODE,RECT_MODE,SELECT_MODE};
    for(int i=0;i<N(ids);i++){
        int id=ids[i],x=33+52*i,selected=editMode==modes[i],hover=id==hot;
        COLORREF c=selected?SUB:hover?EDGE:WELL;
        area(id,x,434,46,35);rect(x,434,46,35,8,c,selected?MINT:hover?SOFT:EDGE);
        glyph(i,x+23,451,selected||hover?MINT:TEXT1,c);
    }
}
static void sideIcon(int id,int x,int y,int on){
    btn(id,x,y,40,34,L"",on);
    int a=x+20,b=y+17;
    COLORREF c=on?MINT:TEXT1;
    if(id==PARTCOPY){
        rect(a-8,b-9,13,14,2,WELL,c);rect(a-4,b-5,13,14,2,WELL,c);
    }else if(id==PARTPASTE){
        rect(a-7,b-8,15,18,3,WELL,c);rect(a-4,b-10,9,5,2,c,c);
        fill(a-4,b,9,1,c);fill(a-4,b+4,7,1,c);
    }else if(id==PARTFLIPX||id==PARTFLIPY){
        for(int i=-10;i<10;i+=4)if(id==PARTFLIPX)fill(a,b+i,1,2,c);else fill(a+i,b,2,1,c);
        for(int i=0;i<7;i++){
            int len=i*2+1;
            if(id==PARTFLIPX){fill(a-9+i,b-i,1,len,c);fill(a+9-i,b-i,1,len,MINT);}
            else{fill(a-i,b-9+i,len,1,c);fill(a-i,b+9-i,len,1,MINT);}
        }
    }
}
static void drawEditorTools(void){
    if(editMode==SELECT_MODE){
        sideIcon(PARTCOPY,32,158,0);sideIcon(PARTPASTE,32,198,0);
        btn(PARTALL,32,238,40,34,L"Всё",0);btn(PARTDONE,32,278,40,34,L"×",0);
        sideIcon(PARTFLIPX,356,158,0);sideIcon(PARTFLIPY,356,198,0);
        if(sel.w){
            WCHAR sz[16];fmt(sz,L"%d×%d",sel.w,sel.h);mid(347,245,56,26,sz,5,SOFT);
        }
    }else{
        btn(PIVOT,32,158,40,34,L"◎",pickingPivot);
        btn(RECENTER,32,198,40,34,L"↺",0);
        if(cfg.shape!=CUSTOM||anim.base){
        int linear=editMode==LINE_MODE||editMode==RECT_MODE;
        int width=linear?lineWidth:brushWidth;
        btn(linear?LINEWIDTHUP:BRUSHUP,32,240,40,28,L"+",0);
        WCHAR brushLabel[10];fmt(brushLabel,L"%d px",width);
        mid(28,270,48,30,brushLabel,5,MINT);
        btn(linear?LINEWIDTHDOWN:BRUSHDOWN,32,302,40,28,L"−",0);
        }
        btn(MIRRORX,356,158,40,34,L"X",mirrorX);

        btn(MIRRORY,356,198,40,34,L"Y",mirrorY);
        btn(DIAG,356,238,40,34,L"╲",mirrorDiag);
        btn(ANTI,356,278,40,34,L"╱",mirrorAnti);
        WCHAR coords[12];fmt(coords,L"%d°",anim.turn*90);mid(347,326,56,30,coords,1,anim.turn?MINT:SOFT);
        fmt(coords,L"X %d",pivotX-16);mid(347,366,56,22,coords,5,SOFT);
        fmt(coords,L"Y %d",pivotY-16);mid(347,388,56,22,coords,5,SOFT);
    }
    btn(ONION,32,342,40,34,L"◫",onion);
    btn(PING,32,382,40,34,L"⇄",anim.ping);
    toolRow();
    btn(UNDO,33,475,36,30,L"↶",0);btn(REDO,74,475,36,30,L"↷",0);
    btn(ROTLEFT,115,475,64,30,L"↺ 90°",0);btn(ROTATE,184,475,64,30,L"↻ 90°",0);
    btn(COMPARE,253,475,44,30,L"До",drag==COMPARE);
    btn(CLEAR,302,475,93,30,sel.w?L"Стереть":L"Очистить",0);
}
static void drawMarquee(void){
    if(!sel.w||editMode!=SELECT_MODE||drag==COMPARE)return;
    int x=GX+sel.x*CELL,y=GY+sel.y*CELL,w=sel.w*CELL,h=sel.h*CELL;
    for(int i=0;i<w;i+=4){
        COLORREF c=(i&4)?RGB(12,16,24):RGB(255,255,255);
        fill(x+i,y,4,2,c);fill(x+i,y+h-1,4,2,c);
    }
    for(int i=0;i<h;i+=4){
        COLORREF c=(i&4)?RGB(12,16,24):RGB(255,255,255);
        fill(x,y+i,2,4,c);fill(x+w-1,y+i,2,4,c);
    }
}
static LPCWSTR editorHint(int id){
    if(id==SHAPE+SOLIDPLUS)return L"Сплошное перекрестие без зазора";
    if(id==SHAPE+CHECKMARK)return L"Галочка";
    if(id==SHAPE+CHEVRON)return L"Шеврон. Вершина указывает в центр экрана.";
    if(id>=SHAPE&&id<SHAPE+CUSTOM){
        static const LPCWSTR titles[]={L"Крест с зазором",L"Точка",L"Круг",L"Т-образный прицел"};
        return titles[id-SHAPE];
    }
    switch(id){
    case BRUSHUP:case BRUSHDOWN:return L"Толщина кисти и ластика, от 1 до 9 пикселей.";
    case LINEWIDTHUP:case LINEWIDTHDOWN:return L"Толщина линий и рамок, от 1 до 9 пикселей.";
    case PENCIL:return L"Кисть (B). Правая кнопка стирает.";
    case ERASE:return L"Ластик (E). Стирает рисунок и готовую основу.";
    case BUCKET:return L"Заливка (G). Заполнить область одного цвета.";
    case SAMPLE:return L"Пипетка (I). Выберите цвет на сетке.";
    case SEGMENT:return L"Линия (L). ЛКМ рисует, ПКМ стирает по прямой.";
    case BOXTOOL:return L"Рамка (R). ЛКМ рисует, ПКМ стирает контур.";
    case REGION:return L"Выделение (M). Обведите фрагмент и перетащите.";
    case PARTCOPY:return L"Копировать фрагмент (Ctrl + C).";
    case PARTPASTE:return L"Вставить фрагмент на этот кадр (Ctrl + V).";
    case PARTALL:return L"Выделить весь рисунок (Ctrl + A).";
    case PARTFLIPX:return L"Отразить выделение слева направо.";
    case PARTFLIPY:return L"Отразить выделение сверху вниз.";
    case PARTDONE:return L"Снять выделение (Esc).";
    case UNDO:return L"Отменить действие на этом кадре (Ctrl + Z).";
    case REDO:return L"Вернуть действие на этом кадре (Ctrl + Y).";
    case COMPARE:return L"Удерживайте, чтобы увидеть рисунок до правки.";
    case CLEAR:return sel.w?L"Стереть выделенную часть (Delete).":L"Очистить кадр вместе с основой (Delete).";
    case GRIDID:
        if(editMode==SELECT_MODE)return sel.w?L"Перетащите фрагмент. Ctrl при переносе создаёт копию.":L"Выделите прямоугольную область мышью.";
        if(editMode==SAMPLE_MODE)return L"Щёлкните по цвету, чтобы взять его для кисти.";
        if(editMode==FILL_MODE)return L"Заливка по границам рисунка и основы.";
        if(editMode==LINE_MODE)return L"Потяните мышью, чтобы провести прямую.";
        if(editMode==RECT_MODE)return L"Потяните мышью, чтобы нарисовать рамку.";
    }
    return NULL;
}
