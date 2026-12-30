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
uniform mat4 mvp,matModel,matNormal;uniform float kind,time;varying vec3 P,N;
void main(){P=vec3(matModel*vec4(vertexPosition,1.));N=(matNormal*vec4(vertexNormal,0.)).xyz;vec3 q=vertexPosition;if((kind>1.5&&kind<2.5)||kind<.5&&P.y>.5){float w=sin(time*1.7+P.x+P.z)*.025*max(q.y,0.);q.x+=w;q.z+=w*.6;}gl_Position=mvp*vec4(q,1.);})";
static const char* SCENE_FS=HEAD NOISE R"(
varying vec3 P,N;uniform vec3 viewPos,sunDir,sunCol,ambCol,fires[3];uniform vec4 colDiffuse;uniform float kind;uniform sampler2D texture0,texture1;uniform vec2 player;
vec3 pbr(vec3 n,vec3 v,vec3 l,vec3 albedo,float rough,vec3 light){
  vec3 h=normalize(v+l);float nl=max(dot(n,l),0.),nv=max(dot(n,v),.001),nh=max(dot(n,h),0.),vh=max(dot(v,h),0.);
  float a=rough*rough,d=a*a/(3.1416*pow(nh*nh*(a*a-1.)+1.,2.)),k=a*.5;
  float g=nl/(nl*(1.-k)+k)*nv/(nv*(1.-k)+k);vec3 F=.04+.96*pow(1.-vh,5.)*vec3(1.);
  return ((1.-F)*albedo+d*g*F/max(4.*nl*nv,.001)*3.1416)*light*nl;}
float detail(vec2 uv){vec4 d=texture2D(texture1,uv);
  return kind<.5?d.r:kind<1.5?d.g:kind<2.5?d.b:kind<3.5?d.a:kind<4.5?d.r:d.b;}
void main(){
  float dist=length(P-viewPos);vec3 v=normalize(viewPos-P),n=normalize(N);if(dot(n,v)<0.)n=-n;
  float rough=.85,s=1.6,bk=1.;
  if(kind<.5){s=.45;rough=.55;bk=.6;}else if(kind<1.5){s=1.3;bk=2.2;}else if(kind<2.5){s=1.1;}else if(kind<3.5){s=.8;rough=.7;bk=2.;}else if(kind<4.5){s=.35;rough=.12;bk=.3;}
  vec3 w=abs(n);w*=w;w/=w.x+w.y+w.z;
  float t=w.x*detail(P.zy*s)+w.y*detail(P.xz*s)+w.z*detail(P.xy*s);
  vec2 uv=w.y>w.x&&w.y>w.z?P.xz:w.x>w.z?P.zy:P.xy;uv*=s;
  float du=detail(uv+vec2(.004,0.))-detail(uv),dv=detail(uv+vec2(0.,.004))-detail(uv);
  vec3 g=w.y>w.x&&w.y>w.z?vec3(du,0.,dv):w.x>w.z?vec3(0.,dv,du):vec3(du,dv,0.);
  n=normalize(n-g*bk*(1.-clamp(dist/12.,0.,1.)));
  vec3 albedo=colDiffuse.rgb*colDiffuse.rgb*(.25+1.5*t);
  float sh=texture2D(texture0,P.xz/64.).r*(1.-smoothstep(.1,1.4,P.y));
  sh=max(sh,(1.-smoothstep(.08,.35,length(P.xz-player)))*.6*step(P.y,.02));
  vec3 c=albedo*ambCol*(.6+.4*n.y)*(1.-.35*sh)+pbr(n,v,sunDir,albedo,rough,sunCol*(1.-.85*sh));
  float rim=pow(1.-max(dot(n,v),0.),3.);c+=ambCol*rim*.35;
  if(kind<.5)c+=sunCol*step(.985,hash(floor(P*90.)+floor(v*6.)))*.7*(1.-sh);
  if(kind>3.5&&kind<4.5)c=mix(c,ambCol*1.8,rim*.8);
  for(int i=0;i<3;i++){vec3 d=fires[i]-P;float r2=dot(d,d);c+=pbr(n,v,normalize(d),albedo,rough,vec3(5.,2.2,.6)/(1.+r2*.6));}
  if(kind>4.5&&kind<5.5)c=colDiffuse.rgb*(.6+1.6*t);
  gl_FragColor=vec4(sqrt(clamp(c,0.,1.)),clamp(dist/30.,0.,1.));})";
