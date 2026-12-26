#include <bcrypt.h>
#include <winhttp.h>
#include "release_key.h"
#define RELEASE_MAJOR 6
#define RELEASE_MINOR 5
#define MIRA_SITE L"https://pushe4kagg-debug.github.io/Mira-X/"
#define MIRA_REPO L"pushe4kagg-debug/Mira-X"
#define UPDATE_LIMIT (16u*1024*1024)
static struct {DWORD advanced,manual,checked,snoozed;} options;
static WCHAR v6file[P];
#define extendedMode options.advanced
#define SOURCE_LEN 144
static WCHAR repo[SOURCE_LEN]=MIRA_REPO;
static int normalizeSource(LPCWSTR input,WCHAR *out){
    while(*input==' '||*input=='\t')input++;
    const WCHAR prefix[]=L"https://github.com/";
    if(!_wcsnicmp(input,prefix,N(prefix)-1))input+=N(prefix)-1;
    size_t n=wcslen(input);
    while(n&&(input[n-1]==' '||input[n-1]=='\t'))n--;
    if(n&&input[n-1]=='/')n--;
    if(n>4&&!_wcsnicmp(input+n-4,L".git",4))n-=4;
    if(!n||n>=SOURCE_LEN)return 0;
    int slash=-1;
    for(int i=0;i<(int)n;i++){
        WCHAR c=input[i];
        if(c=='/'){
            if(slash>=0||i==0||i>39||input[i-1]=='-')return 0;
            slash=i;continue;
        }
        if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||(c=='-'&&i))continue;
        if(slash>=0&&(c=='_'||c=='.'))continue;
        return 0;
    }
    if(slash<0||n<=slash+1||n>slash+101)return 0;
    if((n==slash+2&&input[slash+1]=='.')||(n==slash+3&&input[slash+1]=='.'&&input[slash+2]=='.'))return 0;
    return SUCCEEDED(StringCchCopyNW(out,SOURCE_LEN,input,n));
}
static BOOL optionsIO(HANDLE f,int wr){
    WCHAR legacyRepo[144]={0};
    BYTE tag=0x64,editor[3]={(BYTE)brushWidth,(BYTE)lineWidth,(BYTE)editSlot};
    if(wr&&!same(repo,MIRA_REPO))copy(legacyRepo,repo);
    if(!blockIO(f,&options.advanced,4,wr)||extendedMode>1||
       !blockIO(f,legacyRepo,sizeof(legacyRepo),wr))return FALSE;
    if(wr){
        return blockIO(f,&tag,1,1)&&blockIO(f,&options.manual,12,1)&&blockIO(f,editor,3,1);
    }
    DWORD actual=0;
    if(!ReadFile(f,&tag,1,&actual,NULL))return FALSE;
    if(!actual||tag==0x62){
        options.manual=actual&&!legacyRepo[0];
        options.checked=options.snoozed=0;
        return TRUE;
    }
    if((tag!=0x63&&tag!=0x64)||!blockIO(f,&options.manual,12,0)||options.manual>1)return FALSE;
    if(tag==0x64){
        if(!blockIO(f,editor,3,0))return FALSE;
        brushWidth=clampi(editor[0],1,9);lineWidth=clampi(editor[1],1,9);
        editSlot=editor[2]<=SLOTS?editor[2]:0;
        WCHAR clean[SOURCE_LEN];
        if(!legacyRepo[SOURCE_LEN-1]&&normalizeSource(legacyRepo,clean))copy(repo,clean);
    }
    return TRUE;
}
typedef struct {BYTE magic[4];DWORD major,minor,size;BYTE digest[32],sig[64];} Manifest;
_Static_assert(sizeof(Manifest)==112,"manifest format");
static BOOL sha256(void *data,DWORD size,BYTE *out){
    BCRYPT_ALG_HANDLE alg=NULL;
    if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,NULL,0)<0)return FALSE;
    NTSTATUS st=BCryptHash(alg,NULL,0,data,size,out,32);
    BCryptCloseAlgorithmProvider(alg,0);return st>=0;
}
static BOOL authentic(Manifest *m){
    BYTE hash[32];
    if(memcmp(m->magic,"MXU1",4)||m->size<1024||m->size>UPDATE_LIMIT||
       m->major>65535||m->minor>65535||!sha256(m,48,hash))return FALSE;
    BCRYPT_ALG_HANDLE alg=NULL;BCRYPT_KEY_HANDLE pub=NULL;
    if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_ECDSA_P256_ALGORITHM,NULL,0)<0)return FALSE;
    BOOL ok=BCryptImportKeyPair(alg,NULL,BCRYPT_ECCPUBLIC_BLOB,&pub,(PUCHAR)releaseKey,sizeof(releaseKey),0)>=0&&
        BCryptVerifySignature(pub,NULL,hash,32,m->sig,64,0)>=0;
    if(pub)BCryptDestroyKey(pub);
    BCryptCloseAlgorithmProvider(alg,0);return ok;
}
static BOOL newer(const Manifest *m){
    return m->major>RELEASE_MAJOR||(m->major==RELEASE_MAJOR&&m->minor>RELEASE_MINOR);
}
static BOOL checkSetup(Manifest *m,BYTE *bytes,DWORD size){
    BYTE hash[32];
    return size==m->size&&sha256(bytes,size,hash)&&!memcmp(hash,m->digest,32);
}
enum {UP_CURRENT=1,UP_MISSING,UP_BAD,UP_DOWNLOAD,UP_WRITE,UP_READY,UP_LAUNCH,UP_INSTALL,UP_SETUP,UP_NEW,UP_CANCEL};
static HANDLE updateThread,installer;
static WCHAR setupPath[P],updateMsg[164];
static int updateError;
static volatile LONG abortUpdate;
// Load the HTTP stack only on request. HTTPS-only redirects are required for GitHub assets.
static int getAsset(LPCWSTR url,BYTE *dst,DWORD size,DWORD *used){
    HMODULE net=LoadLibraryExW(L"winhttp.dll",NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(!net)return UP_DOWNLOAD;
    HINTERNET session=NULL,site=NULL,q=NULL;
    int result=UP_DOWNLOAD;
#define API(fn) __typeof__(&WinHttp##fn) fn=(__typeof__(&WinHttp##fn))GetProcAddress(net,"WinHttp" #fn);if(!fn)goto done
    API(CloseHandle); API(Open); API(SetTimeouts); API(Connect); API(OpenRequest); API(SetOption);
    API(SendRequest); API(ReceiveResponse); API(QueryHeaders); API(ReadData);
#undef API

    session=Open(L"MiraX/6.5",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,NULL,NULL,0);
    if(!session||!SetTimeouts(session,6000,8000,10000,15000))goto done;
    site=Connect(session,L"github.com",INTERNET_DEFAULT_HTTPS_PORT,0);
    if(!site)goto done;
    q=OpenRequest(site,L"GET",url,NULL,NULL,NULL,WINHTTP_FLAG_SECURE|WINHTTP_FLAG_REFRESH);
    DWORD redirect=WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP,disable=WINHTTP_DISABLE_COOKIES|WINHTTP_DISABLE_AUTHENTICATION;
    if(!q||!SetOption(q,WINHTTP_OPTION_REDIRECT_POLICY,&redirect,sizeof(redirect))||
       !SetOption(q,WINHTTP_OPTION_DISABLE_FEATURE,&disable,sizeof(disable))||
       !SendRequest(q,NULL,0,NULL,0,0,0)||!ReceiveResponse(q,NULL))goto done;
    DWORD status=0,len=sizeof(status);
    if(!QueryHeaders(q,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,NULL,&status,&len,NULL))goto done;
    if(status==404){result=UP_MISSING;goto done;}
    if(status!=200)goto done;
    DWORD pos=0,got=0;BYTE tail;
    ULONGLONG until=GetTickCount64()+90000;
    while(!abortUpdate&&GetTickCount64()<until){
        if(!ReadData(q,pos<size?dst+pos:&tail,pos<size?min(65536u,size-pos):1,&got))goto done;
        if(!got||pos==size){result=!got&&(pos==size||(used&&pos))?0:UP_BAD;if(used)*used=pos;break;}
        pos+=got;
    }
done:
    if(q)CloseHandle(q);
    if(site)CloseHandle(site);
    if(session)CloseHandle(session);
    FreeLibrary(net);
    return abortUpdate?UP_CANCEL:result;
}
static int installedCopy(void){
    WCHAR path[P];DWORD n=sizeof(path);
    return RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\MiraCrosshair",
        L"DisplayIcon",RRF_RT_REG_SZ,NULL,path,&n)==ERROR_SUCCESS&&same(path,self);
}

