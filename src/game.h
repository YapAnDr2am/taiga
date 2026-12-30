// Логика игры без графики
#pragma once
#include <cmath>
#include <cstdlib>
#include <vector>
#include <algorithm>
#include <cstdio>
#include <string>
enum Tile { GRASS, TREE, ROCK, BUSH, WATER, FIRE, STUMP, PEBBLE, CLIFF, BENCH, WALL, DOOR, BED, CHEST, TRAP, CATCH, LOG, RADIO, NOTE, PART };
enum Kind { WOLF, HARE, DEER, BEAR };
enum Act { USE, EAT, MAKESNOW, THROW, SLEEP };
enum Recipe { R_FIRE, R_BENCH, R_WALL, R_DOOR, R_BED, R_SPEAR, R_KNIFE, R_AXE, R_PICK, R_COAT, R_REMOVE, R_CHEST, R_TRAP, R_COOK, R_STORE, R_TAKE, R_ROD, R_COUNT };
struct Cost { const char* name; int wood,stone,hide; bool needBench; };
static const Cost RECIPES[R_COUNT]={{"Костёр",3,1,0,false},{"Верстак",5,2,0,false},{"Стена",4,0,0,false},{"Дверь",3,0,0,false},
  {"Кровать",6,0,1,false},{"Копьё",2,2,0,true},{"Нож",1,1,0,true},{"Топор",3,2,0,true},{"Кирка",3,3,0,true},{"Шуба",0,0,4,true},{"Разобрать",0,0,0,false},
  {"Сундук",6,0,0,false},{"Ловушка",3,0,0,false},{"Жарить мясо",0,0,0,false},{"В сундук",0,0,0,false},{"Из сундука",0,0,0,false},{"Удочка",2,0,1,true}};