// GPU-частицы: положение считается целиком в вершинном шейдере
static const char* PART_VS=HEAD R"(
attribute vec3 vertexPosition;attribute vec2 vertexTexCoord;
uniform mat4 mvp;uniform float time,spark,storm;uniform vec3 origin,right,viewPos;varying vec2 uv;varying float dist;
void main(){vec3 s=vertexPosition,p;float size=.014;
  if(spark<.5){p=s*vec3(14.,5.,14.);p.y=mod(p.y-time*(.5+s.x*.4),5.);p.x+=sin(time+s.z*30.)*.3+time*storm*7.;p.y=mod(p.y-time*storm*1.5,5.);
    p.xz=mod(p.xz-viewPos.xz,14.)-7.+viewPos.xz;}
  else{float a=fract(time*(.4+s.y*.6)+s.x);p=origin+vec3((s.x-.5)*a+sin(time*3.+s.z*20.)*.08,a*1.6,(s.z-.5)*a);size=.018*(1.-a);}
  uv=vertexTexCoord;p+=(right*uv.x+vec3(0,1,0)*uv.y)*size;dist=length(p-viewPos);gl_Position=mvp*vec4(p,1.);})";
static const char* PART_FS=HEAD R"(
varying vec2 uv;varying float dist;uniform float spark,bright;
void main(){if(dot(uv,uv)>1.)discard;vec3 c=spark<.5?vec3(.92,.95,1.)*bright:vec3(1.,.55,.1);gl_FragColor=vec4(c,clamp(dist/30.,0.,1.));})";
// Постобработка: объёмный туман, bloom, motion blur, цветокоррекция
static const char* POST_FS=HEAD NOISE R"(
varying vec2 fragTexCoord;uniform sampler2D texture0;
uniform vec3 viewPos,fwd,right,up,fogCol,fire;uniform vec2 blur,px;uniform float time,cold,q_,nightK,dense;
void main(){
  vec2 uv=fragTexCoord;vec4 s=texture2D(texture0,uv);vec3 c=s.rgb;
  for(int i=1;i<5;i++)c+=texture2D(texture0,uv+blur*(float(i)/4.-.5)).rgb;
  c/=5.;if(dot(blur,blur)<.000001)c=s.rgb;c*=c;
  vec2 q=uv*2.-1.;vec3 ray=normalize(fwd+right*q.x+up*q.y);
  float far=min(s.a*30.,16.),stp=far/6.,T=1.;vec3 fog=vec3(0.);
  if(q_>.5){for(int i=0;i<6;i++){
    vec3 p=viewPos+ray*(float(i)+hash(vec3(uv*999.,time)))*stp;
    float d=dense*exp(-max(p.y,0.)*1.1)*smoothstep(.2,.8,noise(p*.5+vec3(time*.25,0.,time*.1)));
    vec3 f=fire-p;float a=exp(-d*stp);
    fog+=T*(1.-a)*(fogCol+vec3(2.5,1.,.25)/(1.+dot(f,f)));T*=a;}}else{T=exp(-far*dense*.4);fog=fogCol*(1.-T);}
  if(s.a>.99){
    float h=max(ray.y,0.),cl=smoothstep(.45,.8,fbm(vec3(ray.xz/(h+.25)*2.+time*.04,0.)));
    c=mix(fogCol,fogCol*vec3(.45,.6,.95),smoothstep(0.,.6,h));c=mix(c,fogCol*1.35,cl*.7);
    float night=nightK;
    c+=night*step(.996,hash(floor(ray*220.)))*(1.-cl)*.8;
    c+=vec3(1.,.85,.6)*pow(max(dot(ray,normalize(vec3(.5,.35,.3))),0.),300.)*(1.-night);}
  if(s.a>.99)T=mix(T,1.,.6),fog*=.4;
  c=c*T+fog;
  vec3 glow=vec3(0.);
  for(int i=0;i<16;i++){if(q_<.5)break;float a=float(i)*2.4,r=2.+float(i)*1.4;vec3 b=texture2D(texture0,uv+vec2(cos(a),sin(a))*r*px).rgb;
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
  void cone(float y0,float y1,float r0,float r1,int sides,float jag){
    auto pt=[&](int i,float y,float r){i%=sides;float k=1+jag*sinf(i*7.3f+y*11),a=i*2*PI/sides;return Vector3{cosf(a)*r*k,y+(k-1)*.3f,sinf(a)*r*k};};
    for(int i=0;i<sides;i++){tri(pt(i,y0,r0),pt(i,y1,r1),pt(i+1,y0,r0));tri(pt(i+1,y0,r0),pt(i,y1,r1),pt(i+1,y1,r1));}
  }
  void blob(float jag,int seed){
    auto pt=[&](int i,int j){float a=(i%9)*2*PI/9,b=j*PI/6-PI/2,r=1+jag*sinf((i%9)*5.1f+j*3.7f+seed)*(j>0&&j<6);return Vector3{cosf(a)*cosf(b)*r,sinf(b)*r,sinf(a)*cosf(b)*r};};
    for(int j=0;j<6;j++)for(int i=0;i<9;i++){tri(pt(i,j),pt(i,j+1),pt(i+1,j));tri(pt(i+1,j),pt(i,j+1),pt(i+1,j+1));}
  }
  Mesh make(){
    Mesh m={};m.vertexCount=v.size()/3;m.triangleCount=m.vertexCount/3;
    m.vertices=(float*)MemAlloc(v.size()*4);m.normals=(float*)MemAlloc(n.size()*4);
    std::copy(v.begin(),v.end(),m.vertices);std::copy(n.begin(),n.end(),m.normals);UploadMesh(&m,false);return m;
  }
};
static float ground(float x,float z){return .09f*(sinf(x*1.7f+sinf(z*.9f))*sinf(z*1.3f)-1);}
struct View { bool menu=false; bool blur=true; float storm=0; int quality=1; float pitch=0,step=0; };

struct Gfx{
  Shader sc,pt,post;Material mat,pmat;Mesh land,trunk[3],leaf[3],cap[3],rock,parts,sph,cyl,box;RenderTexture2D rt={};
  float yaw=0,pit=0;Texture2D shadow={};std::vector<unsigned char> sm;int key=-1;
  int kindLoc=-1;std::vector<float> turn;
  Texture2D makeDetail(){
    const int N=512;std::vector<unsigned char> d(N*N*4,128);
    auto rnd=[](int n){return GetRandomValue(0,n-1);};
    auto stroke=[&](int ch,float x,float y,float a,int len,int val){
      for(int i=0;i<len;i++){int u=((int)(x+cosf(a)*i)%N+N)%N,v=((int)(y+sinf(a)*i)%N+N)%N;unsigned char&p=d[(v*N+u)*4+ch];p=(unsigned char)((p+val*2)/3);}};
    for(int i=0;i<14000;i++){float x=rnd(N),y=rnd(N);int v=rnd(2)?255:60+rnd(90);stroke(0,x,y,0,2,v);stroke(0,x,y+1,0,2,v);} // зёрна снега
    for(int i=0;i<3500;i++)stroke(1,rnd(N),rnd(N),PI/2+(rnd(100)-50)*.004f,8+rnd(50),i%3?20+rnd(60):170+rnd(80)); // кора
    for(int i=0;i<9000;i++)stroke(2,rnd(N),rnd(N),rnd(628)*.01f,6+rnd(14),rnd(2)?rnd(70):180+rnd(75)); // хвоя и мех
    for(int i=0;i<9000;i++)stroke(3,rnd(N),rnd(N),rnd(628)*.01f,1+rnd(4),rnd(256)); // зерно камня
    for(int i=0;i<110;i++){float x=rnd(N),y=rnd(N),a=rnd(628)*.01f;for(int k=0;k<14;k++){stroke(3,x,y,a,9,0);x+=cosf(a)*8;y+=sinf(a)*8;a+=(rnd(100)-50)*.02f;}} // трещины
    Image img={d.data(),N,N,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};Texture2D t=LoadTextureFromImage(img);
    GenTextureMipmaps(&t);SetTextureFilter(t,TEXTURE_FILTER_TRILINEAR);SetTextureWrap(t,TEXTURE_WRAP_REPEAT);return t;
  }
  void set(Shader s,const char*name,const void*val,int type){SetShaderValue(s,GetShaderLocation(s,name),val,type);}
  void v3(Shader s,const char*name,Vector3 v){set(s,name,&v,SHADER_UNIFORM_VEC3);}
  void f1(Shader s,const char*name,float v){set(s,name,&v,SHADER_UNIFORM_FLOAT);}
  void bakeShadows(const Game&g){
    int sum=0;for(int i=0;i<W*H;i++)sum+=g.map[i]*(i+1);
    if(sum==key)return;key=sum;std::fill(sm.begin(),sm.end(),0);
    auto stamp=[&](float x,float z,float r,float a){
      for(int j=(int)((z-r)*8);j<=(int)((z+r)*8);j++)for(int i=(int)((x-r)*8);i<=(int)((x+r)*8);i++){
        if(i<0||j<0||i>=512||j>=512)continue;
        float d=std::hypot((i+.5f)/8-x,(j+.5f)/8-z)/r;if(d>=1)continue;
        unsigned char v=(unsigned char)(255*a*std::min(1.f,(1-d)*2.5f));sm[j*512+i]=std::max(sm[j*512+i],v);}};
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
      int t=g.get(x,y);float cx=x+.5f,cz=y+.5f;
      if(t==TREE){stamp(cx,cz,.6f,.75f);for(int k=1;k<8;k++){float h=k*.28f;stamp(cx-h*.7f,cz-h*.42f,.55f*(1-k/9.f),.8f);}}
      else if(t==CLIFF){for(int k=0;k<5;k++)stamp(cx-k*.3f,cz-k*.18f,.75f,.8f);}
      else if(t==ROCK||t==BUSH||t==WALL||t==BENCH||t==LOG||t==CHEST){stamp(cx-.2f,cz-.12f,.6f,.8f);}
    }
    UpdateTexture(shadow,sm.data());
  }
  void init(){
    sc=LoadShaderFromMemory(SCENE_VS,SCENE_FS);pt=LoadShaderFromMemory(PART_VS,PART_FS);post=LoadShaderFromMemory(nullptr,POST_FS);
    mat=LoadMaterialDefault();mat.shader=sc;pmat=LoadMaterialDefault();pmat.shader=pt;
    sm.assign(512*512,0);Image img={sm.data(),512,512,1,PIXELFORMAT_UNCOMPRESSED_GRAYSCALE};
    shadow=LoadTextureFromImage(img);SetTextureFilter(shadow,TEXTURE_FILTER_BILINEAR);
    mat.maps[MATERIAL_MAP_DIFFUSE].texture=shadow;
    mat.maps[MATERIAL_MAP_SPECULAR].texture=makeDetail();kindLoc=GetShaderLocation(sc,"kind");
    sph=GenMeshSphere(1,10,14);cyl=GenMeshCylinder(1,1,12);box=GenMeshCube(1,1,1);
    Builder g;
    for(int i=0;i<72;i++)for(int j=0;j<72;j++){
      auto p=[](int a,int b){float x=a*.8f-9,z=b*.8f-9;return Vector3{x,ground(x,z),z};};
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
    const int N=1500;parts={};parts.vertexCount=N*6;parts.triangleCount=N*2;
    parts.vertices=(float*)MemAlloc(N*18*4);parts.texcoords=(float*)MemAlloc(N*12*4);
    const float q[12]={-1,-1,1,-1,1,1,-1,-1,1,1,-1,1};
    for(int i=0;i<N;i++){
      float s[3]={GetRandomValue(0,9999)/1e4f,GetRandomValue(0,9999)/1e4f,GetRandomValue(0,9999)/1e4f};
      for(int k=0;k<6;k++){for(int c=0;c<3;c++)parts.vertices[(i*6+k)*3+c]=s[c];for(int c=0;c<2;c++)parts.texcoords[(i*6+k)*2+c]=q[k*2+c];}
    }
    UploadMesh(&parts,false);
  }
  void put(Mesh&m,float kind,Color c,Matrix tr){SetShaderValue(sc,kindLoc,&kind,SHADER_UNIFORM_FLOAT);mat.maps[MATERIAL_MAP_DIFFUSE].color=c;DrawMesh(m,mat,tr);}
  void draw(Mesh&m,float kind,Color c,Vector3 p,Vector3 s,float rot=0){
    put(m,kind,c,MatrixMultiply(MatrixMultiply(MatrixScale(s.x,s.y,s.z),MatrixRotateY(rot)),MatrixTranslate(p.x,p.y,p.z)));
  }
  // гладкий отрезок (конечности)
  void limb(Vector3 a,Vector3 b,float r,Color c){
    Vector3 d=Vector3Subtract(b,a);float len=Vector3Length(d);if(len<.001f)return;
    Matrix rot=QuaternionToMatrix(QuaternionFromVector3ToVector3({0,1,0},Vector3Scale(d,1/len)));
    put(cyl,6,c,MatrixMultiply(MatrixMultiply(MatrixScale(r,len,r),rot),MatrixTranslate(a.x,a.y,a.z)));
    draw(sph,6,c,a,{r,r,r});draw(sph,6,c,b,{r,r,r});
  }
  void animal(const Animal&v,float time){
    float x=v.rx+.5f,z=v.ry+.5f,y=ground(x,z);Vector3 f={sinf(v.a),0,cosf(v.a)},r={f.z,0,-f.x};
    auto at=[&](float fw,float side,float h){return Vector3{x+f.x*fw+r.x*side,y+h,z+f.z*fw+r.z*side};};
    float walk=(std::fabs(v.x-v.rx)+std::fabs(v.y-v.ry))>.03f?sinf(time*12):0;
    const float size[4]={1,.45f,1.2f,1.45f};float k=size[v.kind];
    const Color col[4]={{105,108,115,255},{225,228,232,255},{140,98,62,255},{82,54,38,255}};
    Color c=v.hurt>0?Color{230,60,50,255}:col[v.kind];
    float leg=v.kind==DEER?.38f:.24f,body=(leg+.08f)*k;
    limb(at(-.2f*k,0,body),at(.17f*k,0,body+.02f*k),(v.kind==BEAR?.17f:.13f)*k,c);
    for(int i:{-1,1})for(int j:{-1,1})limb(at(j*.19f*k,i*.08f*k,body),at(j*.19f*k+walk*i*j*.08f*k,i*.09f*k,.02f),(v.kind==DEER?.028f:.045f)*k,c);
    float hh=body+(v.kind==DEER?.3f:.12f)*k;Vector3 head=at(.36f*k,0,hh);
    limb(at(.2f*k,0,body),head,.06f*k,c);draw(sph,6,c,head,{.1f*k,.09f*k,.1f*k});
    limb(head,at(.48f*k,0,hh-.03f*k),.04f*k,c);
    for(int i:{-1,1}){
      limb(at(.34f*k,i*.06f*k,hh+.06f*k),at(.3f*k,i*.08f*k,hh+(v.kind==HARE?.3f:.16f)*k),.022f*k,c);
      draw(sph,5,v.kind==WOLF?Color{255,210,40,255}:Color{20,20,20,255},at(.445f*k,i*.05f*k,hh+.025f*k),{.014f*k,.014f*k,.014f*k});
      if(v.kind==DEER){limb(at(.32f*k,i*.04f,hh+.08f*k),at(.25f,i*.22f,hh+.36f),.012f,{205,180,140,255});limb(at(.27f,i*.17f,hh+.28f),at(.4f,i*.2f,hh+.4f),.01f,{205,180,140,255});}
    }
    draw(sph,6,v.kind==DEER?Color{235,235,230,255}:c,at(-.34f*k,0,body+.03f),{.06f*k,.06f*k,.08f*k});
  }
  void render(const Game&g,Camera3D cam,const View&view,float dt){
    int w=GetScreenWidth(),h=GetScreenHeight();const float scale[3]={.45f,.6f,.8f};
    int rw=w*scale[view.quality],rh=h*scale[view.quality];
    if(rt.texture.width!=rw){if(rt.id)UnloadRenderTexture(rt);rt=LoadRenderTexture(rw,rh);SetTextureWrap(rt.texture,TEXTURE_WRAP_CLAMP);SetTextureFilter(rt.texture,TEXTURE_FILTER_BILINEAR);}
    float time=GetTime(),L=view.menu?.3f:g.light(),storm=view.menu?1:view.storm;bakeShadows(g);
    auto mix=[&](Vector3 n,Vector3 d){return Vector3Lerp(n,d,L);};
    f1(sc,"time",time);Vector2 pl={g.px,g.py};set(sc,"player",&pl,SHADER_UNIFORM_VEC2);
    Vector3 fire[3]={{0,-99,0},{0,-99,0},{0,-99,0}};Vector3 nearest={0,-99,0};float best=1e9f;int nf=0;
    std::vector<std::pair<float,Vector3>> list;
    for(auto&f:g.fires){Vector3 p={f.x+.5f,.5f+sinf(time*13)*.04f,f.y+.5f};list.push_back({std::hypot(p.x-g.px,p.z-g.py),p});}
    for(auto&q:list)if(q.first<best){best=q.first;nearest=q.second;}
    std::sort(list.begin(),list.end(),[](const std::pair<float,Vector3>&a,const std::pair<float,Vector3>&b){return a.first<b.first;});
    for(auto&q:list)if(nf<3)fire[nf++]=q.second;
    v3(sc,"viewPos",cam.position);v3(sc,"sunDir",Vector3Normalize({.5f,.7f,.3f}));
    v3(sc,"sunCol",mix({.05f,.07f,.14f},{1.1f,.95f,.8f}));v3(sc,"ambCol",mix({.03f,.05f,.11f},{.3f,.38f,.5f}));
    SetShaderValueV(sc,GetShaderLocation(sc,"fires"),fire,SHADER_UNIFORM_VEC3,3);
    Vector3 sky=mix({.05f,.08f,.17f},{.67f,.75f,.82f});
    BeginTextureMode(rt);ClearBackground({(unsigned char)(sky.x*255),(unsigned char)(sky.y*255),(unsigned char)(sky.z*255),255});
    BeginMode3D(cam);rlDisableColorBlend();rlDisableBackfaceCulling(); // в альфа-канале хранится глубина
    draw(land,0,{232,238,246,255},{0,0,0},{1,1,1});
    Vector3 look={cosf(g.a),0,sinf(g.a)},right={-look.z,0,look.x};float far=view.quality?15:11;
    for(int y=-1;y<=H;y++)for(int x=-1;x<=W;x++){
      float cx=x+.5f,cz=y+.5f,dx=cx-g.px,dz=cz-g.py,d=std::hypot(dx,dz);
      if(d>far||(d>2.5f&&(dx*look.x+dz*look.z)/d<.35f))continue;
      float gy=ground(cx,cz);int k=((x*7+y*13)%3+3)%3;float rot=x*2.1f+y;Vector3 p={cx,gy,cz};
      switch(g.get(x,y)){
        case TREE:{float sz=.9f+((x*31+y*17)&7)*.07f;Vector3 s={sz,sz,sz};draw(trunk[k],1,{98,70,48,255},p,s,rot);draw(leaf[k],2,{44,94,70,255},p,s,rot);if(d<9||view.quality==2)draw(cap[k],0,{240,246,252,255},p,s,rot);}break;
        case ROCK:draw(rock,3,{140,145,142,255},{cx,gy+.15f,cz},{.38f,.28f,.34f},rot);break;
        case CLIFF:{float hh=.9f+((x*13+y*7)&3)*.35f;
          draw(rock,3,{112,118,124,255},{cx,gy+hh*.4f,cz},{.66f,hh*.7f,.66f},rot);
          draw(rock,3,{130,135,140,255},{cx+.15f,gy+hh,cz-.1f},{.4f,hh*.5f,.42f},rot*2);
          draw(rock,0,{240,246,252,255},{cx+.15f,gy+hh*1.42f,cz-.1f},{.3f,.12f,.32f},rot*2);}break;
        case PEBBLE:draw(rock,3,{96,100,100,255},{cx,gy+.05f,cz},{.1f,.07f,.09f},rot);break;
        case BUSH:draw(rock,1,{104,82,66,255},{cx,gy+.2f,cz},{.28f,.24f,.28f},rot);
          for(int i=0;i<5;i++)draw(sph,6,{210,44,40,255},{cx+cosf(i*1.3f)*.3f,gy+.22f+(i%3)*.08f,cz+sinf(i*1.3f)*.3f},{.045f,.045f,.045f});break;
        case WATER:draw(rock,4,{130,190,220,255},{cx,-.11f,cz},{.62f,.08f,.62f});break;
        case STUMP:draw(cyl,1,{140,104,70,255},{cx,gy,cz},{.16f,.18f,.16f});break;
        case BENCH:
          draw(box,1,{150,108,70,255},{cx,.42f,cz},{.85f,.09f,.55f});
          for(float i:{-.34f,.34f})for(float j:{-.2f,.2f})draw(box,1,{100,70,46,255},{cx+i,.19f,cz+j},{.08f,.4f,.08f});
          limb({cx-.25f,.5f,cz},{cx+.1f,.5f,cz+.12f},.022f,{120,84,50,255});draw(box,3,{150,155,160,255},{cx+.12f,.5f,cz+.13f},{.12f,.08f,.08f});break;
        case WALL:for(int i=0;i<6;i++)draw(box,1,{(unsigned char)(128+i%2*18),90,58,255},{cx,.11f+i*.21f,cz},{1.02f,.2f,1.02f});
          draw(box,0,{240,246,252,255},{cx,1.3f,cz},{1.08f,.08f,1.08f});break;
        case DOOR:{bool ns=g.get(x-1,y)==WALL||g.get(x+1,y)==WALL;
          for(float i:{-.44f,.44f})draw(box,1,{110,76,48,255},{cx+(ns?i:0),.62f,cz+(ns?0:i)},{.12f,1.25f,.12f});
          draw(box,1,{110,76,48,255},{cx,1.22f,cz},{ns?1.f:.14f,.14f,ns?.14f:1.f});}break;
        case BED:draw(box,1,{120,84,54,255},{cx,.1f,cz},{.62f,.16f,.95f});draw(box,6,{150,60,55,255},{cx,.21f,cz+.08f},{.6f,.09f,.66f});draw(box,6,{225,220,210,255},{cx,.22f,cz-.33f},{.42f,.09f,.2f});break;
        case LOG:for(int i=0;i<6;i++)draw(box,1,{(unsigned char)(82+i%2*14),56,38,255},{cx,.11f+i*.21f,cz},{1.02f,.2f,1.02f});draw(box,0,{240,246,252,255},{cx,1.32f,cz},{1.1f,.12f,1.1f});break;
        case CHEST:draw(box,1,{130,86,48,255},{cx,.18f,cz},{.66f,.34f,.44f});draw(box,1,{100,64,36,255},{cx,.39f,cz},{.7f,.1f,.48f});draw(box,3,{200,170,80,255},{cx,.3f,cz},{.1f,.12f,.5f});break;
        case TRAP:case CATCH:for(float i:{-.25f,.25f})for(float j:{-.25f,.25f})limb({cx+i,0,cz+j},{cx+i*.5f,.35f,cz+j*.5f},.025f,{120,84,50,255});
          limb({cx-.13f,.35f,cz},{cx+.13f,.35f,cz},.02f,{120,84,50,255});
          if(g.get(x,y)==CATCH)draw(sph,6,{225,228,232,255},{cx,.12f,cz},{.17f,.12f,.14f});break;
        case RADIO:draw(box,1,{100,70,46,255},{cx,.2f,cz},{.7f,.4f,.45f});draw(box,3,{70,90,70,255},{cx,.55f,cz},{.45f,.3f,.25f});
          limb({cx+.18f,.7f,cz},{cx+.3f,1.25f,cz},.01f,{180,185,190,255});draw(sph,5,g.radio?Color{60,255,90,255}:Color{255,60,40,255},{cx-.14f,.62f,cz+.14f},{.03f,.03f,.03f});break;
        case NOTE:limb({cx,0,cz},{cx,.55f,cz},.025f,{120,84,50,255});draw(box,0,{250,245,225,255},{cx,.6f,cz},{.3f,.22f,.04f},rot);break;
        case PART:draw(box,1,{170,130,70,255},{cx,.17f,cz},{.34f,.32f,.34f},rot);draw(sph,5,{255,200,60,255},{cx,.48f+sinf(time*3)*.05f,cz},{.05f,.05f,.05f});break;
        case FIRE:
          for(int i=0;i<3;i++)draw(box,1,{70,44,28,255},{cx,gy+.07f,cz},{.64f,.09f,.11f},i*1.05f);
          for(int i=0;i<6;i++)draw(rock,3,{90,90,95,255},{cx+cosf(i*1.05f)*.36f,gy+.05f,cz+sinf(i*1.05f)*.36f},{.1f,.08f,.1f},i);
          draw(trunk[0],5,{255,140,30,255},{cx,gy+.1f,cz},{1.1f,.28f+sinf(time*11+x)*.05f,1.1f},time*3);break;
      }
    }
    turn.resize(g.animals.size());
    for(size_t i=0;i<g.animals.size();i++){Animal a=g.animals[i];float d=std::remainder(a.a-turn[i],2*PI);turn[i]+=d*std::min(1.f,dt*6);a.a=turn[i];
      if(std::hypot(a.rx-g.px,a.ry-g.py)<far)animal(a,time);}
    for(auto&b:g.shots)draw(sph,0,{245,250,255,255},{b.x,b.h,b.y},{.07f,.07f,.07f});
    for(int i=0;i<6;i++){ // вороны
      float a=time*.25f+i*1.7f,rad=4+i;Vector3 p={g.px+cosf(a)*rad,3.2f+sinf(time+i)*.4f,g.py+sinf(a)*rad};
      Vector3 f={-sinf(a),0,cosf(a)},s={f.z,0,-f.x};float flap=sinf(time*7+i)*.14f;
      limb(Vector3Subtract(p,Vector3Scale(f,.1f)),Vector3Add(p,Vector3Scale(f,.1f)),.045f,{22,22,28,255});
      for(float k:{-.3f,.3f})limb(p,{p.x+s.x*k,p.y+flap,p.z+s.z*k},.018f,{22,22,28,255});
    }
    if(!view.menu){
      auto at=[&](float fw,float side,float y){return Vector3{g.px+look.x*fw+right.x*side,y,g.py+look.z*fw+right.z*side};};
      Color coat=g.coat?Color{120,86,60,255}:Color{62,74,104,255},pants={46,52,72,255},boot={88,58,38,255};
      if(!g.sleep){
        for(int i:{-1,1}){
          float sw=sinf(view.step)*.1f*i,lift=std::max(0.f,sw)*.35f;
          Vector3 hip=at(-.07f,.075f*i,.4f),knee=at(.01f+sw*.6f,.085f*i,.23f+lift),foot=at(.02f+sw,.09f*i,.07f+lift);
          limb(hip,knee,.058f,pants);limb(knee,foot,.048f,pants);
          limb(foot,at(.14f+sw,.092f*i,.045f+lift),.05f,boot);
        }
        limb(at(-.09f,-.07f,.42f),at(-.09f,.07f,.42f),.085f,coat);
        limb(at(-.13f,0,.42f),at(-.13f,0,.54f),.1f,coat);
      }
      // руки, инструмент и удар
      float hit=sinf(g.swing/.35f*PI);Vector3 cf=Vector3Normalize(Vector3Subtract(cam.target,cam.position)),cu=Vector3CrossProduct(right,cf);
      auto eye=[&](float x,float y,float z){return Vector3Add(cam.position,Vector3Add(Vector3Add(Vector3Scale(right,x),Vector3Scale(cu,y)),Vector3Scale(cf,z)));};
      if(g.tool==5&&g.balls)draw(sph,0,{245,250,255,255},eye(.17f-hit*.09f,-.11f+hit*.06f,.31f+hit*.14f),{.045f,.045f,.045f});
      Vector3 hand=eye(.17f-hit*.09f,-.15f+hit*.06f,.3f+hit*.14f);
      limb(eye(.27f,-.27f,.14f),hand,.032f,coat);draw(sph,6,{200,150,115,255},hand,{.034f,.034f,.034f});
      if(g.tool>=1&&g.tool<=4){
        Vector3 tip=eye(.14f-hit*.14f,(g.tool==1?.02f:.01f)-hit*.14f,(g.tool==1||g.tool==4?.62f:.42f)+hit*.12f);
        limb(Vector3Lerp(hand,tip,-.35f),tip,.011f,{130,92,56,255});
        draw(rock,g.tool==4?1:3,g.tool==4?Color{200,60,50,255}:Color{150,156,162,255},tip,{.032f,.032f,.032f});
        if(g.tool==3)limb(Vector3Add(tip,Vector3Scale(right,.07f)),Vector3Add(tip,Vector3Scale(right,-.07f)),.014f,{150,156,162,255});
        if(g.tool==2)limb(tip,Vector3Add(tip,Vector3Scale(right,-.07f)),.022f,{150,156,162,255});
      }
    }
    v3(pt,"viewPos",cam.position);v3(pt,"right",right);f1(pt,"time",fmodf(time,600));f1(pt,"bright",.35f+.65f*L);f1(pt,"storm",storm);
    f1(pt,"spark",0);Mesh flakes=parts;if(!view.quality){flakes.vertexCount/=2;flakes.triangleCount/=2;}DrawMesh(flakes,pmat,MatrixIdentity());
    f1(pt,"spark",1);Mesh sparks=parts;sparks.vertexCount=240;sparks.triangleCount=80;
    for(int i=0;i<nf;i++){v3(pt,"origin",{fire[i].x,.2f,fire[i].z});DrawMesh(sparks,pmat,MatrixIdentity());}
    rlEnableColorBlend();rlEnableBackfaceCulling();EndMode3D();EndTextureMode();
    Vector2 blur={0,0};
    if(view.blur&&!view.menu)blur={Clamp((g.a-yaw)*.25f,-.04f,.04f),Clamp((view.pitch-pit)*.3f,-.04f,.04f)};
    yaw=g.a;pit=view.pitch;
    Vector3 fwd=Vector3Normalize(Vector3Subtract(cam.target,cam.position));
    float th=tanf(cam.fovy*DEG2RAD/2);Vector3 up=Vector3CrossProduct(right,fwd);
    v3(post,"viewPos",cam.position);v3(post,"fwd",fwd);v3(post,"right",Vector3Scale(right,th*w/h));v3(post,"up",Vector3Scale(up,th));
    v3(post,"fogCol",mix({.012f,.02f,.05f},{.5f,.58f,.68f}));v3(post,"fire",nearest);
    set(post,"blur",&blur,SHADER_UNIFORM_VEC2);Vector2 px={1.f/rw,1.f/rh};set(post,"px",&px,SHADER_UNIFORM_VEC2);
    f1(post,"time",fmodf(time,100));f1(post,"cold",g.warm<40?(40-g.warm)/40:0);
    f1(post,"q_",view.quality);f1(post,"nightK",1-L);f1(post,"dense",.1f+.18f*storm);
  }
  void present(){
    BeginShaderMode(post);
    DrawTexturePro(rt.texture,{0,0,(float)rt.texture.width,-(float)rt.texture.height},{0,0,(float)GetScreenWidth(),(float)GetScreenHeight()},{0,0},0,WHITE);
    EndShaderMode();
  }
};
