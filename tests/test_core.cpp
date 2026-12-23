#include "../src/adpcm.h"
#include "../src/jitter.h"
#include <cassert>
#include <cmath>
#include <cstdio>
int main(){
  Aead a; random_bytes(a.key,32); Bytes m={1,2,3},p; Bytes s=a.seal(5,m);
  assert(a.open(5,s.data(),s.size(),p)&&p==m); assert(!a.open(6,s.data(),s.size(),p)); s[0]^=1; assert(!a.open(5,s.data(),s.size(),p));
  adpcm::State st[2]; int16_t in[SAMPLES],out[SAMPLES]; double err=0,sig=0,ph=0;
  for(int k=0;k<50;k++){ for(int i=0;i<FRAMES;i++){ in[2*i]=in[2*i+1]=(int16_t)(8000*sin(ph)); ph+=0.0576; }
    Bytes e=adpcm::encode(in,st); assert(adpcm::decode(e.data(),e.size(),out));
    if(k>2) for(int i=0;i<SAMPLES;i++){ err+=pow(in[i]-out[i],2); sig+=pow(in[i],2); } }
  assert(10*log10(sig/err)>25);
  Jitter j(3); auto pk=[](int v){ return std::vector<int16_t>(SAMPLES,(int16_t)v); };
  j.push(1,pk(1)); assert(j.pop()[0]==0); j.push(3,pk(3)); j.push(2,pk(2));
  assert(j.pop()[0]==1); assert(j.pop()[0]==2); assert(j.pop()[0]==3);
  j.push(5,pk(5)); assert(j.pop()[0]==0 && j.lost==1); assert(j.pop()[0]==5);
  puts("core tests passed");
}
