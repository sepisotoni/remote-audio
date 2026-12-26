#pragma once
#include "protocol.h"
// Old clients used to send UDP hellos throughout the session, but the sender
// only reads the initial authenticated hello. Remove stale datagrams before
// the new TCP handshake, so they cannot consume the next session's timeout.
inline unsigned drain_stale_udp(sock_t s){
 unsigned count=0;
 for(;count<8192;count++){
   fd_set readable; FD_ZERO(&readable); FD_SET(s,&readable); timeval now{0,0};
   if(select((int)s+1,&readable,nullptr,nullptr,&now)<=0) break;
   char buf[2048]; sockaddr_in peer{}; socklen_t len=sizeof peer;
   if(recvfrom(s,buf,sizeof buf,0,(sockaddr*)&peer,&len)<0) break;
 }
 return count;
}
