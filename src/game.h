// Логика игры без графики
#pragma once
#include <cmath>
#include <cstdlib>
#include <vector>
#include <algorithm>
enum Tile { GRASS, TREE, ROCK, BUSH, WATER, FIRE, STUMP, PEBBLE };
enum Act { USE, EAT, MAKEFIRE, SPEAR, SLEEP };
const int W=32, H=32; const float DAY=90;
struct Fire { int x,y; float fuel; };
struct Wolf { int x,y,hp; };
struct Game {
  int map[W*H]={}; float px=16.5f,py=16.5f,a=0,hp=100,food=80,water=80,warm=100,stam=100,cd=0,time=0,acc=0;
  int wood=0,stone=0,berry=0,meat=0,chop=0,aim=-1; bool spear=false,sleep=false,over=false;
  std::vector<Fire> fires; std::vector<Wolf> wolves; const char* msg="Подойдите к дереву и нажмите Бить.";
  static float cl(float v){return std::max(0.f,std::min(100.f,v));}
  int get(int x,int y)const{return x<0||y<0||x>=W||y>=H?TREE:map[y*W+x];}
  bool night()const{return std::fmod(time,DAY)>DAY*0.6f;}
  bool nearFire(int x,int y)const{for(auto&f:fires)if(std::abs(f.x-x)+std::abs(f.y-y)<=3)return true;return false;}
  int wolfAt(int x,int y)const{for(size_t i=0;i<wolves.size();i++)if(wolves[i].x==x&&wolves[i].y==y)return (int)i;return -1;}
  bool open(int x,int y)const{int t=get(x,y);return t==GRASS||t==STUMP||t==PEBBLE;}
  void reset(){
    *this=Game();
    for(int&t:map){int r=rand()%100;t=r<18?TREE:r<22?ROCK:r<29?BUSH:r<33?PEBBLE:GRASS;}
    for(int k=0;k<9;k++){int x=rand()%(W-3),y=rand()%(H-3);for(int j=0;j<6;j++){int i=rand()%3;map[(y+i)*W+x+rand()%3]=WATER;}}
    for(int y=14;y<19;y++)for(int x=14;x<19;x++)map[y*W+x]=GRASS;
    map[16*W+19]=TREE;map[18*W+16]=PEBBLE;
  }
  void target(int&x,int&y)const{
    x=(int)px;y=(int)py;
    for(float d=0.6f;d<=1.6f&&x==(int)px&&y==(int)py;d+=0.2f){x=(int)std::floor(px+cosf(a)*d);y=(int)std::floor(py+sinf(a)*d);}
  }
  bool freeAt(float x,float y)const{
    for(float i:{-.2f,.2f})for(float j:{-.2f,.2f}){int cx=(int)std::floor(x+i),cy=(int)std::floor(y+j);if(!open(cx,cy)||wolfAt(cx,cy)>=0)return false;}
    return true;
  }
  void move(float fwd,float side,float dt){
    if(fwd||side){sleep=false;stam=cl(stam-dt*0.8f);}
    float k=(stam<15||warm<25?1.3f:2.5f)*dt/std::max(1.f,std::hypot(fwd,side));
    float x=px+(cosf(a)*fwd-sinf(a)*side)*k,y=py+(sinf(a)*fwd+cosf(a)*side)*k;
    if(freeAt(x,py))px=x;
    if(freeAt(px,y))py=y;
  }
  void action(Act act){
    if(over)return;
    if(act==SLEEP){sleep=!sleep;msg=sleep?"Вы отдыхаете.":"Вы встали.";return;}
    sleep=false;int x,y;target(x,y);int t=get(x,y);bool in=x>=0&&y>=0&&x<W&&y<H;
    if(act==USE){
      if(cd>0)return;
      if(stam<5){msg="Нет сил. Отдохните.";return;}
      cd=0.9f;stam=cl(stam-4);int w=wolfAt(x,y);
      if(w>=0){wolves[w].hp-=spear?2:1;msg="Удар по волку!";if(wolves[w].hp<=0){wolves.erase(wolves.begin()+w);meat+=2;msg="Волк побеждён. +2 мяса";}}
      else if(t==TREE&&in){if(aim!=y*W+x){aim=y*W+x;chop=0;}if(++chop<4)msg="Рубите дерево...";else{aim=-1;wood+=3;map[y*W+x]=STUMP;msg="+3 дров";}}
      else if(t==PEBBLE){stone++;map[y*W+x]=GRASS;msg="Подобран камень.";}
      else if(t==ROCK)msg="Валун руками не разбить.";
      else if(t==BUSH){berry+=2;map[y*W+x]=GRASS;msg="+2 рябины";}
      else if(t==WATER){water=cl(water+30);warm=cl(warm-5);msg="Напились из проруби.";}
      else if(t==FIRE&&wood>0){wood--;for(auto&f:fires)if(f.x==x&&f.y==y)f.fuel+=20;msg="Подбросили дров.";}
    }else if(act==EAT){
      if(meat){meat--;if(nearFire((int)px,(int)py)){food=cl(food+35);msg="Жареное мясо.";}else{food=cl(food+12);hp=std::max(1.f,hp-12);msg="Сырое мясо! Вам плохо.";}}
      else if(berry){berry--;food=cl(food+15);msg="Ягоды съедены.";}else msg="Есть нечего.";
    }else if(act==MAKEFIRE){
      if(wood<3||stone<1||!(t==GRASS||t==STUMP)||wolfAt(x,y)>=0){msg="Нужно 3 дров, 1 камень и место.";return;}
      if(rand()%100<35){wood--;msg="Ветер задул огонь.";return;}
      wood-=3;stone--;map[y*W+x]=FIRE;fires.push_back({x,y,45});msg="Костёр горит.";
    }else if(act==SPEAR){
      if(!spear&&wood>=2&&stone>=2){wood-=2;stone-=2;spear=true;msg="Копьё готово.";}else msg=spear?"Копьё уже есть.":"Нужно 2 дров и 2 камня.";
    }
  }
  void second(){
    time++;int x0=(int)px,y0=(int)py;bool n=night(),w=nearFire(x0,y0);
    food=cl(food-(warm<50?0.8f:0.45f));water=cl(water-(sleep?0.4f:0.8f));
    stam=cl(stam+(sleep?(w?5:2.5f):-0.25f));warm=cl(warm+(w?6:n?-2.5f:-0.6f));
    int bad=(food<=0)+(water<=0)+(warm<=0);
    hp=cl(hp-bad*3+(!bad&&food>50&&water>50?(sleep&&w?1.5f:0.2f):0));
    for(auto&f:fires)if(--f.fuel<=0)map[f.y*W+f.x]=GRASS;
    fires.erase(std::remove_if(fires.begin(),fires.end(),[](const Fire&f){return f.fuel<=0;}),fires.end());
    if(!n)wolves.clear();
    else if(wolves.size()<3&&rand()%100<12){int x=x0+(rand()%2?6:-6),y=y0+rand()%9-4;if(get(x,y)==GRASS&&!nearFire(x,y)){wolves.push_back({x,y,4});msg="Вы слышите вой...";}}
    for(auto&v:wolves){
      int dx=x0-v.x,dy=y0-v.y;
      if(std::abs(dx)+std::abs(dy)==1){if(!w){hp=cl(hp-12);sleep=false;msg="Волк кусает!";}continue;}
      int sx=(dx>0)-(dx<0),sy=(dy>0)-(dy<0);bool horiz=std::abs(dx)>=std::abs(dy);
      for(int k=0;k<2;k++){
        bool h=(k==0)==horiz;int x=v.x+(h?sx:0),y=v.y+(h?0:sy);
        if((x!=v.x||y!=v.y)&&open(x,y)&&!nearFire(x,y)&&wolfAt(x,y)<0&&!(x==x0&&y==y0)){v.x=x;v.y=y;break;}
      }
    }
    if(hp<=0){over=true;msg="Вы не выжили.";}else if(time>=DAY*3){over=true;msg="Победа! Спасатели рядом.";}
  }
  void update(float dt){if(over)return;cd=std::max(0.f,cd-dt);acc+=dt;if(acc>=1){acc-=1;second();}}
};
