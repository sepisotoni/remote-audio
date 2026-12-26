#define RA_GAIN_MATH_ONLY
#include "../src/endpoint_gain.h"
#include <cassert>
#include <cstdio>
int main(){
 assert(endpoint_gain(0,1,false)==1);assert(endpoint_gain(-48.28f,.04f,false)<.004f);assert(endpoint_gain(-6.0206f,.5f,false)>.499f&&endpoint_gain(-6.0206f,.5f,false)<.501f);assert(endpoint_gain(0,1,true)==0);assert(endpoint_gain(-60,0,false)==0);
 int16_t data[]={32767,-32768,1000,-1000};apply_gain(data,2,2,1,1);assert(data[0]==32767&&data[1]==-32768&&data[2]==1000&&data[3]==-1000);apply_gain(data,2,2,0,0);for(int i=0;i<4;i++)assert(data[i]==0);
 int16_t ramp[]={1000,-1000,1000,-1000};apply_gain(ramp,2,2,1,0);assert(ramp[0]==500&&ramp[1]==-500&&ramp[2]==0&&ramp[3]==0);puts("Gain tests passed: unity, dB attenuation, mute, zero and ramp.");
}