static const int GOALS=10;
static const char* GOAL[GOALS]={"Соберите 10 дров","Сделайте верстак","Разведите костёр","Постройте дом (5 стен рядом)","Поставьте кровать","Поставьте сундук","Поставьте ловушку","Найдите старую избушку","Найдите 3 детали радио","Почините радио в избушке"};
const int W=40,H=40,DAYS=14; const float CYCLE=900,DAYLEN=390;
struct Fire { int x,y; float fuel; };
struct Animal { int x,y,hp,kind; float rx,ry,a,stun,hurt; };
struct Ball { float x,y,h,vx,vy,vh; };
struct Game {
  int map[W*H]={}; float px=20.5f,py=20.5f,a=0,hp=100,food=90,water=90,warm=100,stam=100,cd=0,swing=0,time=0,acc=0;
  int wood=0,stone=0,hide=0,berry=0,meat=0,balls=0,chop=0,aim=-1;
  bool spear=false,knife=false,axe=false,pick=false,coat=false,sleep=false,over=false,won=false;
  int tool=0,cooked=0,parts=0,notes=0,goal=0,box[5]={},hx=0,hy=0,sfx=0;bool rod=false,radio=false;float storm=0;unsigned char seen[W*H]={};
  std::vector<Fire> fires; std::vector<Animal> animals; std::vector<Ball> shots; const char* msg="Соберите дрова и камни, затем сделайте верстак.";
  static float cl(float v){return std::max(0.f,std::min(100.f,v));}
  static float smooth(float t){t=std::max(0.f,std::min(1.f,t));return t*t*(3-2*t);}
  // 1 = день, 0 = ночь; темнеет и светлеет после 2/3 дня и ночи
  float light()const{
    float t=std::fmod(time+acc,CYCLE),night=CYCLE-DAYLEN;
    if(t<DAYLEN)return 1-smooth((t-DAYLEN*2/3)/(DAYLEN/3));
    return smooth((t-DAYLEN-night*2/3)/(night/3));
  }
  bool night()const{return light()<0.5f;}
  int get(int x,int y)const{return x<0||y<0||x>=W||y>=H?TREE:map[y*W+x];}
  bool near(int x,int y,int tile,int r)const{for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)if(get(x+i,y+j)==tile)return true;return false;}
  bool indoors()const{int n=0;for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++){int t=get((int)px+i,(int)py+j);if(t==WALL||t==DOOR||t==LOG)n++;}return n>=5;}
  bool nearFire(int x,int y)const{for(auto&f:fires)if(std::abs(f.x-x)+std::abs(f.y-y)<=3)return true;return false;}
  int animalAt(int x,int y)const{for(size_t i=0;i<animals.size();i++)if(animals[i].x==x&&animals[i].y==y)return (int)i;return -1;}
  bool open(int x,int y)const{int t=get(x,y);return t==GRASS||t==STUMP||t==PEBBLE;}
  void spawn(int kind,int x,int y){const int hps[4]={4,1,4,12};if(get(x,y)==GRASS&&animalAt(x,y)<0)animals.push_back({x,y,hps[kind],kind,(float)x,(float)y,0,0,0});}
  int count(int kind)const{int n=0;for(auto&v:animals)n+=v.kind==kind;return n;}
  void reset(){
    *this=Game();
    for(int&t:map){int r=rand()%100;t=r<17?TREE:r<20?ROCK:r<22?BUSH:r<27?PEBBLE:GRASS;}
    for(int k=0;k<12;k++){int x=rand()%(W-3),y=rand()%(H-3);for(int j=0;j<6;j++){int i=rand()%3;map[(y+i)*W+x+rand()%3]=WATER;}}
    for(int k=0;k<14;k++){int x=rand()%(W-4),y=rand()%(H-4);for(int j=0;j<7;j++){int i=rand()%3;map[(y+i)*W+x+rand()%4]=CLIFF;}}
    for(int y=17;y<24;y++)for(int x=17;x<24;x++)map[y*W+x]=GRASS;
    map[20*W+23]=TREE;map[22*W+20]=PEBBLE;map[18*W+21]=PEBBLE;
    // избушка, записки и детали радио
    hx=rand()%2?6:W-7;hy=rand()%2?6:H-7;
    for(int j=-3;j<=3;j++)for(int i=-3;i<=3;i++)map[(hy+j)*W+hx+i]=GRASS;
    for(int i=-2;i<=2;i++){map[(hy-2)*W+hx+i]=LOG;map[(hy+i)*W+hx-2]=LOG;map[(hy+i)*W+hx+2]=LOG;if(i)map[(hy+2)*W+hx+i]=LOG;}
    map[(hy-1)*W+hx]=RADIO;
    for(int k=0;k<7;k++){int x,y;do{x=2+rand()%(W-4);y=2+rand()%(H-4);}while(std::abs(x-20)+std::abs(y-20)<9||map[y*W+x]!=GRASS);map[y*W+x]=k<3?PART:NOTE;}
    for(int k=0;k<200&&(count(HARE)<4||count(DEER)<2);k++)spawn(count(HARE)<4?HARE:DEER,rand()%W,rand()%H);
  }
  void target(int&x,int&y)const{
    x=(int)px;y=(int)py;
    int own=get(x,y);
    if((own==TREE||own==BUSH)&&(x+.5f-px)*cosf(a)+(y+.5f-py)*sinf(a)>0)return;
    for(float d=0.6f;d<=1.6f&&x==(int)px&&y==(int)py;d+=0.2f){x=(int)std::floor(px+cosf(a)*d);y=(int)std::floor(py+sinf(a)*d);}
  }
  bool freeAt(float x,float y)const{
    for(float i:{-.2f,.2f})for(float j:{-.2f,.2f}){int cx=(int)std::floor(x+i),cy=(int)std::floor(y+j);int t=get(cx,cy);bool in=cx>=0&&cy>=0&&cx<W&&cy<H;
      if(in&&t==TREE){if(std::hypot(x-cx-.5f,y-cy-.5f)<.3f&&std::hypot(x-cx-.5f,y-cy-.5f)<std::hypot(px-cx-.5f,py-cy-.5f))return false;continue;}
      if(!(open(cx,cy)||t==DOOR||(in&&t==BUSH))||animalAt(cx,cy)>=0)return false;}
    return true;
  }
  void move(float fwd,float side,float dt){
    if(fwd||side){sleep=false;stam=cl(stam-dt*0.15f);}
    float k=(stam<15||warm<25?1.3f:2.5f)*dt/std::max(1.f,std::hypot(fwd,side));
    float x=px+(cosf(a)*fwd-sinf(a)*side)*k,y=py+(sinf(a)*fwd+cosf(a)*side)*k;
    if(freeAt(x,py))px=x;
    if(freeAt(px,y))py=y;
  }
  void damage(int i,int d){
    Animal&v=animals[i];v.hp-=d;sfx|=1<<2;v.hurt=0.25f;
    if(v.hp>0){msg="Попадание!";return;}
    const int m[4]={2,1,4,6},h[4]={1,1,2,3};
    meat+=m[v.kind]+(knife?1:0);hide+=h[v.kind];animals.erase(animals.begin()+i);msg="Добыча! Получены мясо и шкура.";
  }
  void action(Act act){
    if(over)return;
    if(act==SLEEP){sleep=!sleep;msg=sleep?"Вы отдыхаете. У кровати и в доме отдых лучше.":"Вы встали.";return;}
    sleep=false;
    if(act==EAT){
      if(cooked){cooked--;food=cl(food+35);msg="Жареное мясо.";}
      else if(meat){meat--;if(nearFire((int)px,(int)py)){food=cl(food+35);msg="Жареное мясо.";}else{food=cl(food+12);hp=std::max(1.f,hp-12);msg="Сырое мясо! Вам плохо.";}}
      else if(berry){berry--;food=cl(food+10);msg="Ягоды съедены.";}else msg="Есть нечего.";
      return;
    }
    if(cd>0)return;
    if(act==USE&&tool==5)act=balls?THROW:MAKESNOW;
    if(act==USE&&tool==6){action(EAT);cd=.8f;return;}
    if(act==MAKESNOW){cd=1.2f;balls=std::min(20,balls+3);sfx|=1<<0;warm=cl(warm-1.5f);msg="Слеплены снежки.";return;}
    if(act==THROW){
      if(!balls){msg="Сначала слепите снежки.";return;}
      balls--;cd=0.6f;swing=0.35f;shots.push_back({px,py,0.7f,cosf(a)*8,sinf(a)*8,1.2f});return;
    }
    if(stam<5){msg="Нет сил. Отдохните.";return;}
    cd=0.7f;swing=0.35f;stam=cl(stam-2);sfx|=1<<1;
    int x,y;target(x,y);int t=get(x,y),v=animalAt(x,y);bool in=x>=0&&y>=0&&x<W&&y<H;
    if(v>=0){damage(v,tool==1?3:tool==2?2:1);return;}
    if(!in)return;
    int&m=map[y*W+x];
    if(t==CATCH){meat++;hide++;m=TRAP;sfx|=1<<3;msg="В ловушке заяц.";}
    else if(t==PART){parts++;m=GRASS;sfx|=1<<3;msg="Найдена деталь радио!";}
    else if(t==NOTE){
      static const char* N[4]={"«Радио в избушке цело, но без трёх деталей.»","«Ящики с деталями мы растеряли в метель.»","«Волки боятся огня. Не давайте ему гаснуть.»","«Если слышите это, спасатели придут на 14-е сутки.»"};
      msg=N[notes%4];notes++;m=GRASS;sfx|=1<<3;}
    else if(t==RADIO){if(radio)msg="Вас слышат. Держитесь до 14-х суток.";else if(parts>=3){radio=true;sfx|=1<<3;msg="Радио ожило! Спасатели придут на 14-е сутки.";}else msg="Не хватает деталей: нужно 3.";}
    else if(t==WATER&&tool==4){if(rand()%100<40){meat++;sfx|=1<<3;msg="Поймали рыбу!";}else msg="Не клюёт...";warm=cl(warm-1);}
    else if(t==TREE){if(aim!=y*W+x){aim=y*W+x;chop=0;}if(++chop<(tool==2?2:5))msg="Рубите дерево...";else{aim=-1;wood+=tool==2?5:3;m=STUMP;msg="Дерево упало.";}}
    else if(t==PEBBLE){stone++;m=GRASS;msg="Подобран камень.";}
    else if(t==ROCK){if(tool==3){stone+=3;m=GRASS;msg="Валун расколот: +3 камня.";}else msg="Выберите кирку.";}
    else if(t==BUSH){berry+=2;m=GRASS;msg="+2 рябины";}
    else if(t==WATER){water=cl(water+30);warm=cl(warm-5);msg="Напились из проруби.";}
    else if(t==FIRE&&wood>0){wood--;for(auto&f:fires)if(f.x==x&&f.y==y)f.fuel+=60;msg="Подбросили дров.";}
    else if(t==BENCH)msg="Верстак: откройте Крафт.";
  }
  bool craft(int r){
    const Cost&c=RECIPES[r];int x,y;target(x,y);int t=get(x,y);bool in=x>=0&&y>=0&&x<W&&y<H;
    if(c.needBench&&!near((int)px,(int)py,BENCH,2)){msg="Подойдите к верстаку.";return false;}
    if(wood<c.wood||stone<c.stone||hide<c.hide){msg="Не хватает ресурсов.";return false;}
    if(r==R_REMOVE){
      if(!in||(t!=WALL&&t!=DOOR&&t!=BED&&t!=BENCH&&t!=CHEST&&t!=TRAP)){msg="Встаньте лицом к постройке.";return false;}
      wood+=t==BENCH?3:2;map[y*W+x]=GRASS;msg="Разобрано.";return true;
    }
    if(r==R_COOK){if(!meat||!nearFire((int)px,(int)py)){msg="Нужны сырое мясо и костёр рядом.";return false;}cooked+=meat;meat=0;msg="Мясо пожарено впрок.";return true;}
    if(r==R_STORE||r==R_TAKE){
      if(!in||t!=CHEST){msg="Встаньте лицом к сундуку.";return false;}
      int*own[5]={&wood,&stone,&hide,&meat,&cooked};
      for(int i=0;i<5;i++){int&from=r==R_STORE?*own[i]:box[i],&to=r==R_STORE?box[i]:*own[i];to+=from;from=0;}
      msg=r==R_STORE?"Всё сложено в сундук.":"Всё забрано из сундука.";return true;
    }
    if(r<=R_BED||r==R_CHEST||r==R_TRAP){
      if(!in||!(t==GRASS||t==STUMP||t==PEBBLE)||animalAt(x,y)>=0){msg="Перед вами нет свободного места.";return false;}
      const int tiles[5]={FIRE,BENCH,WALL,DOOR,BED};map[y*W+x]=r==R_CHEST?CHEST:r==R_TRAP?TRAP:tiles[r];
      if(r==R_FIRE)fires.push_back({x,y,150});
    }else{
      bool*own[5]={&spear,&knife,&axe,&pick,&coat};bool&o=r==R_ROD?rod:*own[r-R_SPEAR];
      if(o){msg="Это уже есть.";return false;}
      o=true;
    }
    wood-=c.wood;stone-=c.stone;hide-=c.hide;msg="Готово!";return true;
  }
  void step(Animal&v,int sx,int sy){
    int x=v.x+sx,y=v.y+sy;
    if((sx||sy)&&open(x,y)&&animalAt(x,y)<0&&!(x==(int)px&&y==(int)py)&&!((v.kind==WOLF||v.kind==BEAR)&&nearFire(x,y))){v.x=x;v.y=y;v.a=atan2f((float)sx,(float)sy);}
  }
  void second(){
    time++;
    if((int)time%60==0){ // лес понемногу восстанавливается
      for(int&t:map)if(t==STUMP&&rand()%100<4)t=TREE;
      int bushes=0,pebbles=0;for(int t:map){bushes+=t==BUSH;pebbles+=t==PEBBLE;}
      int x=rand()%W,y=rand()%H;
      if(map[y*W+x]==GRASS&&!near(x,y,WALL,3)&&std::hypot(x-px,y-py)>6){if(bushes<30)map[y*W+x]=BUSH;else if(pebbles<60)map[y*W+x]=PEBBLE;}
    }
    if(storm>0)storm--;else if(time>CYCLE/2&&rand()%1100==0){storm=180+rand()%180;msg="Начинается метель! Ищите укрытие.";}
    for(int&t:map)if(t==TRAP&&rand()%300==0)t=CATCH;
    for(int j=-5;j<=5;j++)for(int i=-5;i<=5;i++){int x=(int)px+i,y=(int)py+j;if(x>=0&&y>=0&&x<W&&y<H&&i*i+j*j<=26)seen[y*W+x]=1;}
    if(goal<GOALS){
      int bx=(int)px,by=(int)py;auto has=[&](int tile){for(int t:map)if(t==tile)return true;return false;};
      const bool done[GOALS]={wood>=10,has(BENCH),!fires.empty(),indoors()&&!near(bx,by,LOG,2),has(BED),has(CHEST),has(TRAP)||has(CATCH),std::hypot(px-hx,py-hy)<4,parts>=3,radio};
      if(done[goal]){goal++;cooked+=1;sfx|=1<<3;msg="Цель выполнена! +1 жареное мясо.";}
    }
    int x0=(int)px,y0=(int)py;bool n=night(),f0=nearFire(x0,y0),home=indoors(),bed=near(x0,y0,BED,1);
    food=cl(food-0.1f);water=cl(water-0.13f);
    stam=cl(stam+(sleep?(bed?4:f0?2.5f:1.2f):0.2f));
    float cold=(0.12f+0.33f*(1-light()))*(home?0.25f:1)*(coat?0.6f:1)*(storm>0&&!home?2:1);
    warm=cl(warm+(f0?3:-cold));
    int bad=(food<=0)+(water<=0)+(warm<=0);
    hp=cl(hp-bad*1.5f+(!bad&&food>40&&water>40?(sleep&&(f0||home)?0.8f:0.1f):0));
    for(auto&f:fires)if(--f.fuel<=0)map[f.y*W+f.x]=GRASS;
    fires.erase(std::remove_if(fires.begin(),fires.end(),[](const Fire&f){return f.fuel<=0;}),fires.end());
    if(!n)animals.erase(std::remove_if(animals.begin(),animals.end(),[](const Animal&v){return v.kind==WOLF;}),animals.end());
    int sx=x0+(rand()%2?9:-9),sy=y0+rand()%15-7;
    if(n&&count(WOLF)<3&&rand()%100<4){spawn(WOLF,sx,sy);msg="Вы слышите вой...";sfx|=1<<4;}
    else if(count(HARE)<4&&rand()%100<6)spawn(HARE,sx,sy);
    else if(count(DEER)<2&&rand()%100<3)spawn(DEER,sx,sy);
    else if(time>120&&!count(BEAR)&&rand()%200<1)spawn(BEAR,sx,sy);
    for(auto&v:animals){
      if(v.stun>0){v.stun--;continue;}
      int dx=x0-v.x,dy=y0-v.y,dist=std::abs(dx)+std::abs(dy);
      int ux=(dx>0)-(dx<0),uy=(dy>0)-(dy<0);bool horiz=std::abs(dx)>=std::abs(dy);
      bool hunter=v.kind==WOLF||(v.kind==BEAR&&dist<6);
      if(hunter){
        if(dist==1){if(!f0){hp=cl(hp-(v.kind==BEAR?18:8));sleep=false;msg=v.kind==BEAR?"Медведь бьёт лапой!":"Волк кусает!";}continue;}
        int ox=v.x,oy=v.y;step(v,horiz?ux:0,horiz?0:uy);if(v.x==ox&&v.y==oy)step(v,horiz?0:ux,horiz?uy:0);
      }else if(dist<5&&v.kind!=BEAR){
        int ox=v.x,oy=v.y;step(v,horiz?-ux:0,horiz?0:-uy);if(v.x==ox&&v.y==oy)step(v,horiz?0:(rand()%2?1:-1),horiz?(rand()%2?1:-1):0);
      }else if(rand()%4==0){bool h=rand()%2;int d=rand()%2?1:-1;step(v,h?d:0,h?0:d);}
    }
    if(hp<=0){over=true;msg="Вы не выжили.";}else if(time>=CYCLE*DAYS){if(radio){over=won=true;msg="Победа! Спасатели рядом.";}else msg="Спасатели не знают, где вы. Почините радио!";}
  }
  template<class F>void fields(F f){
    f(map);f(px);f(py);f(a);f(hp);f(food);f(water);f(warm);f(stam);f(time);f(acc);
    f(wood);f(stone);f(hide);f(berry);f(meat);f(balls);f(spear);f(knife);f(axe);f(pick);f(coat);
    f(cooked);f(parts);f(notes);f(goal);f(box);f(hx);f(hy);f(rod);f(radio);f(storm);f(seen);
  }
  bool save(const char*path){
    std::string tmp=std::string(path)+".tmp";FILE*file=fopen(tmp.c_str(),"wb");if(!file)return false;
    int head=15,nf=(int)fires.size(),na=(int)animals.size();bool ok=fwrite(&head,4,1,file)==1;
    fields([&](auto&v){ok&=fwrite(&v,sizeof v,1,file)==1;});
    ok&=fwrite(&nf,4,1,file)==1&&fwrite(&na,4,1,file)==1;
    ok&=fwrite(fires.data(),sizeof(Fire),nf,file)==(size_t)nf&&fwrite(animals.data(),sizeof(Animal),na,file)==(size_t)na;
    ok&=fclose(file)==0;return ok&&rename(tmp.c_str(),path)==0;
  }
  bool load(const char*path){
    FILE*file=fopen(path,"rb");if(!file)return false;
    Game g;int head=0,nf=0,na=0;bool ok=fread(&head,4,1,file)==1&&head==15;
    g.fields([&](auto&v){ok=ok&&fread(&v,sizeof v,1,file)==1;});
    ok=ok&&fread(&nf,4,1,file)==1&&fread(&na,4,1,file)==1&&nf>=0&&na>=0&&nf<=W*H&&na<=W*H;
    if(ok){g.fires.resize(nf);g.animals.resize(na);ok=fread(g.fires.data(),sizeof(Fire),nf,file)==(size_t)nf&&fread(g.animals.data(),sizeof(Animal),na,file)==(size_t)na;}
    fclose(file);if(ok){*this=g;msg="Игра загружена.";}return ok;
  }
  void update(float dt){
    if(over)return;
    cd=std::max(0.f,cd-dt);swing=std::max(0.f,swing-dt);
    for(auto&v:animals){float k=(v.kind==HARE?2.2f:1.15f)*dt;v.rx+=std::max(-k,std::min(k,v.x-v.rx));v.ry+=std::max(-k,std::min(k,v.y-v.ry));v.hurt=std::max(0.f,v.hurt-dt);}
    for(size_t i=0;i<shots.size();){
      Ball&b=shots[i];b.x+=b.vx*dt;b.y+=b.vy*dt;b.h+=b.vh*dt;b.vh-=5*dt;
      int hit=-1;for(size_t k=0;k<animals.size();k++)if(std::hypot(animals[k].rx+.5f-b.x,animals[k].ry+.5f-b.y)<0.5f&&b.h<1.3f)hit=(int)k;
      int t=get((int)std::floor(b.x),(int)std::floor(b.y));
      if(hit>=0){animals[hit].stun=3;damage(hit,1);}
      if(hit>=0||b.h<0||t==TREE||t==CLIFF||t==WALL)shots.erase(shots.begin()+i);else i++;
    }
    acc+=dt;if(acc>=1){acc-=1;second();}
  }
};
