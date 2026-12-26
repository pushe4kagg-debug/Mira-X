static const Notes currentNews={{L"На вкладке «Обновление» появилась кнопка «Сайт Mira X».",
    L"На сайте есть инструкция по установке и ответы на частые вопросы.",
    L"Кнопка «Связаться на GitHub» рядом открывает раздел для отзывов.",
    L"Исходный код каждой новой версии доступен на странице выпуска."}};
static void projectLinks(void){
    int hover=hot==WEBSITEBTN;
    area(WEBSITEBTN,452,548,144,40);
    COLORREF bgc=hover?WELL:CANVAS,c=hover?MINT:TEXT1;
    if(hover)rect(452,548,144,40,9,bgc,EDGE);
    circle(472,568,10,c);circle(472,568,8,bgc);
    for(int dir=-1;dir<=1;dir+=2){
        line(472,559,472+dir*4,564,1,c);
        line(472+dir*4,564,472+dir*4,572,1,c);
        line(472+dir*4,572,472,577,1,c);
    }
    line(463,568,481,568,1,c);
    left(491,548,103,40,L"Сайт Mira X",1,c);
    hover=hot==GITHUBBTN;
    area(GITHUBBTN,602,548,238,40);
    bgc=hover?WELL:CANVAS;c=hover?MINT:TEXT1;
    if(hover)rect(602,548,238,40,9,bgc,EDGE);
    glyph(7,623,568,c,bgc);
    left(643,548,194,40,L"Связаться на GitHub",1,c);
}
static void updatePage(void){
    int busy=updateThread||installer;
    WCHAR title[96];
    if(available)fmt(title,L"Доступна Mira X %lu.%lu",offered.version.major,offered.version.minor);
    else copy(title,L"Mira X 6.5");
    rect(24,132,816,94,13,PANEL,available?MINT:EDGE);
    left(46,144,495,34,title,3,available?MINT:TEXT1);
    left(46,179,528,32,*updateMsg?updateMsg:L"Обновление установится только с вашего согласия.",0,updateError?RED:SOFT);
    if(!busy)btn(UPDATEBTN,578,158,240,42,L"Проверить обновления",available?0:2);
    else mid(578,158,240,42,job==INSTALL_NOW?L"Установка…":L"Проверка…",1,MINT);
    rect(24,239,816,200,13,PANEL,EDGE);
    glyph(IC_NEWS,56,265,MINT,PANEL);
    left(77,249,510,32,available?L"Что нового":L"Что нового в версии 6.5",2,TEXT1);
    const Notes *notes=available?&offered.notes:&currentNews;
    if(available)btn(NEWSBTN,655,248,163,32,L"Подробнее  ↗",0);
    if(!notes->line[0][0])left(46,291,756,30,L"Описание доступно на странице выпуска. Нажмите «Подробнее».",0,SOFT);
    for(int i=0;i<4&&notes->line[i][0];i++){
        int y=285+i*(available?25:33);
        circle(50,y+13,3,MINT);
        left(65,y,748,26,notes->line[i],0,TEXT1);
    }
    if(available&&!busy){
        left(46,388,438,37,L"Сейчас установлена Mira X 6.5",0,SOFT);
        btn(LATERBTN,518,388,126,37,L"Позже",0);
        btn(INSTALLBTN,654,388,164,37,canInstall?L"Установить":L"Скачать",2);
    }
    rect(24,452,816,72,13,PANEL,EDGE);
    glyph(IC_BELL,54,488,options.manual?SOFT:MINT,PANEL);
    left(73,460,252,27,L"Уведомления",1,TEXT1);
    left(73,486,261,27,options.manual?L"Проверка по кнопке":L"Проверка раз в сутки",0,SOFT);
    toggleSwitch(NOTIFYBTN,276,476,!options.manual);
    fill(342,464,1,48,EDGE);
    left(363,460,288,27,L"Источник обновлений",1,TEXT1);
    left(363,486,298,27,repo,0,SOFT);
    if(!busy)btn(SOURCEBTN,674,470,144,36,L"Изменить",0);
}
static void generalPage(void){
    rect(24,132,816,80,13,PANEL,EDGE);
    left(46,139,692,30,L"Расширенный режим",2,TEXT1);
    left(46,171,712,28,extendedMode?L"Мини-игры включены. Рисование и анимация доступны в обоих режимах.":L"Включите, чтобы открыть мини-игры. Рисование и анимация уже доступны.",0,SOFT);
    toggleSwitch(ADVANCED,773,158,extendedMode);
    rect(24,223,816,146,13,PANEL,EDGE);fill(44,294,772,1,EDGE);
    left(46,228,680,29,L"Скрывать прицел при появлении курсора",2,TEXT1);
    left(46,257,710,25,L"Прицел вернётся, когда игра спрячет курсор Windows. У профиля могут быть свои правила.",0,SOFT);
    toggleSwitch(HIDECURSOR,773,246,ex.global.cursor);
    left(46,301,455,30,L"Открывать Mira X по клавишам",2,TEXT1);
    int capture=binding==30;
    WCHAR title[200];chordText(capture?recorded:prefs.open,title);
    chordButton(OPENKEY,502,312,269,35,*title?title:capture?L"Нажмите клавиши…":L"+  Назначить",capture?2:prefs.open.key[0]?1:0);
    btn(OPENRESET,780,312,38,35,L"×",0);
    left(46,333,450,24,capture?L"Зажмите кнопки вместе и отпустите.":L"Работает из трея во всех приложениях.",0,capture?MINT:SOFT);
    rect(24,380,816,144,13,PANEL,EDGE);fill(44,451,772,1,EDGE);
    left(46,385,670,31,L"Запускать вместе с Windows",2,TEXT1);
    left(46,416,701,24,L"Mira X запустится в трее. Прицел появится только в выбранных играх.",0,SOFT);
    toggleSwitch(AUTORUN,773,404,autoStart);
    left(46,457,680,31,L"При ручном запуске сворачивать в трей",2,TEXT1);
    left(46,488,700,25,L"Открыть окно можно по значку в трее или назначенной клавишей.",0,SOFT);
    toggleSwitch(STARTTRAY,773,476,cfg.hidden);
}
