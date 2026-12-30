#include "raylib.h"
#include "gfx.h"
#include "audio.h"
#include "icons.h"
#include <ctime>
#include <cstdio>
struct Settings {
  int ver=5,vol=2,blur=1,quality=1,fps=60,showFps=0,bob=1,sens=2,size=1,alpha=1;
  // действие, крафт, сон (x от правого края), джойстик (x от левого)
  float pos[4][2]={{15,18},{12,44},{32,13},{24,24}};
};
static const char* PATH="/data/data/com.taiga.game/files/settings.bin";
static Settings cfg;
static const char* SAVE="/data/data/com.taiga.game/files/game.sav";
static void load(){FILE*f=fopen(PATH,"rb");if(!f)return;Settings s;if(fread(&s,sizeof s,1,f)==1&&s.ver==cfg.ver)cfg=s;fclose(f);}
static void save(){FILE*f=fopen(PATH,"wb");if(!f)return;fwrite(&cfg,sizeof cfg,1,f);fclose(f);}
static Font font;static float u=10;
static void text(const char*s,float x,float y,float size,Color c=WHITE,bool center=false){
  if(center)x-=MeasureTextEx(font,s,size,0).x/2;
  DrawTextEx(font,s,{x+size*.07f,y+size*.07f},size,0,Fade(BLACK,.7f*c.a/255));DrawTextEx(font,s,{x,y},size,0,c);
}
// деревянная доска с инеем
static void plank(Rectangle r,float al,bool hot=false){
  DrawRectangleRounded({r.x,r.y+u,r.width,r.height},.3f,8,Fade(BLACK,.35f*al));
  DrawRectangleRounded(r,.3f,8,Fade(hot?Color{168,104,48,255}:Color{92,62,42,255},al));
  for(int i=1;i<3;i++)DrawLineEx({r.x+u,r.y+r.height*i/3},{r.x+r.width-u,r.y+r.height*i/3},u*.25f,Fade({60,38,24,255},al*.8f));
  DrawRectangleRounded({r.x+u*.6f,r.y-u*.3f,r.width-u*1.2f,u*1.2f},1,6,Fade({232,242,250,255},al));
  for(float k:{.2f,.55f,.8f})DrawTriangle({r.x+r.width*k-u*.5f,r.y+u*.5f},{r.x+r.width*k,r.y+u*2.2f},{r.x+r.width*k+u*.5f,r.y+u*.5f},Fade({200,226,245,255},al));
}
static void button(Vector2 c,float r,int ic,float al,bool busy){
  DrawCircleV(c,r*1.07f,Fade({200,226,245,255},al*.8f));
  DrawCircleV(c,r,Fade(busy?Color{40,30,24,255}:Color{92,62,42,255},al));
  icon(ic,c,r*.58f,std::min(1.f,al+.35f));
}
enum State { MENU, PLAY, CRAFT, SETTINGS, LAYOUT, MAP };
int main(){
  srand(time(nullptr));InitWindow(0,0,"Frostbound");load();SetTargetFPS(cfg.fps);
  int cp[95+256],n=0;for(int c=32;c<127;c++)cp[n++]=c;for(int c=0x400;c<0x500;c++)cp[n++]=c;
  font=LoadFontEx("font.ttf",96,cp,n);SetTextureFilter(font.texture,TEXTURE_FILTER_BILINEAR);
  Game g;g.reset();bool saved=g.load(SAVE),confirm=false;float autosave=0;Game menu;Gfx gfx;gfx.init();
  auto makeMenu=[&](){menu=g;menu.animals.clear();menu.px=20.5f;menu.py=20.5f;
    for(int x=21;x<30;x++)for(int y=19;y<23;y++)menu.map[y*W+x]=GRASS;
    menu.spawn(WOLF,25,20);menu.spawn(WOLF,27,22);menu.spawn(WOLF,28,19);
    for(auto&w:menu.animals)w.a=-PI/2;};
  makeMenu();
  State state=MENU,back=MENU;int stickId=-1,lookId=-1,dragged=-1,prev[10],np=0;Vector2 last={};float pitch=0,bob=0,stateT=0,fade=1;
  bool quit=false;Audio audio;audio.init();float stepAt=0,howl=8;
  Camera3D cam={};cam.up={0,1,0};cam.fovy=60;cam.projection=CAMERA_PERSPECTIVE;
  float mf=0,ms=0,turnLeft=0,pitchTo=0;
  auto owned=[&](int i){return i==1?g.spear:i==2?g.axe:i==3?g.pick:i==4?g.rod:true;};
  auto go=[&](State s){if(state==PLAY&&saved&&!g.over)g.save(SAVE);confirm=false;state=s;stateT=0;stickId=lookId=dragged=-1;};
  while(!quit&&!WindowShouldClose()){
    float dt=std::min(GetFrameTime(),.1f),sw=GetScreenWidth(),sh=GetScreenHeight();u=sh/100;stateT+=dt;fade=std::max(0.f,fade-dt*1.2f);
    int ids[10],cnt=std::min(GetTouchPointCount(),10);Vector2 pts[10];bool fresh[10];
    for(int i=0;i<cnt;i++){ids[i]=GetTouchPointId(i);pts[i]=GetTouchPosition(i);fresh[i]=true;for(int k=0;k<np;k++)if(prev[k]==ids[i])fresh[i]=false;}
    np=cnt;for(int i=0;i<cnt;i++)prev[i]=ids[i];
    bool tapped=false;Vector2 tap={-1,-1};for(int i=0;i<cnt;i++)if(fresh[i]){tapped=true;tap=pts[i];}
    auto hit=[&](Rectangle r){if(!tapped||stateT<.25f||!CheckCollisionPointRec(tap,r))return false;tapped=false;return true;};
    float rad=u*(7.5f+cfg.size*1.6f),al=.35f+cfg.alpha*.22f;
    Vector2 btn[3];for(int b=0;b<3;b++)btn[b]={sw-u*cfg.pos[b][0],sh-u*cfg.pos[b][1]};
    Vector2 home={u*cfg.pos[3][0],sh-u*cfg.pos[3][1]},knob=home,gear={sw-u*9,u*9};
    bool inMenu=state==MENU||(back==MENU&&(state==SETTINGS||state==LAYOUT));
    float fwd=0,side=0;
    if(state==PLAY){
      bool stickOn=false,lookOn=false;
      for(int i=0;i<cnt;i++){
        Vector2 p=pts[i];int id=ids[i];
        if(fresh[i]){
          bool used=false;
          if(g.over){if(stateT>.5f){g.reset();makeMenu();go(MENU);fade=1;}used=true;}
          else if(CheckCollisionPointCircle(p,{sw-u*24,u*9},u*7)){go(MAP);used=true;}
          else if(CheckCollisionPointCircle(p,gear,u*8)){back=PLAY;go(SETTINGS);used=true;}
          for(int b=0;b<3&&!used&&state==PLAY;b++)if(CheckCollisionPointCircle(p,btn[b],b?rad:rad*1.3f)){
            used=true;
            if(b==0)g.action(USE);else if(b==1)go(CRAFT);else g.action(SLEEP);
          }
          for(int i=0;i<7&&!used&&state==PLAY;i++)if(CheckCollisionPointRec(p,{sw/2+(i-3.5f)*u*13,sh-u*14,u*12,u*12})){
            used=true;
            if(!owned(i))g.msg="Сначала сделайте этот предмет в крафте.";
            else if(i==5&&g.tool==5)g.action(MAKESNOW);
            else g.tool=i;
          }
          if(!used){if(stickId<0&&CheckCollisionPointCircle(p,home,u*22))stickId=id;else{lookId=id;last=p;}}
        }
        if(id==stickId){
          stickOn=true;float dx=p.x-home.x,dy=p.y-home.y,k=std::max(1.f,std::hypot(dx,dy)/(u*14));
          dx/=k;dy/=k;knob={home.x+dx,home.y+dy};side=dx/(u*14);fwd=-dy/(u*14);
        }else if(id==lookId){
          lookOn=true;float s=.0025f+cfg.sens*.0018f;turnLeft+=(p.x-last.x)*s;pitchTo=Clamp(pitchTo-(p.y-last.y)*s*.7f,-1.25f,.8f);last=p;
        }
      }
      if(!stickOn)stickId=-1;
      if(!lookOn)lookId=-1;
      float k=std::min(1.f,dt*9);mf+=(fwd-mf)*k;ms+=(side-ms)*k;
      float turn=turnLeft*std::min(1.f,dt*20);g.a+=turn;turnLeft-=turn;pitch+=(pitchTo-pitch)*std::min(1.f,dt*20);
      if(std::fabs(mf)<.02f)mf=0;
      if(std::fabs(ms)<.02f)ms=0;
      float ox=g.px,oy=g.py;if(!g.over)g.move(mf,ms,dt);g.update(dt);bob+=std::hypot(g.px-ox,g.py-oy)*4.5f;
      autosave+=dt;
      if(g.over){if(saved){remove(SAVE);saved=false;}}
      else if(!saved||autosave>5){g.save(SAVE);saved=true;autosave=0;}
    }
    { // звук
      float v=cfg.vol*.33f;bool play=state==PLAY;
      audio.loop(S_WIND,v*(inMenu?.8f:play?.3f+(g.storm>0?.7f:0):0));
      audio.loop(S_FIRE,play&&g.nearFire((int)g.px,(int)g.py)?v*.8f:0);
      if(play){
        if(bob-stepAt>PI/2){stepAt=bob;audio.play(S_STEP,v*.5f);}
        for(int i=0;i<5;i++)if(g.sfx&(1<<i))audio.play(i==0?S_STEP:i,v);
        g.sfx=0;
      }
      howl-=dt;if(inMenu&&howl<0){howl=9+rand()%8;audio.play(S_HOWL,v*.6f);}
    }
    static float amp=0;amp+=((std::fabs(mf)+std::fabs(ms)>.1f?1:0)-amp)*std::min(1.f,dt*6);
    View view;view.storm=g.storm>0?1:0;view.blur=cfg.blur;view.quality=cfg.quality;view.menu=inMenu;view.pitch=pitch;view.step=bob;
    if(inMenu){
      float a=sinf(GetTime()*.1f)*.25f;menu.a=a;
      for(auto&w:menu.animals){w.rx=w.x+sinf(GetTime()*.3f+w.y)*.7f;w.ry=w.y;}
      cam.position={menu.px,.85f,menu.py};cam.target={menu.px+cosf(a),.9f,menu.py+sinf(a)};
      gfx.render(menu,cam,view,dt);
    }else{
      float eye=(g.sleep?.35f:.75f)+(cfg.bob?sinf(bob*2)*.035f*amp:0);
      cam.position={g.px,eye,g.py};cam.target={g.px+cosf(g.a),eye+tanf(pitch),g.py+sinf(g.a)};
      gfx.render(g,cam,view,dt);
    }
    BeginDrawing();gfx.present();
    if(state==MENU){
      DrawRectangleGradientH(0,0,sw*.7f,sh,Fade({4,10,24,255},.85f),Fade(BLACK,0));
      auto ease=[&](float d){float t=Clamp((stateT-d)/.8f,0,1);return 1-(1-t)*(1-t)*(1-t);};
      float a=ease(.1f);
      // логотип: снежный кристалл
      Vector2 o={u*20,u*20};float spin=GetTime()*.15f;
      for(int i=0;i<6;i++){float q=spin+i*PI/3;Vector2 d={cosf(q),sinf(q)},e={o.x+d.x*u*11*a,o.y+d.y*u*11*a},m={o.x+d.x*u*6*a,o.y+d.y*u*6*a};
        DrawLineEx(o,e,u*.8f,Fade({200,230,255,255},a));
        for(float s:{-.8f,.8f})DrawLineEx(m,{m.x+cosf(q+s)*u*4*a,m.y+sinf(q+s)*u*4*a},u*.6f,Fade({200,230,255,255},a));}
      DrawCircleV(o,u*2,Fade({242,169,59,255},a));
      text("FROSTBOUND",u*35-(1-ease(.4f))*u*30,u*11,u*15,Fade({232,244,255,255},ease(.4f)));
      text("тайга помнит каждый костёр",u*37,u*29,u*4.2f,Fade({170,200,225,255},ease(.7f)));
      const char* items[4]={saved?"Продолжить":"Выживать",confirm?"Стереть и начать?":"Новая игра","Настройки","Выход"};
      for(int i=0;i<4;i++){float e=ease(.8f+i*.15f);Rectangle r={u*10-(1-e)*u*60,u*(39+i*15),u*56,u*12};
        plank(r,e,i==0);text(items[i],r.x+r.width/2,r.y+u*3.2f,u*5.5f,Fade(WHITE,e),true);
        if(!hit(r))continue;
        if(i==0){go(PLAY);fade=1;}
        if(i==1){
          if(saved&&!confirm)confirm=true;
          else{remove(SAVE);saved=false;g.reset();makeMenu();pitch=pitchTo=turnLeft=0;go(PLAY);fade=1;}
        }
        if(i==2){back=MENU;go(SETTINGS);}
        if(i==3)quit=true;
      }
    }else if(state==PLAY){
      { // шкалы
        const int ic[5]={I_HEART,I_FOOD,I_DROP,I_TEMP,I_BOLT};const float val[5]={g.hp,g.food,g.water,g.warm,g.stam};
        const Color cl[5]={{232,70,66,255},{220,140,60,255},{80,170,240,255},{250,200,80,255},{150,220,120,255}};
        static float shown[5]={100,90,90,100,100};
        for(int i=0;i<5;i++){shown[i]+=(val[i]-shown[i])*std::min(1.f,dt*5);float y=u*(5+i*5.6f);icon(ic[i],{u*7,y},u*2.4f);
          DrawRectangleRounded({u*11,y-u*1.3f,u*30,u*2.6f},1,6,Fade(BLACK,.45f));
          if(shown[i]>2)DrawRectangleRounded({u*11,y-u*1.3f,u*.3f*shown[i],u*2.6f},1,6,cl[i]);}
        const int ri[4]={I_WOOD,I_STONE,I_HIDE,I_BOLT};const int rv[3]={g.wood,g.stone,g.hide};
        for(int i=0;i<3;i++){float x=u*(48+i*14);icon(ri[i],{x,u*6},u*2.6f);text(TextFormat("%d",rv[i]),x+u*4,u*3.8f,u*4.5f);}
      }
      float t=std::fmod(g.time,CYCLE);int left=(int)(t<DAYLEN?DAYLEN-t:CYCLE-t);
      icon(t<DAYLEN?I_FIRE:I_SLEEP,{u*92,u*6},u*2.6f);
      text(TextFormat("%d/14  %d:%02d",std::min(DAYS,1+(int)(g.time/CYCLE)),left/60,left%60),u*96,u*3.8f,u*4.5f);
      if(g.indoors())icon(I_DOOR,{u*124,u*6},u*3);
      text(g.msg,sw/2,sh-u*22,u*3.8f,{255,214,140,255},true);
      text(g.goal<GOALS?GOAL[g.goal]:"Доживите до 14-х суток",u*4,u*32,u*3.2f,{190,235,190,255});
      text("+",sw/2,sh/2-u*3,u*6,WHITE,true);
      if(cfg.showFps)text(TextFormat("%d FPS",GetFPS()),sw-u*18,sh-u*6,u*4);
      { // компас
        float hx=20.5f,hz=20.5f;
        for(int i=0;i<W*H;i++)if(g.map[i]==BED){hx=i%W+.5f;hz=i/W+.5f;break;}
        float cx=sw*.55f,cw=u*24;DrawRectangleRounded({cx-cw,u*11,cw*2,u*6},.5f,8,Fade(BLACK,.3f));
        auto mark=[&](float ang,const char*s){float d=std::remainder(ang-g.a,2*PI);if(std::fabs(d)<1.4f)text(s,cx+d/1.4f*cw*.9f,u*12,u*3.8f,WHITE,true);};
        mark(-PI/2,"N");mark(0,"E");mark(PI/2,"S");mark(PI,"W");
        float d=std::remainder(atan2f(hz-g.py,hx-g.px)-g.a,2*PI);if(std::fabs(d)<1.4f)icon(I_WALL,{cx+d/1.4f*cw*.9f,u*19},u*2);
      }
      DrawCircleV({sw-u*24,u*9},u*5.5f,Fade({92,62,42,255},al+.2f));icon(I_MAP,{sw-u*24,u*9},u*3.5f);
      DrawPoly(gear,8,u*5,GetTime()*10,Fade({200,226,245,255},al));DrawCircleV(gear,u*2,Fade({60,40,28,255},1));
      DrawRing(home,u*14,u*16,0,360,48,Fade({200,226,245,255},al));DrawCircleV(home,u*14,Fade({60,40,28,255},al*.5f));
      DrawCircleV(knob,u*7,Fade({92,62,42,255},std::min(1.f,al+.25f)));DrawRing(knob,u*6,u*7,0,360,32,Fade({232,242,250,255},al));
      button(btn[0],rad*1.3f,g.tool==5&&!g.balls?I_SNOW:g.tool,al,g.cd>0);
      button(btn[1],rad,I_CRAFT,al,false);button(btn[2],rad,I_SLEEP,al,false);
      { // хотбар
        static float sel=0;sel+=(g.tool-sel)*std::min(1.f,dt*14);
        for(int i=0;i<7;i++){Rectangle r={sw/2+(i-3.5f)*u*13,sh-u*14,u*12,u*12};
          DrawRectangleRounded(r,.25f,6,Fade({40,28,20,255},.65f));icon(i,{r.x+u*6,r.y+u*6},u*3.8f,owned(i)?1:.25f);
          if(i==5)text(TextFormat("%d",g.balls),r.x+u*8,r.y+u*7.5f,u*3.5f);
          if(i==6)text(TextFormat("%d",g.cooked+g.meat+g.berry),r.x+u*8,r.y+u*7.5f,u*3.5f);}
        DrawRectangleRoundedLines({sw/2+(sel-3.5f)*u*13,sh-u*14,u*12,u*12},.25f,6,{255,200,90,255});
      }
      if(g.over){DrawRectangle(0,0,sw,sh,Fade(BLACK,.6f));text(g.msg,sw/2,sh*.38f,u*9,WHITE,true);text("Коснитесь, чтобы выйти в меню",sw/2,sh*.55f,u*4.5f,WHITE,true);}
    }else if(state==CRAFT){
      float in=Clamp(stateT/.25f,0,1),slide=(1-in)*(1-in)*u*25;
      DrawRectangle(0,0,sw,sh,Fade({4,10,24,255},.8f*in));
      const int have[3]={g.wood,g.stone,g.hide},res[3]={I_WOOD,I_STONE,I_HIDE};
      for(int k=0;k<3;k++){float x=sw/2+(k-1)*u*18;icon(res[k],{x-u*3,u*5},u*2.8f);text(TextFormat("%d",have[k]),x+u,u*2.8f,u*4.5f);}
      text(g.msg,sw/2,u*9.5f,u*3.4f,{255,214,140,255},true);
      bool bench=g.near((int)g.px,(int)g.py,BENCH,2);
      const int ic[R_COUNT]={I_FIRE,I_BENCH,I_WALL,I_DOOR,I_BED,I_SPEAR,I_KNIFE,I_AXE,I_PICK,I_COAT,I_CROSS,I_CHEST,I_TRAP,I_FOOD,I_IN,I_OUT,I_ROD};
      for(int i=0;i<=R_COUNT;i++){
        Rectangle r={sw/2+(i%6-3)*u*27+u,u*(16+(i/6)*27)+slide,u*25,u*25};
        if(i==R_COUNT){plank(r,1,true);text("Назад",r.x+r.width/2,r.y+u*10,u*5,WHITE,true);if(hit(r))go(PLAY);continue;}
        const Cost&c=RECIPES[i];bool ok=g.wood>=c.wood&&g.stone>=c.stone&&g.hide>=c.hide&&(!c.needBench||bench);
        plank(r,ok?1:.5f);icon(ic[i],{r.x+u*12.5f,r.y+u*9},u*5.5f,ok?1:.5f);
        text(c.name,r.x+u*12.5f,r.y+u*15.5f,u*3,WHITE,true);
        const int need[3]={c.wood,c.stone,c.hide};float x=r.x+u*3;
        for(int k=0;k<3;k++)if(need[k]){icon(res[k],{x,r.y+u*21},u*1.7f);text(TextFormat("%d",need[k]),x+u*2,r.y+u*19.3f,u*3.2f);x+=u*7.5f;}
        if(c.needBench)icon(I_BENCH,{r.x+u*3.5f,r.y+u*4},u*2.2f);
        if(hit(r)&&g.craft(i)&&(i<=R_BED||i==R_REMOVE||i==R_CHEST||i==R_TRAP))go(PLAY);
      }
    }else if(state==SETTINGS){
      DrawRectangle(0,0,sw,sh,Fade({4,10,24,255},.75f));text("Настройки",sw/2,u*3,u*8,WHITE,true);
      const char* off[2]={"выкл","вкл"};const char* q[3]={"низкая","средняя","высокая"};const char* lv[5]={"очень низкая","низкая","средняя","высокая","очень высокая"};const char* sz[3]={"малый","средний","крупный"};const char* vis[3]={"слабая","средняя","яркая"};
      for(int i=0;i<11;i++){
        const char*s=i==10?TextFormat("Громкость: %d из 3",cfg.vol):i==0?TextFormat("Размытие: %s",off[cfg.blur]):i==1?TextFormat("Графика: %s",q[cfg.quality]):i==2?TextFormat("Лимит кадров: %d",cfg.fps):
          i==3?TextFormat("Счётчик FPS: %s",off[cfg.showFps]):i==4?TextFormat("Покачивание: %s",off[cfg.bob]):i==5?TextFormat("Камера: %s",lv[cfg.sens]):
          i==6?TextFormat("Размер кнопок: %s",sz[cfg.size]):i==7?TextFormat("Видимость кнопок: %s",vis[cfg.alpha]):i==8?"Расставить кнопки":"Назад";
        Rectangle r={sw/2+(i%2?u*2:-u*72),u*(15+(i/2)*14),u*70,u*11};plank(r,1,i==8||i==9);text(s,r.x+r.width/2,r.y+u*3,u*4.6f,WHITE,true);
        if(!hit(r))continue;
        if(i==0)cfg.blur^=1;
        if(i==1)cfg.quality=(cfg.quality+1)%3;
        if(i==2){cfg.fps=cfg.fps==30?60:30;SetTargetFPS(cfg.fps);}
        if(i==3)cfg.showFps^=1;
        if(i==4)cfg.bob^=1;
        if(i==5)cfg.sens=(cfg.sens+1)%5;
        if(i==6)cfg.size=(cfg.size+1)%3;
        if(i==7)cfg.alpha=(cfg.alpha+1)%3;
        if(i==10)cfg.vol=(cfg.vol+1)%4;
        save();
        if(i==8)go(LAYOUT);
        if(i==9)go(back);
      }
    }else if(state==MAP){
      DrawRectangle(0,0,sw,sh,Fade({4,10,24,255},.85f));
      float c=u*2.2f,ox=sw/2-W*c/2,oy=u*8;
      for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        if(!g.seen[y*W+x])continue;int t=g.map[y*W+x];
        Color k=t==TREE?Color{46,104,76,255}:t==WATER?Color{110,180,220,255}:t==CLIFF||t==ROCK?Color{120,126,134,255}:t==FIRE?ORANGE:t==LOG||t==RADIO?Color{150,90,50,255}:
          t==WALL||t==DOOR||t==BED||t==BENCH||t==CHEST||t==TRAP||t==CATCH?Color{230,190,110,255}:t==PART?GOLD:t==NOTE?PINK:t==BUSH?RED:Color{222,232,240,255};
        DrawRectangle(ox+x*c,oy+y*c,c+1,c+1,k);
      }
      Vector2 me={ox+g.px*c,oy+g.py*c};DrawCircleV(me,c*.8f,{220,40,40,255});DrawLineEx(me,{me.x+cosf(g.a)*c*2.5f,me.y+sinf(g.a)*c*2.5f},c*.5f,{220,40,40,255});
      text("Карта  (север сверху)",sw/2,u*2,u*4.5f,WHITE,true);
      Rectangle r={sw-u*34,sh-u*18,u*28,u*12};plank(r,1,true);text("Назад",r.x+r.width/2,r.y+u*3,u*5,WHITE,true);if(hit(r))go(PLAY);
    }else if(state==LAYOUT){
      DrawRectangle(0,0,sw,sh,Fade({4,10,24,255},.6f));text("Перетащите кнопки пальцем",sw/2,u*4,u*5,WHITE,true);
      Rectangle ok={sw/2-u*42,u*14,u*40,u*12},rs={sw/2+u*2,u*14,u*40,u*12};
      plank(ok,1,true);text("Готово",ok.x+ok.width/2,ok.y+u*3,u*5,WHITE,true);plank(rs,1);text("Сбросить",rs.x+rs.width/2,rs.y+u*3,u*5,WHITE,true);
      if(hit(ok)){save();go(SETTINGS);}
      if(hit(rs)){Settings d;for(int i=0;i<4;i++){cfg.pos[i][0]=d.pos[i][0];cfg.pos[i][1]=d.pos[i][1];}}
      if(!cnt)dragged=-1;
      else{
        if(tapped&&stateT>.25f){for(int b=0;b<3;b++)if(CheckCollisionPointCircle(tap,btn[b],rad))dragged=b;if(CheckCollisionPointCircle(tap,home,u*16))dragged=3;}
        if(dragged>=0){cfg.pos[dragged][0]=Clamp((dragged==3?pts[0].x:sw-pts[0].x)/u,8,sw/u/2);cfg.pos[dragged][1]=Clamp((sh-pts[0].y)/u,8,85);}
      }
      DrawRing(home,u*14,u*16,0,360,48,Fade(WHITE,.7f));
      for(int b=0;b<3;b++){const int li[3]={I_HAND,I_CRAFT,I_SLEEP};button(btn[b],b?rad:rad*1.3f,li[b],al,false);}
    }
    DrawRectangle(0,0,sw,sh,Fade(BLACK,fade));
    EndDrawing();
  }
  CloseWindow();return 0;
}
