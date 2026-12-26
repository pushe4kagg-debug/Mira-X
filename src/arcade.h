// Mira X 6.2 • independent mini-games. All coordinates are local to the 200 x 240 play surface.
enum {FALL,FLY,MINES,BREAKOUT,SNAKE,TILES,NG};
enum {A_SHOW,A_NEXT,A_PAUSE,A_RESET,A_LEFT,A_RIGHT,A_UP,A_DOWN,A_ACT,A_ALT,AK};
#define BW 9
#define BH 13
#define MS 9

typedef struct {
    int type,px,py,width;
    KeyCombo keys[AK];
} ArcadeOptions;
typedef struct {KeyCombo open;BYTE levels[NG],difficulty[NG],base[SLOTS+1],ping[SLOTS+1],basic;} Preferences;
static Preferences prefs;
static void change(void);
static ArcadeOptions ao;
static WCHAR v3file[P];
static void arcadeDefaults(void){ZeroMemory(&ao,sizeof(ao));ao.px=78;ao.py=50;ao.width=200;}
static int validArcade(void){return (unsigned)ao.type<NG&&(unsigned)ao.px<=100&&(unsigned)ao.py<=100&&ao.width>=100&&ao.width<=500;}
static const int standard[AK]={0,0,0,0,VK_LEFT,VK_RIGHT,VK_UP,VK_DOWN,VK_SPACE,'F'};
static KeyCombo arcadeKey(int i){
    KeyCombo k=ao.keys[i];if(!k.key[0])k.key[0]=(BYTE)standard[i];return k;
}
static const LPCWSTR titles[]={L"Тетрис",L"Взлёт",L"Сапёр",L"Рикошет",L"Змейка",L"2048"};
static const LPCWSTR commands[]={L"Показать / скрыть",L"Следующая игра",L"Пауза",L"Новая партия",
    L"Влево",L"Вправо",L"Вверх",L"Вниз",L"Действие",L"Флаг"};
typedef struct {
    int ready,started,paused,over,score,steps;
    int x,y,rot,form,tone,fall,lines;
    BYTE cells[BH][BW];
    BYTE mine[MS][MS],open[MS][MS],flag[MS][MS];int planted,flags;
    float fx,fy,vx,vy,bat;
    int gap[3],gates[3],lives;
    BYTE bricks[6][8],body[225],tiles[20],nextTile;
    int dx,dy,tx,ty,length,apple;
} Round;
static Round sessions[NG];
#define run sessions[ao.type]
static BOOL arcadeOn;
static BYTE actHeld[AK],localHeld[AK];
static int miniMs;
static HWND mini;
static int arcadeSettings;
#define TW 4
#define TH 5
#define SN 15
static int stageGame(void){return ao.type==FALL||ao.type==MINES||ao.type==BREAKOUT;}
static int stage(void){return prefs.levels[ao.type];}
static int difficulty(void){return prefs.difficulty[ao.type];}
static int mineCount(void){return 6+difficulty()*5+stage()-1;}
static int paddle(void){return 29-difficulty()*6-(stage()-1);}
static float speed(void){return .84f+.16f*difficulty()+.052f*(stage()-1);}
static int dropInterval(void){return max(2,19-difficulty()*5-stage()+1);}
static void progressLevel(void){
    if(stage()<10){prefs.levels[ao.type]++;change();}
}
static void food(void){
    int freeCount=SN*SN-run.length;
    if(!freeCount){run.over=2;return;}
    int chosen=rand()%freeCount;
    BYTE used[SN*SN]={0};
    for(int i=0;i<run.length;i++)used[run.body[i]]=1;
    for(int i=0;i<SN*SN;i++)if(!used[i]&&!chosen--){run.apple=i;return;}
}
static void crawl(void){
    run.dx=run.tx;run.dy=run.ty;
    int x=run.body[0]%SN+run.dx,y=run.body[0]/SN+run.dy;
    // Two pairs of gates allow crossing the border through its middle.
    if(x==SN/2)y=(y+SN)%SN;
    if(y==SN/2)x=(x+SN)%SN;
    int head=y*SN+x,grow=head==run.apple;
    if((unsigned)x>=SN||(unsigned)y>=SN){run.over=1;return;}
    for(int i=0;i<run.length-!grow;i++)if(head==run.body[i]){run.over=1;return;}
    if(grow)run.length++;
    MoveMemory(run.body+1,run.body,run.length-1);run.body[0]=(BYTE)head;
    if(grow){run.score+=10;food();}
}
static void addTile(void){
    int n=0,empty[TW*TH];
    for(int i=0;i<TW*TH;i++)if(!run.tiles[i])empty[n++]=i;
    if(n){run.tiles[empty[rand()%n]]=run.nextTile;run.nextTile=rand()%6?1:2;}
}
static int tilePossible(void){
    for(int i=0;i<TW*TH;i++)if(!run.tiles[i]||
        (i%TW&&run.tiles[i]==run.tiles[i-1])||(i>=TW&&run.tiles[i]==run.tiles[i-TW]))return 1;
    return 0;
}
static void slideTiles(int dx,int dy){
    if(!dx&&!dy)return;
    BYTE last[TW*TH];CopyMemory(last,run.tiles,sizeof(last));
    int len=dx?TW:TH,num=dx?TH:TW;
    for(int row=0;row<num;row++){
        int origin=dx?row*TW+(dx>0?TW-1:0):row+(dy>0?(TH-1)*TW:0);
        int step=-dx-dy*TW,count=0;
        BYTE values[TH]={0};
        for(int i=0;i<len;i++){
            int idx=origin+step*i;
            if(last[idx])values[count++]=last[idx];
            run.tiles[idx]=0;
        }
        int dst=origin;
        for(int i=0;i<count;i++){
            int v=values[i];
            if(i+1<count&&v==values[i+1]){
                i++;v++;run.score+=1<<v;
                if(v==11)run.over=2;
            }
            run.tiles[dst]=(BYTE)v;dst+=step;
        }
    }
    if(!run.over&&memcmp(last,run.tiles,sizeof(last)))addTile();
    if(!run.over&&!tilePossible())run.over=1;
}

