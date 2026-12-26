// ra-sender: captures the output mix and streams it (the "server" side in RDP terms).
#include "adpcm.h"
#include "audio.h"
#include "pairing.h"
#include "endpoint_gain.h"
#include "udp_session.h"
#include <atomic>
#include <iostream>
#include <atomic>
int main(int argc,char** argv){
  setvbuf(stdout,nullptr,_IONBF,0); net_init();
  std::string dev, input, cfg, log, bind_ip; int port=47800; bool tone=false, pair=false, follow_volume=false;
  for(int i=1;i<argc;i++){ std::string a=argv[i];
    if(a=="--port"&&i+1<argc) port=atoi(argv[++i]); else if(a=="--device"&&i+1<argc) dev=argv[++i]; else if(a=="--input"&&i+1<argc) input=argv[++i]; else if(a=="--config"&&i+1<argc) { cfg=argv[++i];
#ifdef _WIN32
      if(_putenv_s("RA_CONFIG",cfg.c_str())) return 1;
#else
      if(setenv("RA_CONFIG",cfg.c_str(),1)) return 1;
#endif
    } else if(a=="--log"&&i+1<argc) log=argv[++i]; else if(a=="--bind"&&i+1<argc) bind_ip=argv[++i]; else if(a=="--follow-volume") follow_volume=true; else if(a=="--tone") tone=true; else if(a=="--pair") pair=true;
    else if(a=="--forget"){ save_pairs("paired-clients",{}); puts("Forgot all paired devices."); return 0; }
#ifdef _WIN32
    else if(a=="--list"){ find_device("",true); return 0; } else if(a=="--list-inputs"){ find_device("",true,eCapture); return 0; }
#endif
    else { puts("ra-sender [--port 47800] [--device <render name>] [--input <capture name>] [--list] [--list-inputs] [--pair] [--forget] [--tone]"); return 1; } }
  if(!log.empty()){ if(!freopen(log.c_str(),"w",stdout)) return 1; setvbuf(stdout,nullptr,_IONBF,0); } if(port<1||port>65535) return 1; sockaddr_in me{}; me.sin_family=AF_INET; me.sin_port=htons((uint16_t)port); if(!bind_ip.empty() && inet_pton(AF_INET,bind_ip.c_str(),&me.sin_addr)!=1){puts("Invalid bind address.");return 1;}
  sock_t ls=socket(AF_INET,SOCK_STREAM,0); int one=1;
#ifndef _WIN32
  setsockopt(ls,SOL_SOCKET,SO_REUSEADDR,&one,sizeof one);
#endif
  sock_t us=socket(AF_INET,SOCK_DGRAM,0);
  if(bind(ls,(sockaddr*)&me,sizeof me)||bind(us,(sockaddr*)&me,sizeof me)||listen(ls,1)){ puts("Cannot bind port. Is it already running? Press Enter."); getchar(); return 1; }
  printf("Listening on port %d (TCP and UDP)\n",port);
  sock_timeout(us,20);
  char host[256]={0}; gethostname(host,sizeof host-1); addrinfo hi{},*ai=nullptr; hi.ai_family=AF_INET;
  if(!getaddrinfo(host,nullptr,&hi,&ai)) for(auto* x=ai;x;x=x->ai_next){ char ip[64]; inet_ntop(AF_INET,&((sockaddr_in*)x->ai_addr)->sin_addr,ip,sizeof ip); printf("This PC's address: %s\n",ip); }
  // Pairing is open only on first run, with --pair, or after typing p. The code lasts 5 minutes.
  typedef std::chrono::steady_clock Clock;
  std::string code; int failures=0; bool pairing=false; Clock::time_point expires; std::atomic<bool> ask{pair||load_pairs("paired-clients").empty()};
  auto open_pairing=[&]{ code=new_code(); failures=0; pairing=true; expires=Clock::now()+std::chrono::minutes(5); printf("Pairing code: %s (valid 5 minutes)\n",code.c_str()); };
  if(ask.exchange(false)) open_pairing(); else puts("Pairing is closed. Type p and press Enter to pair a new device.");
  std::thread([&ask]{ std::string l; while(std::getline(std::cin,l)) if(l=="p") ask=true; }).detach();
  sock_timeout(ls,500);
  for(;;){
    Control c; fd_set r; FD_ZERO(&r); FD_SET(ls,&r); timeval tv{0,500000};
    int ready=select((int)ls+1,&r,nullptr,nullptr,&tv);
    if(ask.exchange(false)) open_pairing();
    if(pairing&&Clock::now()>expires){ pairing=false; puts("Pairing code expired. Type p and press Enter for a new one."); }
    if(ready<=0) continue;
    c.s=accept(ls,nullptr,nullptr); if(c.s==INVALID_SOCKET) continue;
    unsigned stale=drain_stale_udp(us); if(stale) printf("Discarded %u stale UDP hello packets.\n",stale);
    setsockopt(c.s,IPPROTO_TCP,TCP_NODELAY,(char*)&one,sizeof one); sock_timeout(c.s,15000);
    uint8_t hello[101]; Bytes salt(32),pub,secret; Keys k; Ecdh e;
    if(!recv_all(c.s,hello,101)||memcmp(hello,"RA02",4)||(hello[4]!='C'&&hello[4]!='T')||!random_bytes(salt.data()+16,16)||!e.generate(pub)){ sock_close(c.s); continue; }
    bool with_code=hello[4]=='C'; std::string id=hex(Bytes(hello+5,hello+21)); memcpy(salt.data(),hello+21,16);
    auto pairs=load_pairs("paired-clients"); bool known=pairs.count(id)>0;
    Bytes reply={(uint8_t)(with_code?(pairing?0:2):(known?0:1))}; reply.insert(reply.end(),salt.begin()+16,salt.end()); reply.insert(reply.end(),pub.begin(),pub.end());
    if(!send_all(c.s,reply.data(),reply.size())||reply[0]||!e.agree(Bytes(hello+37,hello+101),secret)||!make_keys(hex(secret)+":"+(with_code?code:pairs[id]),salt,k)){ sock_close(c.s); continue; }
    c.tx=k.ctl_s2c; c.rx=k.ctl_c2s;
    uint8_t t; Bytes b;
    // The client proves it knows the code or token before the host sends anything encrypted.
    if(!c.recv_pdu(t,b)||t!=SNDC_FORMATS){ puts("Authentication failed or timed out."); sock_close(c.s);
      std::this_thread::sleep_for(std::chrono::seconds(2));
      if(with_code&&++failures>=3){ pairing=false; puts("Too many wrong codes. Pairing closed."); }
      continue; }
    if(!c.send_pdu(SNDC_FORMATS,{FMT_PCM,FMT_ADPCM})){ sock_close(c.s); continue; }
    if(with_code){ Bytes tok(32); if(!random_bytes(tok.data(),32)||!c.send_pdu(SNDC_PAIR,tok)){ sock_close(c.s); continue; }
      pairs[id]=hex(tok); save_pairs("paired-clients",pairs); pairing=false; puts("Device paired. Pairing is now closed."); }
    bool has_pcm=false,has_ad=false; for(auto f:b){ has_pcm|=f==FMT_PCM; has_ad|=f==FMT_ADPCM; }
    uint8_t q=Q_DYNAMIC; if(c.recv_pdu(t,b)&&t==SNDC_QUALITYMODE&&b.size()==1&&b[0]<=Q_HIGH) q=b[0]; else { sock_close(c.s); continue; }
    if(!(has_pcm||has_ad)||!c.send_pdu(SNDC_TRAINING,Bytes(64,0))||!c.recv_pdu(t,b)||t!=SNDC_TRAINING){ sock_close(c.s); continue; }
    // wait for the client's authenticated UDP hello to learn its address
    sockaddr_in peer{}; bool got=false;
    for(int i=0;i<250&&!got;i++){ uint8_t d[128]; socklen_t pl=sizeof peer; int n=recvfrom(us,(char*)d,sizeof d,0,(sockaddr*)&peer,&pl); Bytes p;
      if(n>8){ uint64_t ctr=get32(d)|(uint64_t)get32(d+4)<<32; got=k.udp_c2s.open(ctr,d+8,n-8,p); } }
    if(!got){ puts("No UDP from receiver (firewall?)"); sock_close(c.s); continue; }
    Capture cap; cap.tone=tone;
    if(!cap.open(dev,input)){ puts("Cannot open capture device; verify endpoint name and recording access."); c.send_pdu(SNDC_CLOSE); sock_close(c.s); continue; }
    #ifdef _WIN32
    EndpointGain master;
    if(follow_volume && !tone && !master.open(dev)){puts("Cannot read hardware endpoint volume; refusing unattenuated playback."); c.send_pdu(SNDC_CLOSE);sock_close(c.s);continue;}
#endif
    puts("Receiver connected.");
    sock_timeout(c.s,0);
    std::atomic<bool> alive{true}; std::atomic<uint32_t> acked{0};
    std::thread rd([&]{ uint8_t t; Bytes b; while(c.recv_pdu(t,b)){ if(t==SNDC_WAVECONFIRM&&b.size()==4) acked=get32(b.data()); else if(t==SNDC_CLOSE) break; } alive=false; });
    AudioThread scheduling; int16_t pcm[SAMPLES]; adpcm::State st[2]; uint32_t seq=0; uint64_t ctr=0; bool low=q==Q_MEDIUM; int good=0;
    while(alive){
      bool dead=false; if(!cap.read(pcm,dead)){ if(dead){ puts("Capture device lost."); break; } continue; }
      #ifdef _WIN32
      if(follow_volume && !tone && !master.process(pcm)){puts("Endpoint volume device lost.");break;}
#endif
      if(q==Q_DYNAMIC){ int32_t behind=(int32_t)(seq-acked.load());
        if(behind>60){ low=true; good=0; } else if(behind<20){ if(++good>1000) low=false; } else good=0; }
      bool ad=(low&&has_ad)||!has_pcm;
      Bytes body; ++seq; put32(body,seq); put32(body,seq*5); body.push_back(ad?FMT_ADPCM:FMT_PCM);
      if(ad){ Bytes e=adpcm::encode(pcm,st); body.insert(body.end(),e.begin(),e.end()); }
      else body.insert(body.end(),(uint8_t*)pcm,(uint8_t*)pcm+SAMPLES*2);
      Bytes sealed=k.udp_s2c.seal(ctr,pdu(SNDC_WAVE2,body)), d; put32(d,(uint32_t)ctr); put32(d,(uint32_t)(ctr>>32)); ++ctr;
      d.insert(d.end(),sealed.begin(),sealed.end());
      sendto(us,(char*)d.data(),(int)d.size(),0,(sockaddr*)&peer,sizeof peer);
    }
    c.send_pdu(SNDC_CLOSE); sock_shutdown(c.s); rd.join(); sock_close(c.s); puts("Receiver disconnected.");
  }
}
