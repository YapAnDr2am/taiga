#include "raylib.h"
#include "gfx.h"
#include <ctime>
int main(){
  srand(time(nullptr));InitWindow(0,0,"Taiga");SetTargetFPS(60);
  int cp[95+256],n=0;for(int c=32;c<127;c++)cp[n++]=c;for(int c=0x400;c<0x500;c++)cp[n++]=c;
  Font font=LoadFontEx("font.ttf",96,cp,n);SetTextureFilter(font.texture,TEXTURE_FILTER_BILINEAR);
  Game g;g.reset();Gfx gfx;gfx.init();
  int state=0;float menuT=0,fade=1;
  int stickId=-1,lookId=-1,prev[10],np=0;Vector2 last{};float pitch=0,bob=0;
  Camera3D cam{};cam.up={0,1,0};cam.fovy=60;cam.projection=CAMERA_PERSPECTIVE;
  while(!WindowShouldClose()){
    float dt=std::min(GetFrameTime(),.1f),sw=GetScreenWidth(),shh=GetScreenHeight(),u=shh/100;
    Vector2 home{u*24,shh-u*24};
    Vector2 btn[5]={{sw-u*12,shh-u*14},{sw-u*30,shh-u*14},{sw-u*12,shh-u*33},{sw-u*30,shh-u*33},{sw-u*12,shh-u*52}};
    const char* names[5]={"Бить","Есть","Костёр","Копьё","Сон"};
    if(state!=2){
      menuT+=dt;bool tap=false;
      Rectangle play={sw/2-u*24,shh*.68f,u*48,u*14};
      int c=std::min(GetTouchPointCount(),10);
      for(int i=0;i<c;i++){int id=GetTouchPointId(i);bool fresh=true;for(int k=0;k<np;k++)if(prev[k]==id)fresh=false;
        if(fresh&&CheckCollisionPointRec(GetTouchPosition(i),play))tap=true;}
      np=c;for(int i=0;i<c;i++)prev[i]=GetTouchPointId(i);
      if(tap&&state==0&&menuT>1.2f){state=1;menuT=0;}
      fade=state==0?std::max(0.f,1-menuT/1.5f):std::min(1.f,menuT/.8f);
      if(state==1&&menuT>.9f){state=2;fade=1;g.a=0;}
      else{
        if(state==0)g.a=.6f+sinf(GetTime()*.12f)*.8f;
        cam.position={g.px,.9f,g.py};cam.target={g.px+cosf(g.a),.98f,g.py+sinf(g.a)};
        gfx.render(g,cam,0,dt);
        BeginDrawing();gfx.present();
        DrawRectangleGradientV(0,0,sw,shh,Fade(BLACK,.15f),Fade(BLACK,.65f));
        auto ease=[&](float d){float t=state==1?1:Clamp((menuT-d)/.8f,0,1);return 1-(1-t)*(1-t)*(1-t);};
        float a=ease(.2f),b=ease(.6f),cc=ease(1.f);
        // логотип: ели и луна
        float lx=sw/2,ly=shh*.22f-(1-a)*u*12;
        DrawCircle(lx+u*9,ly-u*7,u*5,Fade({255,226,170,255},a));
        for(int i=-1;i<=1;i++){float x=lx+i*u*8,k=i?0.75f:1.f;
          for(int j=0;j<3;j++){float y=ly-u*12*k+j*u*5*k,hw=u*(3+j*1.6f)*k;
            DrawTriangle({x,y},{x-hw,y+u*8*k},{x+hw,y+u*8*k},Fade({36,96,78,255},a));
            DrawTriangle({x,y},{x-hw*.35f,y+u*2.8f*k},{x+hw*.35f,y+u*2.8f*k},Fade(RAYWHITE,a));}}
        auto mid=[&](const char*s,float y,float size,Color col,float al){
          Vector2 m=MeasureTextEx(font,s,size,size*.04f);
          DrawTextEx(font,s,{sw/2-m.x/2+u*.5f,y+u*.5f},size,size*.04f,Fade(BLACK,al*.6f));
          DrawTextEx(font,s,{sw/2-m.x/2,y},size,size*.04f,Fade(col,al));};
        mid("ТРИ ЗИМНИЕ НОЧИ",shh*.36f+(1-b)*u*8,u*11,WHITE,b);
        mid("Продержитесь до прихода спасателей",shh*.51f+(1-b)*u*8,u*4.2f,{200,222,240,255},b);
        float pulse=1+.03f*sinf(GetTime()*3);
        Rectangle r={sw/2-u*24*pulse,play.y+(1-cc)*u*20,u*48*pulse,u*14};
        DrawRectangleRounded(r,.5f,12,Fade({242,169,59,255},cc*.95f));
        mid("ИГРАТЬ",r.y+u*3.5f,u*7,{40,26,10,255},cc);
        DrawRectangle(0,0,sw,shh,Fade(BLACK,fade));
        EndDrawing();continue;
      }
    }
    fade=std::max(0.f,fade-dt);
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
        lookOn=true;g.a+=(p.x-last.x)*.006f;pitch=std::max(-1.25f,std::min(.8f,pitch-(p.y-last.y)*.004f));last=p;
      }
    }
    np=cnt;for(int i=0;i<cnt;i++)prev[i]=GetTouchPointId(i);
    if(!stickOn)stickId=-1;
    if(!lookOn)lookId=-1;
    float ox=g.px,oy=g.py;if(!g.over)g.move(fwd,side,dt);g.update(dt);
    bob+=std::hypot(g.px-ox,g.py-oy)*4.5f;gfx.step_=bob;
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
    DrawRectangle(0,0,sw,shh,Fade(BLACK,fade));
    EndDrawing();
  }
  CloseWindow();return 0;
}
