// ra-sender: captures the output mix and streams it (the "server" side in RDP terms).
#include "adpcm.h"
#include "audio.h"
#include <atomic>
int main(int argc,char** argv){
  setvbuf(stdout,nullptr,_IONBF,0); net_init();
  std::string key=getenv("RA_KEY")?getenv("RA_KEY"):"", dev; int port=47800; bool tone=false;
  for(int i=1;i<argc;i++){ std::string a=argv[i];
    if(a=="--key"&&i+1<argc) key=argv[++i]; else if(a=="--port"&&i+1<argc) port=atoi(argv[++i]);
    else if(a=="--device"&&i+1<argc) dev=argv[++i]; else if(a=="--tone") tone=true;
#ifdef _WIN32
    else if(a=="--list"){ find_device("",true); return 0; }
#endif
    else { puts("ra-sender --key <12+ chars> [--port 47800] [--device <name>] [--tone] [--list]"); return 1; } }
  if(key.size()<12){ puts("Set --key (or RA_KEY) to at least 12 characters."); return 1; }
  sockaddr_in me{}; me.sin_family=AF_INET; me.sin_port=htons((uint16_t)port);
  sock_t ls=socket(AF_INET,SOCK_STREAM,0); int one=1;
#ifndef _WIN32
  setsockopt(ls,SOL_SOCKET,SO_REUSEADDR,&one,sizeof one);
#endif
  sock_t us=socket(AF_INET,SOCK_DGRAM,0);
  if(bind(ls,(sockaddr*)&me,sizeof me)||bind(us,(sockaddr*)&me,sizeof me)||listen(ls,1)){ puts("Cannot bind port."); return 1; }
  printf("Listening on port %d (TCP and UDP)\n",port);
  sock_timeout(us,20);
  for(;;){
    Control c; c.s=accept(ls,nullptr,nullptr); if(c.s==INVALID_SOCKET) continue;
    setsockopt(c.s,IPPROTO_TCP,TCP_NODELAY,(char*)&one,sizeof one); sock_timeout(c.s,5000);
    uint8_t hello[20]; Bytes salt(32); Keys k;
    if(!recv_all(c.s,hello,20)||memcmp(hello,"RA01",4)||!random_bytes(salt.data()+16,16)){ sock_close(c.s); continue; }
    memcpy(salt.data(),hello+4,16);
    if(!send_all(c.s,salt.data()+16,16)||!make_keys(key,salt,k)){ sock_close(c.s); continue; }
    c.tx=k.ctl_s2c; c.rx=k.ctl_c2s;
    uint8_t t; Bytes b;
    // formats -> client formats -> quality mode -> training -> confirm
    Bytes fm={FMT_PCM,FMT_ADPCM};
    if(!c.send_pdu(SNDC_FORMATS,fm)||!c.recv_pdu(t,b)||t!=SNDC_FORMATS){ puts("Handshake failed (wrong key?)"); sock_close(c.s); continue; }
    bool has_pcm=false,has_ad=false; for(auto f:b){ has_pcm|=f==FMT_PCM; has_ad|=f==FMT_ADPCM; }
    uint8_t q=Q_DYNAMIC; if(c.recv_pdu(t,b)&&t==SNDC_QUALITYMODE&&b.size()==1&&b[0]<=Q_HIGH) q=b[0]; else { sock_close(c.s); continue; }
    if(!(has_pcm||has_ad)||!c.send_pdu(SNDC_TRAINING,Bytes(64,0))||!c.recv_pdu(t,b)||t!=SNDC_TRAINING){ sock_close(c.s); continue; }
    // wait for the client's authenticated UDP hello to learn its address
    sockaddr_in peer{}; bool got=false;
    for(int i=0;i<250&&!got;i++){ uint8_t d[128]; socklen_t pl=sizeof peer; int n=recvfrom(us,(char*)d,sizeof d,0,(sockaddr*)&peer,&pl); Bytes p;
      if(n>8){ uint64_t ctr=get32(d)|(uint64_t)get32(d+4)<<32; got=k.udp_c2s.open(ctr,d+8,n-8,p); } }
    if(!got){ puts("No UDP from receiver (firewall?)"); sock_close(c.s); continue; }
    Capture cap; cap.tone=tone;
    if(!cap.open(dev)){ puts("Cannot open capture device."); c.send_pdu(SNDC_CLOSE); sock_close(c.s); continue; }
    puts("Receiver connected.");
    sock_timeout(c.s,0);
    std::atomic<bool> alive{true}; std::atomic<uint32_t> acked{0};
    std::thread rd([&]{ uint8_t t; Bytes b; while(c.recv_pdu(t,b)){ if(t==SNDC_WAVECONFIRM&&b.size()==4) acked=get32(b.data()); else if(t==SNDC_CLOSE) break; } alive=false; });
    int16_t pcm[SAMPLES]; adpcm::State st[2]; uint32_t seq=0; uint64_t ctr=0; bool low=q==Q_MEDIUM; int good=0;
    while(alive){
      bool dead=false; if(!cap.read(pcm,dead)){ if(dead){ puts("Capture device lost."); break; } continue; }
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
