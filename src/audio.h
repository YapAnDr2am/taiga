// Звуки создаются кодом, без файлов
#pragma once
#include "raylib.h"
#include <cmath>
#include <cstdlib>
#include <vector>
enum Snd { S_STEP, S_CHOP, S_HIT, S_PICK, S_HOWL, S_WIND, S_FIRE, S_COUNT };
struct Audio {
  Sound s[S_COUNT];
  static float noise(){return rand()/(float)RAND_MAX*2-1;}
  static Sound make(int type){
    const float len[S_COUNT]={.14f,.2f,.15f,.18f,1.8f,4,3};int R=22050,n=(int)(R*len[type]);
    std::vector<short> d(n);float low=0,ph=0;
    for(int i=0;i<n;i++){
      float t=i/(float)R,k=i/(float)n,v=0;
      if(type==S_STEP){low+=(noise()-low)*.25f;v=low*(1-k)*(1-k)*.9f;}
      if(type==S_CHOP){low+=(noise()-low)*.5f;v=(low*.6f+sinf(t*900)*.5f)*powf(1-k,4);}
      if(type==S_HIT){ph+=(160-100*k)/R;v=sinf(ph*6.283f)*(1-k)*.9f;}
      if(type==S_PICK){v=sinf(t*(k<.5f?4200:5600))*(1-k)*.35f;}
      if(type==S_HOWL){ph+=(320+220*sinf(k*3.14f)+6*sinf(t*30))/R;v=(sinf(ph*6.283f)+.3f*sinf(ph*12.566f))*sinf(k*3.14f)*.35f;}
      if(type==S_WIND){low+=(noise()-low)*(.03f+.02f*sinf(k*6.283f*2));v=low*1.6f*fminf(1,fminf(k,1-k)*8);}
      if(type==S_FIRE){low+=(noise()-low)*.05f;v=low*.5f+(rand()%900==0?noise():0);}
      d[i]=(short)(fmaxf(-1,fminf(1,v))*30000);
    }
    Wave w={(unsigned)n,(unsigned)R,16,1,d.data()};return LoadSoundFromWave(w);
  }
  void init(){InitAudioDevice();for(int i=0;i<S_COUNT;i++)s[i]=make(i);}
  void play(int i,float vol){if(vol>0){SetSoundVolume(s[i],vol);PlaySound(s[i]);}}
  void loop(int i,float vol){SetSoundVolume(s[i],vol);if(vol>0&&!IsSoundPlaying(s[i]))PlaySound(s[i]);if(vol<=0)StopSound(s[i]);}
};
