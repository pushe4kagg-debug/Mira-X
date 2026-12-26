#include <psapi.h>
static int measuring,loadTenths;
static SIZE_T resident;
static ULONGLONG prevTick,prevCpu;
static ULONGLONG timeValue(FILETIME ft){return (ULONGLONG)ft.dwHighDateTime<<32|ft.dwLowDateTime;}
static void measure(void){
    PROCESS_MEMORY_COUNTERS pm={.cb=sizeof(pm)};
    HANDLE proc=GetCurrentProcess();FILETIME start,end,k,u;
    if(GetProcessMemoryInfo(proc,&pm,sizeof(pm)))resident=pm.WorkingSetSize;
    ULONGLONG now=GetTickCount64();
    if(GetProcessTimes(proc,&start,&end,&k,&u)){
        ULONGLONG sum=timeValue(k)+timeValue(u);
        if(prevTick&&now>prevTick){
            DWORD cores=max(1,GetActiveProcessorCount(ALL_PROCESSOR_GROUPS));
            ULONGLONG divisor=(now-prevTick)*10*cores;
            loadTenths=(int)((sum-prevCpu+divisor/2)/divisor);
        }
        prevCpu=sum;prevTick=now;
    }
}
static void syncMeter(void){
    int visible=page==2&&profile<0&&arcadeSettings==5&&IsWindowVisible(mainWin)&&!IsIconic(mainWin)&&GetForegroundWindow()==mainWin;
    if(visible==measuring)return;
    measuring=visible;
    if(visible){prevTick=0;loadTenths=-1;measure();SetTimer(mainWin,10,1000,NULL);}
    else KillTimer(mainWin,10);
}
static void meterPage(void){
    syncMeter();
    rect(24,132,816,390,13,PANEL,EDGE);
    left(46,156,743,38,L"Нагрузка Mira X",3,TEXT1);
    left(46,207,720,28,L"Показатели обновляются раз в секунду, пока эта страница активна.",0,SOFT);
    for(int i=0;i<2;i++){
        int x=46+396*i;
        rect(x,263,375,128,12,WELL,EDGE);
        left(x+22,278,324,33,i?L"Оперативная память":L"Процессор",1,SOFT);
        WCHAR value[60];int mib=(int)(resident*10/(1024*1024));
        if(i)fmt(value,L"%d,%d МБ",mib/10,mib%10);
        else if(loadTenths<0)copy(value,L"Измеряем…");
        else fmt(value,L"%d,%d %%",loadTenths/10,loadTenths%10);
        left(x+22,320,324,43,value,3,MINT);
    }
    left(46,410,752,32,L"Учтён только процесс Mira X с открытым окном настроек.",0,SOFT);
    btn(GENERAL,46,458,198,40,L"← К настройкам",1);
}
