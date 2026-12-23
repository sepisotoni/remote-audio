// Sockets and crypto: Winsock + CNG on Windows, BSD sockets + OpenSSL on Linux.
#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <bcrypt.h>
typedef SOCKET sock_t;
inline void net_init(){ WSADATA w; WSAStartup(MAKEWORD(2,2),&w); }
inline void sock_close(sock_t s){ closesocket(s); }
inline void sock_shutdown(sock_t s){ shutdown(s,SD_BOTH); }
inline void sock_timeout(sock_t s,int ms){ DWORD t=ms; setsockopt(s,SOL_SOCKET,SO_RCVTIMEO,(char*)&t,sizeof t); }
#else
#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>
#include <csignal>
#include <openssl/evp.h>
#include <openssl/rand.h>
typedef int sock_t;
#define INVALID_SOCKET (-1)
inline void net_init(){ signal(SIGPIPE,SIG_IGN); }
inline void sock_close(sock_t s){ close(s); }
inline void sock_shutdown(sock_t s){ shutdown(s,SHUT_RDWR); }
inline void sock_timeout(sock_t s,int ms){ timeval t{ms/1000,(ms%1000)*1000}; setsockopt(s,SOL_SOCKET,SO_RCVTIMEO,&t,sizeof t); }
#endif
typedef std::vector<uint8_t> Bytes;

inline bool random_bytes(uint8_t* p,size_t n){
#ifdef _WIN32
  return BCryptGenRandom(nullptr,p,(ULONG)n,BCRYPT_USE_SYSTEM_PREFERRED_RNG)==0;
#else
  return RAND_bytes(p,(int)n)==1;
#endif
}
// PBKDF2-HMAC-SHA256, 200k rounds.
inline bool derive(const std::string& pass,const Bytes& salt,uint8_t* out,size_t n){
#ifdef _WIN32
  BCRYPT_ALG_HANDLE a; if(BCryptOpenAlgorithmProvider(&a,BCRYPT_SHA256_ALGORITHM,nullptr,BCRYPT_ALG_HANDLE_HMAC_FLAG)) return false;
  auto r=BCryptDeriveKeyPBKDF2(a,(PUCHAR)pass.data(),(ULONG)pass.size(),(PUCHAR)salt.data(),(ULONG)salt.size(),200000,out,(ULONG)n,0);
  BCryptCloseAlgorithmProvider(a,0); return r==0;
#else
  return PKCS5_PBKDF2_HMAC(pass.data(),(int)pass.size(),salt.data(),(int)salt.size(),200000,EVP_sha256(),(int)n,out)==1;
#endif
}

// AES-256-GCM. One key per direction and channel, so a counter nonce never repeats.
struct Aead {
  uint8_t key[32]{};
  static void nonce(uint64_t c,uint8_t n[12]){ memset(n,0,12); for(int i=0;i<8;i++) n[4+i]=(uint8_t)(c>>(8*i)); }
  bool crypt(bool enc,uint64_t ctr,const uint8_t* in,size_t len,uint8_t* out,uint8_t tag[16]) const {
    uint8_t n[12]; nonce(ctr,n);
#ifdef _WIN32
    BCRYPT_ALG_HANDLE a; BCRYPT_KEY_HANDLE k;
    if(BCryptOpenAlgorithmProvider(&a,BCRYPT_AES_ALGORITHM,nullptr,0)) return false;
    BCryptSetProperty(a,BCRYPT_CHAINING_MODE,(PUCHAR)BCRYPT_CHAIN_MODE_GCM,sizeof(BCRYPT_CHAIN_MODE_GCM),0);
    bool ok=false;
    if(!BCryptGenerateSymmetricKey(a,&k,nullptr,0,(PUCHAR)key,32,0)){
      BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO i; BCRYPT_INIT_AUTH_MODE_INFO(i);
      i.pbNonce=n; i.cbNonce=12; i.pbTag=tag; i.cbTag=16; ULONG done=0;
      auto f=enc?BCryptEncrypt:BCryptDecrypt;
      ok=f(k,(PUCHAR)in,(ULONG)len,&i,nullptr,0,out,(ULONG)len,&done,0)==0;
      BCryptDestroyKey(k);
    }
    BCryptCloseAlgorithmProvider(a,0); return ok;
#else
    EVP_CIPHER_CTX* c=EVP_CIPHER_CTX_new(); int l=0,f=0;
    bool ok=EVP_CipherInit_ex(c,EVP_aes_256_gcm(),nullptr,key,n,enc)==1 && EVP_CipherUpdate(c,out,&l,in,(int)len)==1;
    if(ok&&!enc) EVP_CIPHER_CTX_ctrl(c,EVP_CTRL_GCM_SET_TAG,16,tag);
    ok=ok&&EVP_CipherFinal_ex(c,out+l,&f)==1;
    if(ok&&enc) EVP_CIPHER_CTX_ctrl(c,EVP_CTRL_GCM_GET_TAG,16,tag);
    EVP_CIPHER_CTX_free(c); return ok;
#endif
  }
  Bytes seal(uint64_t ctr,const Bytes& p) const { Bytes o(p.size()+16); if(!crypt(true,ctr,p.data(),p.size(),o.data(),o.data()+p.size())) o.clear(); return o; }
  bool open(uint64_t ctr,const uint8_t* d,size_t n,Bytes& p) const {
    if(n<=16) return false; p.resize(n-16); uint8_t tag[16]; memcpy(tag,d+n-16,16);
    return crypt(false,ctr,d,n-16,p.data(),tag);
  }
};
