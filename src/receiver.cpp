// ra-receiver: connects to a sender and plays the stream (the "client" side).
#include "adpcm.h"
#include "audio.h"
#include "jitter.h"
#include "pairing.h"
#include <iostream>
#include <atomic>
static int run(int argc,char** argv){
  std::string code, host, dev; int port=47800, secs=0, target=8; uint8_t q=Q_DYNAMIC; bool null=false, safe_local=false, force_pair=false, pair_only=false;
  for(int i=1;i<argc;i++){ std::string a=argv[i];
    if(a=="--code"&&i+1<argc) code=argv[++i]; else if(a=="--pair-only") pair_only=true; else if(a=="--config"&&i+1<argc){std::string cfg=argv[++i];
#ifdef _WIN32
if(_putenv_s("RA_CONFIG",cfg.c_str()))return 1;
#else
if(setenv("RA_CONFIG",cfg.c_str(),1))return 1;
#endif
} else if(a=="--port"&&i+1<argc) port=atoi(argv[++i]);
    else if(a=="--device"&&i+1<argc) dev=argv[++i]; else if(a=="--buffer"&&i+1<argc) target=atoi(argv[++i])/5;
    else if(a=="--seconds"&&i+1<argc) secs=atoi(argv[++i]); else if(a=="--prompt-code") force_pair=true; else if(a=="--null") null=true; else if(a=="--safe-local") safe_local=true;
    else if(a=="--quality"&&i+1<argc){ std::string v=argv[++i]; q=v=="high"?Q_HIGH:v=="medium"?Q_MEDIUM:Q_DYNAMIC; }
    else if(a[0]!='-') host=a;
    else { puts("ra-receiver <sender-ip> [--code 123456] [--quality dynamic|medium|high] [--buffer ms] [--device <name>] [--port n] [--null] [--seconds n]"); return 1; } }
  #ifdef _WIN32
  if(safe_local && !null){ auto name=output_name(dev); if(name.empty() || name.find(L"Remote Audio")!=std::wstring::npos){ puts("No local playback endpoint. Switch to the physical console or reconnect RDP with audio played on this computer."); return 3; } puts("Local playback device verified."); }
#endif
  auto hosts=load_pairs("paired-hosts"); auto self=load_pairs("identity");
  if(host.empty()){ auto last=load_pairs("last"); std::string d=last.count("host")?last["host"]:"";
    std::cout<<"Host PC address"<<(d.empty()?"":" ["+d+"]")<<": "<<std::flush; std::getline(std::cin,host); if(host.empty()) host=d; }
  if(host.empty()){ puts("No address given."); return 1; }
  if(!self.count("id")){ Bytes r(16); if(!random_bytes(r.data(),16)) return 1; self["id"]=hex(r); save_pairs("identity",self); }
  bool with_code=force_pair||!code.empty()||!hosts.count(host);
  if(with_code&&code.empty()){ std::cout<<"Pairing code shown on the host: "<<std::flush; std::getline(std::cin,code); }
  if(target<2) target=2; if(target>100) target=100;
  addrinfo hint{},*ai=nullptr; hint.ai_family=AF_INET; hint.ai_socktype=SOCK_STREAM;
  if(getaddrinfo(host.c_str(),std::to_string(port).c_str(),&hint,&ai)){ puts("Unknown host."); return 1; }
  Control c; c.s=socket(AF_INET,SOCK_STREAM,0);
  if(connect(c.s,ai->ai_addr,(int)ai->ai_addrlen)){ puts("Cannot connect."); return 1; }
  int nodelay=1; setsockopt(c.s,IPPROTO_TCP,TCP_NODELAY,(char*)&nodelay,sizeof nodelay); sock_timeout(c.s,20000);
  Bytes salt(32),pub,secret; Keys k; Ecdh e; if(!random_bytes(salt.data(),16)||!e.generate(pub)) return 1;
  Bytes hello={'R','A','0','2',(uint8_t)(with_code?'C':'T')};
  for(int i=0;i<16;i++) hello.push_back((uint8_t)strtol(self["id"].substr(2*i,2).c_str(),nullptr,16));
  hello.insert(hello.end(),salt.begin(),salt.begin()+16); hello.insert(hello.end(),pub.begin(),pub.end());
  uint8_t r[81];
  if(!send_all(c.s,hello.data(),hello.size())||!recv_all(c.s,r,81)){ puts("Host closed the connection."); return 1; }
  if(r[0]==2){ puts("The host is not accepting new devices. Open pairing on the matching host stream."); return 1; }
  if(r[0]){ puts("The host no longer knows this PC. Run with --code to pair again; saved token retained."); return 1; }
  memcpy(salt.data()+16,r+1,16);
  if(!e.agree(Bytes(r+17,r+81),secret)||!make_keys(hex(secret)+":"+(with_code?code:hosts[host]),salt,k)) return 1;
  c.tx=k.ctl_c2s; c.rx=k.ctl_s2c;
  uint8_t t; Bytes b;
  if(!c.send_pdu(SNDC_FORMATS,{FMT_PCM,FMT_ADPCM})||!c.recv_pdu(t,b)||t!=SNDC_FORMATS){ puts(with_code?"Pairing failed. Check the code.":"Authentication failed or timed out; saved pairing retained. Retry, or use --prompt-code to pair again."); return 1; }
  if(with_code){ if(!c.recv_pdu(t,b)||t!=SNDC_PAIR||b.size()!=32) return 1; hosts[host]=hex(b); save_pairs("paired-hosts",hosts); puts("Paired. No code needed next time."); }
  save_pairs("last",{{"host",host}});
  if(pair_only){c.send_pdu(SNDC_CLOSE);sock_shutdown(c.s);return 0;}
  if(!c.send_pdu(SNDC_QUALITYMODE,{q})||!c.recv_pdu(t,b)||t!=SNDC_TRAINING||!c.send_pdu(SNDC_TRAINING,b)){ puts("Handshake failed."); return 1; }
  #ifdef _WIN32
  if(safe_local && !null){auto name=output_name(dev); if(name.empty() || name.find(L"Remote Audio")!=std::wstring::npos){puts("Playback endpoint changed to RDP; stopped safely.");return 3;}}
#endif
  Playback out; out.null=null; if(!out.open(dev)){ puts("Cannot open playback device."); return 1; }
  sock_t us=socket(AF_INET,SOCK_DGRAM,0); if(connect(us,ai->ai_addr,(int)ai->ai_addrlen)) return 1;
  sock_timeout(us,200); sock_timeout(c.s,0);
  std::atomic<bool> alive{true}; Jitter j(target); std::atomic<uint64_t> packets{0}; uint64_t pcm_packets=0, adpcm_packets=0, nonzero=0, samples=0; double energy=0; int peak=0;
  std::thread ctl([&]{ uint8_t t; Bytes b; while(c.recv_pdu(t,b)) if(t==SNDC_CLOSE) break; alive=false; });
  std::thread udp([&]{
    uint64_t hn=0,last=0; auto next=std::chrono::steady_clock::now();
    while(alive){
      if(packets.load()==0 && std::chrono::steady_clock::now()>=next){ Bytes s=k.udp_c2s.seal(hn,{'h','i'}), d; put32(d,(uint32_t)hn); put32(d,(uint32_t)(hn>>32)); ++hn; d.insert(d.end(),s.begin(),s.end()); send(us,(char*)d.data(),(int)d.size(),0); next+=std::chrono::seconds(1); }
      uint8_t d[2048]; int n=recv(us,(char*)d,sizeof d,0); if(n<=8) continue;
      uint64_t ctr=get32(d)|(uint64_t)get32(d+4)<<32; if(ctr+256<last) continue;    // stale replay
      Bytes p,body; uint8_t t; if(!k.udp_s2c.open(ctr,d+8,n-8,p)||!parse(p,t,body)||t!=SNDC_WAVE2||body.size()<10) continue;
      if(ctr>last) last=ctr;
      std::vector<int16_t> pcm(SAMPLES);
      if(body[8]==FMT_PCM&&body.size()==9+SAMPLES*2) memcpy(pcm.data(),&body[9],SAMPLES*2);
      else if(body[8]!=FMT_ADPCM||!adpcm::decode(&body[9],body.size()-9,pcm.data())) continue;
      if(body[8]==FMT_PCM) ++pcm_packets; else ++adpcm_packets; for(int16_t v:pcm){ int a=v<0?-(int)v:(int)v; if(a>peak) peak=a; if(v) ++nonzero; energy+=(double)v*v; ++samples; } uint32_t seq=get32(body.data()); if(++packets==1)puts("Audio packet stream active."); j.push(seq,std::move(pcm));
      if(seq==1 || seq%4==0){ Bytes a; put32(a,seq); c.send_pdu(SNDC_WAVECONFIRM,a); }
    }
  });
  AudioThread scheduling; puts("Connected. Ctrl+C to stop.");
  auto start=std::chrono::steady_clock::now();
  while(alive){ if(!out.write(j.pop())){ puts("Playback device lost."); break; }
    if(secs&&std::chrono::steady_clock::now()-start>std::chrono::seconds(secs)) break; }
  alive=false; c.send_pdu(SNDC_CLOSE); sock_shutdown(c.s); ctl.join(); udp.join();
  printf("packets=%llu played=%llu lost=%llu dropped=%llu\n",(unsigned long long)packets,(unsigned long long)j.played,(unsigned long long)j.lost,(unsigned long long)j.dropped);
  printf("pcm=%llu adpcm=%llu underruns=%llu late=%llu duplicate=%llu max_queue=%zu prebuffer_silence=%llu nonzero=%llu peak=%d rms=%.2f\n",(unsigned long long)pcm_packets,(unsigned long long)adpcm_packets,(unsigned long long)j.underruns,(unsigned long long)j.late,(unsigned long long)j.duplicates,j.max_queue,(unsigned long long)j.startup_silence,(unsigned long long)nonzero,peak,samples?sqrt(energy/samples):0.0); return packets?0:2;
}
int main(int argc,char** argv){
  setvbuf(stdout,nullptr,_IONBF,0); net_init();
  int rc=run(argc,argv);
  if(argc==1&&rc){ puts("Press Enter to close."); std::cin.get(); }   // started from a shortcut
  return rc;
}
