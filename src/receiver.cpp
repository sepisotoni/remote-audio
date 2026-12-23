// ra-receiver: connects to a sender and plays the stream (the "client" side).
#include "adpcm.h"
#include "audio.h"
#include "jitter.h"
#include <atomic>
int main(int argc,char** argv){
  setvbuf(stdout,nullptr,_IONBF,0); net_init();
  std::string key=getenv("RA_KEY")?getenv("RA_KEY"):"", host, dev; int port=47800, secs=0, target=8; uint8_t q=Q_DYNAMIC; bool null=false;
  for(int i=1;i<argc;i++){ std::string a=argv[i];
    if(a=="--key"&&i+1<argc) key=argv[++i]; else if(a=="--port"&&i+1<argc) port=atoi(argv[++i]);
    else if(a=="--device"&&i+1<argc) dev=argv[++i]; else if(a=="--buffer"&&i+1<argc) target=atoi(argv[++i])/5;
    else if(a=="--seconds"&&i+1<argc) secs=atoi(argv[++i]); else if(a=="--null") null=true;
    else if(a=="--quality"&&i+1<argc){ std::string v=argv[++i]; q=v=="high"?Q_HIGH:v=="medium"?Q_MEDIUM:Q_DYNAMIC; }
    else if(a[0]!='-') host=a;
    else { puts("ra-receiver <sender-ip> --key <key> [--quality dynamic|medium|high] [--buffer ms] [--device <name>] [--port n] [--null] [--seconds n]"); return 1; } }
  if(host.empty()||key.size()<12){ puts("Need <sender-ip> and --key (12+ chars)."); return 1; }
  if(target<2) target=2; if(target>100) target=100;
  addrinfo hint{},*ai=nullptr; hint.ai_family=AF_INET; hint.ai_socktype=SOCK_STREAM;
  if(getaddrinfo(host.c_str(),std::to_string(port).c_str(),&hint,&ai)){ puts("Unknown host."); return 1; }
  Control c; c.s=socket(AF_INET,SOCK_STREAM,0);
  if(connect(c.s,ai->ai_addr,(int)ai->ai_addrlen)){ puts("Cannot connect."); return 1; }
  sock_timeout(c.s,10000);
  Bytes salt(32); Keys k; if(!random_bytes(salt.data(),16)) return 1;
  Bytes hello={'R','A','0','1'}; hello.insert(hello.end(),salt.begin(),salt.begin()+16);
  if(!send_all(c.s,hello.data(),hello.size())||!recv_all(c.s,salt.data()+16,16)||!make_keys(key,salt,k)) return 1;
  c.tx=k.ctl_c2s; c.rx=k.ctl_s2c;
  uint8_t t; Bytes b;
  if(!c.recv_pdu(t,b)||t!=SNDC_FORMATS){ puts("Handshake failed (wrong key?)"); return 1; }
  if(!c.send_pdu(SNDC_FORMATS,{FMT_PCM,FMT_ADPCM})||!c.send_pdu(SNDC_QUALITYMODE,{q})||!c.recv_pdu(t,b)||t!=SNDC_TRAINING||!c.send_pdu(SNDC_TRAINING,b)){ puts("Handshake failed (wrong key?)"); return 1; }
  Playback out; out.null=null; if(!out.open(dev)){ puts("Cannot open playback device."); return 1; }
  sock_t us=socket(AF_INET,SOCK_DGRAM,0); if(connect(us,ai->ai_addr,(int)ai->ai_addrlen)) return 1;
  sock_timeout(us,200); sock_timeout(c.s,0);
  std::atomic<bool> alive{true}; Jitter j(target); std::atomic<uint64_t> packets{0};
  std::thread ctl([&]{ uint8_t t; Bytes b; while(c.recv_pdu(t,b)) if(t==SNDC_CLOSE) break; alive=false; });
  std::thread udp([&]{
    uint64_t hn=0,last=0; auto next=std::chrono::steady_clock::now();
    while(alive){
      if(std::chrono::steady_clock::now()>=next){ Bytes s=k.udp_c2s.seal(hn,{'h','i'}), d; put32(d,(uint32_t)hn); put32(d,(uint32_t)(hn>>32)); ++hn; d.insert(d.end(),s.begin(),s.end()); send(us,(char*)d.data(),(int)d.size(),0); next+=std::chrono::seconds(1); }
      uint8_t d[2048]; int n=recv(us,(char*)d,sizeof d,0); if(n<=8) continue;
      uint64_t ctr=get32(d)|(uint64_t)get32(d+4)<<32; if(ctr+256<last) continue;    // stale replay
      Bytes p,body; uint8_t t; if(!k.udp_s2c.open(ctr,d+8,n-8,p)||!parse(p,t,body)||t!=SNDC_WAVE2||body.size()<10) continue;
      if(ctr>last) last=ctr;
      std::vector<int16_t> pcm(SAMPLES);
      if(body[8]==FMT_PCM&&body.size()==9+SAMPLES*2) memcpy(pcm.data(),&body[9],SAMPLES*2);
      else if(body[8]!=FMT_ADPCM||!adpcm::decode(&body[9],body.size()-9,pcm.data())) continue;
      uint32_t seq=get32(body.data()); ++packets; j.push(seq,std::move(pcm));
      Bytes a; put32(a,seq); c.send_pdu(SNDC_WAVECONFIRM,a);
    }
  });
  puts("Connected. Ctrl+C to stop.");
  auto start=std::chrono::steady_clock::now();
  while(alive){ if(!out.write(j.pop())){ puts("Playback device lost."); break; }
    if(secs&&std::chrono::steady_clock::now()-start>std::chrono::seconds(secs)) break; }
  alive=false; c.send_pdu(SNDC_CLOSE); sock_shutdown(c.s); ctl.join(); udp.join();
  printf("packets=%llu played=%llu lost=%llu dropped=%llu\n",(unsigned long long)packets,(unsigned long long)j.played,(unsigned long long)j.lost,(unsigned long long)j.dropped);
  return packets?0:2;
}
