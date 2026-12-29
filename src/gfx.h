// Графика: шум, геометрия, PBR, частицы, постобработка (GLSL ES 1.00)
#pragma once
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include "game.h"
#include <string>
#define HEAD "#version 100\nprecision highp float;\n"
#define NOISE "float hash(vec3 p){p=fract(p*.3183+.1);p*=17.;return fract(p.x*p.y*p.z*(p.x+p.y+p.z));}\n" \
"float noise(vec3 x){vec3 i=floor(x),f=fract(x);f=f*f*(3.-2.*f);return mix(mix(mix(hash(i),hash(i+vec3(1,0,0)),f.x),mix(hash(i+vec3(0,1,0)),hash(i+vec3(1,1,0)),f.x),f.y)," \
"mix(mix(hash(i+vec3(0,0,1)),hash(i+vec3(1,0,1)),f.x),mix(hash(i+vec3(0,1,1)),hash(i+vec3(1,1,1)),f.x),f.y),f.z);}\n" \
"float fbm(vec3 p){return .55*noise(p)+.3*noise(p*2.1)+.15*noise(p*4.3);}\n"

static const char* SCENE_VS=HEAD R"(
attribute vec3 vertexPosition;attribute vec3 vertexNormal;
uniform mat4 mvp,matModel;uniform float kind,time;varying vec3 P,N;
void main(){P=vec3(matModel*vec4(vertexPosition,1.));N=mat3(matModel[0].xyz,matModel[1].xyz,matModel[2].xyz)*vertexNormal;vec3 q=vertexPosition;if((kind>1.5&&kind<2.5)||kind<.5&&P.y>.5){float w=sin(time*1.7+P.x+P.z)*.025*max(q.y,0.);q.x+=w;q.z+=w*.6;}gl_Position=mvp*vec4(q,1.);})";
static const char* SCENE_FS=HEAD NOISE R"(
varying vec3 P,N;uniform vec3 viewPos,sunDir,sunCol,ambCol,fires[3];uniform vec4 colDiffuse;uniform float kind;uniform sampler2D texture0;uniform vec2 player;
vec3 pbr(vec3 n,vec3 v,vec3 l,vec3 albedo,float rough,vec3 light){
  vec3 h=normalize(v+l);float nl=max(dot(n,l),0.),nv=max(dot(n,v),.001),nh=max(dot(n,h),0.),vh=max(dot(v,h),0.);
  float a=rough*rough,d=a*a/(3.1416*pow(nh*nh*(a*a-1.)+1.,2.)),k=a*.5;
  float g=nl/(nl*(1.-k)+k)*nv/(nv*(1.-k)+k);vec3 F=.04+.96*pow(1.-vh,5.)*vec3(1.);
  return ((1.-F)*albedo+d*g*F/max(4.*nl*nv,.001)*3.1416)*light*nl;}
void main(){
  float dist=length(P-viewPos);vec3 v=normalize(viewPos-P),n=normalize(N);if(dot(n,v)<0.)n=-n;
  vec3 s=vec3(8.);float rough=.85;
  if(kind<.5){s=vec3(5.);rough=.55;}else if(kind<1.5){s=vec3(30.,4.,30.);}else if(kind<2.5){s=vec3(18.);}else if(kind<3.5){s=vec3(9.);rough=.7;}else if(kind<4.5){s=vec3(3.);rough=.12;}
  float t=fbm(P*s);
  vec3 bump=vec3(fbm(P*s+vec3(.3,0,0)),fbm(P*s+vec3(0,.3,0)),fbm(P*s+vec3(0,0,.3)))-t;
  n=normalize(n-bump*(kind<.5?.5:1.5));
  vec3 albedo=colDiffuse.rgb*colDiffuse.rgb*(.7+.6*t);
  float sh=texture2D(texture0,P.xz/32.).r*(1.-smoothstep(.1,1.4,P.y));
  sh=max(sh,(1.-smoothstep(.08,.35,length(P.xz-player)))*.6*step(P.y,.02));
  vec3 c=albedo*ambCol*(.6+.4*n.y)*(1.-.35*sh)+pbr(n,v,sunDir,albedo,rough,sunCol*(1.-.85*sh));
  float rim=pow(1.-max(dot(n,v),0.),3.);c+=ambCol*rim*.35;
  if(kind<.5)c+=sunCol*step(.985,hash(floor(P*90.)+floor(v*6.)))*.7*(1.-sh);
  if(kind>3.5&&kind<4.5)c=mix(c,ambCol*1.8,rim*.8);
  for(int i=0;i<3;i++){vec3 d=fires[i]-P;float r2=dot(d,d);c+=pbr(n,v,normalize(d),albedo,rough,vec3(5.,2.2,.6)/(1.+r2*.6));}
  if(kind>4.5&&kind<5.5)c=colDiffuse.rgb*(1.+t);
  gl_FragColor=vec4(sqrt(clamp(c,0.,1.)),clamp(dist/30.,0.,1.));})";
