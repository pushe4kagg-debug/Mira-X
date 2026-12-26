#include <windows.h>
int WINAPI wWinMain(HINSTANCE i,HINSTANCE b,LPWSTR s,int n){
    HWND w=CreateWindowExW(0,L"STATIC",L"Mira test",WS_VISIBLE|WS_OVERLAPPEDWINDOW|SS_CENTER,100,100,300,200,0,0,i,0);
    SetForegroundWindow(w);MSG m;
    SetTimer(w,101,8000,NULL);
    while(IsWindow(w)&&GetMessageW(&m,NULL,0,0)>0){if(m.message==WM_TIMER&&m.wParam==101)break;
        if(m.message==WM_APP)SetForegroundWindow((HWND)m.wParam);
        DispatchMessageW(&m);}
    return 0;
}
