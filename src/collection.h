// The file order also defines the library and game-profile menu order.
// Move occupied slots stably. A profile follows its sight across every swap.
static int itemCount(void){int n=0;for(int i=0;i<SLOTS;i++)n+=!!ex.items[i].name[0];return n;}
static int slotAt(int at){
    for(int i=0;i<SLOTS;i++)if(ex.items[i].name[0]&&at--==0)return i;
    return -1;
}
static int itemAt(int row){return slotAt(libTop+row);}
static int maxTop(void){return max(0,itemCount()-4);}
static void swapSlot(int *slot,int a,int b){
    if(*slot==a+1)*slot=b+1;
    else if(*slot==b+1)*slot=a+1;
}
static void swapEntries(int a,int b){
    Item hold=ex.items[a];ex.items[a]=ex.items[b];ex.items[b]=hold;
    swapSlot(&selected,a,b);swapSlot(&editSlot,a,b);
    for(int j=0;j<cfg.count;j++)swapSlot(&ex.profiles[j].slot,a,b);
}
static void moveEntry(int from,int to){
    int step=from<to?1:-1;
    if(from==to||slotAt(from)<0||slotAt(to)<0)return;
    for(int i=from;i!=to;i+=step)swapEntries(slotAt(i),slotAt(i+step));
    change();save();if(!saveError)tell(L"Порядок сохранён");
}
static int libraryStart,libraryDrop,libMoved,libX,libY,libGrab,libDelta,edgeStep;
static void scrollLibrary(int delta){
    libTop=clampi(libTop+delta,0,maxTop());hot=0;refresh();
}
static int thumbHeight(void){return 310*4/max(4,itemCount());}
static int thumbTop(void){return 182+libTop*(310-thumbHeight())/max(1,maxTop());}
static void libraryPointer(int x,int y){
    if(drag==LIBSCROLL){
        int range=310-thumbHeight();
        if(range)libTop=(clampi(y-libGrab-182,0,range)*maxTop()+range/2)/range;
    }else if(drag==LIBMOVE){
        if(!libMoved&&abs(x-libX)<5&&abs(y-libY)<5)return;
        libMoved=1;
        libraryDrop=clampi(libTop+clampi((y-177)/80,0,3),0,itemCount()-1);
        int edge=y<193&&libTop?-1:y>480&&libTop<maxTop()?1:0;
        if(edge!=edgeStep){
            edgeStep=edge;
            if(edge)SetTimer(mainWin,15,270,NULL);else KillTimer(mainWin,15);
        }
    }
    refresh();
}
static void libraryGrab(int id,int x,int y){
    if(id==LIBSCROLL){
        int off=y-thumbTop();
        libGrab=off>=0&&off<thumbHeight()?off:thumbHeight()/2;
        drag=LIBSCROLL;libraryPointer(x,y);
    }else{
        libMoved=0;libX=x;libY=y;libraryStart=libraryDrop=libTop+id-APPLY;drag=LIBMOVE;
    }
    SetCapture(mainWin);
}
static void stopLibraryDrag(void){
    KillTimer(mainWin,15);edgeStep=libMoved=0;
}
static void libraryBar(void){
    int n=itemCount();WCHAR range[64];
    if(n>4){
        area(LIBSCROLL,819,179,21,316);
        rect(827,182,5,310,3,WELL,WELL);
        COLORREF c=hot==LIBSCROLL||drag==LIBSCROLL?MINT:SOFT;
        rect(825,thumbTop(),9,thumbHeight(),5,c,c);
        fmt(range,L"%d – %d  /  %d",libTop+1,libTop+4,n);
        label(669,500,165,32,range,0,SOFT,DT_RIGHT);
    }
    if(drag==LIBMOVE&&libMoved){
        fmt(range,L"Переносим «%s» на место %d",ex.items[slotAt(libraryStart)].name,libraryDrop+1);
        left(39,500,620,32,range,1,MINT);
        if(libraryDrop>=libTop&&libraryDrop<libTop+4){
            int y=177+80*(libraryDrop-libTop)+(libraryDrop>libraryStart?78:0);
            fill(40,y,766,3,MINT);circle(40,y+1,4,MINT);
        }
    }
}
static int canSaveSlot(void){
    return editSlot>0&&editSlot<=SLOTS&&ex.items[editSlot-1].name[0];
}
static void saveSlot(void){
    if(!canSaveSlot())return;
    Item *item=&ex.items[editSlot-1];snapshot(&item->sight);
    selected=editSlot;change();save();
    WCHAR msg[96];fmt(msg,L"Сохранено в «%s»",item->name);
    if(!saveError)tell(msg);
}
