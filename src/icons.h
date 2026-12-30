// Иконки рисуются кодом в квадрате со стороной 2s
#pragma once
#include "raylib.h"
enum Icon { I_HAND,I_SPEAR,I_AXE,I_PICK,I_ROD,I_SNOW,I_FOOD,I_CRAFT,I_SLEEP,I_HEART,I_DROP,I_TEMP,I_BOLT,I_WOOD,I_STONE,I_HIDE,I_BERRY,I_MAP,I_FIRE,I_WALL,I_DOOR,I_BED,I_CHEST,I_TRAP,I_KNIFE,I_COAT,I_CROSS,I_IN,I_OUT,I_BENCH };
static void icon(int id,Vector2 c,float s,float al=1){
  auto col=[&](int r,int g,int b){return Fade(Color{(unsigned char)r,(unsigned char)g,(unsigned char)b,255},al);};
  auto P=[&](float x,float y){return Vector2{c.x+x*s,c.y+y*s};};
  auto L=[&](float a,float b,float d,float e,float w,Color k){DrawLineEx(P(a,b),P(d,e),w*s,k);DrawCircleV(P(a,b),w*s*.5f,k);DrawCircleV(P(d,e),w*s*.5f,k);};
  auto C=[&](float x,float y,float r,Color k){DrawCircleV(P(x,y),r*s,k);};
  auto R=[&](float x,float y,float w,float h,Color k){DrawRectangleRounded({c.x+x*s,c.y+y*s,w*s,h*s},.25f,4,k);};
  Color wood=col(196,140,88),steel=col(200,212,222),white=col(245,248,252),red=col(232,70,66),blue=col(90,180,240),gold=col(250,190,70),dark=col(60,42,30);
  switch(id){
    case I_HAND:R(-.45f,-.15f,.9f,.85f,col(230,180,140));for(int i=0;i<4;i++)L(-.33f+i*.22f,0,-.33f+i*.22f,-.65f,.18f,col(230,180,140));L(-.4f,.35f,-.75f,0,.2f,col(230,180,140));break;
    case I_SPEAR:L(-.75f,.75f,.45f,-.45f,.14f,wood);DrawPoly(P(.55f,-.55f),3,s*.38f,-45,steel);break;
    case I_AXE:L(-.6f,.75f,.3f,-.55f,.18f,wood);DrawCircleSector(P(.2f,-.4f),s*.55f,-60,80,12,steel);break;
    case I_PICK:L(-.55f,.75f,.15f,-.35f,.18f,wood);L(-.55f,-.6f,.2f,-.5f,.17f,steel);L(.2f,-.5f,.7f,.1f,.17f,steel);break;
    case I_ROD:L(-.7f,.75f,.55f,-.7f,.11f,wood);L(.55f,-.7f,.55f,.3f,.05f,white);C(.55f,.4f,.14f,red);break;
    case I_SNOW:C(-.3f,.3f,.42f,white);C(.35f,.3f,.38f,col(215,232,245));C(0,-.25f,.45f,white);break;
    case I_FOOD:C(-.15f,-.15f,.55f,col(190,96,60));L(.15f,.15f,.6f,.6f,.22f,white);C(.66f,.52f,.14f,white);C(.52f,.68f,.14f,white);break;
    case I_CRAFT:L(-.65f,.65f,.55f,-.55f,.17f,wood);L(.2f,-.8f,.8f,-.2f,.32f,steel);L(-.55f,-.55f,.65f,.65f,.17f,steel);C(-.55f,-.55f,.22f,steel);break;
    case I_SLEEP:C(0,0,.75f,gold);C(.35f,-.28f,.62f,col(92,62,42));C(.45f,.35f,.07f,white);C(.65f,0,.05f,white);break;
    case I_HEART:C(-.33f,-.2f,.42f,red);C(.33f,-.2f,.42f,red);DrawTriangle(P(-.72f,-.02f),P(0,.75f),P(.72f,-.02f),red);break;
    case I_DROP:C(0,.25f,.5f,blue);DrawTriangle(P(0,-.8f),P(-.47f,.1f),P(.47f,.1f),blue);break;
    case I_TEMP:L(0,-.6f,0,.35f,.36f,white);C(0,.45f,.34f,red);L(0,0,0,.45f,.16f,red);break;
    case I_BOLT:DrawTriangle(P(.25f,-.85f),P(-.5f,.15f),P(.1f,.1f),gold);DrawTriangle(P(-.1f,-.1f),P(-.25f,.85f),P(.5f,-.15f),gold);break;
    case I_WOOD:for(float y:{-.3f,.3f}){L(-.5f,y,.4f,y,.48f,wood);C(.45f,y,.2f,col(232,196,140));C(.45f,y,.08f,dark);}break;
    case I_STONE:DrawPoly(P(-.15f,.15f),6,s*.65f,10,col(140,148,156));DrawPoly(P(.3f,-.2f),5,s*.42f,0,col(176,184,192));break;
    case I_HIDE:R(-.5f,-.55f,1,1.1f,col(166,116,72));for(float x:{-.55f,.55f})for(float y:{-.55f,.55f})C(x,y,.22f,col(166,116,72));break;
    case I_BERRY:L(0,-.8f,0,-.2f,.1f,col(90,150,90));C(-.35f,.15f,.32f,red);C(.35f,.15f,.32f,red);C(0,.5f,.32f,red);break;
    case I_MAP:R(-.75f,-.55f,1.5f,1.1f,col(230,214,170));L(-.25f,-.5f,-.25f,.5f,.06f,dark);L(.25f,-.5f,.25f,.5f,.06f,dark);L(-.6f,.3f,.55f,-.3f,.1f,red);break;
    case I_FIRE:C(0,.15f,.48f,col(240,120,40));DrawTriangle(P(0,-.85f),P(-.47f,.1f),P(.47f,.1f),col(240,120,40));C(0,.3f,.25f,gold);L(-.6f,.7f,.6f,.7f,.18f,wood);break;
    case I_WALL:for(int i=0;i<4;i++)L(-.6f,-.55f+i*.37f,.6f,-.55f+i*.37f,.3f,wood);break;
    case I_DOOR:R(-.45f,-.75f,.9f,1.5f,wood);C(.22f,.05f,.1f,gold);break;
    case I_BED:R(-.8f,0,1.6f,.4f,wood);R(-.75f,-.3f,.45f,.35f,white);R(-.25f,-.22f,1,.3f,red);break;
    case I_CHEST:R(-.7f,-.45f,1.4f,1,wood);L(-.65f,-.05f,.65f,-.05f,.1f,dark);R(-.12f,-.18f,.24f,.34f,gold);break;
    case I_TRAP:L(-.7f,.6f,0,-.6f,.14f,wood);L(.7f,.6f,0,-.6f,.14f,wood);L(-.45f,.2f,.45f,.2f,.12f,wood);L(-.75f,.65f,.75f,.65f,.12f,wood);break;
    case I_KNIFE:L(-.65f,.65f,-.2f,.2f,.25f,wood);L(-.15f,.15f,.6f,-.6f,.22f,steel);break;
    case I_COAT:R(-.4f,-.5f,.8f,1.25f,col(150,100,64));L(-.45f,-.35f,-.75f,.3f,.26f,col(150,100,64));L(.45f,-.35f,.75f,.3f,.26f,col(150,100,64));L(0,-.45f,0,.7f,.07f,white);break;
    case I_CROSS:L(-.55f,-.55f,.55f,.55f,.22f,red);L(-.55f,.55f,.55f,-.55f,.22f,red);break;
    case I_IN:case I_OUT:{R(-.65f,.15f,1.3f,.6f,wood);float a=id==I_IN?-.8f:.1f,b=id==I_IN?.1f:-.8f;L(0,a,0,b,.18f,white);float d=id==I_IN?-.3f:.3f;L(0,b,-.28f,b+d,.16f,white);L(0,b,.28f,b+d,.16f,white);}break;
    default:R(-.75f,-.3f,1.5f,.3f,wood);L(-.55f,0,-.55f,.65f,.18f,wood);L(.55f,0,.55f,.65f,.18f,wood);L(-.2f,-.55f,.3f,-.55f,.14f,steel);
  }
}
