// Capture and playback. Windows: WASAPI. Linux: PulseAudio/PipeWire tools.
#pragma once
#include "protocol.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <thread>
struct Pacer {
  std::chrono::steady_clock::time_point t=std::chrono::steady_clock::now();
  void wait(int frames){ t+=std::chrono::microseconds(frames*1000000LL/RATE); auto n=std::chrono::steady_clock::now(); if(t<n-std::chrono::milliseconds(100)) t=n; std::this_thread::sleep_until(t); }
};
#ifdef _WIN32
#include <initguid.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <avrt.h>
#ifdef _MSC_VER
#pragma comment(lib, "avrt.lib")
#endif
#include <functiondiscoverykeys_devpkey.h>
#ifndef AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM
#define AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM 0x80000000
#endif
#ifndef AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY
#define AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY 0x08000000
#endif
inline std::wstring wide(const std::string& s){ int n=MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,nullptr,0); std::wstring w(n,0); MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,&w[0],n); w.resize(n-1); return w; }
// name empty = default output device; otherwise first output whose name contains it. list=true prints them.
inline IMMDevice* find_device(const std::string& name,bool list=false,EDataFlow flow=eRender){
  CoInitializeEx(nullptr,COINIT_MULTITHREADED);
  IMMDeviceEnumerator* e=nullptr; if(FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,__uuidof(IMMDeviceEnumerator),(void**)&e))) return nullptr;
  IMMDevice* found=nullptr;
  if(name.empty()&&!list) e->GetDefaultAudioEndpoint(flow,eConsole,&found);
  else { IMMDeviceCollection* c=nullptr; UINT n=0; if(SUCCEEDED(e->EnumAudioEndpoints(flow,DEVICE_STATE_ACTIVE,&c))) c->GetCount(&n);
    for(UINT i=0;i<n&&!found;i++){ IMMDevice* d; c->Item(i,&d); IPropertyStore* p; d->OpenPropertyStore(STGM_READ,&p); PROPVARIANT v; PropVariantInit(&v); p->GetValue(PKEY_Device_FriendlyName,&v);
      if(list) wprintf(L"  %ls\n",v.pwszVal);
      if(!list && v.pwszVal && (flow==eCapture ? _wcsicmp(v.pwszVal,wide(name).c_str())==0 : wcsstr(v.pwszVal,wide(name).c_str())!=nullptr)) found=d; else d->Release();
      PropVariantClear(&v); p->Release(); }
    if(c) c->Release(); }
  e->Release(); return found;
}
inline std::wstring output_name(const std::string& name){
  IMMDevice* d=find_device(name); if(!d) return L"";
  std::wstring result; IPropertyStore* p=nullptr;
  if(SUCCEEDED(d->OpenPropertyStore(STGM_READ,&p)) && p){
    PROPVARIANT v; PropVariantInit(&v);
    if(SUCCEEDED(p->GetValue(PKEY_Device_FriendlyName,&v)) && v.vt==VT_LPWSTR && v.pwszVal) result=v.pwszVal;
    PropVariantClear(&v); p->Release();
  }
  d->Release(); return result;
}
struct Wasapi {
  IAudioClient* client=nullptr; IAudioCaptureClient* cap=nullptr; IAudioRenderClient* ren=nullptr;
  std::vector<int16_t> pending; UINT32 size=0;
  bool open(const std::string& name,bool capture,bool input=false){
    IMMDevice* d=find_device(name,false,input?eCapture:eRender); if(!d) return false;
    if(FAILED(d->Activate(__uuidof(IAudioClient),CLSCTX_ALL,nullptr,(void**)&client))) return false;
    d->Release();
    WAVEFORMATEX f{WAVE_FORMAT_PCM,CHANNELS,RATE,RATE*4,4,16,0};
    DWORD flags=AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM|AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY|(capture&&!input?AUDCLNT_STREAMFLAGS_LOOPBACK:0);
    if(FAILED(client->Initialize(AUDCLNT_SHAREMODE_SHARED,flags,capture?1000000:400000,0,&f,nullptr))) return false;
    client->GetBufferSize(&size);
    HRESULT h=capture?client->GetService(__uuidof(IAudioCaptureClient),(void**)&cap):client->GetService(__uuidof(IAudioRenderClient),(void**)&ren);
    return SUCCEEDED(h) && SUCCEEDED(client->Start());
  }
  // false = no full block yet (loopback sends nothing during silence). dead is set on device loss.
  bool read(int16_t* out,bool& dead){
    UINT32 n=0; if(FAILED(cap->GetNextPacketSize(&n))){ dead=true; return false; }
    while(n){ BYTE* p; DWORD fl; if(FAILED(cap->GetBuffer(&p,&n,&fl,nullptr,nullptr))){ dead=true; return false; }
      size_t at=pending.size(); pending.resize(at+n*CHANNELS,0); if(!(fl&AUDCLNT_BUFFERFLAGS_SILENT)) memcpy(&pending[at],p,n*4);
      cap->ReleaseBuffer(n); if(FAILED(cap->GetNextPacketSize(&n))){ dead=true; return false; } }
    if(pending.size()<SAMPLES){ Sleep(2); return false; }
    memcpy(out,pending.data(),SAMPLES*2); pending.erase(pending.begin(),pending.begin()+SAMPLES); return true;
  }
  bool write(const std::vector<int16_t>& pcm){
    UINT32 frames=(UINT32)pcm.size()/CHANNELS, pad=0;
    for(;;){ if(FAILED(client->GetCurrentPadding(&pad))) return false; if(pad<RATE/50 && size-pad>=frames) break; Sleep(1); }  // keep <= 25 ms queued
    BYTE* p; if(FAILED(ren->GetBuffer(frames,&p))) return false; memcpy(p,pcm.data(),frames*4); return SUCCEEDED(ren->ReleaseBuffer(frames,0));
  }
  ~Wasapi(){ if(client){ client->Stop(); } if(cap) cap->Release(); if(ren) ren->Release(); if(client) client->Release(); }
};
#endif

