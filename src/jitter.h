// Reorders packets, fills gaps with silence, bounds latency and nudges for clock drift.
#pragma once
#include "protocol.h"
#include <map>
#include <mutex>
struct Jitter {
  explicit Jitter(int target=8):target(target){}
  int target; std::map<uint32_t,std::vector<int16_t>> q; uint32_t next=0; bool playing=false; double avg=0;
  uint64_t lost=0, dropped=0, played=0, underruns=0, late=0, duplicates=0, startup_silence=0; size_t max_queue=0; std::mutex m;
  void push(uint32_t seq,std::vector<int16_t> pcm){
    std::lock_guard<std::mutex> g(m);
    if(playing && (int32_t)(seq-next)<0) { ++late; return; }          // too late
    if(q.count(seq)) { ++duplicates; return; } q[seq]=std::move(pcm); if(q.size()>max_queue) max_queue=q.size();
    while((int)q.size()>target*3){ q.erase(q.begin()); ++dropped; if(playing) next=q.begin()->first; }
  }
  // Returns interleaved stereo; usually FRAMES frames, one more or fewer while correcting drift.
  std::vector<int16_t> pop(){
    std::lock_guard<std::mutex> g(m); std::vector<int16_t> silence(SAMPLES,0);
    if(!playing){ if((int)q.size()<target) { ++startup_silence; return silence; } playing=true; next=q.begin()->first; avg=target; }
    if(q.empty()){ ++underruns; playing=false; return silence; }       // underrun: rebuffer
    avg=avg*0.99+q.size()*0.01;
    auto it=q.find(next++); if(it==q.end()){ ++lost; return silence; }
    auto out=std::move(it->second); q.erase(it); ++played;
    if(played%20==0){
      if(avg>target+2) out.resize(out.size()-CHANNELS);
      else if(avg<target-2){ int16_t l=out[out.size()-2], r=out[out.size()-1]; out.push_back(l); out.push_back(r); }
    }
    return out;
  }
};
