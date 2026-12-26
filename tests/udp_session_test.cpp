#include "../src/udp_session.h"
#include <cassert>
#include <cstdio>
int main(){net_init(); sock_t r=socket(AF_INET,SOCK_DGRAM,0), s=socket(AF_INET,SOCK_DGRAM,0); sockaddr_in a{};a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);assert(!bind(r,(sockaddr*)&a,sizeof a));socklen_t n=sizeof a;assert(!getsockname(r,(sockaddr*)&a,&n));for(int i=0;i<64;i++)assert(sendto(s,"old",3,0,(sockaddr*)&a,sizeof a)==3);unsigned count=drain_stale_udp(r);printf("Drained %u stale packets\n",count);assert(count==64);assert(sendto(s,"new",3,0,(sockaddr*)&a,sizeof a)==3);sock_timeout(r,1000);char b[4]={};assert(recv(r,b,4,0)==3 && !strcmp(b,"new"));sock_close(r);sock_close(s);puts("Fresh session datagram preserved.");}