struct AudioThread {
#ifdef _WIN32
  HANDLE handle=nullptr;
  AudioThread(){DWORD index=0;handle=AvSetMmThreadCharacteristicsW(L"Audio",&index);}
  ~AudioThread(){if(handle)AvRevertMmThreadCharacteristics(handle);}
#else
  AudioThread()=default;
#endif
};
struct Capture {
  bool tone=false; double ph=0; Pacer pace;
#ifdef _WIN32
  Wasapi w;
  bool open(const std::string& dev,const std::string& input={}){ return tone || (input.empty()?w.open(dev,true):w.open(input,true,true)); }
  bool read(int16_t* o,bool& dead){ if(!tone) return w.read(o,dead); gen(o); return true; }
#else
  FILE* f=nullptr;
  bool open(const std::string& dev,const std::string& input={}){
    if(!input.empty()) return false;
    if(tone) return true;
    std::string d=dev.empty()?"remote_audio.monitor":dev;
    for(char c:d) if(!isalnum((unsigned char)c)&&!strchr("._-",c)) return false;   // goes into a shell command
    f=popen(("parec --device="+d+" --format=s16le --rate=48000 --channels=2 --latency-msec=10").c_str(),"r"); return f!=nullptr;
  }
  bool read(int16_t* o,bool& dead){ if(tone){ gen(o); return true; } if(fread(o,2,SAMPLES,f)!=SAMPLES){ dead=true; return false; } return true; }
  ~Capture(){ if(f) pclose(f); }
#endif
  void gen(int16_t* o){ pace.wait(FRAMES); for(int i=0;i<FRAMES;i++){ o[2*i]=o[2*i+1]=(int16_t)(8000*sin(ph)); ph+=2*3.14159265*440/RATE; } }
};
struct Playback {
  bool null=false; Pacer pace;
#ifdef _WIN32
  Wasapi w;
  bool open(const std::string& dev){ return null || w.open(dev,false); }
  bool write(const std::vector<int16_t>& p){ if(!null) return w.write(p); pace.wait((int)p.size()/CHANNELS); return true; }
#else
  bool open(const std::string&){ return null; }
  bool write(const std::vector<int16_t>& p){ pace.wait((int)p.size()/CHANNELS); return true; }
#endif
};
