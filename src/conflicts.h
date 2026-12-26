// Compare only actions which can coexist. Each independent game profile replaces global aim bindings.
typedef struct {int id,scope; KeyCombo key;} KeyUse;
static int subsetKeys(KeyCombo a,KeyCombo b){
    if(!a.key[0]||!b.key[0])return 0;
    for(int i=0;i<KEYS&&a.key[i];i++)if(!hasKey(b,a.key[i]))return 0;
    return 1;
}
static void useLabel(KeyUse k,WCHAR *label){
    if(k.id==29)StringCchCopyW(label,80,L"Открыть Mira X");
    else if(k.id>=10)StringCchPrintfW(label,80,L"Мини-игры · %s",commands[k.id-10]);
    else if(k.id==HOLDS)StringCchCopyW(label,80,L"Вкл. / выкл. прицел");
    else StringCchPrintfW(label,80,L"Скрыть прицел %d",k.id+1);
}
static int collisions(int target,int owner,KeyCombo proposed,WCHAR *msg){
    // Compare the shared actions once. Then append just one profile at a time.
    KeyUse keys[AK+1+HOLDS+1];int shared=0,level=0;
    keys[shared++]=(KeyUse){29,-2,prefs.open};
    if(extendedMode)for(int i=0;i<AK;i++)keys[shared++]=(KeyUse){10+i,-2,arcadeKey(i)};
    if(target>=10)owner=-2;
    for(int p=-1;p<cfg.count;p++){
        if(p>=0&&!ex.profiles[p].own)continue;
        if(target>=0&&target<10&&p!=owner)continue;
        int n=shared;
        for(int i=0;i<=HOLDS;i++)keys[n++]=(KeyUse){i,p,bindingsFor(p)->keys[i]};
        for(int a=0;a<n;a++){
            KeyUse first=keys[a];
            if(target>=0){
                if(first.id!=target||first.scope!=owner)continue;
                first.key=proposed;
            }
            if(!first.key.key[0])continue;
            for(int b=target>=0?0:a+1;b<n;b++){
                if(a==b||(p>=0&&a<shared&&b<shared))continue;
                KeyUse other=keys[b];
                if(!subsetKeys(first.key,other.key)&&!subsetKeys(other.key,first.key))continue;
                int exact=sameKeyCombo(first.key,other.key);
                int grade=exact?2:1;
                // Built-in play keys are inactive until a mini-game is opened.
                if((first.id<10||first.id==29||other.id<10||other.id==29)&&
                   ((other.id>=10+A_LEFT&&other.id<10+AK&&!ao.keys[other.id-10].key[0])||
                    (first.id>=10+A_LEFT&&first.id<10+AK&&!ao.keys[first.id-10].key[0])))grade=1;
                if(level>=grade)continue;
                level=grade;
                WCHAR one[80],two[80],k1[200],k2[200];
                useLabel(first,one);useLabel(other,two);chordText(first.key,k1);chordText(other.key,k2);
                LPCWSTR where=p<0?L"Общие настройки":*aliases[p]?aliases[p]:base(cfg.games[p]);
                StringCchPrintfW(msg,240,L"%.35s\n%.35s — %.24s\n%.35s — %.24s\n%s",where,one,k1,two,k2,
                    target<0?L"Измените одну из привязок.":grade==2?L"Кнопки уже заняты. Изменения отменены.":L"Могут сработать оба действия. Сохранить?");
                if(grade==2)return level;
            }
        }
    }
    return level;
}
static int proposedIndex,proposedProfile;
static KeyCombo proposedKeys;
static void commitBinding(int idx,int owner,KeyCombo key){
    if(idx==29){if(!registerOpen(key))return;prefs.open=key;}
    else if(idx>=10)ao.keys[idx-10]=key;
    else bindingsFor(owner)->keys[idx]=key;
    change();
}
static void assignBinding(int idx,int owner,KeyCombo key){
    WCHAR msg[240];
    int kind=collisions(idx,owner,key,msg);
    if(!kind){commitBinding(idx,owner,key);return;}
    warn(msg);pendingId=kind==1?ALLOWOVERLAP:0;
    proposedIndex=idx;proposedProfile=owner;proposedKeys=key;
}
static void auditBindings(int announce){
    WCHAR msg[240];
    if(collisions(-1,-1,(KeyCombo){0},msg))warn(msg);
    else if(announce)tell(L"Конфликтов в активных привязках нет");
}
static void finishBinding(int vk){
    if(!binding||!vk||!hasKey(recorded,vk))return;
    int idx=binding-1;stopBinding();assignBinding(idx,profile,recorded);
}