// GPU-частицы: положение считается целиком в вершинном шейдере
static const char* PART_VS=HEAD R"(
attribute vec3 vertexPosition;attribute vec2 vertexTexCoord;
uniform mat4 mvp;uniform float time,spark;uniform vec3 origin,right,viewPos;varying vec2 uv;varying float dist;
void main(){vec3 s=vertexPosition,p;float size=.014;
  if(spark<.5){p=s*vec3(14.,5.,14.);p.y=mod(p.y-time*(.5+s.x*.4),5.);p.x+=sin(time+s.z*30.)*.3;
    p.xz=mod(p.xz-viewPos.xz,14.)-7.+viewPos.xz;}
  else{float a=fract(time*(.4+s.y*.6)+s.x);p=origin+vec3((s.x-.5)*a+sin(time*3.+s.z*20.)*.08,a*1.6,(s.z-.5)*a);size=.018*(1.-a);}
  uv=vertexTexCoord;p+=(right*uv.x+vec3(0,1,0)*uv.y)*size;dist=length(p-viewPos);gl_Position=mvp*vec4(p,1.);})";
static const char* PART_FS=HEAD R"(
varying vec2 uv;varying float dist;uniform float spark,bright;
void main(){if(dot(uv,uv)>1.)discard;vec3 c=spark<.5?vec3(.92,.95,1.)*bright:vec3(1.,.55,.1);gl_FragColor=vec4(c,clamp(dist/30.,0.,1.));})";
// Постобработка: объёмный туман, bloom, motion blur, цветокоррекция
static const char* POST_FS=HEAD NOISE R"(
varying vec2 fragTexCoord;uniform sampler2D texture0;
uniform vec3 viewPos,fwd,right,up,fogCol,fire;uniform vec2 blur,px;uniform float time,cold;
void main(){
  vec2 uv=fragTexCoord;vec4 s=texture2D(texture0,uv);vec3 c=s.rgb;
  for(int i=1;i<5;i++)c+=texture2D(texture0,uv+blur*(float(i)/4.-.5)).rgb;
  c/=5.;c*=c;
  vec2 q=uv*2.-1.;vec3 ray=normalize(fwd+right*q.x+up*q.y);
  float far=min(s.a*30.,16.),stp=far/10.,T=1.;vec3 fog=vec3(0.);
  for(int i=0;i<10;i++){
    vec3 p=viewPos+ray*(float(i)+hash(vec3(uv*999.,time)))*stp;
    float d=.11*exp(-max(p.y,0.)*1.1)*smoothstep(.25,.8,fbm(p*.45+vec3(time*.25,0.,time*.1)));
    vec3 f=fire-p;float a=exp(-d*stp);
    fog+=T*(1.-a)*(fogCol+vec3(2.5,1.,.25)/(1.+dot(f,f)));T*=a;}
  if(s.a>.99){
    float h=max(ray.y,0.),cl=smoothstep(.45,.8,fbm(vec3(ray.xz/(h+.25)*2.+time*.04,0.)));
    c=mix(fogCol,fogCol*vec3(.45,.6,.95),smoothstep(0.,.6,h));c=mix(c,fogCol*1.35,cl*.7);
    float night=step(fogCol.r,.1);
    c+=night*step(.996,hash(floor(ray*220.)))*(1.-cl)*.8;
    c+=vec3(1.,.85,.6)*pow(max(dot(ray,normalize(vec3(.5,.35,.3))),0.),300.)*(1.-night);}
  c=c*T+fog;
  vec3 glow=vec3(0.);
  for(int i=0;i<16;i++){float a=float(i)*2.4,r=2.+float(i)*1.4;vec3 b=texture2D(texture0,uv+vec2(cos(a),sin(a))*r*px).rgb;
    glow+=max(b-.6,0.)*clamp((b.r-b.b)*2.,0.,1.);}
  c+=glow*.22;
  c=(c*(2.51*c+.03))/(c*(2.43*c+.59)+.14);
  float l=dot(c,vec3(.299,.587,.114));c=mix(vec3(l),c,1.1-cold*.6);
  c*=mix(vec3(.9,.97,1.1),vec3(1.08,1.,.92),smoothstep(.1,.7,l));
  c*=1.-.28*dot(q,q)*.7;c+=(hash(vec3(uv*777.,time))-.5)*.02;
  gl_FragColor=vec4(sqrt(clamp(c,0.,1.)),1.);})";

