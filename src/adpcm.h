// IMA ADPCM, 4:1. Every packet carries its own predictor state, so loss does not corrupt later packets.
#pragma once
#include "protocol.h"
namespace adpcm {
static const int STEP[89]={7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
static const int ADJ[8]={-1,-1,-1,-1,2,4,6,8};
struct State { int pred=0, idx=0; };
inline void step_state(State& s,int code){
  int st=STEP[s.idx], d=st>>3; if(code&4) d+=st; if(code&2) d+=st>>1; if(code&1) d+=st>>2;
  s.pred+=(code&8)?-d:d; if(s.pred>32767) s.pred=32767; if(s.pred<-32768) s.pred=-32768;
  s.idx+=ADJ[code&7]; if(s.idx<0) s.idx=0; if(s.idx>88) s.idx=88;
}
inline int enc1(State& s,int v){
  int d=v-s.pred, c=0, st=STEP[s.idx]; if(d<0){c=8;d=-d;}
  if(d>=st){c|=4;d-=st;} if(d>=st>>1){c|=2;d-=st>>1;} if(d>=st>>2) c|=1;
  step_state(s,c); return c;
}
// st[2] persists across packets on the encoder side.
inline Bytes encode(const int16_t* pcm,State st[2]){
  Bytes o; for(int c=0;c<2;c++){ o.push_back(st[c].pred&255); o.push_back((st[c].pred>>8)&255); o.push_back((uint8_t)st[c].idx); }
  for(int f=0;f<FRAMES;f++){ int l=enc1(st[0],pcm[2*f]), r=enc1(st[1],pcm[2*f+1]); o.push_back((uint8_t)(l|r<<4)); }
  return o;
}
inline bool decode(const uint8_t* p,size_t n,int16_t* pcm){
  if(n!=6+FRAMES) return false; State s[2];
  for(int c=0;c<2;c++){ s[c].pred=(int16_t)(p[3*c]|p[3*c+1]<<8); s[c].idx=p[3*c+2]; if(s[c].idx>88) return false; }
  for(int f=0;f<FRAMES;f++){ int b=p[6+f]; step_state(s[0],b&15); step_state(s[1],b>>4); pcm[2*f]=(int16_t)s[0].pred; pcm[2*f+1]=(int16_t)s[1].pred; }
  return true;
}
}
