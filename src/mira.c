// Mira X | Windows 10/11 x64 | UTF-8
#ifndef UNICODE
#define UNICODE
#endif
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <shlobj.h>
#include <commdlg.h>
#include <dwmapi.h>
#include <strsafe.h>
#include <stdint.h>
#include <math.h>
#include <winver.h>

#include <string.h>
#include <stddef.h>
#include <stdlib.h>
#include <wchar.h>
#define N(a) ((int)(sizeof(a)/sizeof((a)[0])))
#define fmt(buf,...) StringCchPrintfW(buf,N(buf),__VA_ARGS__)
#define copy(buf,s) StringCchCopyW(buf,N(buf),s)
#define P 1024
#define GRID 33
#define CUTOUT 8  // Clear a cell of the geometric layer without flattening it.
#define GAMES 64
#define SIDE 148
#define W 864
#define H 598
#define WM_TRAY (WM_APP+10)
#define WM_REOPEN (WM_APP+11)
#define WM_SYNC (WM_APP+12)
#define SIGN 0x4D520103
// Preserve persisted IDs 4 (pixel art) and 5 (legacy). The 3-bit base index is dense.
enum {CROSS,DOT,RING,TEE,CUSTOM,SPARK,SOLIDPLUS,CHECKMARK,CHEVRON};
static const int formsUI[]={CROSS,SOLIDPLUS,DOT,RING,TEE,CHEVRON};
static int baseIndex(int shape){return shape>=SOLIDPLUS?shape-1:shape+1;}
static int baseShape(int idx){return idx>=5?idx+1:idx-1;}
enum {LEN,GAP,THICK,CENTER,BORDER,ALPHA,PARAMS};
static const int lower[]={1,0,1,0,0,10}, upper[]={32,20,12,16,5,100};
typedef struct {
    DWORD sign; int shape, v[PARAMS]; COLORREF ink;
    int enabled, hold, toggle, hidden, count;
    BYTE pixels[GRID][GRID];
    WCHAR games[GAMES][P];
} Config;
static Config cfg;

#define SLOTS 32
#define HOLDS 4
#define KEYS 16
enum {NUM_ENTER=256, WHEEL_UP,WHEEL_DOWN,WHEEL_LEFT,WHEEL_RIGHT,KEYLIMIT};
#define MAGIC2 0x4D523202
#define MAGIC 0x4D523301
#define DEPTH 32
typedef BYTE Grid[GRID][GRID];
#define FRAMES 12
typedef struct {int size,count,fps;Grid extra[FRAMES-1];BYTE base,ping,turn;} Anim;
typedef struct {int shape,v[PARAMS];COLORREF ink;Grid pixels;} Sight2;
typedef struct {int shape,v[PARAMS];COLORREF ink;Grid pixels;Anim anim;} Sight;
static Anim anim;
static int editing,shownFrame,playing,previewFrame,liveFrame,liveShape,liveFrames,liveFps;
static WCHAR v2file[P],v4file[P];
static int drawing,prevShape,mirrorDiag,mirrorAnti,pivotX=16,pivotY=16,pickingPivot,onion,previewDir=1,liveDir=1,livePing;
static int nextFrame(int i,int n,int ping,int *dir){
    if(n<=1)return 0;
    if(!ping)return (i+1)%n;
    if(!i)*dir=1;else if(i==n-1)*dir=-1;
    return i+*dir;
}
static Grid *gridAt(int n){return n?&anim.extra[n-1]:&cfg.pixels;}
#define EDITGRID (*gridAt(editing))
static void initAnim(Anim *a){ZeroMemory(a,sizeof(*a));a->count=a->size=1;a->fps=6;}
static BOOL animOK(const Anim *a){
    if(a->turn>3||a->base>7||a->ping>1||a->size<1||a->size>4||a->count<1||a->count>FRAMES||a->fps<1||a->fps>16)return FALSE;
    for(int i=0;i<a->count-1;i++)for(int j=0;j<GRID*GRID;j++)if(((const BYTE*)a->extra[i])[j]>CUTOUT)return FALSE;
    return TRUE;
}

typedef struct {WORD key[KEYS];} KeyCombo;
typedef struct {KeyCombo keys[HOLDS+1];int cursor;} Bindings;
typedef struct {int slot,own,initialized;Bindings bind;} Profile;
typedef struct {WCHAR name[32];Sight sight;} Item;
typedef struct {DWORD magic;Bindings global;Profile profiles[GAMES];Item items[SLOTS];} Extras;
static Extras ex;
static int selected,editSlot,brushWidth=1,lineWidth=1;
static WCHAR aliases[GAMES][96];
static int selectionMatches(void){
    if(selected<=0||selected>SLOTS||!ex.items[selected-1].name[0])return 0;
    Sight *s=&ex.items[selected-1].sight;
    if(s->anim.turn!=anim.turn||s->shape!=cfg.shape||s->ink!=cfg.ink||memcmp(s->v,cfg.v,sizeof(s->v)))return 0;
    return s->shape!=CUSTOM||(!memcmp(s->pixels,cfg.pixels,sizeof(Grid))&&s->anim.count==anim.count&&
        s->anim.base==anim.base&&s->anim.ping==anim.ping&&s->anim.fps==anim.fps&&s->anim.size==anim.size&&!memcmp(s->anim.extra,anim.extra,(anim.count-1)*sizeof(Grid)));
}
static int profile=-1,liveGame=-1,mirrorX,mirrorY,brushOnly,brush=1,libTop;
typedef struct {int pos,end;BYTE turns[DEPTH+1],bases[DEPTH+1];Grid data[DEPTH+1];} FrameHistory;
static FrameHistory histories[FRAMES];
static int order[FRAMES];
#define ACTIVE_UNDO (histories[order[editing]])
#define historyPos ACTIVE_UNDO.pos
#define historyEnd ACTIVE_UNDO.end
#define history ACTIVE_UNDO.data
static void resetHistory(void){
    for(int i=0;i<FRAMES;i++){order[i]=i;histories[i].pos=histories[i].end=0;}
}
static void moveHistory(int from,int to){
    int slot=order[from],step=from<to?1:-1;
    for(int i=from;i!=to;i+=step)order[i]=order[i+step];
    order[to]=slot;
}
static void resetSelection(void);
static Grid *displayGrid;
static Grid *renderGrid(void){return displayGrid?displayGrid:gridAt(shownFrame);}
static WCHAR legacy[P],notice[140];
static BYTE heldKeys[KEYLIMIT],usedKeys[KEYLIMIT];
static WORD watch[KEYLIMIT];static int nw;
static KeyCombo recorded;
static Bindings *bindingsFor(int i){
    return i>=0&&ex.profiles[i].own?&ex.profiles[i].bind:&ex.global;
}
static void snapshot(Sight *s){
    s->anim=anim;s->shape=cfg.shape;s->ink=cfg.ink;
    CopyMemory(s->v,cfg.v,sizeof(s->v));CopyMemory(s->pixels,cfg.pixels,sizeof(s->pixels));
}
static void applySight(const Sight *s){
    anim=s->anim;cfg.shape=s->shape;cfg.ink=s->ink;
    CopyMemory(cfg.v,s->v,sizeof(cfg.v));CopyMemory(cfg.pixels,s->pixels,sizeof(cfg.pixels));
}
static BOOL goodSight(const Sight *s){
    if(!animOK(&s->anim)||(unsigned)s->shape>CHEVRON||s->ink>0xffffff)return FALSE;
    for(int i=0;i<PARAMS;i++)if(s->v[i]<lower[i]||s->v[i]>upper[i])return FALSE;
    for(int i=0;i<GRID*GRID;i++)if(((const BYTE*)s->pixels)[i]>CUTOUT)return FALSE;
    return TRUE;
}
static void initExtras(void){
    ZeroMemory(&ex,sizeof(ex));ex.magic=MAGIC;
    ex.global.keys[0].key[0]=(BYTE)cfg.hold;
    ex.global.keys[HOLDS].key[0]=(BYTE)cfg.toggle;
}
static int validExtras(void){
    Sight s;snapshot(&s);
    if(ex.magic!=MAGIC||!goodSight(&s))return 0;
    for(int i=0;i<SLOTS;i++)if(ex.items[i].name[31]||(ex.items[i].name[0]&&!goodSight(&ex.items[i].sight)))return 0;
    for(int i=0;i<cfg.count;i++){
        int slot=ex.profiles[i].slot;
        if((unsigned)slot>SLOTS||(slot&&!ex.items[slot-1].name[0]))return 0;
    }
    return 1;
}
static void remember(void){
    if(historyPos==DEPTH){
        MoveMemory(history,history+1,DEPTH*sizeof(Grid));MoveMemory(ACTIVE_UNDO.turns,ACTIVE_UNDO.turns+1,DEPTH);
        MoveMemory(ACTIVE_UNDO.bases,ACTIVE_UNDO.bases+1,DEPTH);
        historyPos--;
    }
    ACTIVE_UNDO.turns[historyPos]=ACTIVE_UNDO.bases[historyPos]=0;
    CopyMemory(history[historyPos],EDITGRID,sizeof(Grid));historyEnd=++historyPos;
}
static void stepHistory(int dir){
    if(dir<0&&historyPos){
        if(historyEnd==historyPos)CopyMemory(history[historyPos],EDITGRID,sizeof(Grid));
        historyPos--;
    }else if(dir>0&&historyPos<historyEnd)historyPos++;
    else return;
    int step=dir<0?historyPos:historyPos-1;
    int delta=ACTIVE_UNDO.turns[step];
    anim.base^=ACTIVE_UNDO.bases[step];
    anim.turn=(BYTE)((anim.turn+4+dir*delta)%4);
    CopyMemory(EDITGRID,history[historyPos],sizeof(Grid));
}

static WCHAR file[P],v61file[P],tempfile[P],self[P],command[P+32];
static const WCHAR runkey[]=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static HWND mainWin,overlay,active;
static HINSTANCE inst;
static HWINEVENTHOOK focusHook,moveHook,closeHook;
static int holding,pressed,raw,autoStart,dirty,saveError;
static int page,picker,binding,zoom=4,bg,scroll,hot,drag,editMode;
static int mx=-1,my=-1,lastX,lastY;
static UINT trayRestart;
static HICON icon;
static BOOL trayOK;
static void syncTarget(void);
static void showMain(void);
static void drawUI(HDC dc);
static void refresh(void){if(IsWindowVisible(mainWin)&&!IsIconic(mainWin))InvalidateRect(mainWin,NULL,FALSE);}
static int clampi(int x,int a,int b){return x<a?a:x>b?b:x;}
static int same(LPCWSTR a,LPCWSTR b){return CompareStringOrdinal(a,-1,b,-1,TRUE)==CSTR_EQUAL;}
static LPCWSTR base(LPCWSTR path){LPCWSTR p=wcsrchr(path,L'\\');return p?p+1:path;}
static HWND nameBox;
static WCHAR alert[240];
static int pendingId,approvedId,dialogFocus;
static void warn(LPCWSTR msg){
    copy(alert,msg);hot=dialogFocus=0;
    if(nameBox){ShowWindow(nameBox,SW_HIDE);SetFocus(mainWin);}
    refresh();
}

