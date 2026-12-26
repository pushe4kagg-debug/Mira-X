// Read metadata only when a visible row changes, without starting the executable.
#define RENAMEGAME 310
typedef struct {WCHAR path[P],title[128];HICON icon;} GameInfo;
static GameInfo infoCache[6];
static WCHAR windowNames[128][128];
static void clearInfo(void){
    for(int i=0;i<6;i++)if(infoCache[i].icon)DestroyIcon(infoCache[i].icon);
    ZeroMemory(infoCache,sizeof(infoCache));
}
static int genericTitle(LPCWSTR s){
    return !s||!*s||same(s,L"Game")||same(s,L"Unreal Engine")||same(s,L"Unity")||same(s,L"Launcher")||
        same(s,L"Unreal Engine 4")||same(s,L"Unreal Engine 5")||same(s,L"UE4Game")||same(s,L"UE5Game")||same(s,L"BootstrapPackagedGame");
}
static BOOL versionTitle(LPCWSTR path,WCHAR *out){
    DWORD ignored=0,n=GetFileVersionInfoSizeW(path,&ignored);
    if(!n||n>4194304)return FALSE;
    void *data=malloc(n);if(!data)return FALSE;
    BOOL found=FALSE;
    if(GetFileVersionInfoW(path,0,n,data)){
        typedef struct {WORD lang,cp;} Translation;
        Translation *table=NULL;UINT bytes=0;
        VerQueryValueW(data,L"\\VarFileInfo\\Translation",(void**)&table,&bytes);
        int count=table?min(24,(int)(bytes/sizeof(Translation))):0;
        for(int key=0;key<2&&!found;key++)for(int j=0;j<=count&&!found;j++){
            WCHAR query[96],*value=NULL;UINT len=0;
            fmt(query,L"\\StringFileInfo\\%04x%04x\\%s",j<count?table[j].lang:0x409,j<count?table[j].cp:0x4b0,key?L"FileDescription":L"ProductName");
            if(VerQueryValueW(data,query,(void**)&value,&len)&&len>1&&value&&wmemchr(value,0,len)&&!genericTitle(value)){
                StringCchCopyNW(out,128,value,127);found=TRUE;
            }
        }
    }
    free(data);return found;
}
static GameInfo *gameInfo(int row,LPCWSTR path,LPCWSTR fallback){
    GameInfo *t=&infoCache[row];if(same(t->path,path))return t;
    if(t->icon)DestroyIcon(t->icon);
    ZeroMemory(t,sizeof(*t));copy(t->path,path);
    if(!versionTitle(path,t->title)){
        if(fallback&&*fallback)copy(t->title,fallback);
        else{
            StringCchCopyNW(t->title,N(t->title),base(path),127);
            WCHAR *ext=wcsrchr(t->title,L'.');if(ext)*ext=0;
            LPCWSTR suffixes[]={L"-Win64-Shipping",L"-Win32-Shipping",L"-Shipping",L"_x64",L"-x64"};
            for(int i=0;i<N(suffixes);i++){
                int offset=lstrlenW(t->title)-lstrlenW(suffixes[i]);
                if(offset>0&&same(t->title+offset,suffixes[i]))t->title[offset]=0;
            }
            for(WCHAR *c=t->title;*c;c++)if(*c=='_')*c=' ';
        }
    }
    SHFILEINFOW si={0};
    if(SHGetFileInfoW(path,0,&si,sizeof(si),SHGFI_ICON|SHGFI_LARGEICON))t->icon=si.hIcon;
    return t;
}
static void drawGameIcon(GameInfo *info,int x,int y){
    if(info->icon)DrawIconEx(d,px(x),px(y),info->icon,px(36),px(36),0,NULL,DI_NORMAL);
    else{rect(x,y,36,36,9,WELL,EDGE);crossIcon(x+18,y+18,CROSS,MINT,WELL);}
}
