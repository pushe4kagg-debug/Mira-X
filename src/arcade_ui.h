enum {AGAME=400,ACENTER=406,ASIDE,ASWITCH,ARESET,APAUSE,AKPAGE,AOPTIONS,ABACK,AMAP,ASIZE,AMINES,
      ADEC=420,AINC=425,APICK=430,ACLEAR=450,LEVELDOWN=480,LEVELUP,MODE};
static const LPCWSTR help1[]={L"Заполняйте ряды. Блоки падают после очистки.",L"Проведите капсулу между синими воротами.",L"Откройте все безопасные клетки.",L"Разбейте 48 блоков.",L"Собирайте кристаллы. Боковые ворота соединены.",L"Сдвигайте числа. Соберите плитку 2048 на поле 4 × 5."};
static const LPCWSTR help2[]={L"← → ход   ↑ поворот   ↓ быстрее   Пробел бросок",L"Пробел или ↑ для прыжка. Пролетите в просвет.",L"Стрелки для движения, Пробел открыть, F флаг.",L"Пробел запускает мяч. ← → двигают ракетку.",L"Стрелки меняют направление. Пробел начинает игру.",L"Стрелки сдвигают ряды. Равные плитки складываются."};
static void arcadeSettingsView(void){
    left(26,127,815,27,L"Назначьте кнопки для активной игры. Для движения можно оставить стандартные клавиши.",0,SOFT);
    for(int col=0;col<2;col++){
        int x=24+col*414;
        rect(x,166,402,310,13,PANEL,EDGE);
        for(int row=0;row<5;row++){
            int i=row+col*5,y=179+row*60;
            if(row)fill(x+14,y-13,372,1,EDGE);
            left(x+15,y,147,35,commands[i],0,TEXT1);
            WCHAR name[200];int recording=binding==i+11;
            chordText(recording?recorded:arcadeKey(i),name);
            if(!*name)copy(name,recording?L"Нажмите…":L"+ Назначить");
            if(!recording&&!ao.keys[i].key[0]&&i>=A_LEFT){
                LPCWSTR defs[]={L"←",L"→",L"↑",L"↓",L"Пробел",L"F"};
                copy(name,defs[i-A_LEFT]);
            }
            chordButton(APICK+i,x+164,y,177,35,name,recording?2:ao.keys[i].key[0]?1:0);
            btn(ACLEAR+i,x+348,y,38,35,L"×",0);
        }
    }
    left(26,484,812,24,binding?L"Зажмите до 16 кнопок вместе, затем отпустите. Отмена доступна внизу.":L"Крестик убирает привязку или возвращает стандартное управление. Цветом отмечены ваши кнопки.",0,binding?MINT:SOFT);
    left(26,508,818,23,L"Mira X не блокирует ввод. Выбирайте сочетания, которые свободны в основной игре.",0,SOFT);
}
static void arcadeLogo(int i,int x,int y){
    COLORREF c=accents[i];
    if(!i){fill(x-10,y-9,9,9,c);fill(x+1,y-9,9,9,c);fill(x-10,y+2,9,9,c);}
    if(i==1){fill(x-12,y-2,7,5,accents[3]);fill(x-6,y-6,9,13,c);fill(x+3,y-3,6,7,TEXT1);fill(x-3,y-4,4,4,CANVAS);}
    if(i==2){circle(x,y,7,c);fill(x-11,y-1,22,3,c);fill(x-1,y-11,3,22,c);circle(x-2,y-2,2,CANVAS);}
    if(i==4){fill(x-10,y-7,7,15,c);fill(x-10,y+2,18,6,c);fill(x+3,y-4,6,6,MINT);fill(x+5,y-3,2,2,CANVAS);}
    if(i==5){rect(x-11,y-10,23,21,5,c,c);mid(x-11,y-10,23,21,L"2",1,CANVAS);}
    if(i==3){rect(x-12,y+6,25,5,2,c,c);circle(x+3,y-4,5,TEXT1);}
}
static void gameSlider(int x,int y,int key,LPCWSTR title,int n){
    WCHAR buf[30];fmt(buf,key?L"%d%%":L"%d px",n);
    left(x,y,116,31,title,1,TEXT1);btn(ADEC+key,x+119,y,34,31,L"−",0);
    mid(x+156,y,94,31,buf,1,MINT);btn(AINC+key,x+253,y,34,31,L"+",0);
    int end=(key?n:(n-100)/4)*267/100;
    fill(x+9,y+44,267,4,EDGE);fill(x+9,y+44,end,4,MINT);
    circle(x+9+end,y+46,6,MINT);
    area(ASIZE+key+50,x,y+34,287,24);
}
static void arcadeView(void){
    ensureRound();
    for(int i=0;i<NG;i++){
        int x=24+137*i,sel=ao.type==i;
        COLORREF c=sel?SUB:hot==AGAME+i?WELL:PANEL;
        area(AGAME+i,x,84,131,45);rect(x,84,131,45,10,c,sel?MINT:EDGE);
        arcadeLogo(i,x+23,106);mid(x+39,84,84,45,titles[i],1,sel?MINT:TEXT1);
    }
    rect(24,142,250,384,13,PANEL,EDGE);
    if(drawBoard()){
        SetStretchBltMode(d,COLORONCOLOR);
        StretchBlt(d,px(49),px(160),px(200),px(240),boardDC,0,0,200,240,SRCCOPY);
    }
    area(AMINES,49,160,200,240);
    if(stageGame()){
        WCHAR level[32];fmt(level,L"Уровень %d / 10",stage());
        btn(LEVELDOWN,36,405,34,31,L"−",0);mid(71,405,156,31,level,1,TEXT1);
        btn(LEVELUP,228,405,33,31,L"+",0);
        LPCWSTR mode[]={L"Легко",L"Норма",L"Трудно"};
        for(int i=0;i<3;i++)btn(MODE+i,36+i*76,444,73,30,mode[i],difficulty()==i);
    }else{
        mid(31,409,235,26,L"Играйте прямо здесь",1,TEXT1);
        mid(31,441,235,28,L"После проигрыша — Пробел",5,SOFT);
    }
    btn(ARESET,36,483,110,32,run.over==2&&stageGame()&&stage()<10?L"Дальше":L"Заново",0);
    btn(APAUSE,152,483,109,32,run.paused?L"Дальше":L"Пауза",1);
    rect(287,142,553,139,13,PANEL,EDGE);
    left(305,153,362,30,L"Показывать в игре",2,TEXT1);
    toggleSwitch(ASWITCH,774,156,arcadeOn);
    WCHAR goal[112];copy(goal,help1[ao.type]);
    if(ao.type==MINES)fmt(goal,L"Откройте безопасные клетки. Мин на поле — %d.",mineCount());
    if(ao.type==FALL)copy(goal,L"Соберите 4 ряда, чтобы повысить уровень и скорость падения.");
    if(ao.type==BREAKOUT)fmt(goal,L"Разбейте 48 блоков. Попыток — %d. Ракетка — %d пикс.",4-difficulty(),2*paddle());
    left(305,185,512,24,goal,0,SOFT);
    left(305,208,512,24,help2[ao.type],0,SOFT);
    WCHAR keys[200],sub[256];chordText(ao.keys[A_SHOW],keys);
    if(*keys)fmt(sub,L"Показ и скрытие   •   %s",keys);else copy(sub,L"Кнопка показа не назначена");
    left(305,239,317,31,sub,0,*keys?MINT:SOFT);
    btn(AKPAGE,640,237,182,32,L"Настроить кнопки",1);
    rect(287,293,553,233,13,PANEL,EDGE);
    left(305,304,189,29,L"Положение поля",2,TEXT1);
    rect(305,348,190,108,5,CANVAS,EDGE);
    fill(400,352,1,100,EDGE);fill(309,402,182,1,EDGE);
    int w=12+(ao.width-100)*36/400,h=w*6/5;
    int x=310+(180-w)*ao.px/100,y=353+(98-h)*ao.py/100;
    rect(x,y,w,h,3,SUB,MINT);crossIcon(400,402,CROSS,TEXT1,CANVAS);
    area(AMAP,305,348,190,108);
    btn(ACENTER,305,474,100,32,L"По центру",ao.px==50&&ao.py==50);
    btn(ASIDE,411,474,84,32,L"Рядом",ao.px==78&&ao.py==50);
    gameSlider(527,311,0,L"Размер",ao.width);
    gameSlider(527,379,1,L"Горизонталь",ao.px);
    gameSlider(527,447,2,L"Вертикаль",ao.py);
}
static void moveMini(int id,int x,int y){
    if(id==AMAP){
        int w=12+(ao.width-100)*36/400,h=w*6/5;
        ao.px=clampi((x-310-w/2)*100/(180-w),0,100);
        ao.py=clampi((y-353-h/2)*100/(98-h),0,100);
    }else{
        int key=id-ASIZE-50,n=clampi(((x-536)*100+133)/267,0,100);
        if(!key)ao.width=100+n*4;
        if(key==1)ao.px=n;
        if(key==2)ao.py=n;
    }
    change();
}
static void miniClick(int id,int key,int x,int y){
    if(id>=AGAME&&id<AGAME+NG){
        ZeroMemory(localHeld,sizeof(localHeld));
        ao.type=id-AGAME;ensureRound();change();
    }else if(id==ACENTER||id==ASIDE){ao.px=id==ACENTER?50:78;ao.py=50;change();}
    else if(id==ASWITCH){arcadeOn=!arcadeOn;tell(arcadeOn?L"Поле появится в активной игре из списка":L"Поле скрыто");}
    else if(id>=LEVELDOWN&&id<MODE+3&&stageGame()){
        int level=stage(),mode=difficulty();
        if(id>=MODE)mode=id-MODE;else level=clampi(level+(id==LEVELUP?1:-1),1,10);
        if(mode!=difficulty()||level!=stage()){
            if((run.started||run.planted||run.flags||run.score)&&!run.over&&!confirm(id,L"Начать заново с новыми настройками сложности? Текущая партия завершится."))return;
            prefs.levels[ao.type]=(BYTE)level;prefs.difficulty[ao.type]=(BYTE)mode;startRound();change();
        }
    }
    else if(id==ARESET||id==APAUSE)gameAction(id==ARESET?(run.over==2&&stageGame()&&stage()<10?A_ACT:A_RESET):A_PAUSE);
    else if(id==AKPAGE){ZeroMemory(localHeld,sizeof(localHeld));arcadeSettings=1;page=2;profile=-1;}
    else if(id==AOPTIONS||id==ABACK)arcadeSettings=id==AOPTIONS?1:2;
    else if(id==AMAP||(id>=ASIZE+50&&id<=ASIZE+52)){drag=id;SetCapture(mainWin);moveMini(id,x,y);}
    else if(id>=ADEC&&id<=AINC+2){
        int step=id>=AINC?1:-1,k=id-(step>0?AINC:ADEC);
        if(k==0)ao.width=clampi(ao.width+step*10,100,500);
        if(k==1)ao.px=clampi(ao.px+step,0,100);
        if(k==2)ao.py=clampi(ao.py+step,0,100);
        change();
    }else if(id==AMINES){
        if(ao.type==MINES&&!run.over&&!run.paused){
            int i=x-59,j=y-198;if(i<0||j<0||i>=180||j>=180)return;
            run.x=i/20;run.y=j/20;
        }
        gameAction(key==VK_RBUTTON?A_ALT:A_ACT);
    }else if(id>=APICK&&id<APICK+AK){
        beginBinding(id-APICK+11);
    }else if(id>=ACLEAR&&id<ACLEAR+AK){
        ZeroMemory(&ao.keys[id-ACLEAR],sizeof(KeyCombo));change();
    }
    refresh();
}