static const int forms[][5][2]={
 {{0,0},{1,0},{0,1},{9,0}},{{-1,0},{0,0},{1,0},{9,0}},
 {{0,0},{-1,0},{1,0},{0,1},{0,-1}},{{0,0},{0,1},{1,0},{1,1},{9,0}},
 {{0,0},{-1,0},{1,0},{-1,1},{1,1}},{{0,0},{1,0},{9,0}},
 {{-1,-1},{-1,0},{0,0},{0,1},{1,1}},{{-1,0},{0,0},{1,0},{0,1},{0,2}}
};
static void part(int i,int r,int *dx,int *dy){
    int x=forms[run.form][i][0],y=forms[run.form][i][1];
    while(r--){int t=x;x=-y;y=t;}*dx=x;*dy=y;
}
static int clearAt(int x,int y,int r){
    for(int i=0;i<5&&forms[run.form][i][0]!=9;i++){
        int dx,dy;part(i,r,&dx,&dy);dx+=x;dy+=y;
        if((unsigned)dx>=BW||(unsigned)dy>=BH||run.cells[dy][dx])return 0;
    }
    return 1;
}
static void spawn(void){
    run.form=rand()%N(forms);run.tone=1+rand()%5;run.rot=0;run.x=BW/2;run.y=0;run.fall=0;
    for(int i=0;i<5&&forms[run.form][i][0]!=9;i++)if(forms[run.form][i][1]<0)run.y=1;
    if(!clearAt(run.x,run.y,0))run.over=1;
}
// Solid lines vanish. Loose cells then settle independently, allowing chain reactions.
static void cascade(void){
    for(int chain=1;;chain++){
        int lines=0;
        for(int y=0;y<BH;y++){
            int x=0;while(x<BW&&run.cells[y][x])x++;
            if(x==BW){ZeroMemory(run.cells[y],BW);lines++;}
        }
        if(!lines)break;
        run.score=min(999999,run.score+lines*lines*100*chain);int before=run.lines/4;run.lines+=lines;
        for(int q=before;q<run.lines/4;q++)progressLevel();
        for(int x=0;x<BW;x++){
            int dst=BH;
            for(int y=BH-1;y>=0;y--)if(run.cells[y][x])run.cells[--dst][x]=run.cells[y][x];
            while(dst)run.cells[--dst][x]=0;
        }
    }
}
static void fallStep(void){
    if(clearAt(run.x,run.y+1,run.rot)){run.y++;return;}
    for(int i=0;i<5&&forms[run.form][i][0]!=9;i++){
        int a,b;part(i,run.rot,&a,&b);run.cells[run.y+b][run.x+a]=(BYTE)run.tone;
    }
    cascade();spawn();
}
static int nearby(int x,int y){
    int n=0;
    for(int j=max(0,y-1);j<=min(MS-1,y+1);j++)
        for(int i=max(0,x-1);i<=min(MS-1,x+1);i++)n+=run.mine[j][i];
    return n;
}
static void uncover(int x,int y){
    if((unsigned)x>=MS||(unsigned)y>=MS||run.open[y][x]||run.flag[y][x])return;
    if(run.mine[y][x]){run.over=1;return;}
    run.open[y][x]=1;run.score++;
    if(run.score==MS*MS-mineCount())run.over=2;
    if(!nearby(x,y))for(int j=y-1;j<=y+1;j++)for(int i=x-1;i<=x+1;i++)uncover(i,j);
}
static void sweep(int x,int y){
    if(run.flag[y][x])return;
    if(!run.planted){
        for(int n=0;n<mineCount();){
            int i=rand()%MS,j=rand()%MS;
            if((abs(i-x)>1||abs(j-y)>1)&&!run.mine[j][i]){run.mine[j][i]=1;n++;}
        }
        run.planted=1;
    }
    uncover(x,y);
}
static void resetBall(void){
    run.started=0;run.fx=run.bat;run.fy=202;run.vx=2.2f*speed();run.vy=-3.6f*speed();
}
static void startRound(void){
    ZeroMemory(&run,sizeof(run));run.ready=1;
    if(ao.type==FALL){
        for(int j=0;j<(stage()-1)/3+(difficulty()==2);j++){
            int gap=rand()%BW;
            for(int i=0;i<BW;i++)if(i!=gap&&rand()%4)run.cells[BH-1-j][i]=(BYTE)(1+rand()%5);
        }
        spawn();
    }
    if(ao.type==SNAKE){
        run.length=4;run.dx=run.tx=1;
        for(int j=0;j<4;j++)run.body[j]=(BYTE)(SN*7+6-j);
        food();
    }
    if(ao.type==TILES){run.started=1;run.nextTile=1;addTile();addTile();}
    if(ao.type==FLY){
        run.fy=129;
        for(int i=0;i<3;i++){run.gates[i]=157+i*115;run.gap[i]=88+rand()%91;}
    }
    if(ao.type==MINES)run.x=run.y=4;
    if(ao.type==BREAKOUT){run.bat=100;run.lives=4-difficulty();memset(run.bricks,1,sizeof(run.bricks));resetBall();}
}
static void ensureRound(void){if(!run.ready)startRound();}
static void gameAction(int k){
    ensureRound();
    if(k==A_RESET){startRound();return;}
    if(k==A_PAUSE){if(!run.over)run.paused=!run.paused;return;}
    if(run.paused)return;
    if(run.over){if(k==A_ACT){if(run.over==2&&stageGame())progressLevel();startRound();}return;}
    int dx=(k==A_RIGHT)-(k==A_LEFT),dy=(k==A_DOWN)-(k==A_UP);
    if(ao.type==TILES)slideTiles(dx,dy);
    else if(ao.type==SNAKE){
        if((dx||dy)&&dx*run.dx+dy*run.dy>=0){run.tx=dx;run.ty=dy;run.started=1;}
        if(k==A_ACT)run.started=1;
    }else if(ao.type==FALL){
        run.started=1;
        if(dx&&clearAt(run.x+dx,run.y,run.rot))run.x+=dx;
        if(k==A_UP){
            int r=(run.rot+1)%4;
            int kicks[]={0,-1,1,-2,2};
            for(int j=0;j<=2;j++)for(int i=0;i<N(kicks);i++)if(clearAt(run.x+kicks[i],run.y+j,r)){
                run.x+=kicks[i];run.y+=j;run.rot=r;return;
            }
        }
        if(k==A_DOWN){fallStep();run.fall=0;}
        if(k==A_ACT){while(clearAt(run.x,run.y+1,run.rot))run.y++;fallStep();}
    }else if(ao.type==FLY){
        if(k==A_ACT||k==A_UP){run.started=1;run.vy=-4.5f;}
    }else if(ao.type==MINES){
        run.x=clampi(run.x+dx,0,MS-1);run.y=clampi(run.y+dy,0,MS-1);
        if(k==A_ALT&&!run.open[run.y][run.x]){
            BYTE *flag=&run.flag[run.y][run.x];
            if(*flag||run.flags<mineCount()){*flag=!*flag;run.flags+=*flag?1:-1;}
        }
        if(k==A_ACT)sweep(run.x,run.y);
    }else{
        if(dx)run.bat=(float)clampi((int)run.bat+dx*6,paddle()+4,196-paddle());
        if(!run.started)run.fx=run.bat;
        if(k==A_ACT||k==A_UP)run.started=1;
    }
}
static void bounce(void){
    for(int sub=0;sub<3;sub++){
        float ox=run.fx,oy=run.fy;
        run.fx+=run.vx/3;run.fy+=run.vy/3;
        if(run.fx<9){run.fx=9;run.vx=fabsf(run.vx);}
        if(run.fx>191){run.fx=191;run.vx=-fabsf(run.vx);}
        if(run.fy<34){run.fy=34;run.vy=fabsf(run.vy);}
        if(run.vy>0&&oy<=204&&run.fy>=204&&fabsf(run.fx-run.bat)<=paddle()+3){
            float offset=(run.fx-run.bat)/(paddle()+3);
            run.vx=3.9f*offset*speed();run.vy=-sqrtf(21*speed()*speed()-run.vx*run.vx);run.fy=203.9f;
        }
        if(run.fy>234){if(--run.lives==0)run.over=1;else resetBall();return;}
        int hit=0;
        for(int j=0;j<6&&!hit;j++)for(int i=0;i<8;i++){
            int x=9+i*23,y=41+j*13;
            if(!run.bricks[j][i]||run.fx<x-4||run.fx>x+24||run.fy<y-4||run.fy>y+14)continue;
            run.bricks[j][i]=0;hit=1;run.score+=10;
            if(ox<x-4||ox>x+24)run.vx=-run.vx;else run.vy=-run.vy;
            run.fx=ox;run.fy=oy;
            if(run.score==480)run.over=2;
            break;
        }
        if(run.over)return;
    }
}
static void advanceGame(const BYTE *keys){
    if(run.over||run.paused||!run.started)return;
    run.steps++;
    if(ao.type==SNAKE)crawl();
    else if(ao.type==FALL){
        int dx=keys[A_RIGHT]-keys[A_LEFT];
        if(dx&&run.steps%2==0&&clearAt(run.x+dx,run.y,run.rot))run.x+=dx;
        if(++run.fall>=(keys[A_DOWN]?2:dropInterval())){fallStep();run.fall=0;}
    }else if(ao.type==FLY){
        run.vy+=0.33f;run.fy+=run.vy;
        if(run.fy<37||run.fy>225)run.over=1;
        for(int i=0;i<3;i++){
            int prev=run.gates[i];run.gates[i]-=2+min(2,run.score/12);
            if(prev>=29&&run.gates[i]<29)run.score++;
            if(run.gates[i]<-22){run.gates[i]+=345;run.gap[i]=84+rand()%94;}
            if(run.gates[i]<=60&&run.gates[i]>=29&&fabsf(run.fy-run.gap[i])>29)run.over=1;
        }
    }else if(ao.type==BREAKOUT){
        run.bat=(float)clampi((int)run.bat+(keys[A_RIGHT]-keys[A_LEFT])*6,paddle()+4,196-paddle());
        bounce();
    }
}
