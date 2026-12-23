// Message types use the MS-RDPEA msgType values. Layouts are simplified (see docs/PROTOCOL.md).
#pragma once
#include "platform.h"
#include <mutex>
enum : uint8_t { SNDC_CLOSE=0x01, SNDC_WAVECONFIRM=0x05, SNDC_TRAINING=0x06, SNDC_FORMATS=0x07, SNDC_QUALITYMODE=0x0C, SNDC_WAVE2=0x0D };
enum : uint8_t { FMT_PCM=1, FMT_ADPCM=2 };
enum : uint8_t { Q_DYNAMIC=0, Q_MEDIUM=1, Q_HIGH=2 };
constexpr int RATE=48000, CHANNELS=2, FRAMES=240 /* 5 ms */, SAMPLES=FRAMES*CHANNELS;

inline void put32(Bytes& b,uint32_t v){ for(int i=0;i<4;i++) b.push_back((uint8_t)(v>>(8*i))); }
inline uint32_t get32(const uint8_t* p){ return p[0]|p[1]<<8|p[2]<<16|(uint32_t)p[3]<<24; }
inline Bytes pdu(uint8_t type,const Bytes& body){
  Bytes b={type,0,(uint8_t)body.size(),(uint8_t)(body.size()>>8)}; b.insert(b.end(),body.begin(),body.end()); return b;
}
inline bool parse(const Bytes& m,uint8_t& type,Bytes& body){
  if(m.size()<4 || (size_t)(m[2]|m[3]<<8)!=m.size()-4) return false;
  type=m[0]; body.assign(m.begin()+4,m.end()); return true;
}
inline bool send_all(sock_t s,const uint8_t* p,size_t n){ while(n){ int r=send(s,(const char*)p,(int)n,0); if(r<=0) return false; p+=r; n-=r; } return true; }
inline bool recv_all(sock_t s,uint8_t* p,size_t n){ while(n){ int r=recv(s,(char*)p,(int)n,0); if(r<=0) return false; p+=r; n-=r; } return true; }

// Encrypted, length-prefixed TCP control channel.
struct Control {
  sock_t s=INVALID_SOCKET; Aead tx,rx; uint64_t txn=0,rxn=0; std::mutex m;
  bool send_pdu(uint8_t type,const Bytes& body={}){
    std::lock_guard<std::mutex> g(m); Bytes c=tx.seal(txn++,pdu(type,body)), f; if(c.empty()) return false;
    put32(f,(uint32_t)c.size()); f.insert(f.end(),c.begin(),c.end()); return send_all(s,f.data(),f.size());
  }
  bool recv_pdu(uint8_t& type,Bytes& body){
    uint8_t h[4]; if(!recv_all(s,h,4)) return false; uint32_t n=get32(h); if(n<20||n>4096) return false;
    Bytes c(n),p; return recv_all(s,c.data(),n) && rx.open(rxn++,c.data(),n,p) && parse(p,type,body);
  }
};
struct Keys { Aead ctl_s2c, ctl_c2s, udp_s2c, udp_c2s; };
inline bool make_keys(const std::string& pass,const Bytes& salt,Keys& k){
  uint8_t o[128]; if(!derive(pass,salt,o,sizeof o)) return false;
  memcpy(k.ctl_s2c.key,o,32); memcpy(k.ctl_c2s.key,o+32,32); memcpy(k.udp_s2c.key,o+64,32); memcpy(k.udp_c2s.key,o+96,32); return true;
}
