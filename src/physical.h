// Windows reports the same VK for navigation and the keypad with Num Lock off.
// Convert both raw input and window messages to the same physical identity.
static int physicalKey(int vk,int scan,int extended,int e1){
    if(vk<=0||vk>=255)return 0;
    if(vk==VK_PAUSE||e1)return VK_PAUSE;
    if(vk==VK_CANCEL)return VK_CANCEL;
    if(vk==VK_SNAPSHOT)return VK_SNAPSHOT;
    if(vk==VK_SHIFT||vk==VK_LSHIFT||vk==VK_RSHIFT){
        if(extended)return 0; // synthetic E0 shifts around navigation/Print Screen
        return scan==0x36||vk==VK_RSHIFT?VK_RSHIFT:VK_LSHIFT;
    }
    if(vk==VK_CONTROL)return extended?VK_RCONTROL:VK_LCONTROL;
    if(vk==VK_MENU)return extended?VK_RMENU:VK_LMENU;
    if(vk==VK_RETURN)return extended?NUM_ENTER:VK_RETURN;
    if(scan==0x35&&extended)return VK_DIVIDE;
    if(scan>=0x47&&scan<=0x53){
        static const WORD nav[]={VK_HOME,VK_UP,VK_PRIOR,0,VK_LEFT,VK_CLEAR,VK_RIGHT,0,VK_END,VK_DOWN,VK_NEXT,VK_INSERT,VK_DELETE};
        static const WORD pad[]={VK_NUMPAD7,VK_NUMPAD8,VK_NUMPAD9,VK_SUBTRACT,VK_NUMPAD4,VK_NUMPAD5,VK_NUMPAD6,VK_ADD,VK_NUMPAD1,VK_NUMPAD2,VK_NUMPAD3,VK_NUMPAD0,VK_DECIMAL};
        int j=scan-0x47;
        if(vk==nav[j]||vk==pad[j]||vk==VK_SEPARATOR)return extended&&nav[j]?nav[j]:pad[j];
    }
    return vk;
}
static int isMouseKey(int vk){return (vk>=1&&vk<=6&&vk!=VK_CANCEL)||vk>=WHEEL_UP;}
static int splitKey(int vk){
    return vk==VK_RETURN||vk==NUM_ENTER||vk==VK_INSERT||vk==VK_DELETE||vk==VK_CLEAR||
           (vk>=VK_PRIOR&&vk<=VK_DOWN)||(vk>=VK_NUMPAD0&&vk<=VK_NUMPAD9)||vk==VK_DECIMAL;
}
static int hasKey(KeyCombo c,int k){
    for(int i=0;i<KEYS&&c.key[i];i++)if(c.key[i]==k)return 1;
    return 0;
}
static int openId,openHeld,rawMask;
static BYTE opener[KEYLIMIT];
static void bindKey(int vk);
static void finishBinding(int vk);
static BOOL setDevices(int wanted){
    if(wanted==rawMask)return TRUE;
    RAWINPUTDEVICE devices[2];UINT n=0;
    for(int bit=1;bit<=2;bit*=2)if((rawMask^wanted)&bit){
        devices[n++]=(RAWINPUTDEVICE){1,(USHORT)(bit==1?6:2),wanted&bit?RIDEV_INPUTSINK:RIDEV_REMOVE,wanted&bit?mainWin:NULL};
    }
    if(!RegisterRawInputDevices(devices,n,sizeof(devices[0])))return FALSE;
    rawMask=wanted;return TRUE;
}
static int inputMask(BOOL enable,KeyCombo open){
    int mask=binding?1:0;
    if(enable)for(int j=0;j<nw;j++)mask|=isMouseKey(watch[j])?2:1;
    for(int i=0;i<KEYS&&open.key[i];i++)mask|=isMouseKey(open.key[i])?2:1;
    return mask;
}
static void inputs(BOOL enable){
    KeyCombo empty={0};
    raw=setDevices(inputMask(enable,openId?prefs.open:empty))&&enable&&nw;
}
static void clearOpen(void){
    openHeld=openId=0;ZeroMemory(opener,sizeof(opener));inputs(active!=NULL);
}
static BOOL registerOpen(KeyCombo k){
    if(!setDevices(inputMask(active!=NULL,k))){
        tell(L"Не удалось подключить устройство ввода");return FALSE;
    }
    ZeroMemory(opener,sizeof(opener));openHeld=0;openId=1;return TRUE;
}
static void beginBinding(int id){
    binding=id;ZeroMemory(&recorded,sizeof(recorded));inputs(active!=NULL);refresh();
}
static void stopBinding(void){
    binding=0;ZeroMemory(opener,sizeof(opener));openHeld=0;inputs(active!=NULL);refresh();
}
static int down(int vk){return vk>0&&vk<256&&(GetAsyncKeyState(vk)&0x8000);}
