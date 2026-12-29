#include "raylib.h"
#include "gfx.h"
#include <ctime>
int main(){
  srand(time(nullptr));InitWindow(0,0,"Taiga");SetTargetFPS(60);
  int cp[95+256],n=0;for(int c=32;c<127;c++)cp[n++]=c;for(int c=0x400;c<0x500;c++)cp[n++]=c;
  Font font=LoadFontEx("/system/fonts/Roboto-Regular.ttf",48,cp,n);
  Game g;g.reset();Gfx gfx;gfx.init();
  int stickId=-1,lookId=-1,prev[10],np=0;Vector2 last{};float pitch=0,bob=0;
  Camera3D cam{};cam.up={0,1,0};cam.fovy=60;cam.projection=CAMERA_PERSPECTIVE;
  while(!WindowShouldClose()){
    float dt=std::min(GetFrameTime(),.1f),sw=GetScreenWidth(),shh=GetScreenHeight(),u=shh/100;
    Vector2 home{u*24,shh-u*24};
    Vector2 btn[5]={{sw-u*12,shh-u*14},{sw-u*30,shh-u*14},{sw-u*12,shh-u*33},{sw-u*30,shh-u*33},{sw-u*12,shh-u*52}};
    const char* names[5]={"Бить","Есть","Костёр","Копьё","Сон"};
    float fwd=0,side=0;bool stickOn=false,lookOn=false;Vector2 knob=home;
    int cnt=std::min(GetTouchPointCount(),10);
    for(int i=0;i<cnt;i++){
      int id=GetTouchPointId(i);Vector2 p=GetTouchPosition(i);
      bool fresh=true;for(int k=0;k<np;k++)if(prev[k]==id)fresh=false;
      if(fresh){
        bool hit=false;
        if(g.over){g.reset();hit=true;}
        for(int b=0;b<5&&!hit;b++)if(CheckCollisionPointCircle(p,btn[b],u*8)){hit=true;g.action((Act)b);}
        if(!hit){if(CheckCollisionPointCircle(p,home,u*20))stickId=id;else{lookId=id;last=p;}}
      }
      if(id==stickId){
        stickOn=true;float dx=p.x-home.x,dy=p.y-home.y,k=std::max(1.f,std::hypot(dx,dy)/(u*14));
        dx/=k;dy/=k;knob={home.x+dx,home.y+dy};side=dx/(u*14);fwd=-dy/(u*14);
      }else if(id==lookId){
        lookOn=true;g.a+=(p.x-last.x)*.006f;pitch=std::max(-.8f,std::min(.8f,pitch-(p.y-last.y)*.004f));last=p;
      }
    }
    np=cnt;for(int i=0;i<cnt;i++)prev[i]=GetTouchPointId(i);
    if(!stickOn)stickId=-1;
    if(!lookOn)lookId=-1;
    float ox=g.px,oy=g.py;if(!g.over)g.move(fwd,side,dt);g.update(dt);
    bob+=std::hypot(g.px-ox,g.py-oy)*4.5f;
    float eye=(g.sleep?.35f:.75f)+sinf(bob*2)*.035f;
    cam.position={g.px,eye,g.py};cam.target={g.px+cosf(g.a),eye+tanf(pitch),g.py+sinf(g.a)};
    gfx.render(g,cam,pitch,dt);
    BeginDrawing();gfx.present();
    auto text=[&](const char*s,float x,float y){DrawTextEx(font,s,{x+2,y+2},u*4,0,BLACK);DrawTextEx(font,s,{x,y},u*4,0,WHITE);};
    text(TextFormat("Здоровье %.0f  Сытость %.0f  Вода %.0f  Тепло %.0f  Силы %.0f",g.hp,g.food,g.water,g.warm,g.stam),u*8,u*4);
    text(TextFormat("День %d  Дрова %d  Камни %d  Ягоды %d  Мясо %d",std::min(3,1+(int)(g.time/DAY)),g.wood,g.stone,g.berry,g.meat),u*8,u*10);
    text(g.msg,u*8,u*16);if(g.over)text("Коснитесь экрана, чтобы начать заново",sw*.25f,shh*.45f);
    text("+",sw/2-u,shh/2-u*2);
    DrawCircleV(home,u*16,Fade(BLACK,.25f));DrawCircleLines(home.x,home.y,u*16,Fade(WHITE,.6f));DrawCircleV(knob,u*7,Fade(WHITE,.5f));
    for(int b=0;b<5;b++){DrawCircleV(btn[b],u*8,Fade(BLACK,b==0&&g.cd>0?.6f:.3f));DrawCircleLines(btn[b].x,btn[b].y,u*8,Fade(WHITE,.6f));text(names[b],btn[b].x-MeasureTextEx(font,names[b],u*4,0).x/2,btn[b].y-u*2);}
    EndDrawing();
  }
  CloseWindow();return 0;
}
