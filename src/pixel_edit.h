// Four-neighbour fill. Base geometry separates regions without changing the editable base.
static int cellX(int x){return clampi((x-GX)/CELL,0,GRID-1);}
static int cellY(int y){return clampi((y-GY)/CELL,0,GRID-1);}
static int cellBase(int x,int y){
    int basis=cfg.shape==CUSTOM?baseShape(anim.base):cfg.shape;
    if(basis<0)return 0;
    int k=cfg.shape==CUSTOM?anim.size:1;
    int a=SIDE/2-(GRID*k)/2+x*k,b=SIDE/2-(GRID*k)/2+y*k;
    for(int j=0;j<k;j++)for(int i=0;i<k;i++)if(inside(a+i,b+j,basis,cfg.v))return 1;
    return 0;
}
static int cellInk(int x,int y){
    BYTE ink=EDITGRID[y][x];
    if(ink==CUTOUT)return 0;
    return ink?ink:cellBase(x,y);
}
static void putGrid(const Grid pixels){
    if(!memcmp(EDITGRID,pixels,sizeof(Grid)))return;
    attachArt();remember();CopyMemory(EDITGRID,pixels,sizeof(Grid));change();
}
static void flood(int x,int y){
    int ink=cellInk(x,y);
    if(ink==brush)return;
    Grid filled;CopyMemory(filled,EDITGRID,sizeof(Grid));
    WORD todo[GRID*GRID];int head=0,tail=0;
    todo[tail++]=(WORD)(y*GRID+x);filled[y][x]=(BYTE)brush;
    static const int dx[]={-1,1,0,0},dy[]={0,0,-1,1};
    while(head<tail){
        int p=todo[head++];
        for(int i=0;i<4;i++){
            int u=p%GRID+dx[i],v=p/GRID+dy[i];
            if((unsigned)u>=GRID||(unsigned)v>=GRID||filled[v][u]==brush||cellInk(u,v)!=ink)continue;
            filled[v][u]=(BYTE)brush;todo[tail++]=(WORD)(v*GRID+u);
        }
    }
    putGrid(filled);
}
static void chooseTool(int mode){
    pickingPivot=0;editMode=mode;resetSelection();refresh();
}
static void pickPixel(int x,int y){
    int ink=cellInk(x,y);
    if(!ink){tell(L"Здесь пусто. Выберите окрашенный пиксель.");return;}
    brush=ink;brushOnly=ink!=1;chooseTool(PEN_MODE);COLORREF c=pigment(ink);
    WCHAR info[90];fmt(info,L"Кисть   #%02X%02X%02X",GetRValue(c),GetGValue(c),GetBValue(c));tell(info);
}
static int inSelection(int x,int y){
    return x>=sel.x&&x<sel.x+sel.w&&y>=sel.y&&y<sel.y+sel.h;
}
static void blankPart(Grid out,PatchRect a){
    for(int j=0;j<a.h;j++)ZeroMemory(&out[a.y+j][a.x],a.w);
}
static void overlayPart(Grid out,const Grid src,PatchRect a,int dx,int dy){
    for(int j=0;j<a.h;j++)for(int i=0;i<a.w;i++){
        BYTE v=src[a.y+j][a.x+i];if(v)out[dy+j][dx+i]=v;
    }
}
static void makeMove(int dx,int dy){
    sel=sourceRect;
    sel.x=clampi(sourceRect.x+dx,0,GRID-sel.w);sel.y=clampi(sourceRect.y+dy,0,GRID-sel.h);
    CopyMemory(proposal,EDITGRID,sizeof(Grid));
    if(floatingPaste){
        if(!clonePart)CopyMemory(proposal,pasteUnder,sizeof(Grid));
        overlayPart(proposal,pasteShape,(PatchRect){0,0,sel.w,sel.h},sel.x,sel.y);
    }else{
        if(!clonePart)blankPart(proposal,sourceRect);
        overlayPart(proposal,EDITGRID,sourceRect,sel.x,sel.y);
    }
    previewPatch=1;
}
static void nudge(int dx,int dy){
    if(!sel.w)return;
    sourceRect=sel;clonePart=0;makeMove(dx,dy);previewPatch=0;putGrid(proposal);refresh();
}
static void partAction(int id){
    if(id==PARTDONE){chooseTool(PEN_MODE);return;}
    if(id==PARTALL){chooseTool(SELECT_MODE);sel=(PatchRect){0,0,GRID,GRID};refresh();return;}
    if(id==PARTPASTE){
        if(!clipRect.w){tell(L"Сначала скопируйте фрагмент.");return;}
        int x=sel.w?sel.x:clipRect.x,y=sel.w?sel.y:clipRect.y;
        chooseTool(SELECT_MODE);sel=clipRect;
        sel.x=min(x,GRID-sel.w);sel.y=min(y,GRID-sel.h);
        CopyMemory(proposal,EDITGRID,sizeof(Grid));
        CopyMemory(pasteUnder,EDITGRID,sizeof(Grid));ZeroMemory(pasteShape,sizeof(Grid));
        overlayPart(pasteShape,clipPixels,clipRect,0,0);floatingPaste=1;
        overlayPart(proposal,clipPixels,clipRect,sel.x,sel.y);putGrid(proposal);
        tell(L"Вставлено. Перетащите фрагмент мышью.");return;
    }
    if(!sel.w){tell(L"Сначала выделите область на сетке.");return;}
    if(id==PARTCOPY){
        clipRect=sel;CopyMemory(clipPixels,EDITGRID,sizeof(Grid));tell(L"Скопировано. Вставить можно и в другой кадр.");return;
    }
    CopyMemory(proposal,EDITGRID,sizeof(Grid));
    floatingPaste=0;
    if(id==CLEAR){
        for(int y=sel.y;y<sel.y+sel.h;y++)for(int x=sel.x;x<sel.x+sel.w;x++)
            proposal[y][x]=(BYTE)erasedInk(x,y);
    }
    else for(int i=0;i<sel.w;i++)for(int j=0;j<sel.h;j++)
        proposal[sel.y+j][sel.x+i]=EDITGRID[sel.y+(id==PARTFLIPY?sel.h-1-j:j)][sel.x+(id==PARTFLIPX?sel.w-1-i:i)];
    putGrid(proposal);refresh();
}
static void clearFrame(void){
    if(sel.w){partAction(CLEAR);return;}
    attachArt();
    if(anim.count==1&&anim.base){
        remember();ACTIVE_UNDO.bases[historyPos-1]=anim.base;
        anim.base=0;ZeroMemory(EDITGRID,sizeof(Grid));change();
    }else{
        Grid empty;
        memset(empty,anim.base?CUTOUT:0,sizeof(Grid));putGrid(empty);
    }
    resetSelection();
}
static void rotatePart(int cw){
    floatingPaste=0;PatchRect r=sel;
    int x=clampi(r.x+(r.w-r.h)/2,0,GRID-r.h),y=clampi(r.y+(r.h-r.w)/2,0,GRID-r.w);
    CopyMemory(proposal,EDITGRID,sizeof(Grid));blankPart(proposal,r);
    for(int i=0;i<r.w;i++)for(int j=0;j<r.h;j++){
        BYTE v=EDITGRID[r.y+j][r.x+i];
        if(v)proposal[y+(cw?i:r.w-1-i)][x+(cw?r.h-1-j:j)]=v;
    }
    sel=(PatchRect){x,y,r.h,r.w};putGrid(proposal);refresh();
}
enum {MARK_PART=1,MOVE_PART,DRAW_LINE,DRAW_BOX};
static void toolDrag(int x,int y){
    int u=cellX(x),v=cellY(y);
    if(gesture==MARK_PART)sel=(PatchRect){min(anchorX,u),min(anchorY,v),abs(u-anchorX)+1,abs(v-anchorY)+1};
    else if(gesture==MOVE_PART)makeMove(u-anchorX,v-anchorY);
    else if(gesture==DRAW_LINE||gesture==DRAW_BOX){
        CopyMemory(proposal,EDITGRID,sizeof(Grid));previewPatch=1;paintValue=strokeButton==VK_RBUTTON?0:brush;
        if(gesture==DRAW_LINE){
            int n=max(1,max(abs(u-anchorX),abs(v-anchorY)));
            for(int i=0;i<=n;i++)reflectPixel((anchorX*(n-i)+u*i+n/2)/n,(anchorY*(n-i)+v*i+n/2)/n);
        }else{
            for(int i=min(anchorX,u);i<=max(anchorX,u);i++){reflectPixel(i,anchorY);reflectPixel(i,v);}
            for(int j=min(anchorY,v);j<=max(anchorY,v);j++){reflectPixel(anchorX,j);reflectPixel(u,j);}
        }
    }
    lastX=u;lastY=v;refresh();
}
static void endGesture(int commit){
    if(!gesture)return;
    if(!commit)sel=sourceRect;
    if(commit&&gesture==MARK_PART)floatingPaste=0;
    if(commit&&previewPatch){
        if(floatingPaste&&clonePart)CopyMemory(pasteUnder,EDITGRID,sizeof(Grid));
        putGrid(proposal);
    }
    gesture=previewPatch=0;refresh();
}
static void startPixel(int x,int y,int key){
    strokeButton=key;anchorX=cellX(x);anchorY=cellY(y);
    if(key==VK_LBUTTON||editMode==LINE_MODE||editMode==RECT_MODE){
        if(key==VK_LBUTTON&&(editMode==SAMPLE_MODE||down(VK_MENU))){pickPixel(anchorX,anchorY);return;}
        if(editMode==FILL_MODE){flood(anchorX,anchorY);return;}
        if(editMode>=SELECT_MODE){
            sourceRect=sel;clonePart=down(VK_CONTROL);
            gesture=editMode==SELECT_MODE?(inSelection(anchorX,anchorY)?MOVE_PART:MARK_PART):editMode==LINE_MODE?DRAW_LINE:DRAW_BOX;
            drag=GRIDID;SetCapture(mainWin);toolDrag(x,y);return;
        }
    }
    if(editMode==SELECT_MODE){chooseTool(PEN_MODE);return;}
    attachArt();remember();
    drag=GRIDID;SetCapture(mainWin);lastX=-1;
    paintValue=key==VK_LBUTTON&&editMode==PEN_MODE?brush:0;pixelLine(x,y);
}
static int toolShortcut(int key,int ctrl){
    if(drag){
        if(key==VK_ESCAPE){endGesture(0);drag=0;ReleaseCapture();refresh();}
        return 1;
    }
    if(ctrl){
        if(key=='C'||key=='X'){
            partAction(PARTCOPY);if(key=='X'&&sel.w)partAction(CLEAR);return 1;
        }
        if(key=='A'||key=='V'){partAction(key=='A'?PARTALL:PARTPASTE);return 1;}
        if(key=='Z'||key=='Y'){
            resetSelection();stepHistory(key=='Z'?-1:1);change();return 1;
        }
        return 0;
    }
    if(sel.w){
        if(key==VK_DELETE){partAction(CLEAR);return 1;}
        if(key>=VK_LEFT&&key<=VK_DOWN){
            nudge((key==VK_RIGHT)-(key==VK_LEFT),(key==VK_DOWN)-(key==VK_UP));return 1;
        }
    }
    if(key==VK_DELETE){clearFrame();return 1;}
    if(key==VK_ESCAPE&&editMode!=PEN_MODE){chooseTool(PEN_MODE);return 1;}
    static const int shortcuts[]={'B','E','G','I','M','L','R'};
    for(int i=0;i<N(shortcuts);i++)if(key==shortcuts[i]){chooseTool(i);return 1;}
    return 0;
}