// Portable visual-only codes. RLE for pixel art, base64url and a typing-error check.
#define CODEMAX 17800
static const char alphabet[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
static unsigned checkBytes(const BYTE *p,int n){
    unsigned h=2166136261u;for(int i=0;i<n;i++)h=(h^p[i])*16777619u;return h;
}
static void encode(const Sight *s,WCHAR *out){
    BYTE b[13200];int n=0;b[n++]=(BYTE)s->shape;
    for(int i=0;i<PARAMS;i++)b[n++]=(BYTE)s->v[i];
    for(int i=0;i<3;i++)b[n++]=(BYTE)(s->ink>>(8*i));
    int v7=s->shape==CUSTOM&&(memchr(s->pixels,CUTOUT,sizeof(Grid))||memchr(s->anim.extra,CUTOUT,(s->anim.count-1)*sizeof(Grid)));
    int v5=v7||(s->shape==CUSTOM&&(s->anim.base||s->anim.ping||s->anim.turn));
    int v3=v5||s->shape==SPARK||(s->shape==CUSTOM&&(s->anim.size>1||s->anim.count>1));
    if(s->shape==CUSTOM){
        if(v3){b[n++]=(BYTE)s->anim.size;b[n++]=(BYTE)s->anim.count;b[n++]=(BYTE)s->anim.fps;if(v5)b[n++]=s->anim.base+8*s->anim.ping+16*s->anim.turn;}
        for(int f=0;f<s->anim.count;f++){
        const BYTE *p=(const BYTE*)(f?s->anim.extra[f-1]:s->pixels);
        for(int i=0;i<GRID*GRID;){
            int k=1;while(k<(v7?16:32)&&i+k<GRID*GRID&&p[i+k]==p[i])k++;
            b[n++]=(BYTE)(((k-1)<<(v7?4:3))|p[i]);i+=k;
        }
    }
    }
    if(s->shape!=CUSTOM&&s->anim.turn)b[n++]=s->anim.turn;
    unsigned h=checkBytes(b,n);for(int i=0;i<4;i++)b[n++]=(BYTE)(h>>(8*i));
    int v6=s->anim.turn||s->shape>=SOLIDPLUS||(s->shape==CUSTOM&&s->anim.base>=5);
    lstrcpyW(out,v7?L"MIRA7-":v6?L"MIRA6-":v5?L"MIRA5-":v3?L"MIRA3-":L"MIRA2-");int j=6,bits=0;unsigned acc=0;
    for(int i=0;i<n;i++){
        acc=acc*256+b[i];bits+=8;
        while(bits>=6){bits-=6;out[j++]=alphabet[(acc>>bits)&63];}
    }
    if(bits)out[j++]=alphabet[(acc<<(6-bits))&63];
    out[j]=0;
}
static BOOL decode(LPCWSTR in,Sight *s){
    while(*in&&*in<=32)in++;
    int v7=!wcsncmp(in,L"MIRA7-",6);
    int v6=v7||!wcsncmp(in,L"MIRA6-",6);
    int v5=v6||!wcsncmp(in,L"MIRA5-",6);
    int v3=v5||!wcsncmp(in,L"MIRA3-",6);
    if(!v3&&wcsncmp(in,L"MIRA2-",6))return FALSE;
    BYTE b[13200];int n=0,bits=0;unsigned acc=0;
    for(in+=6;*in;in++){
        if(*in<=32)continue;
        if(*in>127)return FALSE;
        const char *q=strchr(alphabet,(int)*in);if(!q)return FALSE;
        acc=(acc<<6)|(unsigned)(q-alphabet);bits+=6;
        if(bits>=8){if(n==N(b))return FALSE;bits-=8;b[n++]=(BYTE)(acc>>bits);}
    }
    if(n<14||bits>=6||(acc&((1u<<bits)-1)))return FALSE;
    n-=4;unsigned h=checkBytes(b,n);
    for(int i=0;i<4;i++)if(b[n+i]!=(BYTE)(h>>(8*i)))return FALSE;
    ZeroMemory(s,sizeof(*s));initAnim(&s->anim);s->shape=b[0];if(!v3&&s->shape==SPARK)return FALSE;
    for(int i=0;i<PARAMS;i++)s->v[i]=b[1+i];
    s->ink=RGB(b[7],b[8],b[9]);
    if(s->shape==CUSTOM){
        int i=10;
        if(v3){
            if(n<13)return FALSE;
            s->anim.size=b[i++];s->anim.count=b[i++];s->anim.fps=b[i++];
            if(v5){if(n<14)return FALSE;s->anim.base=b[i]&7;s->anim.ping=(b[i]>>3)&1;s->anim.turn=b[i++]>>4;if(!v6&&s->anim.turn)return FALSE;}
            if(!animOK(&s->anim))return FALSE;
        }
        for(int f=0;f<s->anim.count;f++){
            int pos=0;BYTE *p=(BYTE*)(f?s->anim.extra[f-1]:s->pixels);
            while(i<n&&pos<GRID*GRID){
                int len=(b[i]>>(v7?4:3))+1;
                if(pos+len>GRID*GRID)return FALSE;
                memset(p+pos,b[i++]&(v7?15:7),len);pos+=len;
            }
            if(pos!=GRID*GRID)return FALSE;
        }
        if(i!=n)return FALSE;
    }else if(v6&&n==11)s->anim.turn=b[10];
    else if(n!=10)return FALSE;
    if(s->shape==SPARK)s->shape=DOT;
    return goodSight(s);
}
static void tell(LPCWSTR s){copy(notice,s);SetTimer(mainWin,5,3500,NULL);refresh();}
static void copyCode(const Sight *s){
    WCHAR code[CODEMAX];encode(s,code);
    SIZE_T size=(lstrlenW(code)+1)*sizeof(WCHAR);
    HGLOBAL h=GlobalAlloc(GMEM_MOVEABLE,size);void *p=h?GlobalLock(h):NULL;
    if(p){CopyMemory(p,code,size);GlobalUnlock(h);
        if(OpenClipboard(mainWin)){
            BOOL ok=EmptyClipboard()&&SetClipboardData(CF_UNICODETEXT,h);CloseClipboard();
            if(ok){tell(L"Код прицела скопирован");return;}
        }
    }
    if(h)GlobalFree(h);
    warn(L"Не удалось скопировать код. Повторите попытку.");
}
static BOOL pasteCode(Sight *s){
    BOOL ok=FALSE;
    if(OpenClipboard(mainWin)){
        HANDLE h=GetClipboardData(CF_UNICODETEXT);
        if(h){
            LPCWSTR p=GlobalLock(h);
            if(p){
                SIZE_T n=min(GlobalSize(h)/sizeof(WCHAR),CODEMAX);
                if(wmemchr(p,0,n))ok=decode(p,s);
                GlobalUnlock(h);
            }
        }
        CloseClipboard();
    }
    return ok;
}

#include "arcade.h"
static BOOL blockIO(HANDLE f,void *buf,DWORD size,int writing);
// v2..5 stored four one-byte VKs. Convert on read, keeping original files intact.
static BOOL comboIO(HANDLE f,KeyCombo *key,int wr,int legacyKeys){
    if(legacyKeys){
        BYTE old[4]={0};
        if(wr)for(int j=0;j<4;j++)old[j]=(BYTE)key->key[j];
        if(!blockIO(f,old,sizeof(old),wr))return FALSE;
        if(!wr){ZeroMemory(key,sizeof(*key));for(int j=0;j<4;j++)key->key[j]=old[j];}
        return TRUE;
    }
    BYTE count=0;
    if(wr)while(count<KEYS&&key->key[count])count++;
    else ZeroMemory(key,sizeof(*key));
    if(!blockIO(f,&count,1,wr)||count>KEYS||!blockIO(f,key->key,count*sizeof(WORD),wr))return FALSE;
    for(int j=0;j<count;j++){
        if(!key->key[j]||key->key[j]>=KEYLIMIT)return FALSE;
        for(int p=0;p<j;p++)if(key->key[j]==key->key[p])return FALSE;
    }
    return TRUE;
}
static BOOL bindingIO(HANDLE f,Bindings *b,int wr,int old){
    for(int j=0;j<=HOLDS;j++)if(!comboIO(f,&b->keys[j],wr,old))return FALSE;
    return blockIO(f,&b->cursor,sizeof(int),wr);
}
static BOOL profileIO(HANDLE f,int count,int wr,int old){
    for(int i=0;i<count;i++){
        Profile *p=&ex.profiles[i];
        if(!blockIO(f,p,offsetof(Profile,bind),wr)||!bindingIO(f,&p->bind,wr,old))return FALSE;
    }
    return TRUE;
}
static BOOL arcadeIO(HANDLE f,int wr,int old){
    if(!blockIO(f,&ao,offsetof(ArcadeOptions,keys),wr))return FALSE;
    for(int i=0;i<AK;i++)if(!comboIO(f,&ao.keys[i],wr,old))return FALSE;
    return TRUE;
}
static WCHAR v5file[P];
#define DEFAULT_ACCENT RGB(89,239,190)
static struct {DWORD light; COLORREF accent;} theme;
static BOOL prefIO(HANDLE f,int wr,int old){
    if(wr){
        prefs.basic=(BYTE)(cfg.shape!=CUSTOM?cfg.shape:prevShape);
        for(int i=0;i<=SLOTS;i++){
            Anim *a=i?&ex.items[i-1].sight.anim:&anim;
            prefs.base[i]=a->base+8*a->turn;prefs.ping[i]=a->ping;
        }
    }
    if(!comboIO(f,&prefs.open,wr,old)||!blockIO(f,prefs.levels,offsetof(Preferences,basic)+1-offsetof(Preferences,levels),wr))return FALSE;
    if(!old&&(!blockIO(f,&theme,sizeof(theme),wr)||theme.light>1||theme.accent>0xffffff))return FALSE;
    if(!wr){
        if(prefs.basic==CUSTOM||prefs.basic==SPARK||prefs.basic>CHEVRON)return FALSE;
        prevShape=prefs.basic;
        for(int i=0;i<NG;i++)if(prefs.levels[i]<1||prefs.levels[i]>10||prefs.difficulty[i]>2)return FALSE;
        for(int i=0;i<=SLOTS;i++){
            Anim *a=i?&ex.items[i-1].sight.anim:&anim;
            a->base=prefs.base[i]&7;a->turn=prefs.base[i]>>3;a->ping=prefs.ping[i];
            if((!i||ex.items[i-1].name[0])&&!animOK(a))return FALSE;
        }
    }
    return TRUE;
}
static void save(void);
#include "update.h"
static void defaults(void){
    resetSelection();resetHistory();brushOnly=0;editMode=0;brush=1;
    ZeroMemory(&options,sizeof(options));copy(repo,MIRA_REPO);
    theme.light=0;theme.accent=DEFAULT_ACCENT;
    prevShape=CROSS;ZeroMemory(&prefs,sizeof(prefs));memset(prefs.levels,1,NG);memset(prefs.difficulty,1,NG);
    arcadeDefaults();ZeroMemory(aliases,sizeof(aliases));
    ZeroMemory(&cfg,sizeof(cfg));selected=editSlot=libTop=0;brushWidth=lineWidth=1;
    cfg.sign=SIGN;cfg.enabled=1;cfg.ink=RGB(82,255,177);
    cfg.v[LEN]=7;cfg.v[GAP]=3;cfg.v[THICK]=2;cfg.v[BORDER]=1;cfg.v[ALPHA]=100;
    initAnim(&anim);editing=shownFrame=playing=previewFrame=0;
    cfg.hold=0;cfg.toggle=0;
    drawing=0;
    initExtras();
}
static BOOL valid(void){
    if(cfg.sign!=SIGN || cfg.shape<0 || cfg.shape>CHEVRON || cfg.count<0 || cfg.count>GAMES)return FALSE;
    for(int i=0;i<PARAMS;i++)if(cfg.v[i]<lower[i]||cfg.v[i]>upper[i])return FALSE;
    for(int i=0;i<cfg.count;i++)if(!cfg.games[i][0]||cfg.games[i][P-1])return FALSE;
    return (unsigned)cfg.hold<256 && (unsigned)cfg.toggle<256;
}
static DWORD configSize(void){
    return (DWORD)(offsetof(Config,games)+cfg.count*sizeof(cfg.games[0]));
}
// v3 only writes populated slots and used frames. Older files are read-only.
static BOOL blockIO(HANDLE f,void *buf,DWORD size,int writing){
    DWORD n=0;if(!size)return TRUE;
    return (writing?WriteFile(f,buf,size,&n,NULL):ReadFile(f,buf,size,&n,NULL))&&n==size;
}
static BOOL animIO(HANDLE f,Anim *a,int writing){
    if(!blockIO(f,a,offsetof(Anim,extra),writing)||a->count<1||a->count>FRAMES)return FALSE;
    return blockIO(f,a->extra,(a->count-1)*sizeof(Grid),writing);
}
static BOOL stateIO(HANDLE f,int wr,int old){
    if(!blockIO(f,&ex.magic,sizeof(DWORD),wr)||!bindingIO(f,&ex.global,wr,old)||ex.magic!=MAGIC)return FALSE;
    if(!blockIO(f,&selected,sizeof(selected),wr)||(unsigned)selected>SLOTS)return FALSE;
    if(!blockIO(f,&cfg,offsetof(Config,games),wr)||(unsigned)cfg.count>GAMES)return FALSE;
    if(!blockIO(f,cfg.games,cfg.count*sizeof(cfg.games[0]),wr)||
       !profileIO(f,cfg.count,wr,old)||!animIO(f,&anim,wr))return FALSE;
    for(int i=0;i<SLOTS;i++){
        Item *it=&ex.items[i];
        if(!blockIO(f,it->name,sizeof(it->name),wr))return FALSE;
        if(it->name[0]&&(!blockIO(f,&it->sight,offsetof(Sight,anim),wr)||!animIO(f,&it->sight.anim,wr)))return FALSE;
    }
    return TRUE;
}
static BOOL oldState(HANDLE f,int version){
    if(version==2){
        if(!blockIO(f,&ex.magic,4,0)||!bindingIO(f,&ex.global,0,1)||!profileIO(f,GAMES,0,1)||ex.magic!=MAGIC2)return FALSE;
        ex.magic=MAGIC;
        for(int i=0;i<SLOTS;i++){
            Item *it=&ex.items[i];
            if(!blockIO(f,it->name,sizeof(it->name),0)||!blockIO(f,&it->sight,sizeof(Sight2),0))return FALSE;
            initAnim(&it->sight.anim);
        }
    }
    DWORD n=0;
    if(!ReadFile(f,&cfg,sizeof(cfg),&n,NULL)||!valid()||n!=configSize())return FALSE;
    if(version==1)initExtras();
    return TRUE;
}
static void loadConfig(void){
    defaults();
    LPCWSTR paths[]={legacy,v2file,v3file,v4file,v5file,v6file,v61file,file};
    for(int i=7;i>=0;i--){
        if(!*paths[i])continue;
        HANDLE f=CreateFileW(paths[i],GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,0);
        if(f==INVALID_HANDLE_VALUE)continue;
        BOOL ok=i>=2?stateIO(f,0,i<5):oldState(f,i+1);
        if(i>=3)ok=ok&&arcadeIO(f,0,i<5)&&validArcade()&&blockIO(f,aliases,cfg.count*sizeof(aliases[0]),0);
        if(i>=4)ok=ok&&prefIO(f,0,i<5);
        if(ok)for(int j=0;j<cfg.count;j++)aliases[j][95]=0;
        if(i>=6)ok=ok&&optionsIO(f,0);
        else extendedMode=1; // Preserve access to every feature when importing an earlier version.
        if(ok){
            if(cfg.shape==SPARK)cfg.shape=DOT;
            for(int j=0;j<SLOTS;j++)if(ex.items[j].sight.shape==SPARK)ex.items[j].sight.shape=DOT;
        }
        CloseHandle(f);
        if(!ok||!valid()||!validExtras()){
            defaults();copy(notice,L"Не удалось прочитать файл настроек");
        }else{
            if(i<7)dirty=1;
            if(!editSlot)editSlot=selected;
            if(editSlot&&!ex.items[editSlot-1].name[0])editSlot=0;
            playing=cfg.shape==CUSTOM;if(playing)zoom=1;}
        break;
    }
}
static void save(void){
    KillTimer(mainWin,1);
    if(!dirty)return;
    HANDLE f=CreateFileW(tempfile,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    BOOL ok=FALSE;
    if(f!=INVALID_HANDLE_VALUE){
        ok=stateIO(f,1,0)&&arcadeIO(f,1,0)&&blockIO(f,aliases,cfg.count*sizeof(aliases[0]),1)&&prefIO(f,1,0)&&optionsIO(f,1);
        CloseHandle(f);
        if(ok)ok=MoveFileExW(tempfile,file,MOVEFILE_REPLACE_EXISTING);
    }
    dirty=saveError=!ok;
    refresh();
}
static void change(void){if(selected&&!selectionMatches())selected=0;dirty=1;SetTimer(mainWin,1,350,NULL);refresh();}
static BOOL readStart(void){
    WCHAR buf[P+64]={0};DWORD bytes=sizeof(buf);
    return RegGetValueW(HKEY_CURRENT_USER,runkey,L"MiraCrosshair",RRF_RT_REG_SZ|RRF_NOEXPAND,NULL,buf,&bytes)==ERROR_SUCCESS && same(command,buf);
}
static void startup(void){
    HKEY key;LSTATUS e=RegCreateKeyExW(HKEY_CURRENT_USER,runkey,0,NULL,0,KEY_SET_VALUE,NULL,&key,NULL);
    if(e==ERROR_SUCCESS){
        e=autoStart?RegDeleteValueW(key,L"MiraCrosshair"):
            RegSetValueExW(key,L"MiraCrosshair",0,REG_SZ,(BYTE*)command,(DWORD)(lstrlenW(command)+1)*2);
        RegCloseKey(key);
    }
    autoStart=readStart();
    if(e)warn(L"Не удалось изменить автозапуск. Проверьте разрешения Windows.");
    refresh();
}

// The same integer raster is used in the editor preview and the layered window.
static BYTE mask[SIDE][SIDE],rim[SIDE][SIDE];
static DWORD rgba[SIDE][SIDE];

static int inside(int x,int y,int shape,int *v){
    int dx=x-SIDE/2,dy=y-SIDE/2,t=v[THICK],g=v[GAP],l=v[LEN],c=v[CENTER];
    if(shape==CUSTOM){
        int k=anim.size;
        int a=dx+(GRID*k)/2,b=dy+(GRID*k)/2;
        int p=(unsigned)a<GRID*k&&(unsigned)b<GRID*k ? (*renderGrid())[b/k][a/k] : 0;
        if(p==CUTOUT)return 0;
        if(!p&&anim.base&&((unsigned)a>=GRID*k||(unsigned)b>=GRID*k)){
            int u=clampi(a/k,0,GRID-1),v=clampi(b/k,0,GRID-1);
            if((*renderGrid())[v][u]==CUTOUT)return 0;
        }
        return p||!anim.base?p:inside(x,y,baseShape(anim.base),v);
    }
    if((shape==TEE||shape==CHECKMARK||shape==CHEVRON)&&anim.turn){
        int u=dx,v=dy,offset=shape==TEE&&!(t&1);
        for(int i=0;i<anim.turn;i++){int temp=u;u=v;v=-temp-offset;}
        dx=u;dy=v;
    }
    if(shape==SOLIDPLUS)g=0;
    if(shape==CHEVRON&&abs(dx)<=l&&dy>=abs(dx)&&dy<abs(dx)+t)return 1;
    if(shape==CHECKMARK){
        // The long arm runs to the upper right, the short arm to the upper left.
        int u=dx+l/4,v=dy-l/2;
        int range=u<0?(l+1)/2:l;
        if(abs(u)<=range&&abs(2*(v+abs(u))+!(t&1))<t)return 1;
    }
    int z=shape==DOT?t:c;
    int px=2*dx+!(z&1),py=2*dy+!(z&1);
    if(z && px*px+py*py<=z*z)return 1;
    if(shape==DOT||shape==CHECKMARK||shape==CHEVRON)return 0;
    if(shape==RING){
        int d2=dx*dx+dy*dy;
        return d2<=l*l && (t>=l || d2>(l-t)*(l-t));
    }
    int h=abs(2*dx+!(t&1)),k=abs(2*dy+!(t&1));
    return (h<t && k>=2*g && k<2*(g+l) && (shape!=TEE||dy>=0)) ||
           (k<t && h>=2*g && h<2*(g+l));
}
static COLORREF colors[]={RGB(82,255,177),RGB(66,216,255),RGB(255,244,77),RGB(255,96,98),RGB(231,130,255),RGB(255,255,255)};
static COLORREF pigment(int n){return n>=2&&n<=7?colors[n-2]:cfg.ink;}
static BOOL matchesCurrent(const Sight *s){
    return cfg.shape!=SPARK&&anim.turn==s->anim.turn&&cfg.shape==s->shape&&cfg.ink==s->ink&&!memcmp(cfg.v,s->v,sizeof(cfg.v))
           &&(cfg.shape!=CUSTOM||(s->anim.base==anim.base&&s->anim.size==anim.size&&!memcmp(*renderGrid(),s->pixels,sizeof(Grid))));
}
static void currentRaster(Sight *s){
    s->anim.turn=anim.turn;
    s->shape=cfg.shape;s->ink=cfg.ink;CopyMemory(s->v,cfg.v,sizeof(s->v));
    if(cfg.shape==CUSTOM){s->anim.base=anim.base;s->anim.size=anim.size;CopyMemory(s->pixels,*renderGrid(),sizeof(Grid));}
}
static void raster(void){
    static Sight last;static BOOL validRaster;
    if(validRaster&&matchesCurrent(&last))return;
    currentRaster(&last);validRaster=TRUE;
    int b=cfg.v[BORDER];DWORD a=cfg.v[ALPHA]*255/100;
    DWORD col[8]={0};
    for(int i=1;i<=7;i++){COLORREF k=pigment(i);col[i]=(a<<24)|((GetRValue(k)*a/255)<<16)|((GetGValue(k)*a/255)<<8)|(GetBValue(k)*a/255);}
    ZeroMemory(rim,sizeof(rim));
    for(int y=0;y<SIDE;y++)for(int x=0;x<SIDE;x++){
        mask[y][x]=(BYTE)inside(x,y,cfg.shape,cfg.v);
        if(mask[y][x] && b)for(int j=max(0,y-b);j<=min(SIDE-1,y+b);j++)
            for(int i=max(0,x-b);i<=min(SIDE-1,x+b);i++)
                if((j-y)*(j-y)+(i-x)*(i-x)<=b*b+b)rim[j][i]=1;
    }
    for(int y=0;y<SIDE;y++)for(int x=0;x<SIDE;x++)
        rgba[y][x]=mask[y][x]?col[mask[y][x]]:rim[y][x]?a<<24:0;
}
static BOOL layerReady;
static HDC sightDC;
static HBITMAP sightBitmap;
static void *sightBits;
static void freeSightBuffer(void){
    if(sightDC)DeleteDC(sightDC);
    if(sightBitmap)DeleteObject(sightBitmap);
    sightDC=NULL;sightBitmap=NULL;sightBits=NULL;
}
typedef struct {Sight key;DWORD pixels[SIDE][SIDE];} CachedFrame;
static CachedFrame *cache[FRAMES];
static void freeFrames(void){
    for(int i=0;i<FRAMES;i++){free(cache[i]);cache[i]=NULL;}
}
static void upload(void){
    static Sight shown;
    if(layerReady&&matchesCurrent(&shown))return;
    layerReady=FALSE;
    BOOL animated=active&&cfg.shape==CUSTOM&&anim.count>1;
    CachedFrame *entry=animated?cache[shownFrame]:NULL;
    if(!entry||!matchesCurrent(&entry->key)){
        raster();
        if(animated){
            if(!entry)entry=cache[shownFrame]=malloc(sizeof(CachedFrame));
            if(entry){currentRaster(&entry->key);CopyMemory(entry->pixels,rgba,sizeof(rgba));}
        }
    }
    if(!sightDC){
        sightDC=CreateCompatibleDC(NULL);
        BITMAPINFO bi={0};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth=SIDE;bi.bmiHeader.biHeight=-SIDE;
        bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;
        sightBitmap=CreateDIBSection(sightDC,&bi,DIB_RGB_COLORS,&sightBits,NULL,0);
        if(!sightDC||!sightBitmap||!sightBits||!SelectObject(sightDC,sightBitmap)){
            freeSightBuffer();return;
        }
    }
    CopyMemory(sightBits,entry?entry->pixels:rgba,sizeof(rgba));
    POINT origin={0};SIZE size={SIDE,SIDE};BLENDFUNCTION blend={AC_SRC_OVER,0,255,AC_SRC_ALPHA};
    if(UpdateLayeredWindow(overlay,NULL,NULL,&size,sightDC,&origin,0,&blend,ULW_ALPHA)){
        currentRaster(&shown);layerReady=TRUE;
    }
    if(cfg.shape!=CUSTOM||anim.count<=1)freeSightBuffer();
}
static BOOL imageName(HWND w,WCHAR *buf){
    DWORD pid=0,n=P;GetWindowThreadProcessId(w,&pid);
    if(!pid||pid==GetCurrentProcessId())return FALSE;
    HANDLE p=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    if(!p)return FALSE;
    BOOL ok=QueryFullProcessImageNameW(p,0,buf,&n);
    CloseHandle(p);return ok;
}
static int gameIndex(LPCWSTR path){
    for(int i=0;i<cfg.count;i++)if(same(path,cfg.games[i]))return i;
    return -1;
}
static BOOL targetRect(HWND w,POINT *pos){
    RECT r;
    if(!w||w!=GetForegroundWindow()||IsIconic(w)||!IsWindowVisible(w)||
       !GetClientRect(w,&r)||r.right<=0||r.bottom<=0)return FALSE;
    pos->x=r.right/2-SIDE/2;pos->y=r.bottom/2-SIDE/2;
    return ClientToScreen(w,pos);
}
static BOOL cursorShowing(void){
    CURSORINFO ci={.cbSize=sizeof(ci)};
    return GetCursorInfo(&ci)&&(ci.flags&CURSOR_SHOWING);
}
static int liveMs,editMs;
static void motionTimer(int id,int ms){
    int *old=id==6?&liveMs:&editMs;
    if(*old==ms)return;
    if(ms)SetTimer(mainWin,id,ms,NULL);else KillTimer(mainWin,id);
    *old=ms;
}
#include "canvas.h"
static void editorTimer(void){
    int ms=0;
    if(!*alert&&!nameBox&&page==0&&!active&&IsWindowVisible(mainWin)&&!IsIconic(mainWin)&&GetForegroundWindow()==mainWin){
        if(cfg.shape==CUSTOM&&playing&&anim.count>1)ms=1000/anim.fps;
    }
    motionTimer(7,ms);
}
static void renderLive(void){
    if(!active||liveGame<0)return;
    int slot=ex.profiles[liveGame].slot;
    Sight backup;
    if(slot){snapshot(&backup);applySight(&ex.items[slot-1].sight);}
    livePing=anim.ping;liveShape=cfg.shape;liveFrames=anim.count;liveFps=anim.fps;
    if(liveFrame>=liveFrames)liveFrame=0;
    shownFrame=liveFrame;upload();shownFrame=0;
    if(slot)applySight(&backup);
}
// Reassert the overlay only when the game overtakes it or the display layout changes.
static int fullClient,settleRetries;
static RECT lastClient;
static int aboveGame(HWND layer,HWND game){
    if(!(GetWindowLongPtrW(layer,GWL_EXSTYLE)&WS_EX_TOPMOST))return 0;
    if(!(GetWindowLongPtrW(game,GWL_EXSTYLE)&WS_EX_TOPMOST))return 1;
    HWND p=game;
    for(int i=0;i<128&&(p=GetWindow(p,GW_HWNDPREV));i++)if(p==layer)return 1;
    return 0;
}
static void position(void){
    POINT pt;
    if(!layerReady||!cfg.enabled||holding||!targetRect(active,&pt)||(bindingsFor(liveGame)->cursor&&cursorShowing())){
        motionTimer(6,0);
        if(IsWindowVisible(overlay))ShowWindow(overlay,SW_HIDE);
        return;
    }
    motionTimer(6,liveShape==CUSTOM&&liveFrames>1?1000/liveFps:0);
    RECT r;GetWindowRect(overlay,&r);
    if(!IsWindowVisible(overlay)||r.left!=pt.x||r.top!=pt.y||r.right-r.left!=SIDE||r.bottom-r.top!=SIDE)
        SetWindowPos(overlay,HWND_TOPMOST,pt.x,pt.y,SIDE,SIDE,SWP_NOACTIVATE|SWP_SHOWWINDOW|SWP_NOOWNERZORDER);
}
static void monitorLayer(void){
    if(!active)return;
    RECT rect;
    if(!GetClientRect(active,&rect)||rect.right<=0||rect.bottom<=0){
        layerReady=FALSE;SetRectEmpty(&lastClient);position();hideBoard();return;
    }
    POINT origin={0};if(!ClientToScreen(active,&origin))return;
    OffsetRect(&rect,origin.x,origin.y);
    int changed=!EqualRect(&rect,&lastClient);
    if(changed){
        lastClient=rect;
        MONITORINFO mi={.cbSize=sizeof(mi)};
        fullClient=GetMonitorInfoW(MonitorFromWindow(active,MONITOR_DEFAULTTONEAREST),&mi)&&
            rect.left<=mi.rcMonitor.left+1&&rect.top<=mi.rcMonitor.top+1&&
            rect.right>=mi.rcMonitor.right-1&&rect.bottom>=mi.rcMonitor.bottom-1;
        if(fullClient)layerReady=FALSE;
    }
    if(!layerReady)renderLive();
    position();placeBoard(FALSE);
    UINT flags=SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE|SWP_NOOWNERZORDER;
    int lifted=mini&&IsWindowVisible(mini)&&!aboveGame(mini,active);
    if(lifted)SetWindowPos(mini,HWND_TOPMOST,0,0,0,0,flags);
    if(IsWindowVisible(overlay)&&(changed||lifted||!aboveGame(overlay,active)))
        SetWindowPos(overlay,HWND_TOPMOST,0,0,0,0,flags);
}
#include "physical.h"
static int matchKeys(KeyCombo c){
    if(!c.key[0])return 0;
    for(int i=0;i<KEYS&&c.key[i];i++)if(!heldKeys[c.key[i]])return 0;
    return 1;
}
static void evaluate(int initial){
    Bindings *b=bindingsFor(liveGame);
    int h=0,t=matchKeys(b->keys[HOLDS]);
    for(int i=0;i<HOLDS;i++)h|=matchKeys(b->keys[i]);
    int toggle=t&&!pressed&&!initial;
    if(toggle){cfg.enabled=!cfg.enabled;change();}
    int update=toggle||holding!=h;
    holding=h;pressed=t;
    if(update||initial)position();
}
static void updatePlayKeys(void);
static void evaluateGames(int initial){
    if(!extendedMode)return;
    int redraw=0;
    for(int i=0;i<(arcadeOn?AK:2);i++){
        int on=matchKeys(arcadeKey(i)),edge=on&&!actHeld[i]&&!initial;
        actHeld[i]=(BYTE)on;
        if(!edge)continue;
        if(i==A_SHOW){arcadeOn=!arcadeOn;updatePlayKeys();redraw=1;}
        else if(i==A_NEXT){ao.type=(ao.type+1)%NG;change();redraw=1;}
        else if(arcadeOn){gameAction(i);redraw=1;}
    }
    if(redraw||initial){placeBoard(TRUE);if(!arcadeOn&&(!IsWindowVisible(mainWin)||page!=4))releaseCanvas();}
}
static void observeCombo(KeyCombo combo);
static void updatePlayKeys(void){
    if(arcadeOn)for(int i=A_PAUSE;i<AK;i++)observeCombo(arcadeKey(i));
    else{
        BYTE before[KEYLIMIT];CopyMemory(before,heldKeys,sizeof(before));
        ZeroMemory(usedKeys,sizeof(usedKeys));nw=0;
        Bindings *b=bindingsFor(liveGame);
        for(int i=0;i<=HOLDS;i++)observeCombo(b->keys[i]);
        for(int i=0;i<2;i++)observeCombo(arcadeKey(i));
        CopyMemory(heldKeys,before,sizeof(before));
        for(int i=A_PAUSE;i<AK;i++)actHeld[i]=0;
    }
    inputs(TRUE);
}
static void observeCombo(KeyCombo combo){
    for(int j=0;j<KEYS;j++){
        int k=combo.key[j];if(k&&!usedKeys[k]){watch[nw++]=k;usedKeys[k]=1;heldKeys[k]=!splitKey(k)&&down(k);}
    }
}
static void setupInput(void){
    Bindings *b=bindingsFor(liveGame);nw=0;
    ZeroMemory(usedKeys,sizeof(usedKeys));ZeroMemory(heldKeys,sizeof(heldKeys));
    for(int i=0;i<=HOLDS;i++)observeCombo(b->keys[i]);
    if(extendedMode)for(int i=0;i<(arcadeOn?AK:2);i++)observeCombo(arcadeKey(i));
    inputs(TRUE);evaluate(1);evaluateGames(1);
    // A fullscreen transition can move a game to the top without moving its window.
    SetTimer(mainWin,2,(!raw&&nw)?16:b->cursor?100:650,NULL);
}
static void buttons(int key,int isDown){
    if((unsigned)key>=KEYLIMIT||!usedKeys[key]||!active||active!=GetForegroundWindow())return;
    if(heldKeys[key]==isDown){
        if(isDown&&arcadeOn&&ao.type==MINES)for(int i=A_LEFT;i<=A_DOWN;i++)
            if(actHeld[i]&&hasKey(arcadeKey(i),key)){gameAction(i);placeBoard(TRUE);}
        return;
    }
    heldKeys[key]=(BYTE)isDown;evaluate(0);evaluateGames(0);
}
static void reconcile(void){
    int changed=0;
    for(int i=0;i<nw;i++){
        int k=watch[i];
        if(raw&&(splitKey(k)||k==VK_PAUSE||k==VK_SNAPSHOT||k>=WHEEL_UP))continue;
        BYTE state=(BYTE)down(k);
        if(heldKeys[k]!=state){heldKeys[k]=state;changed=1;}
    }
    if(changed){evaluate(0);evaluateGames(0);}
}
static void dispatchKey(int key,int pressedNow){
    if(key<=0||key>=KEYLIMIT)return;
    if(binding){
        // Mouse recording is handled by the window so the cancel button stays usable.
        if(!isMouseKey(key)&&GetForegroundWindow()==mainWin){
            if(pressedNow)bindKey(key);else finishBinding(key);
        }
        return;
    }
    if(openId&&hasKey(prefs.open,key)){
        opener[key]=(BYTE)pressedNow;
        int all=1;
        for(int i=0;i<KEYS&&prefs.open.key[i];i++)if(!opener[prefs.open.key[i]])all=0;
        if(all&&!openHeld&&GetForegroundWindow()!=mainWin)PostMessageW(mainWin,WM_REOPEN,0,0);
        openHeld=all;
    }
    if(active)buttons(key,pressedNow);
}
static int wheelKey(int horizontal,int delta){
    return horizontal?(delta>0?WHEEL_RIGHT:WHEEL_LEFT):(delta>0?WHEEL_UP:WHEEL_DOWN);
}
static void keyboardEvent(RAWKEYBOARD k){
    int key=physicalKey(k.VKey,k.MakeCode,!!(k.Flags&RI_KEY_E0),!!(k.Flags&RI_KEY_E1));
    int pressedNow=!(k.Flags&RI_KEY_BREAK);
    if(!key)return;
    if(!pressedNow&&key==VK_SNAPSHOT&&binding&&!hasKey(recorded,key))bindKey(key);
    dispatchKey(key,pressedNow);
    // Pause may send only a make code.
    if(key==VK_PAUSE&&pressedNow)dispatchKey(key,0);
}
static void rawInput(HRAWINPUT handle){
    if(!active&&!binding&&!openId)return;
    RAWINPUT data;UINT size=sizeof(data);
    if(GetRawInputData(handle,RID_INPUT,&data,&size,sizeof(RAWINPUTHEADER))==(UINT)-1)return;
    if(data.header.dwType==RIM_TYPEMOUSE){
        int flags=data.data.mouse.usButtonFlags;if(!flags||binding)return;
        if(flags&(RI_MOUSE_WHEEL|RI_MOUSE_HWHEEL)){
            int key=wheelKey(flags&RI_MOUSE_HWHEEL,(SHORT)data.data.mouse.usButtonData);
            dispatchKey(key,1);dispatchKey(key,0);
        }
        static const int keys[]={VK_LBUTTON,VK_RBUTTON,VK_MBUTTON,VK_XBUTTON1,VK_XBUTTON2};
        for(int i=0;flags&&i<5;i++,flags>>=2){
            if(flags&1)dispatchKey(keys[i],1);
            if(flags&2)dispatchKey(keys[i],0);
        }
    }else if(data.header.dwType==RIM_TYPEKEYBOARD)keyboardEvent(data.data.keyboard);
}
static void CALLBACK eventProc(HWINEVENTHOOK hook,DWORD event,HWND w,LONG obj,LONG child,DWORD tid,DWORD time){
    if((cfg.count||editMs)&&(event==EVENT_SYSTEM_FOREGROUND || (w==active&&obj==OBJID_WINDOW)))PostMessageW(mainWin,WM_SYNC,0,0);
}
static void deactivate(void){
    if(active){
        active=NULL;fullClient=0;SetRectEmpty(&lastClient);position();hideBoard();inputs(FALSE);KillTimer(mainWin,2);
        if(moveHook){UnhookWinEvent(moveHook);moveHook=NULL;}
        if(closeHook){UnhookWinEvent(closeHook);closeHook=NULL;}
    }
    freeSightBuffer();freeFrames();if(page!=4||!IsWindowVisible(mainWin))releaseCanvas();holding=pressed=nw=0;liveGame=-1;
}
static void syncTarget(void){
    HWND w=GetForegroundWindow();
    if(active==w&&w&&!IsIconic(w)&&IsWindowVisible(w)){monitorLayer();return;}
    deactivate();
    WCHAR path[P];POINT pt;
    editorTimer();
    if(!cfg.count||!targetRect(w,&pt)||!imageName(w,path)){
        if(cfg.count&&settleRetries>0){settleRetries--;SetTimer(mainWin,12,240,NULL);}
        return;
    }
    liveGame=gameIndex(path);if(liveGame<0)return;
    active=w;settleRetries=0;KillTimer(mainWin,12);
    liveFrame=0;liveDir=1;motionTimer(7,0);layerReady=FALSE;
    DWORD pid=0;GetWindowThreadProcessId(w,&pid);
    closeHook=SetWinEventHook(EVENT_OBJECT_DESTROY,EVENT_OBJECT_DESTROY,NULL,eventProc,pid,0,WINEVENT_OUTOFCONTEXT);
    moveHook=SetWinEventHook(EVENT_OBJECT_LOCATIONCHANGE,EVENT_OBJECT_LOCATIONCHANGE,NULL,eventProc,pid,0,WINEVENT_OUTOFCONTEXT);
    setupInput();monitorLayer();
}

// Only the selected profile is uploaded when entering a game.
// Interface coordinates are logical pixels. The game layer always uses physical pixels.
#define RGBX(v) RGB(((v)>>16)&255,((v)>>8)&255,(v)&255)
#define CANVAS (theme.light?RGBX(0xf1f4f8):RGBX(0x101217))
#define PANEL (theme.light?RGBX(0xffffff):RGBX(0x191c23))
#define WELL (theme.light?RGBX(0xe9eef4):RGBX(0x232731))
#define EDGE (theme.light?RGBX(0xc5cdda):RGBX(0x303540))
#define TEXT1 (theme.light?RGBX(0x18202d):RGBX(0xf1f4fa))
#define SOFT (theme.light?RGBX(0x506075):RGBX(0xa6b0c1))
#define RED (theme.light?RGBX(0xb32242):RGBX(0xff8894))
static COLORREF blendColor(COLORREF c,COLORREF b,int a);
static int luma(COLORREF c){return (GetRValue(c)*299+GetGValue(c)*587+GetBValue(c)*114)/1000;}
static COLORREF onColor(COLORREF c){return luma(c)>140?RGBX(0x0b121a):RGBX(0xffffff);}
static COLORREF contrastAccent(COLORREF c,int light){
    int y=luma(c);
    if(light&&y>95)return blendColor(c,0,9500/y);
    if(!light&&y<171)return blendColor(c,RGBX(0xffffff),8400/(255-y));
    return c;
}
#define MINT contrastAccent(theme.accent,theme.light)
#define SUB blendColor(theme.accent,PANEL,theme.light?17:16)
#define ACCENT_HOVER blendColor(theme.accent,TEXT1,10)
static int pickingAccent;
static COLORREF pickerSource(void){return pickingAccent?theme.accent:cfg.ink;}
static void updateTheme(void){
    int dark=!theme.light;
    DwmSetWindowAttribute(mainWin,20,&dark,sizeof(dark));change();
}
enum {TAB=1,POWER=7,MINIMIZE,CLOSEWIN,SHAPE=10,COLOR=20,CUSTOMCOLOR=28,SLIDE=30,
      LESS=40,MORE=50,ZOOM=60,BACK=64,GRIDID=68,UNDO,CLEAR,ERASE,PENCIL,
      SELECTGAMES=75,BROWSE,RUNNING,PREV,NEXT,BACKLIST,RELOAD,
      HOLDKEY=85,TOGGLEKEY,NOHOLD,NOTOGGLE,AUTORUN,STARTTRAY,
      ROW=100,PROFILE=110,CHORD=120,RESETKEY=130,HIDECURSOR=140,OWN,CHOOSE,EXITPROFILE,
    SAVEAS,SHARE,IMPORT,ITEMUSE=160,ITEMWRITE=170,ITEMCODE=180,ITEMDEL=190,ITEMNAME=200,
    MIRRORX=210,MIRRORY,ROTATE,REDO,ROTLEFT,PIVOT,RECENTER,DIAG,ANTI,ONION,PING,BASE=225,OPENKEY=232,OPENRESET,GENERAL,VIEWMODE,DRAWMODE,ARTLAYER,NEWART,SMALLER=260,BIGGER,SLOWER,FASTER,FPREV,FNEXT,PLAY,FBLANK,FCOPY,FDROP,NEWGAME,PAUSEGAME,FRAME=280,APPLY=300,STOPBIND=330,THEMEPAGE,DARKMODE,LIGHTMODE,ACCENTPICK,RESETSTYLE,SWATCH=340};
static COLORREF backgrounds[]={RGBX(0x11151c),RGBX(0x636e7b),RGBX(0xd2d8de)};
static HDC d;
static HFONT fonts[8];
static double scale=1;
static int px(int a){return (int)(a*scale+0.5);}
static int logical(int a){return (int)(a/scale);}
static void freeFonts(void){for(int i=0;i<N(fonts);i++){if(fonts[i])DeleteObject(fonts[i]);fonts[i]=NULL;}}
static void makeFonts(void){
    int sizes[]={14,15,16,20,24,13,16,14};
    for(int i=0;i<N(fonts);i++)if(!fonts[i])fonts[i]=CreateFontW(-px(sizes[i]),0,0,0,(i==0||i==5)?400:600,
        0,0,0,DEFAULT_CHARSET,0,0,i==6?ANTIALIASED_QUALITY:CLEARTYPE_QUALITY,0,L"Segoe UI");
}
static void fill(int x,int y,int w,int h,COLORREF c){
    RECT r={px(x),px(y),px(x+w),px(y+h)};
    SetDCBrushColor(d,c);FillRect(d,&r,GetStockObject(DC_BRUSH));
}
static void rect(int x,int y,int w,int h,int radius,COLORREF c,COLORREF edge){
    SetDCPenColor(d,edge);SetDCBrushColor(d,c);
    RoundRect(d,px(x),px(y),px(x+w),px(y+h),px(radius*2),px(radius*2));
}
static void circle(int x,int y,int r,COLORREF c){
    SetDCPenColor(d,c);SetDCBrushColor(d,c);
    Ellipse(d,px(x-r),px(y-r),px(x+r),px(y+r));
}
static void line(int x,int y,int u,int v,int width,COLORREF c){
    HPEN pen=CreatePen(PS_SOLID,max(1,px(width)),c);
    HGDIOBJ old=SelectObject(d,pen);
    MoveToEx(d,px(x),px(y),NULL);LineTo(d,px(u),px(v));SelectObject(d,old);DeleteObject(pen);
}
static void label(int x,int y,int w,int h,LPCWSTR s,int font,COLORREF color,UINT align){
    RECT r={px(x),px(y),px(x+w),px(y+h)};
    SelectObject(d,fonts[font]);SetTextColor(d,color);
    DrawTextW(d,s,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS|align);
}
#define left(x,y,w,h,s,f,c) label(x,y,w,h,s,f,c,DT_LEFT)
#define mid(x,y,w,h,s,f,c) label(x,y,w,h,s,f,c,DT_CENTER)
typedef struct {int id,x,y,w,h;} Hit;
static Hit hits[160];static int nh;
static int hit(int x,int y){
    for(int i=nh-1;i>=0;i--){
        Hit t=hits[i];if(x>=t.x&&y>=t.y&&x<t.x+t.w&&y<t.y+t.h)return t.id;
    }
    return 0;
}
static void area(int id,int x,int y,int w,int h){if(nh<N(hits))hits[nh++]=(Hit){id,x,y,w,h};}
enum {ADVANCED=350,UPDATES,GITHUBBTN,UPDATEBTN,AUDIT,ALLOWOVERLAP,PERFORMANCE,INSTALLBTN,LATERBTN,NOTIFYBTN,NEWSBTN=375,SOURCEBTN,SOURCERESET,SAVESLOT,LIBSCROLL,LIBMOVE,BRUSHDOWN,BRUSHUP,LINEWIDTHDOWN,LINEWIDTHUP,PAINTALL,RECOLOR,WEBSITEBTN};
_Static_assert(NOTIFYBTN < 360 && WEBSITEBTN < 400, "Control ID ranges overlap");
enum {IC_TARGET=8,IC_LIBRARY,IC_PAD,IC_SETTINGS,IC_STICK,IC_COPY,IC_TRASH,IC_SAVE,IC_REFRESH,IC_DOWNLOAD,IC_BELL,IC_NEWS,IC_EYE,IC_CLIPBOARD,IC_FOLDER,IC_RUNNING,IC_PLUS,IC_REPLACE,IC_CLOCK};
static void symbolAt(int i,int x,int y,int side,COLORREF fg,COLORREF bg);
static int iconFor(int id){
    if(id>=ITEMUSE&&id<ITEMUSE+4)return 0;
    if(id>=ITEMWRITE&&id<ITEMWRITE+4)return IC_REPLACE;
    if(id>=ITEMCODE&&id<ITEMCODE+4)return IC_COPY;
    if(id>=ITEMDEL&&id<ITEMDEL+4)return IC_TRASH;
    if(id>=PROFILE&&id<PROFILE+5)return IC_SETTINGS;
    if(id>=ROW&&id<ROW+5)return picker?IC_PLUS:IC_TRASH;
    switch(id){
    case SHARE:case FCOPY:return IC_COPY;
    case IMPORT:return IC_CLIPBOARD;
    case SAVESLOT:case SAVEAS:return IC_SAVE;
    case VIEWMODE:return IC_EYE;
    case DRAWMODE:return 0;
    case FBLANK:return IC_PLUS;
    case FDROP:return IC_TRASH;
    case RELOAD:case UPDATEBTN:return IC_REFRESH;
    case INSTALLBTN:return IC_DOWNLOAD;
    case LATERBTN:return IC_CLOCK;
    case RUNNING:return IC_RUNNING;
    case BROWSE:return IC_FOLDER;
    default:return -1;
    }
}
static void pictLabel(int pic,int x,int y,int w,int h,LPCWSTR s,int f,COLORREF c,COLORREF bgc,int side){
    if(pic<0){mid(x,y,w,h,s,f,c);return;}
    if(!*s){symbolAt(pic,x+w/2,y+h/2,side,c,bgc);return;}
    SIZE sz={0};int len=lstrlenW(s);
    SelectObject(d,fonts[f]);GetTextExtentPoint32W(d,s,len,&sz);
    int gap=6;
    if(sz.cx+px(side+gap+4)>px(w)){
        f=7;SelectObject(d,fonts[f]);GetTextExtentPoint32W(d,s,len,&sz);gap=4;
    }
    int start=x+max(2,(w-side-gap-(int)(sz.cx/scale+0.5))/2);
    symbolAt(pic,start+side/2,y+h/2,side,c,bgc);
    int tx=start+side+gap;left(tx,y,x+w-tx-1,h,s,f,c);
}
static void btn(int id,int x,int y,int w,int h,LPCWSTR s,int style){
    area(id,x,y,w,h);int on=id==hot;
    if(style==3||style==4){
        int strong=style==4||on;
        rect(x,y,w,h,8,strong?(on?ACCENT_HOVER:theme.accent):CANVAS,strong?MINT:blendColor(MINT,EDGE,55));
        pictLabel(iconFor(id),x,y,w,h,s,6,strong?onColor(on?ACCENT_HOVER:theme.accent):TEXT1,strong?(on?ACCENT_HOVER:theme.accent):CANVAS,17);
        return;
    }
    COLORREF color=style==2?(on?ACCENT_HOVER:theme.accent):style==1?(on?blendColor(theme.accent,PANEL,24):SUB):on?EDGE:WELL;
    rect(x,y,w,h,8,color,style==2?blendColor(MINT,color,40):style?color:EDGE);
    pictLabel(iconFor(id),x,y,w,h,s,1,style==2?onColor(color):style==1?MINT:TEXT1,color,17);
}
static void toggleSwitch(int id,int x,int y,int on){
    area(id,x-6,y-6,54,36);
    COLORREF c=on?(hot==id?ACCENT_HOVER:theme.accent):(hot==id?SOFT:theme.light?RGBX(0xb4bfcd):RGBX(0x414753));
    rect(x,y,42,24,12,c,on?blendColor(MINT,c,50):c);circle(x+(on?30:12),y+12,8,on?onColor(c):RGBX(0xffffff));
}
static void crossIcon(int x,int y,int type,COLORREF c,COLORREF back){
    if(type==SPARK){
        rect(x-11,y-10,10,10,3,colors[0],colors[0]);rect(x+1,y-10,10,10,3,colors[1],colors[1]);
        rect(x+1,y+2,10,10,3,colors[3],colors[3]);rect(x-11,y+2,10,10,3,colors[2],colors[2]);
    }else if(type==CUSTOM){
        for(int i=0;i<3;i++)for(int j=0;j<3;j++)
            if((i==1&&j!=0)||(i!=1&&j==0))fill(x-10+i*7,y-10+j*7,6,6,c);
    }else if(type==SOLIDPLUS){
        fill(x-12,y-1,25,3,c);fill(x-1,y-12,3,25,c);
    }else if(type==CHEVRON){
        line(x-10,y+5,x,y-5,3,c);line(x,y-5,x+10,y+5,3,c);
    }else if(type==CHECKMARK){
        line(x-10,y,x-4,y+6,3,c);line(x-4,y+6,x+11,y-9,3,c);
    }else if(type==DOT)circle(x,y,5,c);
    else if(type==RING){circle(x,y,11,c);circle(x,y,8,back);}
    else {
        fill(x-13,y-1,9,3,c);fill(x+5,y-1,9,3,c);
        if(type!=TEE)fill(x-1,y-13,3,9,c);
        fill(x-1,y+5,3,9,c);
    }
}

static void header(void){
    int cx=38,cy=35;
    circle(cx,cy,17,SUB);circle(cx,cy,11,MINT);circle(cx,cy,8,SUB);circle(cx,cy,4,MINT);
    fill(cx-2,cy-12,4,6,SUB);fill(cx-2,cy+6,4,6,SUB);fill(cx-12,cy-2,6,4,SUB);fill(cx+6,cy-2,6,4,SUB);
    left(61,12,78,44,L"Mira",3,TEXT1);left(113,12,28,44,L"X",3,MINT);
    LPCWSTR captions[]={L"Прицел",L"Игры",L"Настройки",L"Коллекция",L"Мини-игры"};
    int xx[]={137,344,539,231,420},ww[]={92,74,111,111,117};
    if(!extendedMode){
        xx[0]=149;ww[0]=106;xx[3]=262;ww[3]=135;xx[1]=404;ww[1]=91;xx[2]=502;ww[2]=138;
    }
    for(int i=0;i<(extendedMode?5:4);i++){
        int on=page==i;
        area(TAB+i,xx[i],15,ww[i],40);
        if(on||hot==TAB+i)rect(xx[i],15,ww[i],40,10,on?SUB:WELL,on?SUB:WELL);
        int pic[]={IC_TARGET,IC_PAD,IC_SETTINGS,IC_LIBRARY,IC_STICK};
        pictLabel(pic[i],xx[i],15,ww[i],40,captions[i],extendedMode?7:1,on?MINT:hot==TAB+i?TEXT1:SOFT,on?SUB:hot==TAB+i?WELL:CANVAS,17);
    }
    if(offerVisible()&&page!=2)circle(xx[2]+ww[2]-6,20,4,MINT);
    mid(650,15,62,40,L"Прицел",0,cfg.enabled?TEXT1:SOFT);
    toggleSwitch(POWER,717,23,cfg.enabled);area(MINIMIZE,766,14,40,40);area(CLOSEWIN,810,14,40,40);
    if(hot==MINIMIZE||hot==CLOSEWIN)rect(hot==MINIMIZE?766:810,14,40,40,8,hot==MINIMIZE?WELL:(theme.light?RGBX(0xffd5da):RGBX(0x66323c)),CANVAS);
    line(780,35,792,35,2,SOFT);line(824,29,836,41,2,TEXT1);line(836,29,824,41,2,TEXT1);
    fill(24,69,W-48,1,EDGE);
}
static COLORREF blendColor(COLORREF c,COLORREF b,int a){
    return RGB((GetRValue(c)*a+GetRValue(b)*(100-a))/100,
      (GetGValue(c)*a+GetGValue(b)*(100-a))/100,(GetBValue(c)*a+GetBValue(b)*(100-a))/100);
}
#define GX 82
#define GY 153
#define CELL 8
static BOOL hasArt(void){
    if(anim.count>1)return TRUE;
    static const Grid empty;
    return memcmp(cfg.pixels,empty,sizeof(Grid))!=0;
}
static void attachArt(void){
    if(cfg.shape!=CUSTOM){
        prevShape=cfg.shape;anim.base=(BYTE)baseIndex(cfg.shape);cfg.shape=CUSTOM;change();
    }
}
#include "pixel_ui.h"
static void setView(int grid){
    resetSelection();if(!drawing&&grid){brushOnly=0;brush=1;}drawing=grid;playing=!grid&&cfg.shape==CUSTOM;
    previewFrame=editing;previewDir=1;pickingPivot=0;
}
static void preview(void){
    int art=cfg.shape==CUSTOM,custom=drawing;
    rect(24,90,380,424,14,PANEL,EDGE);
    {
        btn(VIEWMODE,36,100,119,35,L"Просмотр",!custom);
        btn(DRAWMODE,160,100,119,35,L"Рисовать",custom);
    }
    for(int i=0;i<3;i++){
        int x=307+i*29;
        area(BACK+i,x-12,104,24,26);
        circle(x,117,11,bg==i?MINT:hot==BACK+i?TEXT1:EDGE);
        circle(x,117,9,PANEL);circle(x,117,8,backgrounds[i]);
    }
    COLORREF back=backgrounds[bg],grid=blendColor(bg==2?RGBX(0x101217):RGBX(0xf1f4fa),back,custom?17:5);
    fill(25,144,378,282,back);
    int saveDC=SaveDC(d);IntersectClipRect(d,px(25),px(144),px(403),px(426));
    shownFrame=art?(playing?previewFrame:editing):0;
    int origShape=cfg.shape,origBase=anim.base,origTurn=anim.turn;
    if(custom&&previewPatch){
        displayGrid=&proposal;
        if(!art){anim.base=(BYTE)baseIndex(cfg.shape);cfg.shape=CUSTOM;}
    }else if(custom&&drag==COMPARE&&historyPos){
        displayGrid=&history[historyPos-1];anim.base^=ACTIVE_UNDO.bases[historyPos-1];anim.turn=(BYTE)((anim.turn+4-ACTIVE_UNDO.turns[historyPos-1])%4);
    }
    raster();displayGrid=NULL;anim.turn=(BYTE)origTurn;cfg.shape=origShape;anim.base=(BYTE)origBase;shownFrame=0;
    int z=zoom,k=art?anim.size:1;
    int half=(art?(k&1):(cfg.shape==RING||(cfg.v[THICK]&1)))?z/2:0;
    int x0=214-half,y0=285-half;
    if(custom){
        if(art||!hasArt())area(GRIDID,GX,GY,GRID*CELL,GRID*CELL);
        fill(GX+pivotX*CELL,GY,CELL,264,blendColor(MINT,back,mirrorX?25:10));fill(GX,GY+pivotY*CELL,264,CELL,blendColor(MINT,back,mirrorY?25:10));
        for(int y=0;y<GRID;y++)for(int x=0;x<GRID;x++){
            int u=GX+x*CELL,v=GY+y*CELL;
            if((mirrorDiag&&x-pivotX==y-pivotY)||(mirrorAnti&&x-pivotX==pivotY-y))fill(u,v,CELL,CELL,blendColor(MINT,back,23));
            if(art&&onion&&anim.count>1){
                int c=(*gridAt((editing+anim.count-1)%anim.count))[y][x];
                if(c&&c!=CUTOUT)fill(u,v,CELL,CELL,blendColor(pigment(c),back,28));
            }
        }
    }else{
        for(int i=-8;i<=8;i++){fill(214+i*24,144,1,282,grid);fill(25,285+i*24,378,1,grid);}
        for(int i=-1;i<=1;i+=2){
            fill(214+i*166-8,285,16,1,SOFT);fill(214,285+i*120-8,1,16,SOFT);
        }
    }
    for(int y=0;y<SIDE;y++)for(int x=0;x<SIDE;x++)if(mask[y][x]||rim[y][x]){
        COLORREF c=blendColor(mask[y][x]?pigment(mask[y][x]):0,back,cfg.v[ALPHA]);
        if(custom){
            // Map the same physical raster to the cells, including sub-cell base geometry at ×2–×4.
            int u=x-SIDE/2+(GRID*k)/2,v=y-SIDE/2+(GRID*k)/2;
            if((unsigned)u>=GRID*k||(unsigned)v>=GRID*k)continue;
            int x1=GX+u*CELL/k,y1=GY+v*CELL/k;
            fill(x1,y1,GX+(u+1)*CELL/k-x1,GY+(v+1)*CELL/k-y1,c);
        }else if(zoom==1)SetPixelV(d,px(214)+x-SIDE/2,px(285)+y-SIDE/2,c);
        else fill(x0+(x-SIDE/2)*z,y0+(y-SIDE/2)*z,z,z,c);
    }
    if(custom){
        for(int i=0;i<=GRID;i++){fill(GX+i*CELL,GY,1,265,grid);fill(GX,GY+i*CELL,265,1,grid);}
        drawMarquee();
        if(hot==GRIDID){
            int x=GX+clampi((mx-GX)/CELL,0,32)*CELL,y=GY+clampi((my-GY)/CELL,0,32)*CELL;
            int sw=(editMode==LINE_MODE||editMode==RECT_MODE)?lineWidth:(editMode<=RUB_MODE?brushWidth:1);
            x-=sw/2*CELL;y-=sw/2*CELL;int span=sw*CELL;
            IntersectClipRect(d,px(GX),px(GY),px(GX+265),px(GY+265));
            fill(x,y,span,1,MINT);fill(x,y+span,span,1,MINT);fill(x,y,1,span,MINT);fill(x+span,y,1,span,MINT);
        }
    }
    RestoreDC(d,saveDC);
    if(custom&&!art&&hasArt()){
        rect(40,216,348,146,11,PANEL,EDGE);
        mid(48,229,332,30,L"Рисунок скрыт",2,TEXT1);
        mid(44,262,340,26,L"Верните его или начните с чистой сетки.",0,SOFT);
        btn(ARTLAYER,53,305,147,36,L"Показать",1);
        btn(NEWART,208,305,165,36,L"Новый рисунок",0);
        mid(34,443,360,45,L"Сейчас в игре видна только основа.",0,SOFT);
    }else if(custom){
        drawEditorTools();
    }else{
        left(42,435,160,34,L"Масштаб вида",1,SOFT);
        int zs[]={1,4,8};
        for(int i=0;i<3;i++){
            WCHAR title[8];fmt(title,L"×%d",zs[i]);btn(ZOOM+i,215+i*58,435,52,34,title,zoom==zs[i]);
        }
        if(art&&!anim.base)left(42,475,350,28,L"Только рисунок. Выберите основу справа.",0,SOFT);
        else if(art||hasArt()){
            left(42,475,263,29,L"Показывать рисунок",1,TEXT1);
            toggleSwitch(ARTLAYER,344,477,art);
        }else left(42,475,348,28,L"Выберите «Рисовать», чтобы добавить детали.",0,SOFT);
    }
}
static int paramList(int *ids){
    if(cfg.shape==CUSTOM&&!anim.base){ids[0]=BORDER;ids[1]=ALPHA;return 2;}
    int n=0;
    int shape=cfg.shape==CUSTOM?(anim.base?baseShape(anim.base):CROSS):cfg.shape;
    {
        if(shape!=DOT)ids[n++]=LEN;
        if(shape==CROSS||shape==TEE)ids[n++]=GAP;
        ids[n++]=THICK;if(shape!=DOT)ids[n++]=CENTER;
    }
    ids[n++]=BORDER;ids[n++]=ALPHA;
    return n;
}
#define SL 583
#define SW 129
static void artTools(void){
    WCHAR t[64];
    fill(444,341,378,1,EDGE);
    left(444,342,80,32,L"Размер",1,TEXT1);
    btn(SMALLER,515,343,31,31,L"−",0);fmt(t,L"×%d",anim.size);
    mid(549,342,40,32,t,2,MINT);btn(BIGGER,592,343,31,31,L"+",0);
    left(643,342,70,32,L"Кадр/с",1,TEXT1);
    btn(SLOWER,711,343,31,31,L"−",0);fmt(t,L"%d",anim.fps);
    mid(744,342,42,32,t,2,MINT);btn(FASTER,791,343,31,31,L"+",0);
    fill(444,383,378,1,EDGE);
    int f=playing?previewFrame:editing;
    fmt(t,L"Кадр  %d / %d",f+1,anim.count);left(444,392,140,31,t,1,TEXT1);
    btn(FPREV,588,391,40,31,L"‹",0);btn(FNEXT,634,391,40,31,L"›",0);
    btn(PLAY,681,391,141,31,L"Размер в игре",1);
    for(int i=0;i<FRAMES;i++){
        int x=444+i*32;
        int on=i==f,has=i<anim.count;
        COLORREF c=on?MINT:has?(hot==FRAME+i?SOFT:blendColor(theme.accent,PANEL,42)):WELL;
        rect(x,431,26,22,5,c,c);
        if(has){area(FRAME+i,x,429,27,26);fmt(t,L"%d",i+1);mid(x,430,26,23,t,5,on?CANVAS:TEXT1);}
    }
    btn(FBLANK,444,464,130,34,L"Пустой",1);
    btn(FCOPY,582,464,120,34,L"Копия",0);
    btn(FDROP,710,464,112,34,L"Удалить",0);
}
static void appearance(void){
    preview();

    LPCWSTR names[]={L"Длина линий",L"Зазор",L"Толщина",L"Точка в центре",L"Обводка",L"Непрозрачность"};
    int art=cfg.shape==CUSTOM,cy=159;
    int basic=art?anim.base:baseIndex(cfg.shape);
    if(basic==RING+1)names[LEN]=L"Радиус";
    if(basic==baseIndex(CHEVRON))names[LEN]=L"Длина стрелки";
    if(basic==baseIndex(CHECKMARK))names[LEN]=L"Размер галочки";
    if(basic==DOT+1)names[THICK]=L"Диаметр";
    rect(426,90,414,424,14,PANEL,EDGE);
    btn(BASE,439,99,103,36,L"Новый",basic==0);
    for(int i=0;i<N(formsUI);i++){
        int kind=formsUI[i];
        shapeButton(SHAPE+kind,549+i*46,41,kind,basic==baseIndex(kind));
    }
    int choice=drawing;
    int single=drawing&&brushOnly;
    if(choice){
        area(ONLYBRUSH,439,cy-16,118,32);
        rect(439,cy-16,118,32,8,brushOnly?SUB:hot==ONLYBRUSH?EDGE:WELL,brushOnly?MINT:EDGE);
        rect(446,cy-7,14,14,3,brushOnly?MINT:PANEL,brushOnly?MINT:SOFT);
        if(brushOnly){line(449,cy,452,cy+3,2,CANVAS);line(452,cy+3,458,cy-4,2,CANVAS);}
        left(465,cy-16,91,32,L"Только кисть",0,brushOnly?MINT:TEXT1);
    }else left(441,cy-16,64,32,L"Цвет",0,SOFT);
    WCHAR hexLabel[12];fmt(hexLabel,L"#%02X%02X%02X",GetRValue(cfg.ink),GetGValue(cfg.ink),GetBValue(cfg.ink));
    if(choice&&single)btn(MAININK,562,cy-16,88,32,L"Основной",brush==1);
    else btn(CUSTOMCOLOR,choice?562:502,cy-16,choice?88:85,32,hexLabel,single&&brush==1);
    int found=0;
    for(int i=0;i<N(colors);i++){
        int x=choice?667+28*i:606+32*i,sel=single?brush==i+2:colors[i]==cfg.ink,half=choice?14:16;
        found|=colors[i]==cfg.ink;area(COLOR+i,x-half,cy-16,2*half,32);
        if(sel||hot==COLOR+i){circle(x,cy,half-1,sel?colors[i]:SOFT);circle(x,cy,half-3,PANEL);}
        circle(x,cy,choice?9:10,colors[i]);
    }
    if(!choice){
        area(CUSTOMCOLOR,783,cy-19,38,38);circle(802,cy,16,found?(hot==CUSTOMCOLOR?EDGE:WELL):cfg.ink);
        COLORREF plus=found?TEXT1:onColor(cfg.ink);
        line(795,cy,809,cy,2,plus);line(802,cy-7,802,cy+7,2,plus);
    }
    fill(442,182,379,1,EDGE);
    int ids[6],n=paramList(ids);
    for(int j=0;j<n;j++){
        int id=ids[j],y=drawing?196+j*26:208+j*40,val=cfg.v[id];
        left(446,y-18,135,36,names[id],0,art&&!anim.base&&id<BORDER?SOFT:TEXT1);
        area(SLIDE+id,SL-7,y-15,SW+15,30);
        int k=(val-lower[id])*SW/(upper[id]-lower[id]);
        rect(SL,y-2,SW,5,2,EDGE,EDGE);if(k)rect(SL,y-2,k,5,2,MINT,MINT);
        circle(SL+k,y,(hot==SLIDE+id||drag==SLIDE+id)?8:6,MINT);
        WCHAR s[16];fmt(s,id==ALPHA?L"%d%%":L"%d",val);
        area(LESS+id,729,y-15,26,30);area(MORE+id,800,y-15,26,30);
        mid(729,y-16,26,32,L"−",2,hot==LESS+id?MINT:SOFT);
        mid(753,y-16,48,32,s,1,TEXT1);
        mid(800,y-16,26,32,L"+",2,hot==MORE+id?MINT:SOFT);
    }
    if(!basic){
        int y=drawing?238:286;
        fill(445,y,375,1,EDGE);
        left(446,y+6,203,32,L"Цвет всего рисунка",1,TEXT1);
        btn(RECOLOR,662,y+5,158,33,L"Перекрасить",1);
        if(drawing){
            WCHAR b[14],l[14];fmt(b,L"%d px",brushWidth);fmt(l,L"%d px",lineWidth);
            left(445,284,64,37,L"Кисть",1,TEXT1);left(639,284,67,37,L"Линия",1,TEXT1);
            btn(BRUSHDOWN,508,287,30,31,L"−",0);mid(539,285,49,35,b,0,MINT);btn(BRUSHUP,589,287,30,31,L"+",0);
            btn(LINEWIDTHDOWN,710,287,30,31,L"−",0);mid(741,285,49,35,l,0,MINT);btn(LINEWIDTHUP,791,287,30,31,L"+",0);
        }else{
            left(446,342,375,30,L"Задайте единый цвет для всех кадров.",0,SOFT);
            left(446,374,375,30,L"Чтобы добавить основу, выберите форму сверху.",0,SOFT);
        }
    }
    if(drawing){
        if(basic&&n<6&&(art||!hasArt()))left(446,187+n*26,375,22,L"Основа видна на всех кадрах.",0,SOFT);
        if(art||!hasArt())artTools();
        else{
            fill(442,348,379,1,EDGE);
            WCHAR note[80];fmt(note,L"Сохранено кадров — %d    •    Размер ×%d",anim.count,anim.size);
            left(445,361,378,35,note,1,TEXT1);
            left(445,397,378,28,L"«Показать» вернёт их поверх выбранной основы.",0,SOFT);
        }
    }else{
        fill(443,434,379,1,EDGE);
        if(art){
            WCHAR summary[128];fmt(summary,L"Кадров — %d    •    Размер ×%d    •    %d кадр/с",anim.count,anim.size,anim.fps);
            left(444,440,375,32,summary,1,MINT);
            if(basic)btn(RECOLOR,444,474,376,30,L"Перекрасить весь прицел",1);
            else left(444,470,380,30,L"Прицел без готовой основы.",0,SOFT);
        }else{
            left(445,441,378,32,L"Размеры указаны в пикселях экрана.",1,TEXT1);
            left(445,470,378,28,L"Масштаб просмотра не влияет на размер в игре.",0,SOFT);
        }
    }
}

#include "game_info.h"
static WCHAR running[128][P];static int runCount;
static BOOL CALLBACK enumWindow(HWND w,LPARAM p){
    WCHAR path[P];DWORD cloak=0;
    if(!IsWindowVisible(w)||!GetWindowTextLengthW(w)||(GetWindowLongPtrW(w,GWL_EXSTYLE)&WS_EX_TOOLWINDOW))return TRUE;
    DwmGetWindowAttribute(w,DWMWA_CLOAKED,&cloak,sizeof(cloak));
    if(cloak||!imageName(w,path)||gameIndex(path)>=0||same(base(path),L"explorer.exe"))return TRUE;
    for(int i=0;i<runCount;i++)if(same(path,running[i]))return TRUE;
    windowNames[runCount][0]=0;GetWindowTextW(w,windowNames[runCount],128);
    copy(running[runCount],path);runCount++;return runCount<N(running);
}
static void listRunning(void){clearInfo();picker=1;scroll=runCount=0;EnumWindows(enumWindow,0);refresh();}
static void addGame(LPCWSTR path){
    if(cfg.count>=GAMES){warn(L"Список заполнен. Удалите одну из 64 игр.");return;}
    if(same(path,self)||same(base(path),L"explorer.exe")){warn(L"Выберите исполняемый файл игры.");return;}
    LPCWSTR ext=wcsrchr(path,L'.');
    if(!ext||!same(ext,L".exe")){warn(L"Выберите файл с расширением .exe.");return;}
    if(gameIndex(path)<0){
        aliases[cfg.count][0]=0;
        if(picker)for(int j=0;j<runCount;j++)if(same(path,running[j])){
            GameInfo *meta=gameInfo(5,path,windowNames[j]);
            if(same(meta->title,windowNames[j]))StringCchCopyNW(aliases[cfg.count],96,meta->title,95);
            break;
        }
        ZeroMemory(&ex.profiles[cfg.count],sizeof(Profile));copy(cfg.games[cfg.count],path);cfg.count++;change();}
    picker=0;scroll=gameIndex(path)/5*5;
    syncTarget();refresh();
}
static void browse(void){
    WCHAR path[P]={0};OPENFILENAMEW of={0};
    of.lStructSize=sizeof(of);of.hwndOwner=mainWin;of.lpstrFile=path;of.nMaxFile=N(path);
    of.lpstrTitle=L"Выберите EXE игры";of.lpstrFilter=L"Приложения (*.exe)\0*.exe\0";
    of.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR|OFN_DONTADDTORECENT|OFN_PATHMUSTEXIST;
    if(GetOpenFileNameW(&of))addGame(path);
}
static void games(void){
    int n=picker?runCount:cfg.count;
    left(26,90,360,36,picker?L"Открытые приложения":L"Мои игры",4,TEXT1);
    if(picker){
        btn(BACKLIST,548,89,129,38,L"Назад",0);btn(RELOAD,687,89,153,38,L"Обновить",1);
    }else{
        btn(RUNNING,457,89,203,38,L"Из запущенных",0);btn(BROWSE,670,89,170,38,L"Выбрать EXE",2);
    }
    left(26,138,815,28,picker?L"Выберите окно игры. Если её нет в списке, вернитесь назад и укажите EXE вручную.":
         L"Выберите EXE самой игры. Нажмите на название, чтобы изменить его.",1,SOFT);
    rect(24,181,816,310,14,PANEL,EDGE);
    if(!n){
        crossIcon(432,287,CROSS,MINT,PANEL);
        mid(30,311,804,38,picker?L"Нет доступных окон":L"Список пока пуст",3,TEXT1);
        mid(30,352,804,28,picker?L"Запустите игру и нажмите «Обновить».":L"Выберите EXE или добавьте игру из запущенных.",1,SOFT);
    }
    for(int i=0;i<5 && scroll+i<n;i++){
        int y=181+62*i;LPCWSTR path=picker?running[scroll+i]:cfg.games[scroll+i];
        if(i)fill(42,y,780,1,EDGE);
        int k=scroll+i;
        GameInfo *meta=gameInfo(i,path,picker?windowNames[k]:NULL);drawGameIcon(meta,44,y+13);
        LPCWSTR gameName=!picker&&aliases[k][0]?aliases[k]:meta->title;
        left(94,y+6,picker?580:382,25,gameName,2,hot==RENAMEGAME+i?MINT:TEXT1);
        if(picker)left(94,y+31,580,22,base(path),0,SOFT);
        else{
            area(RENAMEGAME+i,91,y+6,400,25);
            WCHAR line2[400];Profile *p=&ex.profiles[k];
            fmt(line2,L"%s   •   %s",base(path),p->slot?ex.items[p->slot-1].name:L"Основной");
            left(94,y+31,398,22,line2,5,SOFT);
            btn(PROFILE+i,508,y+14,175,34,L"Профиль игры",1);
        }
        btn(ROW+i,702,y+14,117,34,picker?L"Добавить":L"Убрать",picker?1:0);
    }
    if(n>5){
        WCHAR s[32];fmt(s,L"%d / %d",scroll/5+1,(n+4)/5);
        mid(650,497,80,32,s,0,SOFT);
        if(scroll)btn(PREV,736,497,48,32,L"‹",0);
        if(scroll+5<n)btn(NEXT,792,497,48,32,L"›",0);
    }
}
static LPCWSTR keyName(int k,WCHAR *buf){
    switch(k){
        case 0:return L"Не задано";case VK_LBUTTON:return L"ЛКМ";case VK_RBUTTON:return L"ПКМ";
        case VK_MBUTTON:return L"Колесо";case VK_XBUTTON1:return L"Мышь 4";case VK_XBUTTON2:return L"Мышь 5";
        case VK_LCONTROL:return L"Левый Ctrl";case VK_RCONTROL:return L"Правый Ctrl";
        case VK_LSHIFT:return L"Левый Shift";case VK_RSHIFT:return L"Правый Shift";
        case VK_LMENU:return L"Левый Alt";case VK_RMENU:return L"Правый Alt";
        case VK_HOME:return L"Home";case VK_END:return L"End";
        case VK_PRIOR:return L"Page Up";case VK_NEXT:return L"Page Down";
        case VK_INSERT:return L"Insert";case VK_DELETE:return L"Delete";
        case VK_UP:return L"↑";case VK_DOWN:return L"↓";case VK_LEFT:return L"←";case VK_RIGHT:return L"→";
        case VK_SNAPSHOT:return L"Print Screen";case VK_PAUSE:return L"Pause";case VK_CANCEL:return L"Break";
        case VK_CAPITAL:return L"Caps Lock";case VK_NUMLOCK:return L"Num Lock";case VK_SCROLL:return L"Scroll Lock";
        case VK_ESCAPE:return L"Esc";case VK_RETURN:return L"Enter";case NUM_ENTER:return L"Num Enter";
        case VK_LWIN:return L"Левый Win";case VK_RWIN:return L"Правый Win";case VK_APPS:return L"Меню";
        case VK_TAB:return L"Tab";case VK_SPACE:return L"Пробел";case VK_BACK:return L"Backspace";
        case VK_ADD:return L"Num +";case VK_SUBTRACT:return L"Num −";case VK_DIVIDE:return L"Num /";
        case VK_MULTIPLY:return L"Num *";case VK_DECIMAL:return L"Num .";case VK_SEPARATOR:return L"Num ,";
        case WHEEL_UP:return L"Колесо ↑";case WHEEL_DOWN:return L"Колесо ↓";
        case WHEEL_LEFT:return L"Колесо ←";case WHEEL_RIGHT:return L"Колесо →";
        case VK_MEDIA_PLAY_PAUSE:return L"Play / Pause";case VK_MEDIA_NEXT_TRACK:return L"Следующий трек";
        case VK_MEDIA_PREV_TRACK:return L"Предыдущий трек";case VK_MEDIA_STOP:return L"Стоп";
        case VK_VOLUME_UP:return L"Громкость +";case VK_VOLUME_DOWN:return L"Громкость −";case VK_VOLUME_MUTE:return L"Без звука";
        case VK_OEM_PLUS:return L"=";case VK_OEM_MINUS:return L"−";case VK_OEM_3:return L"` / Ё";
        case VK_OEM_COMMA:return L",";case VK_OEM_PERIOD:return L".";case VK_OEM_1:return L";";
        case VK_OEM_2:return L"/";case VK_OEM_4:return L"[";case VK_OEM_5:return L"\\";case VK_OEM_6:return L"]";case VK_OEM_7:return L"'";
    }
    if(k>=VK_F1&&k<=VK_F24){StringCchPrintfW(buf,64,L"F%d",1+k-VK_F1);return buf;}
    if(k>=VK_NUMPAD0&&k<=VK_NUMPAD9){StringCchPrintfW(buf,64,L"Num %d",k-VK_NUMPAD0);return buf;}
    if((k>='A'&&k<='Z')||(k>='0'&&k<='9')){buf[0]=(WCHAR)k;buf[1]=0;return buf;}
    UINT scan=MapVirtualKeyW(k,MAPVK_VK_TO_VSC_EX);
    if(!scan||!GetKeyNameTextW(((scan&255)<<16)|((scan&0xff00)?1<<24:0),buf,64))StringCchPrintfW(buf,64,L"VK %u",k);
    return buf;
}
static void formatKeys(KeyCombo c,WCHAR *out,size_t cap){
    out[0]=0;
    for(int i=0;i<KEYS&&c.key[i];i++){
        WCHAR name[64];
        if(i)StringCchCatW(out,cap,L" + ");
        StringCchCatW(out,cap,keyName(c.key[i],name));
    }
}
#define chordText(combo,buf) formatKeys(combo,buf,N(buf))
static void chordButton(int id,int x,int y,int w,int h,LPCWSTR title,int style){
    btn(id,x,y,w,h,L"",style);
    SIZE size;SelectObject(d,fonts[1]);GetTextExtentPoint32W(d,title,lstrlenW(title),&size);
    int f=size.cx<=px(w-10)?1:5;
    COLORREF color=style==2?onColor(hot==id?ACCENT_HOVER:theme.accent):style==1?MINT:TEXT1;
    if(f==5){
        SelectObject(d,fonts[5]);GetTextExtentPoint32W(d,title,lstrlenW(title),&size);
        if(size.cx>px(w-8)){
            RECT area={px(x+3),0,px(x+w-3),0};
            int flags=DT_CENTER|DT_WORDBREAK|DT_NOPREFIX;
            DrawTextW(d,title,-1,&area,flags|DT_CALCRECT);
            if(area.bottom<=px(h-1)&&area.right<=px(x+w-2)){
                area.top=px(y)+(px(h)-area.bottom)/2;area.bottom=px(y+h);area.right=px(x+w-3);
                SetTextColor(d,color);DrawTextW(d,title,-1,&area,flags);return;
            }
        }
    }
    mid(x+4,y,w-8,h,title,f,color);
}
static void keyButton(int i,int x,int y,int w,Bindings *b){
    int capture=binding==i+1;
    WCHAR title[200];chordText(capture?recorded:b->keys[i],title);
    BOOL filled=title[0]!=0;
    if(!filled)copy(title,capture?L"Нажмите кнопки…":L"+  Назначить");
    chordButton(CHORD+i,x,y,w-47,35,title,capture?2:filled?1:0);
    btn(RESETKEY+i,x+w-39,y,39,35,L"×",0);
}
static BOOL confirm(int id,LPCWSTR text);
#include "arcade_ui.h"
#include "style.h"
#include "settings.h"
#include "performance.h"
static void controls(void){
    int game=profile>=0;
    if(!game){
        if(extendedMode){
            btn(GENERAL,24,81,120,36,L"Общие",!arcadeSettings);
            btn(ABACK,152,81,179,36,L"Кнопки прицела",arcadeSettings==2);
            btn(AOPTIONS,339,81,189,36,L"Кнопки мини-игр",arcadeSettings==1);
            btn(THEMEPAGE,536,81,150,36,L"Оформление",arcadeSettings==3);
            btn(UPDATES,694,81,146,36,L"Обновление",arcadeSettings==4);
        }else{
            btn(GENERAL,24,81,166,36,L"Общие",!arcadeSettings);
            btn(ABACK,198,81,213,36,L"Кнопки прицела",arcadeSettings==2);
            btn(THEMEPAGE,419,81,206,36,L"Оформление",arcadeSettings==3);
            btn(UPDATES,633,81,207,36,L"Обновление",arcadeSettings==4);
        }
        if(offerVisible()&&arcadeSettings!=4)circle(826,93,4,MINT);
        if(arcadeSettings==5){meterPage();return;}
        if(arcadeSettings==4){updatePage();return;}
        if(arcadeSettings==3){styleView();return;}
        if(arcadeSettings==1&&extendedMode){arcadeSettingsView();return;}
        if(!arcadeSettings){generalPage();return;}
    }
    Bindings *b=bindingsFor(profile);
    if(game){
        btn(EXITPROFILE,24,85,110,36,L"← Игры",0);
        GameInfo *meta=gameInfo(5,cfg.games[profile],NULL);drawGameIcon(meta,151,84);
        left(198,82,635,41,aliases[profile][0]?aliases[profile]:meta->title,3,TEXT1);
        Profile *p=&ex.profiles[profile];
        rect(24,132,816,67,12,PANEL,EDGE);
        left(43,144,82,40,L"Прицел",1,SOFT);
        btn(CHOOSE,131,146,337,38,p->slot?ex.items[p->slot-1].name:L"Основной прицел  ▾",1);
        left(495,144,275,40,L"Свои кнопки и курсор",1,TEXT1);toggleSwitch(OWN,773,153,p->own);
        label(34,201,800,33,cfg.games[profile],5,SOFT,DT_PATH_ELLIPSIS);
        if(!p->own){
            rect(24,249,816,254,12,PANEL,EDGE);
            mid(40,290,784,40,L"Общее управление",3,TEXT1);
            mid(40,339,784,30,L"Кнопки и скрытие при появлении курсора берутся из раздела «Настройки».",1,SOFT);
            mid(40,371,784,30,L"Включите «Свои кнопки и курсор», чтобы задать их отдельно для этой игры.",1,SOFT);
            mid(40,441,784,28,L"На вкладке «Прицел» можно сохранить свой вариант в коллекцию.",0,MINT);return;
        }
    }
    int y=game?239:144;
    rect(24,y,403,242,14,PANEL,EDGE);
    left(44,y+10,360,29,L"Скрыть при удержании",2,TEXT1);
    for(int i=0;i<HOLDS;i++)keyButton(i,43,y+49+i*46,365,b);
    rect(440,y,400,242,14,PANEL,EDGE);
    left(460,y+10,363,29,L"Включить или выключить",2,TEXT1);
    keyButton(HOLDS,460,y+49,360,b);
    fill(459,y+104,360,1,EDGE);
    if(game){
        left(460,y+118,300,30,L"Скрывать при появлении курсора",1,TEXT1);
        toggleSwitch(HIDECURSOR,777,y+121,b->cursor);
        left(460,y+161,360,24,L"Срабатывает на системный курсор Windows.",0,SOFT);
        left(460,y+186,360,24,L"Игра может рисовать свой курсор отдельно.",0,SOFT);
    }else{
        left(460,y+122,360,30,L"Скрытие при появлении курсора",1,TEXT1);
        btn(GENERAL,460,y+165,360,40,L"Открыть общие настройки",1);
    }
    left(27,y+249,808,34,binding?L"Зажмите до 16 кнопок вместе и отпустите. Для отмены нажмите кнопку внизу.":
      L"Нажмите на поле и зажмите нужные кнопки вместе. Крестик рядом удаляет привязку.",0,binding?MINT:SOFT);
    if(game)return;

    left(27,445,808,30,L"Для разных игр можно настроить свои сочетания в разделе «Игры».",0,SOFT);
}
#include "collection.h"
static void thumb(const Sight *s,int cx,int cy){
    Sight old;snapshot(&old);applySight(s);raster();
    int r=1;
    for(int y=0;y<SIDE;y++)for(int x=0;x<SIDE;x++)if(mask[y][x]||rim[y][x])
        r=max(r,max(abs(x-SIDE/2),abs(y-SIDE/2)));
    int m=min(4,(int)(px(27)*100/(r+1))/100);
    double z=m?m:(double)px(27)/(r+1);
    rect(cx-33,cy-30,66,60,8,CANVAS,EDGE);
    for(int y=0;y<SIDE;y++)for(int x=0;x<SIDE;x++)if(mask[y][x]||rim[y][x]){
        int u=px(cx)+(int)((x-SIDE/2)*z),v=px(cy)+(int)((y-SIDE/2)*z);
        RECT rr={u,v,u+max(m,1),v+max(m,1)};
        SetDCBrushColor(d,blendColor(mask[y][x]?pigment(mask[y][x]):0,CANVAS,cfg.v[ALPHA]));
        FillRect(d,&rr,GetStockObject(DC_BRUSH));
    }
    applySight(&old);
}
static void library(void){
    libTop=clampi(libTop,0,maxTop());int n=itemCount();WCHAR title[64];fmt(title,L"Коллекция   %d / %d",n,SLOTS);
    left(25,84,310,45,title,3,TEXT1);
    btn(IMPORT,589,90,251,38,L"Вставить код из буфера",1);
    LPCWSTR hint=L"Нажмите на прицел для выбора, на имя для переименования. Тяните за миниатюру для перемещения.";
    if(hot>=ITEMWRITE&&hot<ITEMWRITE+4)hint=L"«Заменить» сохранит текущий прицел поверх этого образца во всех его профилях.";
    if(hot>=ITEMUSE&&hot<ITEMUSE+4)hint=L"«Редактор» откроет прицел. «Сохранить» обновит этот же образец для всех связанных игр.";
    if(hot>=ITEMCODE&&hot<ITEMCODE+4)hint=L"Код прицела и кадры попадут в буфер обмена. Передайте код другу или нажмите «Вставить код из буфера».";
    if(hot>=ITEMDEL&&hot<ITEMDEL+4)hint=L"Удалить прицел из коллекции. Перед удалением Mira X попросит подтверждение.";
    left(26,136,812,28,hint,0,SOFT);
    rect(24,177,816,320,14,PANEL,EDGE);
    if(!n){
        crossIcon(432,287,CROSS,MINT,PANEL);
        mid(35,315,792,35,L"Сохраните первый прицел",3,TEXT1);
        mid(35,357,792,23,L"Его можно назначить игре, изменить или отправить другу.",1,SOFT);
    }
    for(int j=0;j<4;j++){
        int id=itemAt(j);if(id<0)break;
        Item *it=&ex.items[id];int y=177+j*80;
        if(j)fill(42,y,780,1,EDGE);
        int chosen=selected==id+1;
        area(APPLY+j,30,y+3,784,74);
        if(chosen||hot==APPLY+j)rect(30,y+3,784,74,11,chosen?SUB:WELL,chosen?MINT:EDGE);
        for(int a=0;a<2;a++)for(int b=0;b<3;b++)circle(38+a*5,y+34+b*6,1,hot==APPLY+j?MINT:SOFT);
        thumb(&it->sight,85,y+40);
        SIZE titleSize={0};SelectObject(d,fonts[2]);
        GetTextExtentPoint32W(d,it->name,lstrlenW(it->name),&titleSize);
        int width=clampi(logical(titleSize.cx)+4,12,194),penX=126+width+8;
        BOOL renameHover=hot==ITEMNAME+j;
        area(ITEMNAME+j,122,y+9,width+32,34);
        left(126,y+12,width,28,it->name,2,chosen||renameHover?MINT:TEXT1);
        COLORREF pencil=renameHover?MINT:SOFT;
        line(penX,y+30,penX+9,y+21,3,pencil);
        line(penX+9,y+19,penX+12,y+22,2,pencil);
        fill(penX-2,y+31,2,2,pencil);
        if(renameHover)fill(126,y+37,width-3,1,MINT);
        int uses=0;for(int i=0;i<cfg.count;i++)uses+=ex.profiles[i].slot==id+1;
        WCHAR info[64];LPCWSTR names[]={L"Крест",L"Точка",L"Круг",L"Т-вид",L"Рисунок",L"Точка",L"Перекрестие",L"Галочка",L"Шеврон"};
        _Static_assert(N(names)==CHEVRON+1,"missing shape name");
        if(chosen)fmt(info,L"✓  Выбран   •   %s",names[it->sight.shape]);
        else fmt(info,L"%s   •   Назначений %d",names[it->sight.shape],uses);
        left(126,y+42,209,22,info,5,chosen?MINT:SOFT);
        btn(ITEMUSE+j,348,y+22,116,36,L"Редактор",chosen?4:3);
        btn(ITEMWRITE+j,470,y+22,114,36,L"Заменить",0);
        btn(ITEMCODE+j,590,y+22,167,36,L"Копировать код",0);
        btn(ITEMDEL+j,765,y+22,43,36,L"",0);
    }
    libraryBar();
}
static int nameSlot,nameKind,recolorAll;
// A one-color drawing from earlier versions may consist solely of palette pixels.
// A single swatch recolors those too. Keep distinct detail colors unless the
// user explicitly requests a uniform color in the picker.
static int inkKinds(void){
    if(cfg.shape!=CUSTOM)return 0;
    int mask=anim.base?2:0;
    for(int f=0;f<anim.count;f++){
        const BYTE *p=(BYTE*)gridAt(f);
        for(int i=0;i<GRID*GRID;i++)if(p[i]&&p[i]!=CUTOUT)mask|=1<<p[i];
    }
    return mask;
}
static void setMainColor(COLORREF next,int all){
    int kinds=inkKinds();
    int mono=kinds&&!(kinds&(kinds-1));
    int old=editing;
    if(all||(mono&&kinds>2)){
        for(int f=0;f<anim.count;f++){
            editing=f;
            BYTE *p=(BYTE*)gridAt(f);int saved=0;
            for(int i=0;i<GRID*GRID;i++)if(p[i]>1&&p[i]<CUTOUT){
                if(!saved){remember();saved=1;}
                p[i]=1;
            }
        }
        editing=old;resetSelection();
    }else if(kinds&&!(kinds&2)){
        tell(L"Несколько цветов. В HEX выберите «Весь прицел».");
    }
    cfg.ink=next;brush=1;change();
}
static Sight pending;
#define ACCEPT 250
#define CANCELNAME 251
 #include "color.h"
static void dialogPaint(void){

    if(nameKind==6){
        nh=0;rect(118,156,628,279,16,PANEL,MINT);
        left(145,176,565,35,L"Источник обновлений",3,TEXT1);
        left(145,218,575,26,L"Ссылка на GitHub или адрес проекта, например " MIRA_REPO,0,SOFT);
        rect(145,253,572,43,8,WELL,EDGE);
        left(145,309,570,28,L"Проверка подписи Mira X останется включённой.",0,SOFT);
        btn(SOURCERESET,145,366,191,40,L"По умолчанию",1);
        btn(CANCELNAME,400,366,148,40,L"Отмена",0);btn(ACCEPT,557,366,160,40,L"Сохранить",2);
        return;
    }
    if(nameKind==4){pickerPaint();return;}
    nh=0;
    rect(205,190,454,215,16,PANEL,MINT);
    left(229,211,408,30,nameKind==5?L"Название игры":nameKind==1?L"Название нового прицела":nameKind==2?L"Переименовать прицел":L"Сохранить прицел по коду",3,TEXT1);
    rect(229,259,405,43,8,WELL,EDGE);
    btn(CANCELNAME,331,339,134,40,L"Отмена",0);
    btn(ACCEPT,475,339,158,40,L"Сохранить",2);
}
enum {ALERTYES=320,ALERTNO};
static void dimWindow(void){
    HDC back=CreateCompatibleDC(d);
    if(!back)return;
    HBITMAP dot=CreateCompatibleBitmap(d,1,1);
    if(dot){
        HGDIOBJ old=SelectObject(back,dot);
        SetPixelV(back,0,0,RGB(4,7,12));
        BLENDFUNCTION blend={AC_SRC_OVER,0,161,0};
        GdiAlphaBlend(d,0,0,px(W),px(H),back,0,0,1,1,blend);
        SelectObject(back,old);DeleteObject(dot);
    }
    DeleteDC(back);
}
static void drawAlert(void){
    nh=0;
    int overlap=pendingId==ALLOWOVERLAP;
    int restart=pendingId>=LEVELDOWN;
    int rewrite=pendingId>=ITEMWRITE&&pendingId<ITEMWRITE+4;
    COLORREF accent=!pendingId||overlap||restart||rewrite?MINT:RED;
    rect(171,183,522,232,15,CANVAS,EDGE);
    rect(177,189,510,220,12,PANEL,EDGE);
    circle(218,228,15,accent);mid(203,212,30,31,L"!",3,CANVAS);
    left(246,209,409,38,pendingId?(overlap?L"Пересечение кнопок":restart?L"Новая партия":rewrite?L"Замена прицела":L"Подтвердите удаление"):wcschr(alert,L'\n')?L"Конфликт кнопок":L"Mira X",3,TEXT1);
    RECT r={px(205),px(259),px(658),px(340)};
    SelectObject(d,fonts[1]);SetTextColor(d,TEXT1);
    if(wcschr(alert,L'\n')){
        SelectObject(d,fonts[0]);
        LPCWSTR cur=alert;
        for(int i=0;i<4&&*cur;i++){
            LPCWSTR end=wcschr(cur,L'\n');r.top=px(257+21*i);r.bottom=px(278+21*i);
            DrawTextW(d,cur,end?(int)(end-cur):-1,&r,DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
            if(!end)break;cur=end+1;
        }
    }else DrawTextW(d,alert,-1,&r,DT_WORDBREAK|DT_NOPREFIX);
    if(pendingId)btn(ALERTNO,351,350,137,38,L"Отмена",!dialogFocus);
    int strong=hot==ALERTYES||dialogFocus||!pendingId;
    area(ALERTYES,499,350,158,38);rect(499,350,158,38,8,strong?accent:WELL,accent);
    mid(499,350,158,38,pendingId?(overlap?L"Сохранить":restart?L"Начать":rewrite?L"Заменить":L"Удалить"):L"Понятно",1,strong?onColor(accent):accent);
}
static LPCWSTR toolHint(int id){
    LPCWSTR hint=editorHint(id);if(hint)return hint;
    if(id==MINIMIZE)return L"Свернуть на панель задач.";
    if(id==CLOSEWIN)return L"Скрыть в трей. Для выхода откройте меню значка.";
    if(id==SAVESLOT)return L"Сохранить в этот же слот и обновить профили (Ctrl+S).";
    if(id==SHARE)return L"Код прицела со всеми кадрами попадёт в буфер обмена. Вставить его можно в «Коллекции».";
    if(id>=FRAME&&id<FRAME+FRAMES)return L"Перетащите кадр, чтобы изменить порядок.";
    if(id==PIVOT)return L"Выберите на сетке центр зеркальной кисти.";
    if(id==RECENTER)return L"Вернуть центр отражения в середину сетки.";
    if(id==DIAG||id==ANTI)return L"Отражать штрихи по выбранной диагонали.";
    if(id==MIRRORX||id==MIRRORY)return id==MIRRORX?L"Отражать штрихи слева направо.":L"Отражать штрихи сверху вниз.";
    if(id==ONION)return L"Показывать тень предыдущего кадра.";
    if(id==PING)return L"Воспроизводить кадры туда и обратно.";
    if((id==ROTATE||id==ROTLEFT)&&sel.w)return L"Повернуть выделенный фрагмент на 90°.";
    if(id==ROTATE||id==ROTLEFT)return id==ROTATE?L"Повернуть основу и кадр на 90° вправо.":L"Повернуть основу и кадр на 90° влево.";
    if(id==BASE)return L"Убрать готовую форму и рисовать на сетке.";
    if(id==ARTLAYER)return L"Показать или скрыть рисунок без удаления кадров.";
    if(id==VIEWMODE)return L"Посмотреть готовый прицел и настроить цвет.";
    if(id==DRAWMODE)return L"Рисовать поверх основы и менять кадры.";
    if(id==ONLYBRUSH)return L"Менять только цвет кисти для новых штрихов.";
    if(id==MAININK)return L"Рисовать основным цветом прицела.";
    if(drawing&&id>=COLOR&&id<COLOR+6)return brushOnly?L"Цвет кисти для новых штрихов.":L"Основной цвет прицела. Для всех цветов откройте HEX.";
    if(id==RECOLOR)return L"Один цвет для всех пикселей и кадров.";
    if(id==CUSTOMCOLOR)return L"Цвет по HEX и перекраска всего прицела.";
    if(cfg.shape==CUSTOM&&!anim.base&&id>=SLIDE&&id<SLIDE+BORDER)return L"Изменение включит основу «Крест».";
    return NULL;
}
static void bindPreview(void){
    if(*alert||nameBox)return;
    KeyCombo c={0};
    if(binding)c=recorded;
    else if(hot==OPENKEY)c=prefs.open;
    else if(hot>=CHORD&&hot<=CHORD+HOLDS)c=bindingsFor(profile)->keys[hot-CHORD];
    else if(hot>=APICK&&hot<APICK+AK)c=arcadeKey(hot-APICK);
    if(!binding&&!c.key[1])return;
    WCHAR full[KEYS*68];chordText(c,full);
    if(!*full)copy(full,L"Нажмите клавиши или кнопки мыши. Можно использовать колесо.");
    fill(20,542,W-40,53,CANVAS);
    RECT span={px(29),0,px(binding?672:833),0};
    SelectObject(d,fonts[0]);SetTextColor(d,MINT);
    DrawTextW(d,full,-1,&span,DT_WORDBREAK|DT_NOPREFIX|DT_CALCRECT);
    int h=span.bottom;span.right=px(binding?672:833);
    span.top=px(567)-h/2;if(span.top+h>px(590))span.top=px(590)-h;
    span.bottom=span.top+h;
    RECT bg=span;InflateRect(&bg,px(4),px(3));SetDCBrushColor(d,CANVAS);FillRect(d,&bg,GetStockObject(DC_BRUSH));
    DrawTextW(d,full,-1,&span,DT_WORDBREAK|DT_NOPREFIX);
    if(binding)btn(STOPBIND,686,550,154,36,L"Отмена",0);
}
static void drawUI(HDC dc){
    d=dc;int state=SaveDC(dc);nh=0;makeFonts();
    SelectObject(d,GetStockObject(DC_BRUSH));SelectObject(d,GetStockObject(DC_PEN));SetBkMode(d,TRANSPARENT);
    fill(0,0,W,H,CANVAS);header();
    if(page==0)appearance();else if(page==4)arcadeView();else if(page==3)library();else if(page==1&&profile<0)games();else controls();
    fill(24,539,816,1,EDGE);
    circle(33,568,4,saveError?RED:cfg.count&&cfg.enabled?MINT:SOFT);
    WCHAR status[140];
    if(saveError)copy(status,L"Не удалось сохранить настройки");
    else if(*notice)copy(status,notice);
    else if(!cfg.count)copy(status,L"Добавьте игру, чтобы увидеть прицел");
    else if(!cfg.enabled)copy(status,L"Прицел выключен");
    else fmt(status,L"Только в активной игре   •   В списке %d",cfg.count);
    int edit=!page&&canSaveSlot();
    if(edit&&!saveError&&!*notice)fmt(status,L"%s%s",selected==editSlot?L"":L"Правки · ",ex.items[editSlot-1].name);
    int statusWidth=edit?227:(page==2&&arcadeSettings==4)?390:page?432:376;
    left(48,549,statusWidth,38,status,0,saveError?RED:notice[0]||edit?MINT:SOFT);
    if(!page){
        btn(SHARE,edit?281:431,550,166,36,L"Копировать код",0);
        if(edit)btn(SAVESLOT,455,550,143,36,L"Сохранить",2);
        btn(SAVEAS,606,550,234,36,L"Сохранить в коллекцию",edit?0:2);
    }else if(!binding&&((page==2&&(arcadeSettings==1||arcadeSettings==2||!arcadeSettings))||(page==1&&profile>=0)))btn(AUDIT,583,550,257,36,L"Проверить конфликты",1);
    else if(page==2&&arcadeSettings==4)projectLinks();
    else label(492,549,348,38,L"Закрытие окна сворачивает Mira X в трей",0,SOFT,DT_RIGHT);
    if(page==2&&!binding&&!arcadeSettings)btn(PERFORMANCE,443,550,132,36,L"Нагрузка",0);
    bindPreview();
    if(*alert||nameBox)dimWindow();
    if(*alert)drawAlert();
    else if(nameBox)dialogPaint();
    else if(!page&&!drag&&toolHint(hot)&&!(*notice&&(hot==ROTATE||hot==ROTLEFT))){
        if(edit&&hot!=SHARE){
            rect(25,510,407,31,7,CANVAS,EDGE);left(33,510,393,31,toolHint(hot),0,MINT);
        }else if(hot==SHARE){
            rect(147,468,681,68,10,CANVAS,MINT);
            left(166,475,644,24,L"Скопирует код прицела со всеми кадрами в буфер обмена.",1,TEXT1);
            left(166,501,644,24,L"Чтобы открыть код, выберите «Коллекция» → «Вставить код из буфера».",0,MINT);
        }else{fill(24,546,402,43,CANVAS);left(28,549,398,38,toolHint(hot),0,MINT);}
    }
    RestoreDC(d,state);editorTimer();syncMiniTimer();syncMeter();
}
static int sameKeyCombo(KeyCombo a,KeyCombo b){
    int n=0;
    for(int i=0;i<KEYS;i++)n+=!!a.key[i]-!!b.key[i];
    if(n)return 0;
    for(int i=0;i<KEYS;i++){
        int j=0;while(j<KEYS&&a.key[i]!=b.key[j])j++;
        if(j==KEYS)return 0;
    }
    return 1;
}
static void bindKey(int vk){
    if(vk<=0||vk>=KEYLIMIT)return;
    for(int i=0;i<KEYS;i++){
        if(recorded.key[i]==vk)return;
        if(!recorded.key[i]){recorded.key[i]=(WORD)vk;refresh();return;}
    }
    stopBinding();tell(L"В одной привязке может быть до 16 кнопок");
}
#include "conflicts.h"
static void endName(int accept){
    if(!nameBox)return;

    if(nameKind==6){
        if(accept){
            WCHAR address[240];GetWindowTextW(nameBox,address,N(address));
            if(!useRepository(address)){warn(L"Укажите публичный проект в формате https://github.com/владелец/проект.");return;}
        }
    }else if(nameKind==4){
        if(accept){
            hexChanged();if(!hexOK){SetFocus(nameBox);SendMessageW(nameBox,EM_SETSEL,0,-1);return;}
            if(pickingAccent){theme.accent=draft;updateTheme();}else{brushOnly=0;setMainColor(draft,recolorAll);if(editMode<FILL_MODE||editMode==SELECT_MODE||editMode==SAMPLE_MODE){editMode=PEN_MODE;resetSelection();}change();}
        }
    }else if(accept&&nameKind==5){
        WCHAR value[96];GetWindowTextW(nameBox,value,N(value));int n=lstrlenW(value);
        while(n&&value[n-1]<=32)value[--n]=0;
        WCHAR *p=value;while(*p&&*p<=32)p++;
        copy(aliases[nameSlot],p);change();
    }else if(accept){
        WCHAR value[32];GetWindowTextW(nameBox,value,N(value));
        int len=lstrlenW(value);while(len&&value[len-1]<=32)value[--len]=0;
        WCHAR *p=value;while(*p&&*p<=32)p++;
        if(!*p){SetFocus(nameBox);return;}
        for(int i=0;i<SLOTS;i++)if(i!=nameSlot&&same(ex.items[i].name,p)){
            warn(L"Такое имя уже есть в коллекции.");SetFocus(nameBox);return;
        }
        copy(ex.items[nameSlot].name,p);
        if(nameKind!=2)ex.items[nameSlot].sight=pending;
        if(nameKind==1)editSlot=selected=nameSlot+1;
        int n=0;for(int i=0;i<nameSlot;i++)n+=!!ex.items[i].name[0];
        page=3;libTop=clampi(libTop,max(0,n-3),min(n,maxTop()));change();tell(L"Прицел сохранён в коллекции");
    }
    DestroyWindow(nameBox);nameBox=NULL;SetFocus(mainWin);refresh();
}
static void layoutName(void){
    if(!nameBox)return;
    makeFonts();
    SendMessageW(nameBox,WM_SETFONT,(WPARAM)fonts[2],TRUE);

    if(nameKind==6)MoveWindow(nameBox,px(157),px(262),px(548),px(26),TRUE);
    else if(nameKind==4)MoveWindow(nameBox,px(517),px(316),px(166),px(23),TRUE);
    else MoveWindow(nameBox,px(240),px(269),px(382),px(26),TRUE);
}
static void startColor(int accent){
    recolorAll=0;pickingAccent=accent;nameKind=4;fromRGB(pickerSource());
    nameBox=CreateWindowExW(0,L"EDIT",L"",WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,0,0,1,1,mainWin,NULL,inst,NULL);
    if(!nameBox)return;
    layoutName();SendMessageW(nameBox,EM_SETLIMITTEXT,31,0);writeHex();
    SetFocus(nameBox);SendMessageW(nameBox,EM_SETSEL,0,-1);
}
static void beginColor(void){startColor(0);}
static void beginName(int kind,int index){
    if(kind==6){
        nameKind=6;nameBox=CreateWindowExW(0,L"EDIT",repo,WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,0,0,1,1,mainWin,NULL,inst,NULL);
        if(nameBox){layoutName();SendMessageW(nameBox,EM_SETLIMITTEXT,220,0);SetFocus(nameBox);SendMessageW(nameBox,EM_SETSEL,0,-1);refresh();}
        return;
    }

    if(kind==5){
        nameKind=5;nameSlot=index;
        LPCWSTR title=aliases[index][0]?aliases[index]:gameInfo(5,cfg.games[index],NULL)->title;
        nameBox=CreateWindowExW(0,L"EDIT",title,WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,0,0,1,1,mainWin,NULL,inst,NULL);
        if(nameBox){layoutName();SendMessageW(nameBox,EM_SETLIMITTEXT,95,0);SetFocus(nameBox);SendMessageW(nameBox,EM_SETSEL,0,-1);refresh();}
        return;
    }
    if(kind!=2){
        for(index=0;index<SLOTS&&ex.items[index].name[0];index++){}
        if(index==SLOTS){warn(L"Коллекция заполнена. Освободите одно место.");return;}
        if(kind==1)snapshot(&pending);
        else if(!pasteCode(&pending)){warn(L"Сначала скопируйте код MIRA2-, MIRA3-, MIRA5-, MIRA6- или MIRA7- целиком. В буфере обмена нет подходящего кода.");return;}
    }
    nameKind=kind;nameSlot=index;
    WCHAR tmp[32];fmt(tmp,kind==3?L"Из кода %d":L"Прицел %d",index+1);
    nameBox=CreateWindowExW(0,L"EDIT",kind==2?ex.items[index].name:tmp,
        WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,0,0,1,1,mainWin,NULL,inst,NULL);
    if(!nameBox){warn(L"Не удалось открыть поле для названия.");return;}
    layoutName();SendMessageW(nameBox,EM_SETLIMITTEXT,31,0);
    SetFocus(nameBox);SendMessageW(nameBox,EM_SETSEL,0,-1);refresh();
}
static void chooseItem(void){
    Profile *p=&ex.profiles[profile];
    HMENU menu=CreatePopupMenu();
    AppendMenuW(menu,MF_STRING|(!p->slot?MF_CHECKED:0),1,L"Основной прицел");
    for(int i=0;i<SLOTS;i++)if(ex.items[i].name[0]){
        WCHAR escaped[66];int k=0;
        for(int j=0;ex.items[i].name[j];j++){
            WCHAR c=ex.items[i].name[j];escaped[k++]=c;if(c=='&')escaped[k++]=c;
        }
        escaped[k]=0;AppendMenuW(menu,MF_STRING|(p->slot==i+1?MF_CHECKED:0),i+2,escaped);
    }
    POINT pt={px(131),px(184)};ClientToScreen(mainWin,&pt);
    int id=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,pt.x,pt.y,0,mainWin,NULL);
    DestroyMenu(menu);
    if(id){p->slot=id-1;change();}
}
static BOOL confirm(int id,LPCWSTR text){
    if(approvedId==id)return TRUE;
    pendingId=id;warn(text);return FALSE;
}
static void itemClick(int id){
    int index=itemAt(id%10);if(index<0)return;
    Item *it=&ex.items[index];int cmd=id-id%10;
    if(cmd==ITEMCODE)copyCode(&it->sight);
    if(cmd==ITEMNAME)beginName(2,index);
    if(cmd==ITEMUSE||cmd==APPLY){
        applySight(&it->sight);
        if(cfg.shape!=CUSTOM){
            prevShape=cfg.shape;initAnim(&anim);anim.turn=it->sight.anim.turn;ZeroMemory(cfg.pixels,sizeof(Grid));
        }else prevShape=anim.base?baseShape(anim.base):CROSS;
        editing=previewFrame=0;setView(cmd==ITEMUSE);if(cfg.shape==CUSTOM)zoom=1;
        resetHistory();resetSelection();brushOnly=0;brush=1;editMode=0;editSlot=selected=index+1;
        if(cmd==ITEMUSE)page=0;
        change();tell(L"Основной прицел выбран");
    }
    if(cmd==ITEMWRITE&&confirm(id,L"Заменить этот образец текущим прицелом? Изменение применится во всех связанных играх.")){
        snapshot(&it->sight);editSlot=selected=index+1;change();tell(L"Прицел в коллекции заменён");
    }
    if(cmd==ITEMDEL&&confirm(id,L"Удалить прицел? Связанные игры перейдут на основной прицел.")){
        for(int i=0;i<cfg.count;i++)if(ex.profiles[i].slot==index+1)ex.profiles[i].slot=0;
        if(editSlot==index+1)editSlot=0;if(selected==index+1)selected=0;
        ZeroMemory(it,sizeof(*it));libTop=min(libTop,maxTop());change();
    }
}
static void slider(int id,int x){
    int i=id-SLIDE;
    if(cfg.shape==CUSTOM&&!anim.base&&i<BORDER)anim.base=1;
    cfg.v[i]=lower[i]+(clampi(x-SL,0,SW)*(upper[i]-lower[i])+SW/2)/SW;
    change();
}
static int paintValue,strokeButton;
static int cellBase(int x,int y);
static int erasedInk(int x,int y){return cellBase(x,y)?CUTOUT:0;}

static void stamp(int x,int y){
    if((unsigned)x<GRID&&(unsigned)y<GRID){
        int v=paintValue?paintValue:erasedInk(x,y);
        if(previewPatch)proposal[y][x]=(BYTE)v;else EDITGRID[y][x]=(BYTE)v;
    }
}
static void reflectPoint(int x,int y){
    int u=x-pivotX,v=y-pivotY;
    stamp(x,y);
    if(mirrorX)stamp(pivotX-u,y);
    if(mirrorY)stamp(x,pivotY-v);
    if(mirrorDiag)stamp(pivotX+v,pivotY+u);
    if(mirrorAnti)stamp(pivotX-v,pivotY-u);
    if((mirrorX&&mirrorY)||(mirrorDiag&&mirrorAnti))stamp(pivotX-u,pivotY-v);
    if((mirrorX||mirrorY)&&(mirrorDiag||mirrorAnti)){
        stamp(pivotX-u,y);stamp(x,pivotY-v);stamp(pivotX-u,pivotY-v);
        stamp(pivotX+v,pivotY+u);stamp(pivotX-v,pivotY-u);
        stamp(pivotX-v,pivotY+u);stamp(pivotX+v,pivotY-u);
    }
}
static void reflectPixel(int x,int y){
    int w=editMode==LINE_MODE||editMode==RECT_MODE?lineWidth:brushWidth;
    for(int j=0;j<w;j++)for(int i=0;i<w;i++)reflectPoint(x+i-w/2,y+j-w/2);
}
static void rotateFrame(int clockwise){
    Grid temp;
    for(int y=0;y<GRID;y++)for(int x=0;x<GRID;x++)
        temp[y][x]=clockwise?EDITGRID[GRID-1-x][y]:EDITGRID[x][GRID-1-y];
    int shape=cfg.shape==CUSTOM?baseShape(anim.base):cfg.shape;
    int samePixels=!memcmp(temp,EDITGRID,sizeof(temp));
    if(shape<0&&samePixels&&!hasArt()){tell(L"Сначала нарисуйте прицел или выберите основу");return;}
    remember();CopyMemory(EDITGRID,temp,sizeof(temp));
    int delta=clockwise?1:3;
    ACTIVE_UNDO.turns[historyPos-1]=(BYTE)delta;anim.turn=(BYTE)((anim.turn+delta)%4);
    change();WCHAR message[100];
    fmt(message,samePixels&&shape!=TEE&&shape!=CHECKMARK&&shape!=CHEVRON?
        L"Поворот %d° • Симметричная форма выглядит так же":L"Поворот %d° • %s",
        anim.turn*90,clockwise?L"90° вправо":L"90° влево");tell(message);
}
static void pixelLine(int x,int y){
    x=clampi((x-GX)/CELL,0,32);y=clampi((y-GY)/CELL,0,32);
    if(lastX<0){lastX=x;lastY=y;}
    int n=max(1,max(abs(x-lastX),abs(y-lastY)));
    for(int i=0;i<=n;i++){
        int xx=lastX+(x-lastX)*i/n,yy=lastY+(y-lastY)*i/n;
        reflectPixel(xx,yy);
    }
    lastX=x;lastY=y;change();
}
#include "pixel_edit.h"
static void tray(DWORD op);
static void hideMain(void){
#ifndef MIRA_TEST
    tray(NIM_MODIFY);
#endif
    if(!trayOK){warn(L"Значок недоступен. Нажмите Alt+F4 для выхода.");return;}
    endName(0);binding=picker=hot=scroll=drag=0;ReleaseCapture();save();
    motionTimer(7,0);miniTimer(0);ShowWindow(mainWin,SW_HIDE);syncMeter();freeFonts();clearInfo();if(!canPlay())releaseCanvas();syncTarget();
}
static void reorderFrame(int dst){
    if(dst==editing||(unsigned)dst>=anim.count)return;
    moveHistory(editing,dst);resetSelection();
    Grid temp;CopyMemory(temp,EDITGRID,sizeof(temp));
    int delta=dst>editing?1:-1;
    for(int i=editing;i!=dst;i+=delta)CopyMemory(*gridAt(i),*gridAt(i+delta),sizeof(Grid));
    editing=previewFrame=dst;CopyMemory(EDITGRID,temp,sizeof(temp));change();
}
static void frameAction(int id){
    if(id==SMALLER||id==BIGGER){
        anim.size=clampi(anim.size+(id==BIGGER?1:-1),1,4);change();
    }else if(id==SLOWER||id==FASTER){
        anim.fps=clampi(anim.fps+(id==FASTER?1:-1),1,16);change();
    }else if(id==PLAY){
        setView(!drawing);zoom=1;
    }else{
        int old=editing;setView(1);
        if(id>=FRAME&&id<FRAME+anim.count)editing=id-FRAME;
        if(id==FPREV||id==FNEXT)editing=(editing+anim.count+(id==FNEXT?1:-1))%anim.count;
        if(id==FBLANK||id==FCOPY){
            if(anim.count==FRAMES){tell(L"Доступно до 12 кадров");return;}
            moveHistory(anim.count,editing+1);histories[order[editing+1]].pos=histories[order[editing+1]].end=0;
            for(int j=anim.count;j>editing+1;j--)CopyMemory(*gridAt(j),*gridAt(j-1),sizeof(Grid));
            if(id==FCOPY)CopyMemory(*gridAt(editing+1),*gridAt(editing),sizeof(Grid));
            else ZeroMemory(*gridAt(editing+1),sizeof(Grid));
            anim.count++;editing++;change();
        }
        if(id==FDROP){
            if(anim.count==1){tell(L"Для одного кадра используйте «Очистить»");return;}
            if(!confirm(id,L"Удалить текущий кадр из анимации?"))return;
            moveHistory(editing,anim.count-1);
            for(int j=editing;j<anim.count-1;j++)CopyMemory(*gridAt(j),*gridAt(j+1),sizeof(Grid));
            anim.count--;ZeroMemory(*gridAt(anim.count),sizeof(Grid));
            editing=min(editing,anim.count-1);change();
        }
        if(old!=editing||id==FDROP)resetSelection();
        previewFrame=editing;
    }
    refresh();
}
static void action(int id,int key,int x,int y){
    if(*alert){
        if(key!=VK_LBUTTON||(id!=ALERTYES&&id!=ALERTNO))return;
        int target=pendingId;pendingId=hot=alert[0]=0;
        if(nameBox){ShowWindow(nameBox,SW_SHOW);SetFocus(nameBox);}
        if(id==ALERTYES&&target){approvedId=target;action(target,VK_LBUTTON,0,0);approvedId=0;}
        refresh();return;
    }
    if(nameBox){
        if(id==ACCEPT||id==CANCELNAME)endName(id==ACCEPT);
        else if(nameKind==4&&id==PAINTALL){recolorAll=!recolorAll;refresh();}
        else if(nameKind==6&&id==SOURCERESET){SetWindowTextW(nameBox,MIRA_REPO);SetFocus(nameBox);}
        else if(nameKind==4&&id>=TINT&&id<=OLDTINT){
            if(id!=OLDTINT){drag=id;SetCapture(mainWin);}
            moveColor(id,x,y);
        }
        return;
    }
    if(binding){if(id==STOPBIND&&key==VK_LBUTTON)stopBinding();else{bindKey(key);if(binding&&isMouseKey(key))SetCapture(mainWin);}return;}
    if(key!=VK_LBUTTON && !((id==GRIDID||id==AMINES)&&key==VK_RBUTTON))return;
    if(id==ADVANCED){
        extendedMode=!extendedMode;arcadeOn=FALSE;arcadeSettings=0;page=2;profile=-1;
        setView(0);ZeroMemory(localHeld,sizeof(localHeld));ZeroMemory(actHeld,sizeof(actHeld));
        hideBoard();releaseCanvas();if(mini){DestroyWindow(mini);mini=NULL;}change();if(active)setupInput();if(extendedMode)auditBindings(0);return;
    }
    if(id==ALLOWOVERLAP&&approvedId==id){commitBinding(proposedIndex,proposedProfile,proposedKeys);return;}
    if(id==AUDIT){auditBindings(1);return;}

    if(id==PERFORMANCE){arcadeSettings=5;hot=0;refresh();return;}
    if(id==UPDATES){arcadeSettings=4;hot=0;refresh();return;}
    if(id==SOURCEBTN&&!updateThread&&!installer){beginName(6,-1);return;}
    if(id==WEBSITEBTN){openUrl(MIRA_SITE);return;}
    if(id==GITHUBBTN){openGitHub(0);return;}
    if(id==UPDATEBTN){startUpdate(CHECK_NOW);return;}
    if(id==INSTALLBTN){startUpdate(INSTALL_NOW);return;}
    if(id==LATERBTN){snoozeUpdate();return;}
    if(id==NOTIFYBTN){options.manual^=1;planCheck();change();return;}
    if(id==NEWSBTN){openGitHub(1);return;}
    if(!extendedMode&&(id==TAB+4||(id>=AGAME&&id!=ABACK)))return;
    if(id>=AGAME){miniClick(id,key,x,y);if(id>=ACLEAR&&id<ACLEAR+AK)auditBindings(0);return;}
    if(id>=TAB&&id<=TAB+4){ZeroMemory(localHeld,sizeof(localHeld));arcadeSettings=0;page=id-TAB;pickingPivot=0;
        if(page!=1)clearInfo();
        if(page!=4&&!canPlay())releaseCanvas();
        profile=-1;picker=scroll=0;autoStart=readStart();}
    else if(id==VIEWMODE||id==DRAWMODE)setView(id==DRAWMODE);
    else if(id==ARTLAYER){
        if(cfg.shape==CUSTOM){
            if(!anim.base){tell(L"Сначала выберите основу для прицела");return;}
            cfg.shape=prevShape=baseShape(anim.base);playing=0;
        }else{attachArt();setView(drawing);}
        change();
    }
    else if(id==NEWART){
        if(!confirm(id,L"Удалить скрытый рисунок со всеми кадрами? Сохранённые в коллекции прицелы останутся."))return;
        initAnim(&anim);ZeroMemory(cfg.pixels,sizeof(Grid));editing=previewFrame=0;resetHistory();resetSelection();change();
    }
    else if(id>=FRAME&&id<FRAME+anim.count){
        frameAction(id);drag=id;SetCapture(mainWin);
    }
    else if(id>=SMALLER&&id<=FDROP){
        if(id!=PLAY&&id!=FDROP&&id!=FPREV&&id!=FNEXT)attachArt();
        frameAction(id);
    }
    else if(id==MINIMIZE){ShowWindow(mainWin,SW_MINIMIZE);return;}
    else if(id==CLOSEWIN){hideMain();return;}
    else if(id==POWER){cfg.enabled=!cfg.enabled;change();position();}
    else if((id>=SHAPE&&id<SHAPE+CUSTOM)||id==SHAPE+SOLIDPLUS||id==SHAPE+CHECKMARK||id==SHAPE+CHEVRON){
        int shape=id-SHAPE;
        if(cfg.shape==CUSTOM){
            for(int f=0;f<anim.count;f++){
                BYTE *p=(BYTE*)gridAt(f);
                for(int i=0;i<GRID*GRID;i++)if(p[i]==CUTOUT)p[i]=0;
            }
            anim.base=(BYTE)baseIndex(shape);
        }
        else cfg.shape=shape;
        if(shape!=prevShape||cfg.shape==CUSTOM){
            anim.turn=0;
            for(int j=0;j<FRAMES;j++){
                ZeroMemory(histories[j].turns,sizeof(histories[j].turns));
                ZeroMemory(histories[j].bases,sizeof(histories[j].bases));
            }
        }
        prevShape=shape;brushOnly=0;brush=1;change();
    }
    else if(id==BASE){
        attachArt();anim.base=0;brushOnly=0;setView(1);
        for(int i=0;i<FRAMES;i++)ZeroMemory(histories[i].bases,sizeof(histories[i].bases));
        change();
    }
    else if(id==ONLYBRUSH){
        brushOnly=!brushOnly;brush=1;
        tell(brushOnly?L"Палитра меняет только новые штрихи":L"Палитра меняет основу и основной цвет");
    }
    else if(id==MAININK)brush=1;
    else if(id>=COLOR&&id<COLOR+N(colors)){
        int single=drawing&&brushOnly;
        if(single)brush=id-COLOR+2;
        else setMainColor(colors[id-COLOR],0);
        if(drawing&&(editMode<FILL_MODE||editMode==SELECT_MODE||editMode==SAMPLE_MODE))chooseTool(PEN_MODE);
    }
    else if(id==CUSTOMCOLOR)beginColor();
    else if(id==RECOLOR){beginColor();recolorAll=1;refresh();}
    else if(id>=SLIDE&&id<SLIDE+PARAMS){drag=id;SetCapture(mainWin);slider(id,x);}
    else if((id>=LESS&&id<LESS+PARAMS)||(id>=MORE&&id<MORE+PARAMS)){
        int i=id%10;if(cfg.shape==CUSTOM&&!anim.base&&i<BORDER)anim.base=1;cfg.v[i]=clampi(cfg.v[i]+(id>=MORE?1:-1),lower[i],upper[i]);change();
    }
    else if(id>=ZOOM&&id<ZOOM+3)zoom=id==ZOOM?1:id==ZOOM+1?4:8;
    else if(id>=BACK&&id<BACK+3)bg=id-BACK;
    else if(id==GRIDID&&pickingPivot){pivotX=clampi((x-GX)/CELL,0,32);pivotY=clampi((y-GY)/CELL,0,32);pickingPivot=0;tell(L"Центр отражения изменён");}
    else if(id==GRIDID)startPixel(x,y,key);
    else if(id>=BRUSHDOWN&&id<=LINEWIDTHUP){
        int *size=id>=LINEWIDTHDOWN?&lineWidth:&brushWidth;
        *size=clampi(*size+((id==BRUSHUP||id==LINEWIDTHUP)?1:-1),1,9);
        dirty=1;SetTimer(mainWin,1,350,NULL);
    }
    else if(id==CLEAR){
        clearFrame();
    }
    else if(id==UNDO||id==REDO){resetSelection();stepHistory(id==UNDO?-1:1);change();}
    else if(id==COMPARE){
        if(!historyPos){tell(L"У этого кадра пока нет изменений");return;}
        drag=COMPARE;SetCapture(mainWin);
    }
    else if(id>=PARTCOPY&&id<=PARTALL)partAction(id);
    else if(id>=BUCKET&&id<=BOXTOOL)chooseTool(FILL_MODE+id-BUCKET);
    else if(id==MIRRORX)mirrorX=!mirrorX;
    else if(id==MIRRORY)mirrorY=!mirrorY;
    else if(id==ROTATE||id==ROTLEFT){if(sel.w)rotatePart(id==ROTATE);else rotateFrame(id==ROTATE);}
    else if(id==PIVOT){pickingPivot=!pickingPivot;if(pickingPivot)tell(L"Выберите центр на сетке. Esc отменяет выбор");}
    else if(id==RECENTER){pivotX=pivotY=16;pickingPivot=0;}
    else if(id==DIAG)mirrorDiag=!mirrorDiag;
    else if(id==ANTI)mirrorAnti=!mirrorAnti;
    else if(id==ONION){onion=!onion;if(anim.count==1&&onion)tell(L"Тень появится со второго кадра");}
    else if(id==PING){attachArt();anim.ping=!anim.ping;change();tell(anim.ping?L"Кадры идут туда и обратно":L"Кадры идут по кругу");}
    else if(id==SAVESLOT)saveSlot();
    else if(id==SAVEAS||id==IMPORT)beginName(id==IMPORT?3:1,-1);
    else if(id==SHARE){Sight s;snapshot(&s);copyCode(&s);}
    else if((id>=ITEMUSE&&id<=ITEMNAME+3)||(id>=APPLY&&id<APPLY+4))itemClick(id);
    else if(page==3&&(id==PREV||id==NEXT))scrollLibrary(id==NEXT?1:-1);
    else if(id>=RENAMEGAME&&id<RENAMEGAME+5&&scroll+id-RENAMEGAME<cfg.count)beginName(5,scroll+id-RENAMEGAME);
    else if(id>=PROFILE&&id<PROFILE+5&&scroll+id-PROFILE<cfg.count)profile=scroll+id-PROFILE;
    else if(id==EXITPROFILE)profile=-1;
    else if(id==CHOOSE&&profile>=0)chooseItem();
    else if(id==OWN&&profile>=0){
        Profile *p=&ex.profiles[profile];
        if(!p->initialized){p->bind=ex.global;p->initialized=1;}
        p->own=!p->own;change();auditBindings(0);
    }
    else if(id==GENERAL)arcadeSettings=0;
    else if(id==THEMEPAGE)arcadeSettings=3;
    else if(id==DARKMODE||id==LIGHTMODE){theme.light=id==LIGHTMODE;updateTheme();}
    else if(id>=SWATCH&&id<SWATCH+N(styleColors)){theme.accent=styleColors[id-SWATCH];updateTheme();}
    else if(id==ACCENTPICK)startColor(1);
    else if(id==RESETSTYLE){theme.light=0;theme.accent=DEFAULT_ACCENT;updateTheme();}
    else if(id==OPENKEY){beginBinding(30);}
    else if(id==OPENRESET){clearOpen();ZeroMemory(&prefs.open,sizeof(KeyCombo));change();}
    else if(id==HIDECURSOR){Bindings *b=bindingsFor(profile);b->cursor=!b->cursor;change();}
    else if(id>=CHORD&&id<=CHORD+HOLDS){beginBinding(id-CHORD+1);}
    else if(id>=RESETKEY&&id<=RESETKEY+HOLDS){ZeroMemory(&bindingsFor(profile)->keys[id-RESETKEY],sizeof(KeyCombo));change();}
    else if(id==ERASE||id==PENCIL)chooseTool(id==ERASE?RUB_MODE:PEN_MODE);
    else if(id==SELECTGAMES){page=1;picker=scroll=0;}
    else if(id==RUNNING||id==RELOAD)listRunning();
    else if(id==BACKLIST)picker=scroll=0;
    else if(id==BROWSE)browse();
    else if(id==PREV)scroll=max(0,scroll-5);
    else if(id==NEXT&&scroll+5<(picker?runCount:cfg.count))scroll+=5;
    else if(id>=ROW&&id<ROW+5){
        int i=scroll+id-ROW;
        if(picker){if(i<runCount)addGame(running[i]);}
        else if(i<cfg.count){
            if(!confirm(id,L"Убрать игру из списка и удалить её профиль? Файлы игры останутся на компьютере."))return;
            cfg.count--;if(i<cfg.count)MoveMemory(cfg.games[i],cfg.games[i+1],(cfg.count-i)*sizeof(cfg.games[0]));
            if(i<cfg.count)MoveMemory(aliases[i],aliases[i+1],(cfg.count-i)*sizeof(aliases[0]));
            ZeroMemory(aliases[cfg.count],sizeof(aliases[0]));
            if(i<cfg.count)MoveMemory(ex.profiles+i,ex.profiles+i+1,(cfg.count-i)*sizeof(Profile));
            ZeroMemory(ex.profiles+cfg.count,sizeof(Profile));
            ZeroMemory(cfg.games[cfg.count],sizeof(cfg.games[0]));
            if(scroll>=cfg.count)scroll=max(0,scroll-5);
            change();deactivate();syncTarget();
        }
    }
    else if(id==AUTORUN)startup();
    else if(id==STARTTRAY){cfg.hidden=!cfg.hidden;change();}
    hot=0;refresh();
}

static void setScale(HMONITOR monitor,UINT dpi,int x,int y,int center){
    MONITORINFO mi={.cbSize=sizeof(mi)};GetMonitorInfoW(monitor,&mi);RECT r=mi.rcWork;
    double fitX=(r.right-r.left-12)/(double)W,fitY=(r.bottom-r.top-12)/(double)H;
    scale=min(dpi/96.,min(fitX,fitY));if(nameBox)SendMessageW(nameBox,WM_SETFONT,(WPARAM)GetStockObject(DEFAULT_GUI_FONT),FALSE);
    freeFonts();layoutName();
    if(center){x=(r.left+r.right-px(W))/2;y=(r.top+r.bottom-px(H))/2;}
    SetWindowPos(mainWin,NULL,clampi(x,r.left,r.right-px(W)),clampi(y,r.top,r.bottom-px(H)),px(W),px(H),SWP_NOZORDER|SWP_NOACTIVATE);
    refresh();
}
static void showMain(void){
    if(!IsWindowVisible(mainWin)){
        POINT pt;GetCursorPos(&pt);HMONITOR mon=MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST);
        setScale(mon,GetDpiForWindow(mainWin),0,0,1);
    }
    autoStart=readStart();ShowWindow(mainWin,IsIconic(mainWin)?SW_RESTORE:SW_SHOW);SetForegroundWindow(mainWin);refresh();
}
static void tray(DWORD op){
    NOTIFYICONDATAW ni={0};ni.cbSize=sizeof(ni);ni.hWnd=mainWin;ni.uID=1;ni.uFlags=NIF_ICON|NIF_TIP|NIF_MESSAGE;
    ni.hIcon=icon;ni.uCallbackMessage=WM_TRAY;
    copy(ni.szTip,L"Mira X 6.5 • Настройки прицела");
    if(op==NIM_DELETE){
        KillTimer(mainWin,4);Shell_NotifyIconW(op,&ni);trayOK=FALSE;return;
    }
    trayOK=Shell_NotifyIconW(op,&ni);
    if(!trayOK)trayOK=Shell_NotifyIconW(op==NIM_MODIFY?NIM_ADD:NIM_MODIFY,&ni);
    // Explorer can discard icons without broadcasting TaskbarCreated.
    SetTimer(mainWin,4,trayOK?60000:3000,NULL);
}
static void trayMenu(void){
    POINT pt;GetCursorPos(&pt);SetForegroundWindow(mainWin);
    HMENU menu=CreatePopupMenu();
    AppendMenuW(menu,MF_STRING,1,L"Открыть Mira X");
    AppendMenuW(menu,MF_STRING|(cfg.enabled?MF_CHECKED:0),2,L"Прицел включён");
    AppendMenuW(menu,MF_SEPARATOR,0,NULL);
    AppendMenuW(menu,MF_STRING,3,L"Выход");
    SetMenuDefaultItem(menu,1,FALSE);
    int id=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,mainWin,NULL);
    DestroyMenu(menu);PostMessageW(mainWin,WM_NULL,0,0);
    if(id==1)showMain();
    else if(id==2){cfg.enabled=!cfg.enabled;change();position();}
    else if(id==3)PostMessageW(mainWin,WM_COMMAND,3,0);
}
static LRESULT CALLBACK overlayProc(HWND w,UINT m,WPARAM wp,LPARAM lp){
    if(m==WM_NCHITTEST)return HTTRANSPARENT;
    if(m==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
    return DefWindowProcW(w,m,wp,lp);
}
static LRESULT CALLBACK wnd(HWND w,UINT m,WPARAM wp,LPARAM lp){
    if(m==trayRestart&&trayRestart){tray(NIM_ADD);SetTimer(w,4,3000,NULL);return 0;}
    switch(m){
    case WM_CTLCOLOREDIT:
        SetTextColor((HDC)wp,TEXT1);SetBkColor((HDC)wp,WELL);SetDCBrushColor((HDC)wp,WELL);return (LRESULT)GetStockObject(DC_BRUSH);
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{
        PAINTSTRUCT ps;HDC dc=BeginPaint(w,&ps);
        if(IsWindowVisible(w)&&!IsIconic(w)){
            HDC mem=CreateCompatibleDC(dc);
            HBITMAP bmp=CreateCompatibleBitmap(dc,px(W),px(H));HGDIOBJ old=SelectObject(mem,bmp);
            drawUI(mem);BitBlt(dc,0,0,px(W),px(H),mem,0,0,SRCCOPY);
            SelectObject(mem,old);DeleteObject(bmp);DeleteDC(mem);
        }
        EndPaint(w,&ps);return 0;
    }
    case WM_DPICHANGED:{
        RECT *r=(RECT*)lp;setScale(MonitorFromRect(r,MONITOR_DEFAULTTONEAREST),HIWORD(wp),r->left,r->top,0);return 0;
    }
    case WM_DWMCOMPOSITIONCHANGED:
    case WM_DISPLAYCHANGE:
        settleRetries=8;deactivate();layerReady=FALSE;
        if(IsWindowVisible(w)&&!IsIconic(w))setScale(MonitorFromWindow(w,MONITOR_DEFAULTTONEAREST),GetDpiForWindow(w),0,0,1);
        syncTarget();return 0;
    case WM_SETCURSOR:
        if(LOWORD(lp)==HTCLIENT){SetCursor(LoadCursorW(NULL,hot==GRIDID?IDC_CROSS:hot?IDC_HAND:IDC_ARROW));return TRUE;}
        break;
    case WM_MOUSEMOVE:{
        int x=logical(GET_X_LPARAM(lp)),y=logical(GET_Y_LPARAM(lp));int t=hit(x,y);
        if(mx<0){TRACKMOUSEEVENT e={sizeof(e),TME_LEAVE,w,0};TrackMouseEvent(&e);}
        if(drag==LIBMOVE||drag==LIBSCROLL)libraryPointer(x,y);
        else if(drag>=FRAME&&drag<FRAME+FRAMES){
            if(t>=FRAME&&t<FRAME+anim.count)reorderFrame(t-FRAME);
        }else if(drag==GRIDID){
            if(cellX(x)!=lastX||cellY(y)!=lastY){if(gesture)toolDrag(x,y);else pixelLine(x,y);}
        }else if(drag==TINT||drag==SATVAL)moveColor(drag,x,y);else if(drag>=AGAME)moveMini(drag,x,y);else if(drag&&drag!=COMPARE)slider(drag,x);
        if(t!=hot||(t==GRIDID&&((x-GX)/CELL!=(mx-GX)/CELL||(y-GY)/CELL!=(my-GY)/CELL)))refresh();
        mx=x;my=y;hot=t;return 0;
    }
    case WM_MOUSELEAVE:mx=-1;hot=0;refresh();return 0;
    case WM_LBUTTONUP:case WM_RBUTTONUP:case WM_MBUTTONUP:case WM_XBUTTONUP:
        if(binding&&GetCapture()==mainWin)ReleaseCapture();
        if(binding)finishBinding(m==WM_LBUTTONUP?VK_LBUTTON:m==WM_RBUTTONUP?VK_RBUTTON:m==WM_MBUTTONUP?VK_MBUTTON:
            GET_XBUTTON_WPARAM(wp)==XBUTTON1?VK_XBUTTON1:VK_XBUTTON2);
        if(drag==LIBMOVE||drag==LIBSCROLL){
            if(m!=WM_LBUTTONUP)return TRUE;
            int x=logical(GET_X_LPARAM(lp)),y=logical(GET_Y_LPARAM(lp));
            libraryPointer(x,y);
            int moved=libMoved,was=drag;stopLibraryDrag();drag=0;ReleaseCapture();
            if(was==LIBMOVE&&x>=24&&x<840&&y>=125&&y<538){
                if(moved)moveEntry(libraryStart,libraryDrop);
                else itemClick(APPLY+libraryStart-libTop);
            }
            refresh();return TRUE;
        }
        if(drag){
            if(drag==GRIDID&&((strokeButton==VK_RBUTTON&&m!=WM_RBUTTONUP)||(strokeButton==VK_LBUTTON&&m!=WM_LBUTTONUP)))return TRUE;
            if(gesture){toolDrag(logical(GET_X_LPARAM(lp)),logical(GET_Y_LPARAM(lp)));endGesture(1);}
            else if(drag==GRIDID){
                int x=logical(GET_X_LPARAM(lp)),y=logical(GET_Y_LPARAM(lp));
                if(lastX!=cellX(x)||lastY!=cellY(y))pixelLine(x,y);
            }
            drag=0;ReleaseCapture();refresh();
        }return TRUE;
    case WM_CAPTURECHANGED:stopLibraryDrag();endGesture(0);drag=0;refresh();return 0;
    case WM_LBUTTONDOWN:case WM_RBUTTONDOWN:case WM_MBUTTONDOWN:case WM_XBUTTONDOWN:{
        int x=logical(GET_X_LPARAM(lp)),y=logical(GET_Y_LPARAM(lp));int id=hit(x,y);
        if(drag&&!binding)return TRUE;
        if(page==3&&!nameBox&&!*alert&&!binding&&m==WM_LBUTTONDOWN&&(id==LIBSCROLL||(id>=APPLY&&id<APPLY+4))){
            if(id==LIBSCROLL||itemAt(id-APPLY)>=0)libraryGrab(id,x,y);
            return TRUE;
        }
        if(!id&&m==WM_LBUTTONDOWN&&!binding&&!nameBox&&!*alert&&y<70){
            SendMessageW(w,WM_NCLBUTTONDOWN,HTCAPTION,GetMessagePos());return 0;
        }
        int vk=m==WM_LBUTTONDOWN?VK_LBUTTON:m==WM_RBUTTONDOWN?VK_RBUTTON:m==WM_MBUTTONDOWN?VK_MBUTTON:
            GET_XBUTTON_WPARAM(wp)==XBUTTON1?VK_XBUTTON1:VK_XBUTTON2;
        action(id,vk,x,y);return TRUE;
    }
    case WM_MOUSEHWHEEL:case WM_MOUSEWHEEL:
        if(binding){int k=wheelKey(m==WM_MOUSEHWHEEL,GET_WHEEL_DELTA_WPARAM(wp));bindKey(k);finishBinding(k);return 0;}
        if(m==WM_MOUSEHWHEEL)return 0;
        if(page==3&&!nameBox&&!*alert){
            if(drag==LIBSCROLL||(drag==LIBMOVE&&!libMoved))return 0;
            libDelta+=GET_WHEEL_DELTA_WPARAM(wp);
            if(abs(libDelta)>=WHEEL_DELTA){scrollLibrary(-libDelta/WHEEL_DELTA);libDelta%=WHEEL_DELTA;}
            if(drag==LIBMOVE)libraryPointer(mx,my);
            return 0;
        }
        if(page==1&&profile<0&&!nameBox)action(GET_WHEEL_DELTA_WPARAM(wp)>0?PREV:NEXT,VK_LBUTTON,0,0);
        return 0;
    case WM_SYSKEYDOWN:case WM_KEYDOWN:case WM_KEYUP:case WM_SYSKEYUP:
        if(*alert){
            if(m==WM_KEYDOWN&&!(lp&(1LL<<30))){
                if(wp==VK_ESCAPE||wp==VK_RETURN)action(wp==VK_RETURN&&(!pendingId||dialogFocus)?ALERTYES:ALERTNO,1,0,0);
                if(wp==VK_TAB||wp==VK_LEFT||wp==VK_RIGHT){dialogFocus=!dialogFocus;refresh();}
            }
            return 0;
        }
        if(binding){
            if(!(rawMask&1)){
                int vk=physicalKey((int)wp,(lp>>16)&255,!!(lp&(1<<24)),0);
                if(m==WM_KEYUP||m==WM_SYSKEYUP){if(vk==VK_SNAPSHOT)bindKey(vk);finishBinding(vk);}else bindKey(vk);
            }
            return 0;
        }
        if(extendedMode&&page==4&&!nameBox&&m!=WM_SYSKEYDOWN&&m!=WM_SYSKEYUP){
            for(int i=A_LEFT;i<AK;i++)if(standard[i]==(int)wp){
                localHeld[i]=(BYTE)(m==WM_KEYDOWN);
                if(m==WM_KEYDOWN&&(!(lp&(1LL<<30))||(ao.type==MINES&&i<=A_DOWN))){
                    gameAction(i);refresh();
                }
                return 0;
            }
        }
        if(m==WM_KEYUP||m==WM_SYSKEYUP)break;
        if(nameBox){if(wp==VK_ESCAPE||wp==VK_RETURN)endName(wp==VK_RETURN);return 0;}
        if(drag==LIBMOVE||drag==LIBSCROLL){if(wp==VK_ESCAPE)ReleaseCapture();return 0;}
        if(!page&&wp=='S'&&down(VK_CONTROL)&&!drag&&canSaveSlot()){saveSlot();return 0;}
        if(!page&&drawing&&!pickingPivot&&(cfg.shape==CUSTOM||!hasArt())&&m==WM_KEYDOWN&&toolShortcut((int)wp,down(VK_CONTROL)))return 0;
        if(wp==VK_ESCAPE){if(pickingPivot){pickingPivot=0;refresh();}else if(profile>=0){profile=-1;refresh();}else if(picker){picker=scroll=0;refresh();}else hideMain();return 0;}
        
        break;
    case WM_ACTIVATE:
        if(mainWin){if(LOWORD(wp)==WA_INACTIVE){motionTimer(7,0);KillTimer(w,10);measuring=0;}else refresh();}
        if(LOWORD(wp)==WA_INACTIVE&&mainWin){ZeroMemory(localHeld,sizeof(localHeld));if(binding)stopBinding();refresh();if(IsWindowVisible(w)&&!IsIconic(w)){save();}}
        break;
    case WM_INPUT:rawInput((HRAWINPUT)lp);break;
    case WM_SYNC:if(active||GetForegroundWindow())settleRetries=4;syncTarget();return 0;
    case WM_TIMER:
        if(wp==15){if(drag==LIBMOVE&&libMoved){scrollLibrary(edgeStep);libraryPointer(mx,my);}return 0;}
        if(wp==14){KillTimer(mainWin,14);notifyUpdate();return 0;}
        if(wp==13){autoCheck();return 0;}
        if(wp==12){KillTimer(mainWin,12);syncTarget();return 0;}
        if(wp==11){cleanupTick();return 0;}
        if(wp==9){updateTick();return 0;}
        if(wp==10&&measuring){syncMeter();if(measuring){measure();refresh();}}
        if(wp==8&&extendedMode)arcadeTick();
        if(wp==6&&liveMs&&active&&active==GetForegroundWindow()&&IsWindowVisible(overlay)){
            if(liveShape==CUSTOM)liveFrame=nextFrame(liveFrame,liveFrames,livePing,&liveDir);
            renderLive();position();
        }
        if(wp==7&&editMs){
            editorTimer();
            if(editMs){
                previewFrame=nextFrame(previewFrame,anim.count,anim.ping,&previewDir);
                refresh();
            }
        }
        if(wp==1)save();
        if(wp==2&&active){
            syncTarget();
            if(active)reconcile();
        }
        if(wp==5){KillTimer(w,5);notice[0]=0;refresh();}
        if(wp==3)syncTarget();
        if(wp==4)tray(NIM_MODIFY);
        return 0;
    case WM_TRAY:
        if(lp==NIN_BALLOONUSERCLICK){if(!binding&&!nameBox&&!*alert){page=2;profile=-1;arcadeSettings=4;hot=0;}showMain();return 0;}
        if(lp==WM_LBUTTONUP||lp==NIN_KEYSELECT)showMain();else if(lp==WM_RBUTTONUP)trayMenu();
        return 0;
    
    case WM_REOPEN:showMain();return 0;
    case WM_COMMAND:
        if(nameBox&&(HWND)lp==nameBox&&HIWORD(wp)==EN_CHANGE)hexChanged();
        if(wp==3&&!lp){if(updateThread){save();if(!dirty)InterlockedExchange(&abortUpdate,1);else warn(L"Не удалось сохранить настройки.");return 0;}save();if(!dirty)DestroyWindow(w);else warn(L"Не удалось сохранить настройки. Проверьте свободное место перед выходом.");}return 0;
    case WM_SIZE:
        if(mainWin&&wp==SIZE_MINIMIZED){save();motionTimer(7,0);syncMiniTimer();syncMeter();}
        else if(mainWin)refresh();
        break;
    case WM_POWERBROADCAST:
        if(wp==PBT_APMRESUMEAUTOMATIC)SetTimer(w,4,2000,NULL);
        return TRUE;
    case WM_CLOSE:if(*alert){action(ALERTNO,1,0,0);return 0;}
        if(trayOK)hideMain();else SendMessageW(w,WM_COMMAND,3,0);
        return 0;
    case WM_QUERYENDSESSION:save();return TRUE;
    case WM_DESTROY:
        binding=0;clearOpen();save();if(focusHook)UnhookWinEvent(focusHook);
        deactivate();tray(NIM_DELETE);freeFonts();clearInfo();DestroyWindow(overlay);DestroyWindow(mini);releaseCanvas();PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(w,m,wp,lp);
}
static BOOL windowsInit(void){
    icon=LoadIconW(inst,MAKEINTRESOURCEW(1));
    WNDCLASSW cls={0};cls.hInstance=inst;cls.lpfnWndProc=wnd;cls.hIcon=icon;
    cls.lpszClassName=L"MiraSettings_v1";cls.hCursor=LoadCursorW(NULL,IDC_ARROW);
    if(!RegisterClassW(&cls))return FALSE;
    cls.lpszClassName=L"MiraSight_v1";cls.lpfnWndProc=overlayProc;
    if(!RegisterClassW(&cls))return FALSE;
    mainWin=CreateWindowExW(WS_EX_APPWINDOW,L"MiraSettings_v1",L"Mira X",WS_POPUP|WS_MINIMIZEBOX|WS_SYSMENU|WS_CLIPCHILDREN,0,0,W,H,NULL,NULL,inst,NULL);
    overlay=CreateWindowExW(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TOPMOST,
        L"MiraSight_v1",L"",WS_POPUP,0,0,SIDE,SIDE,NULL,NULL,inst,NULL);
    if(!mainWin||!overlay)return FALSE;
    SendMessageW(mainWin,WM_SETICON,ICON_BIG,(LPARAM)icon);
    SendMessageW(mainWin,WM_SETICON,ICON_SMALL,(LPARAM)icon);
    int round=2,night=!theme.light;DwmSetWindowAttribute(mainWin,33,&round,sizeof(round));DwmSetWindowAttribute(mainWin,20,&night,sizeof(night));
    return TRUE;
}
#ifndef MIRA_TEST
int WINAPI wWinMain(HINSTANCE h,HINSTANCE prev,LPWSTR args,int cmd){
    inst=h;srand(GetTickCount());
    BOOL silent= same(args,L"--tray");
    HANDLE mutex=CreateMutexW(NULL,FALSE,L"Local\\MiraCrosshair_v1");
    if(mutex&&GetLastError()==ERROR_ALREADY_EXISTS){
        HWND w=FindWindowW(L"MiraSettings_v1",NULL);
        if(w&&!silent){DWORD pid=0;GetWindowThreadProcessId(w,&pid);AllowSetForegroundWindow(pid);PostMessageW(w,WM_REOPEN,0,0);}
        return 0;
    }
    WCHAR dir[P];
    if(FAILED(SHGetFolderPathW(NULL,CSIDL_LOCAL_APPDATA|CSIDL_FLAG_CREATE,NULL,0,dir)))return 1;
    StringCchCatW(dir,N(dir),L"\\MiraCrosshair");CreateDirectoryW(dir,NULL);
    fmt(legacy,L"%s\\settings.bin",dir);fmt(v2file,L"%s\\mira2.bin",dir);fmt(v3file,L"%s\\mira3.bin",dir);fmt(v4file,L"%s\\mira4.bin",dir);fmt(v5file,L"%s\\mira5.bin",dir);fmt(v6file,L"%s\\mira6.bin",dir);fmt(v61file,L"%s\\mira61.bin",dir);fmt(file,L"%s\\mira64.bin",dir);fmt(tempfile,L"%s\\save.tmp",dir);
    if(GetModuleFileNameW(NULL,self,P)>=P)return 1;
    fmt(command,L"\"%s\" --tray",self);
    loadConfig();
    if(!windowsInit())return 2;
    if(prefs.open.key[0])registerOpen(prefs.open);
    if(dirty)save();
    trayRestart=RegisterWindowMessageW(L"TaskbarCreated");tray(NIM_ADD);
    focusHook=SetWinEventHook(EVENT_SYSTEM_FOREGROUND,EVENT_SYSTEM_FOREGROUND,NULL,eventProc,0,0,WINEVENT_OUTOFCONTEXT);
    if(!focusHook)SetTimer(mainWin,3,200,NULL);
    if(!wcsncmp(args,L"--updated ",10)){afterUpdate(args+10);page=2;arcadeSettings=4;copy(updateMsg,L"Обновление успешно установлено.");showMain();}
    else if(!silent&&!cfg.hidden)showMain();
    planCheck();
    syncTarget();
    MSG msg;
    while(GetMessageW(&msg,NULL,0,0)>0){
        if(!*alert&&nameBox&&msg.hwnd==nameBox&&msg.message==WM_KEYDOWN&&(msg.wParam==VK_RETURN||msg.wParam==VK_ESCAPE)){
            endName(msg.wParam==VK_RETURN);continue;
        }
        TranslateMessage(&msg);DispatchMessageW(&msg);
    }
    if(mutex)CloseHandle(mutex);return 0;
}
#endif
