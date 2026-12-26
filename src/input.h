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
