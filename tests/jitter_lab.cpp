#include "../src/jitter.h"
#include <cassert>
#include <cstdio>
std::vector<int16_t> block(int v){return std::vector<int16_t>(SAMPLES,(int16_t)v);}
int main(){
 Jitter j(4);
 j.push(1,block(1)); j.push(3,block(3));j.push(2,block(2));j.push(3,block(999));j.push(5,block(5));
 assert(j.duplicates==1);
 assert(j.pop().front()==1);assert(j.pop().front()==2);assert(j.pop().front()==3);
 assert(j.pop().front()==0);assert(j.lost==1);j.push(4,block(4));assert(j.late==1);assert(j.pop().front()==5);
 assert(j.pop().front()==0);assert(j.underruns==1);
 for(int i=6;i<10;i++)j.push(i,block(i));
 assert(j.pop().front()==6);
 // Large burst must bound storage and resume with the newest buffered audio.
 for(int i=10;i<100;i++)j.push(i,block(i));
 assert(j.q.size()<=12);assert(j.dropped>0);
 auto out=j.pop(); assert(out.front()>=88);
 printf("reorder, duplicate rejection, missing/late packet concealment, underrun recovery, bounded burst: passed\n");
 // 5 minutes at 100 ppm different sample clock, approximate packet producer clock.
 for(double ppm:{-100.0,100.0,-200.0,200.0}) {
   Jitter drift(8);int seq=1;for(int i=0;i<8;i++)drift.push(seq++,block(1));
   double renderFrames=0, sourceFrames=8*FRAMES;
   for(int i=0;i<60000;i++){
     double wanted=8*FRAMES + renderFrames*(1.0+ppm/1e6);
     while(sourceFrames+FRAMES<=wanted){drift.push(seq++,block(1));sourceFrames+=FRAMES;}
     renderFrames+=drift.pop().size()/CHANNELS;
   }
   printf("simulated %+.0f ppm for 300 s: queue=%zu max=%zu lost=%llu underruns=%llu dropped=%llu renderedFrames=%.0f sourceFrames=%.0f\n",ppm,drift.q.size(),drift.max_queue,drift.lost,drift.underruns,drift.dropped,renderFrames,sourceFrames);
 }
}