struct Builder{
  std::vector<float> v,n;
  void tri(Vector3 a,Vector3 b,Vector3 c){
    Vector3 m=Vector3Normalize(Vector3CrossProduct(Vector3Subtract(b,a),Vector3Subtract(c,a)));
    for(Vector3 p:{a,b,c}){v.insert(v.end(),{p.x,p.y,p.z});n.insert(n.end(),{m.x,m.y,m.z});}
  }
  // усечённый конус с неровными краями
  void cone(float y0,float y1,float r0,float r1,int sides,float jag){
    auto pt=[&](int i,float y,float r){i%=sides;float k=1+jag*sinf(i*7.3f+y*11),a=i*2*PI/sides;return Vector3{cosf(a)*r*k,y+(k-1)*.3f,sinf(a)*r*k};};
    for(int i=0;i<sides;i++){tri(pt(i,y0,r0),pt(i,y1,r1),pt(i+1,y0,r0));tri(pt(i+1,y0,r0),pt(i,y1,r1),pt(i+1,y1,r1));}
  }
  void blob(float jag,int seed){
    auto pt=[&](int i,int j){float a=(i%9)*2*PI/9,b=j*PI/6-PI/2,r=1+jag*sinf((i%9)*5.1f+j*3.7f+seed)*(j>0&&j<6);return Vector3{cosf(a)*cosf(b)*r,sinf(b)*r,sinf(a)*cosf(b)*r};};
    for(int j=0;j<6;j++)for(int i=0;i<9;i++){tri(pt(i,j),pt(i,j+1),pt(i+1,j));tri(pt(i+1,j),pt(i,j+1),pt(i+1,j+1));}
  }
  Mesh make(){
    Mesh m={0};m.vertexCount=v.size()/3;m.triangleCount=m.vertexCount/3;
    m.vertices=(float*)MemAlloc(v.size()*4);m.normals=(float*)MemAlloc(n.size()*4);
    std::copy(v.begin(),v.end(),m.vertices);std::copy(n.begin(),n.end(),m.normals);UploadMesh(&m,false);return m;
  }
};
static float ground(float x,float z){return .09f*(sinf(x*1.7f+sinf(z*.9f))*sinf(z*1.3f)-1);}