static HANDLE lockedSetup;
static void discardSetup(void){
    if(lockedSetup){CloseHandle(lockedSetup);lockedSetup=NULL;}
    if(*setupPath){DeleteFileW(setupPath);*setupPath=0;}
}
static BOOL stageSetup(Manifest *m,BYTE *data){
    WCHAR dir[P];DWORD n=GetTempPathW(N(dir),dir);
    if(!n||n>=N(dir)-64)return FALSE;
    BYTE nonce[16];
    if(BCryptGenRandom(NULL,nonce,sizeof(nonce),BCRYPT_USE_SYSTEM_PREFERRED_RNG)<0)return FALSE;
    WCHAR hex[33];for(int i=0;i<16;i++)StringCchPrintfW(hex+i*2,3,L"%02X",nonce[i]);
    fmt(setupPath,L"%sMiraX-%s.exe",dir,hex);
    HANDLE f=CreateFileW(setupPath,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(f==INVALID_HANDLE_VALUE){*setupPath=0;return FALSE;}
    DWORD bytes=0;
    BOOL ok=WriteFile(f,data,m->size,&bytes,NULL)&&bytes==m->size;CloseHandle(f);
    if(ok){
        f=CreateFileW(setupPath,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,NULL);
        if(f!=INVALID_HANDLE_VALUE){
            lockedSetup=f;
            LARGE_INTEGER size;
            if(GetFileSizeEx(f,&size)&&size.QuadPart==m->size&&ReadFile(f,data,m->size,&bytes,NULL)&&checkSetup(m,data,bytes))return TRUE;
        }
    }
    discardSetup();return FALSE;
}
enum {CHECK_NOW,INSTALL_NOW,CHECK_AUTO};
typedef struct {WCHAR line[4][112];} Notes;
typedef struct {Manifest version; Notes notes;} Offer;
static Offer offered,pendingOffer;
static int job,available,canInstall;
static int offerVisible(void){return available;}
static BOOL readNotes(Notes *out,const BYTE *data,int n){
    WCHAR text[1600];Notes clean={0};
    if(n<=0||n>sizeof(text)/sizeof(WCHAR)-1)return FALSE;
    int len=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,(LPCSTR)data,n,text,N(text)-1);
    if(!len)return FALSE;
    int row=0,col=0;
    for(int i=0;i<len;i++){
        WCHAR c=text[i];
        if((!i&&c==0xfeff)||c=='\r')continue;
        if(c=='\n'){if(col){row++;col=0;}continue;}
        if(c<' '||c==127||(c>=0x200b&&c<=0x200f)||(c>=0x2028&&c<=0x202e)||(c>=0x2060&&c<=0x206f)||(c>=0xd800&&c<=0xdfff)||row>=4||col>=N(clean.line[0])-1)return FALSE;
        clean.line[row][col++]=c;
    }
    if(!clean.line[0][0])return FALSE;
    *out=clean;return TRUE;
}
static void releasePath(WCHAR *out,const Manifest *m,LPCWSTR asset){
    StringCchPrintfW(out,288,L"/%s/releases/download/v%lu.%lu/%s",repo,m->major,m->minor,asset);
}
static DWORD WINAPI fetchUpdate(void *unused){
    WCHAR path[288];
    if(job!=INSTALL_NOW){
        ZeroMemory(&pendingOffer,sizeof(pendingOffer));
        Manifest *m=&pendingOffer.version;
        fmt(path,L"/%s/releases/latest/download/MiraX-update.bin",repo);
        int err=getAsset(path,(BYTE*)m,sizeof(*m),NULL);
        if(err)return err;
        if(!authentic(m))return UP_BAD;
        if(!newer(m))return UP_CURRENT;
        BYTE data[1536];DWORD used=0;
        releasePath(path,m,L"MiraX-news.txt");
        if(!getAsset(path,data,sizeof(data),&used))readNotes(&pendingOffer.notes,data,used);
        return UP_NEW;
    }
    // Download exactly the version the user reviewed, even if latest changed.
    Manifest *m=&offered.version;
    if(!newer(m)||!authentic(m)||!installedCopy())return UP_BAD;
    BYTE *data=malloc(m->size);
    if(!data)return UP_WRITE;
    releasePath(path,m,L"MiraX-Setup.exe");
    int err=getAsset(path,data,m->size,NULL);
    if(!err&&!checkSetup(m,data,m->size))err=UP_BAD;
    if(!err&&!stageSetup(m,data))err=UP_WRITE;
    free(data);return err?err:UP_READY;
}
// Only accept the random filename generated by stageSetup. Never take a directory from the command line.
static WCHAR cleanupPath[P];
static int cleanupTries;
static BOOL stagedName(LPCWSTR s){
    if(wcslen(s)!=42||wcsncmp(s,L"MiraX-",6)||wcscmp(s+38,L".exe"))return FALSE;
    for(int i=6;i<38;i++)if(!wcschr(L"0123456789ABCDEF",s[i]))return FALSE;
    return TRUE;
}
static void cleanupTick(void){
    if(!cleanupTries)return;
    if(DeleteFileW(cleanupPath)||GetLastError()!=ERROR_SHARING_VIOLATION||!--cleanupTries){
        KillTimer(mainWin,11);cleanupTries=0;
    }
}
static void afterUpdate(LPCWSTR name){
    if(!stagedName(name)||!installedCopy())return;
    WCHAR dir[P];DWORD n=GetTempPathW(N(dir),dir);
    if(!n||n>N(dir)-64)return;
    fmt(cleanupPath,L"%s%s",dir,name);
    cleanupTries=10;SetTimer(mainWin,11,500,NULL);
}
static DWORD nowSeconds(void){
    FILETIME ft;GetSystemTimeAsFileTime(&ft);
    return (DWORD)((((ULONGLONG)ft.dwHighDateTime<<32)|ft.dwLowDateTime)/10000000-11644473600ULL);
}
static DWORD versionId(void){return (offered.version.major<<16)|offered.version.minor;}
static void openUrl(LPCWSTR url){
    if((INT_PTR)ShellExecuteW(mainWin,L"open",url,NULL,NULL,SW_SHOWNORMAL)<=32)warn(L"Не удалось открыть браузер.");
}
static void openGitHub(int which){
    WCHAR url[320];fmt(url,L"https://github.com/%s/issues",repo);
    if(which&&available){
        Manifest *m=&offered.version;
        if(which==2){
            WCHAR path[288];releasePath(path,m,L"MiraX-Setup.exe");
            fmt(url,L"https://github.com%s",path);
        }else fmt(url,L"https://github.com/%s/releases/tag/v%lu.%lu",repo,m->major,m->minor);
    }
    openUrl(url);
}
static void planCheck(void){
    KillTimer(mainWin,13);
    if(options.manual)return;
    DWORD elapsed=nowSeconds()-options.checked;
    SetTimer(mainWin,13,elapsed>=86400?20000:(86400-elapsed)*1000,NULL);
}
static int useRepository(LPCWSTR address){
    if(updateThread||installer)return 0;
    WCHAR clean[SOURCE_LEN];
    if(!normalizeSource(address,clean))return 0;
    if(!same(repo,clean)){
        copy(repo,clean);KillTimer(mainWin,14);
        available=canInstall=updateError=0;options.snoozed=options.checked=0;
        ZeroMemory(&offered,sizeof(offered));ZeroMemory(&pendingOffer,sizeof(pendingOffer));
        copy(updateMsg,L"Источник изменён. Проверьте обновления.");
        dirty=1;save();planCheck();
    }
    return 1;
}
static void snoozeUpdate(void){
    if(updateThread||installer||!available)return;
    options.snoozed=versionId();available=0;updateError=0;
    copy(updateMsg,L"Отложено. Чтобы вернуться к установке, проверьте обновления.");
    dirty=1;SetTimer(mainWin,1,350,NULL);refresh();
}
static void startUpdate(int mode){
    if(updateThread||installer)return;
    if(mode==INSTALL_NOW){
        if(!available)return;
        if(!canInstall){openGitHub(2);return;}
    }
    job=mode;abortUpdate=0;updateError=0;
    copy(updateMsg,mode==INSTALL_NOW?L"Загружаем и проверяем установщик…":L"Проверяем наличие обновлений…");
    updateThread=CreateThread(NULL,0,fetchUpdate,NULL,0,NULL);
    if(updateThread)SetTimer(mainWin,9,180,NULL);
    else{copy(updateMsg,L"Не удалось начать проверку.");updateError=1;}
    refresh();
}
static void autoCheck(void){
    KillTimer(mainWin,13);
    if(options.manual)return;
    if(updateThread||installer||active||nameBox){SetTimer(mainWin,13,60000,NULL);return;}
    startUpdate(CHECK_AUTO);
    if(!updateThread)SetTimer(mainWin,13,3600000,NULL);
}
static void notifyUpdate(void){
    if(!trayOK||options.manual||!available)return;
    if(active){SetTimer(mainWin,14,60000,NULL);return;}
    NOTIFYICONDATAW ni={0};ni.cbSize=sizeof(ni);ni.hWnd=mainWin;ni.uID=1;
    ni.uFlags=NIF_INFO|NIF_REALTIME;ni.dwInfoFlags=NIIF_INFO|NIIF_RESPECT_QUIET_TIME|NIIF_NOSOUND;
    fmt(ni.szInfoTitle,L"Доступна Mira X %lu.%lu",offered.version.major,offered.version.minor);
    copy(ni.szInfo,L"Нажмите, чтобы узнать, что нового, и выбрать время установки.");
    Shell_NotifyIconW(NIM_MODIFY,&ni);
}
static void checkedResult(DWORD result){
    if(result==UP_CURRENT||result==UP_NEW){
        options.checked=nowSeconds();dirty=1;SetTimer(mainWin,1,350,NULL);planCheck();
        DWORD old=available?versionId():0;
        offered=pendingOffer;
        available=result==UP_NEW;
        canInstall=available&&installedCopy();
        if(job==CHECK_AUTO&&available){
            if(options.snoozed==versionId())available=0;
            else if(old!=versionId())notifyUpdate();
        }
    }else if(job==CHECK_AUTO&&!options.manual)SetTimer(mainWin,13,3600000,NULL);
}
static void updateTick(void){
    HANDLE h=installer?installer:updateThread;
    if(!h||WaitForSingleObject(h,0)!=WAIT_OBJECT_0)return;
    DWORD result=0;
    if(installer){CloseHandle(installer);installer=NULL;result=UP_SETUP;}
    else{GetExitCodeThread(h,&result);CloseHandle(updateThread);updateThread=NULL;}
    KillTimer(mainWin,9);
    if(abortUpdate){discardSetup();save();if(!dirty)DestroyWindow(mainWin);else warn(L"Не удалось сохранить настройки.");return;}
    if(result==UP_READY){
        save();
        if(nameBox||dirty||!installedCopy()||!lockedSetup){discardSetup();result=UP_LAUNCH;}
        else{
            WCHAR cmd[P+40];fmt(cmd,L"\"%s\" /S /MIRAUPDATE",setupPath);
            STARTUPINFOW si={.cb=sizeof(si)};PROCESS_INFORMATION pi={0};
            if(CreateProcessW(setupPath,cmd,NULL,NULL,FALSE,0,NULL,NULL,&si,&pi)){
                CloseHandle(pi.hThread);installer=pi.hProcess;
                CloseHandle(lockedSetup);lockedSetup=NULL;
                SetTimer(mainWin,9,300,NULL);result=UP_INSTALL;
            }else{discardSetup();result=UP_LAUNCH;}
        }
    }
    if(job!=INSTALL_NOW){
        if(job==CHECK_AUTO&&options.manual){updateMsg[0]=0;refresh();return;}
        checkedResult(result);
    }
    updateError=result!=UP_CURRENT&&result!=UP_INSTALL&&result!=UP_NEW;
    switch(result){
    case UP_CURRENT:copy(updateMsg,L"Установлена актуальная версия.");break;
    case UP_NEW:
        if(!available)copy(updateMsg,L"Вы отложили это обновление.");
        else copy(updateMsg,canInstall?L"При установке Mira X сохранит настройки и перезапустится.":L"Переносная версия. Скачайте и запустите установщик вручную.");
        break;
    case UP_INSTALL:copy(updateMsg,L"Подпись проверена. Перезапускаем Mira X…");break;
    case UP_MISSING:copy(updateMsg,L"Выпуск не найден. Проверьте адрес источника.");break;
    case UP_BAD:copy(updateMsg,L"Файл повреждён или подпись неверна. Установка отменена.");break;
    case UP_WRITE:copy(updateMsg,L"Не удалось записать установщик во временную папку.");break;
    case UP_LAUNCH:copy(updateMsg,L"Завершите редактирование и проверьте установку Mira X.");break;
    case UP_SETUP:discardSetup();copy(updateMsg,L"Установщик прервал обновление. Повторите вручную.");break;
    default:copy(updateMsg,L"Нет связи с GitHub. Проверьте сеть и повторите попытку.");break;
    }
    refresh();
}
