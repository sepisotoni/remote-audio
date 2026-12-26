#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>
// Endpoint dB is the real amplitude attenuation, not the audio-tapered slider scalar.
inline float endpoint_gain(float db, float scalar, bool muted){
 if(muted||scalar<=0.f)return 0.f;
 if(!std::isfinite(db))return 0.f;
 return (std::min)(1.f,(std::max)(0.f,std::pow(10.f,db/20.f)));
}
inline void apply_gain(int16_t* pcm,int frames,int channels,float from,float to){
 if(from==1.f&&to==1.f)return; // bit-exact at unity
 for(int i=0;i<frames;i++){float g=from+(to-from)*(float)(i+1)/frames;
 for(int c=0;c<channels;c++){int at=i*channels+c;pcm[at]=(int16_t)std::lround(pcm[at]*g);}}
}
#if defined(_WIN32) && !defined(RA_GAIN_MATH_ONLY)
#include <endpointvolume.h>
struct EndpointGain {
 IAudioEndpointVolume* v=nullptr;
 float gain=0.f,previous=0.f;
 std::chrono::steady_clock::time_point next{};
 bool open(const std::string& name){
   IMMDevice* d=find_device(name);if(!d)return false;
   HRESULT h=d->Activate(__uuidof(IAudioEndpointVolume),CLSCTX_ALL,nullptr,(void**)&v);d->Release();
   if(FAILED(h)||!v)return false;
   DWORD flags=0;if(FAILED(v->QueryHardwareSupport(&flags))||!(flags&ENDPOINT_HARDWARE_SUPPORT_VOLUME))return false;
   if(!refresh(true))return false;previous=gain;return true;
 }
 bool refresh(bool first=false){
   auto now=std::chrono::steady_clock::now();if(!first&&now<next)return true;next=now+std::chrono::milliseconds(50);
   float db=0,scalar=0;BOOL muted=FALSE;
   if(FAILED(v->GetMasterVolumeLevel(&db))||FAILED(v->GetMasterVolumeLevelScalar(&scalar))||FAILED(v->GetMute(&muted)))return false;
   float g=endpoint_gain(db,scalar,muted!=FALSE);
   if(first||fabs(g-gain)>0.000001f){printf("Endpoint volume: %.0f%% %.2f dB mute=%d gain=%.6f\n",scalar*100,db,muted,g);}
   gain=g;return true;
 }
 bool process(int16_t* pcm){ if(!refresh())return false;apply_gain(pcm,FRAMES,CHANNELS,previous,gain);previous=gain;return true;}
 ~EndpointGain(){if(v)v->Release();}
};
#endif