struct Gfx{
  Shader sc,pt,post;Material mat,pmat;Mesh land,trunk[3],leaf[3],cap[3],rock,parts;RenderTexture2D rt{};
  float yaw=0,pit=0,step_=0;Texture2D shadow{};std::vector<unsigned char> sm;int key=-1;
  void bakeShadows(const Game&g){
    int sum=0;for(int i=0;i<W*H;i++)sum+=g.map[i]*(i+1);
    if(sum==key)return;key=sum;std::fill(sm.begin(),sm.end(),0);
    auto stamp=[&](float x,float z,float r,float a){
      for(int j=(int)((z-r)*8);j<=(int)((z+r)*8);j++)for(int i=(int)((x-r)*8);i<=(int)((x+r)*8);i++){
        if(i<0||j<0||i>=256||j>=256)continue;
        float d=std::hypot((i+.5f)/8-x,(j+.5f)/8-z)/r;if(d>=1)continue;
        unsigned char v=(unsigned char)(255*a*std::min(1.f,(1-d)*2.5f));sm[j*256+i]=std::max(sm[j*256+i],v);}};
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
      int t=g.get(x,y);float cx=x+.5f,cz=y+.5f;
      if(t==TREE){stamp(cx,cz,.6f,.75f);for(int k=1;k<8;k++){float h=k*.28f;stamp(cx-h*.7f,cz-h*.42f,.55f*(1-k/9.f),.8f);}}
      else if(t==ROCK||t==BUSH){stamp(cx-.15f,cz-.09f,.45f,.8f);}
    }
    UpdateTexture(shadow,sm.data());
  }
  void set(Shader s,const char*name,const void*val,int type){SetShaderValue(s,GetShaderLocation(s,name),val,type);}
  void v3(Shader s,const char*name,Vector3 v){set(s,name,&v,SHADER_UNIFORM_VEC3);}
  void f1(Shader s,const char*name,float v){set(s,name,&v,SHADER_UNIFORM_FLOAT);}
  void init(){
    sc=LoadShaderFromMemory(SCENE_VS,SCENE_FS);pt=LoadShaderFromMemory(PART_VS,PART_FS);post=LoadShaderFromMemory(nullptr,POST_FS);
    mat=LoadMaterialDefault();mat.shader=sc;pmat=LoadMaterialDefault();pmat.shader=pt;
    sm.assign(256*256,0);Image img={sm.data(),256,256,1,PIXELFORMAT_UNCOMPRESSED_GRAYSCALE};
    shadow=LoadTextureFromImage(img);SetTextureFilter(shadow,TEXTURE_FILTER_BILINEAR);
    mat.maps[MATERIAL_MAP_DIFFUSE].texture=shadow;
    Builder g;
    for(int i=0;i<64;i++)for(int j=0;j<64;j++){
      auto p=[](int a,int b){float x=a*.75f-8,z=b*.75f-8;return Vector3{x,ground(x,z),z};};
      g.tri(p(i,j),p(i,j+1),p(i+1,j));g.tri(p(i+1,j),p(i,j+1),p(i+1,j+1));
    }
    land=g.make();
    for(int k=0;k<3;k++){
      Builder t,l,s;t.cone(-.2f,1.2f,.15f,.07f,7,.15f);
      int tiers=3+k;
      for(int i=0;i<tiers;i++){float y=.6f+i*1.7f/tiers,r=.65f-i*.45f/tiers;l.cone(y,y+.65f,r,0,11,.22f);s.cone(y+.3f,y+.67f,r*.55f,0,11,.2f);}
      trunk[k]=t.make();leaf[k]=l.make();cap[k]=s.make();
    }
    Builder r;r.blob(.3f,2);rock=r.make();
    const int N=1200;parts={0};parts.vertexCount=N*6;parts.triangleCount=N*2;
    parts.vertices=(float*)MemAlloc(N*18*4);parts.texcoords=(float*)MemAlloc(N*12*4);
    const float q[12]={-1,-1,1,-1,1,1,-1,-1,1,1,-1,1};
    for(int i=0;i<N;i++){
      float s[3]={GetRandomValue(0,9999)/1e4f,GetRandomValue(0,9999)/1e4f,GetRandomValue(0,9999)/1e4f};
      for(int k=0;k<6;k++){for(int c=0;c<3;c++)parts.vertices[(i*6+k)*3+c]=s[c];for(int c=0;c<2;c++)parts.texcoords[(i*6+k)*2+c]=q[k*2+c];}
    }
    UploadMesh(&parts,false);
  }
  void draw(Mesh&m,float kind,Color c,Vector3 p,Vector3 s,float rot=0){
    f1(sc,"kind",kind);mat.maps[MATERIAL_MAP_DIFFUSE].color=c;
    DrawMesh(m,mat,MatrixMultiply(MatrixMultiply(MatrixScale(s.x,s.y,s.z),MatrixRotateY(rot)),MatrixTranslate(p.x,p.y,p.z)));
  }
  void render(const Game&g,Camera3D cam,float pitch,float dt){
    int w=GetScreenWidth(),h=GetScreenHeight(),rw=w*6/10,rh=h*6/10; // 60% разрешения ради FPS
    if(rt.texture.width!=rw){if(rt.id)UnloadRenderTexture(rt);rt=LoadRenderTexture(rw,rh);SetTextureWrap(rt.texture,TEXTURE_WRAP_CLAMP);SetTextureFilter(rt.texture,TEXTURE_FILTER_BILINEAR);}
    bool night=g.night();float time=GetTime();bakeShadows(g);
    f1(sc,"time",time);Vector2 pl={g.px,g.py};set(sc,"player",&pl,SHADER_UNIFORM_VEC2);
    Vector3 fire[3]={{0,-99,0},{0,-99,0},{0,-99,0}};float best=1e9f;Vector3 nearest={0,-99,0};int nf=0;
    for(auto&f:g.fires){
      Vector3 p={f.x+.5f,.5f+sinf(time*13)*.04f,f.y+.5f};if(nf<3)fire[nf++]=p;
      float d=std::hypot(p.x-g.px,p.z-g.py);if(d<best){best=d;nearest=p;}
    }
    v3(sc,"viewPos",cam.position);v3(sc,"sunDir",Vector3Normalize({.5f,.7f,.3f}));
    v3(sc,"sunCol",night?Vector3{.04f,.06f,.12f}:Vector3{1.1f,.95f,.8f});
    v3(sc,"ambCol",night?Vector3{.025f,.04f,.09f}:Vector3{.3f,.38f,.5f});
    SetShaderValueV(sc,GetShaderLocation(sc,"fires"),fire,SHADER_UNIFORM_VEC3,3);
    BeginTextureMode(rt);ClearBackground(night?Color{14,22,44,255}:Color{170,190,210,255});
    BeginMode3D(cam);rlDisableColorBlend();rlDisableBackfaceCulling(); // в альфа-канале хранится глубина
    draw(land,0,{232,238,246,255},{0,0,0},{1,1,1});
    Vector3 look={cosf(g.a),0,sinf(g.a)};
    for(int y=-1;y<=H;y++)for(int x=-1;x<=W;x++){
      float cx=x+.5f,cz=y+.5f,dx=cx-g.px,dz=cz-g.py,d=std::hypot(dx,dz);
      if(d>14||(d>2&&(dx*look.x+dz*look.z)/d<0))continue;
      float gy=ground(cx,cz);int k=((x*7+y*13)%3+3)%3;float rot=x*2.1f+y;Vector3 p={cx,gy,cz};
      switch(g.get(x,y)){
        case TREE:{float sz=.9f+((x*31+y*17)&7)*.05f;Vector3 s={sz,sz,sz};draw(trunk[k],1,{98,70,48,255},p,s,rot);draw(leaf[k],2,{44,94,70,255},p,s,rot);draw(cap[k],0,{240,246,252,255},p,s,rot);}break;
        case ROCK:draw(rock,3,{140,145,142,255},{cx,gy+.15f,cz},{.38f,.28f,.34f},rot);break;
        case PEBBLE:draw(rock,3,{96,100,100,255},{cx,gy+.05f,cz},{.1f,.07f,.09f},rot);break;
        case BUSH:draw(rock,1,{104,82,66,255},{cx,gy+.2f,cz},{.28f,.24f,.28f},rot);
          for(int i=0;i<5;i++)draw(rock,6,{210,44,40,255},{cx+cosf(i*1.3f)*.3f,gy+.22f+(i%3)*.08f,cz+sinf(i*1.3f)*.3f},{.045f,.045f,.045f});break;
        case WATER:draw(rock,4,{130,190,220,255},{cx,-.11f,cz},{.62f,.08f,.62f});break;
        case STUMP:draw(rock,1,{140,104,70,255},{cx,gy+.08f,cz},{.17f,.12f,.17f});break;
        case FIRE:
          for(int i=0;i<3;i++)draw(rock,1,{70,44,28,255},{cx,gy+.07f,cz},{.32f,.05f,.06f},i*1.05f);
          draw(trunk[0],5,{255,140,30,255},{cx,gy+.1f,cz},{1.1f,.28f+sinf(time*11+x)*.05f,1.1f},time*3);break;
      }
    }
    for(auto&o:g.wolves){
      float x=o.x+.5f,z=o.y+.5f,a=atan2f(g.px-x,g.py-z);Vector3 f={sinf(a),0,cosf(a)},r={f.z,0,-f.x};
      draw(rock,6,{105,108,115,255},{x,.3f,z},{.2f,.2f,.4f},a);draw(rock,6,{120,122,128,255},{x+f.x*.4f,.5f,z+f.z*.4f},{.15f,.15f,.18f},a);
      for(float i:{-.07f,.07f})draw(rock,5,{255,210,40,255},{x+f.x*.56f+r.x*i,.54f,z+f.z*.56f+r.z*i},{.025f,.025f,.025f});
    }
    Vector3 right={-sinf(g.a),0,cosf(g.a)};
    // ноги игрока
    if(!g.sleep){
      float rot=PI/2-g.a;
      for(int i:{-1,1}){
        float sw=sinf(step_)*.09f*i;
        auto at=[&](float fw,float y){return Vector3{g.px+look.x*fw+right.x*.085f*i,y,g.py+look.z*fw+right.z*.085f*i};};
        draw(rock,6,{52,60,82,255},at(.02f+sw*.4f,.3f),{.055f,.14f,.065f},rot);
        draw(rock,6,{44,50,70,255},at(.08f+sw*.8f,.16f),{.048f,.13f,.055f},rot);
        draw(rock,6,{92,60,36,255},at(.15f+sw,.045f+std::max(0.f,sw)*.3f),{.062f,.045f,.11f},rot);
      }
    }
    v3(pt,"viewPos",cam.position);v3(pt,"right",right);f1(pt,"time",time);f1(pt,"bright",night?.35f:1.f);
    f1(pt,"spark",0);DrawMesh(parts,pmat,MatrixIdentity());
    f1(pt,"spark",1);Mesh sparks=parts;sparks.vertexCount=240;sparks.triangleCount=80;
    for(int i=0;i<nf;i++){v3(pt,"origin",{fire[i].x,.2f,fire[i].z});DrawMesh(sparks,pmat,MatrixIdentity());}
    rlEnableColorBlend();rlEnableBackfaceCulling();EndMode3D();EndTextureMode();
    // смаз от поворота камеры
    Vector2 blur={Clamp((g.a-yaw)*.25f,-.04f,.04f),Clamp((pitch-pit)*.3f,-.04f,.04f)};yaw=g.a;pit=pitch;
    Vector3 fwd=Vector3Normalize(Vector3Subtract(cam.target,cam.position));
    float th=tanf(cam.fovy*DEG2RAD/2);Vector3 up=Vector3CrossProduct(right,fwd);
    v3(post,"viewPos",cam.position);v3(post,"fwd",fwd);v3(post,"right",Vector3Scale(right,th*w/h));v3(post,"up",Vector3Scale(up,th));
    v3(post,"fogCol",night?Vector3{.012f,.02f,.05f}:Vector3{.5f,.58f,.68f});v3(post,"fire",nearest);
    set(post,"blur",&blur,SHADER_UNIFORM_VEC2);Vector2 px={1.f/rw,1.f/rh};set(post,"px",&px,SHADER_UNIFORM_VEC2);
    f1(post,"time",fmodf(time,100));f1(post,"cold",g.warm<40?(40-g.warm)/40:0);
  }
  void present(){
    BeginShaderMode(post);
    DrawTexturePro(rt.texture,{0,0,(float)rt.texture.width,-(float)rt.texture.height},{0,0,(float)GetScreenWidth(),(float)GetScreenHeight()},{0,0},0,WHITE);
    EndShaderMode();
  }
};
