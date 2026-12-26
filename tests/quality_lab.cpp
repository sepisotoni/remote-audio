#include "../src/adpcm.h"
#include <cmath>
#include <cstdio>
#include <algorithm>
#include <random>
int main(){
 const double pi=3.14159265358979323846;
 for(int test=0;test<6;++test){
   double f[]={440,3000,10000,19000,0,0}; const char* name[]={"440 Hz","3 kHz","10 kHz","19 kHz","multitone","quiet multitone"};
   adpcm::State st[2]; double signal=0,err=0; int maxerr=0; unsigned long long changed=0,pcmDiff=0;
   for(int b=0;b<400;++b){
     int16_t in[SAMPLES],out[SAMPLES],raw[SAMPLES];
     for(int i=0;i<FRAMES;++i){
       double t=(b*FRAMES+i)/(double)RATE;
       for(int c=0;c<2;++c){
         double v;
         if(test<4) v=8000*sin(2*pi*(f[test]+c*20)*t);
         else v=(test==4?1.0:0.01)*(4000*sin(2*pi*(440+c*110)*t)+3000*sin(2*pi*3000*t)+1500*sin(2*pi*11000*t)+1000*sin(2*pi*18000*t));
         in[2*i+c]=(int16_t)v;
       }
     }
     memcpy(raw,in,sizeof in);
     auto data=adpcm::encode(in,st); if(!adpcm::decode(data.data(),data.size(),out)) return 1;
     for(int i=0;i<SAMPLES;++i){int diff=(int)in[i]-out[i];signal+=(double)in[i]*in[i];err+=(double)diff*diff;maxerr=std::max(maxerr,abs(diff));changed+=(diff!=0);pcmDiff+=(raw[i]!=in[i]);}
   }
   printf("%s | PCM differing samples=%llu | ADPCM SNR=%.2f dB, max error=%d, differing=%llu\n",name[test],pcmDiff,10*log10(signal/err),maxerr,changed);
 }
}
