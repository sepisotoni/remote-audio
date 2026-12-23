// Pairing: ephemeral ECDH P-256 plus a short code (first time) or a saved 32-byte token (later).
#pragma once
#include "protocol.h"
#include <cstdio>
#include <cstdlib>
#include <map>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#include <openssl/ec.h>
#endif
constexpr uint8_t SNDC_PAIR=0x20;
struct Ecdh {
#ifdef _WIN32
  BCRYPT_ALG_HANDLE a=nullptr; BCRYPT_KEY_HANDLE k=nullptr;
  bool generate(Bytes& pub){
    if(BCryptOpenAlgorithmProvider(&a,BCRYPT_ECDH_P256_ALGORITHM,nullptr,0)||BCryptGenerateKeyPair(a,&k,256,0)||BCryptFinalizeKeyPair(k,0)) return false;
    uint8_t blob[72]; ULONG n=0; if(BCryptExportKey(k,nullptr,BCRYPT_ECCPUBLIC_BLOB,blob,sizeof blob,&n,0)||n!=72) return false;
    pub.assign(blob+8,blob+72); return true;
  }
  bool agree(const Bytes& peer,Bytes& out){
    BCRYPT_ECCKEY_BLOB h{BCRYPT_ECDH_PUBLIC_P256_MAGIC,32}; Bytes blob((uint8_t*)&h,(uint8_t*)&h+8); blob.insert(blob.end(),peer.begin(),peer.end());
    BCRYPT_KEY_HANDLE p; if(BCryptImportKeyPair(a,nullptr,BCRYPT_ECCPUBLIC_BLOB,&p,blob.data(),(ULONG)blob.size(),0)) return false;
    BCRYPT_SECRET_HANDLE s; bool ok=!BCryptSecretAgreement(k,p,&s,0); out.resize(32); ULONG n=0;
    if(ok){ BCryptBuffer b{sizeof(BCRYPT_SHA256_ALGORITHM),KDF_HASH_ALGORITHM,(void*)BCRYPT_SHA256_ALGORITHM}; BCryptBufferDesc d{BCRYPTBUFFER_VERSION,1,&b};
      ok=!BCryptDeriveKey(s,BCRYPT_KDF_HASH,&d,out.data(),32,&n,0)&&n==32; BCryptDestroySecret(s); }
    BCryptDestroyKey(p); return ok;
  }
  ~Ecdh(){ if(k) BCryptDestroyKey(k); if(a) BCryptCloseAlgorithmProvider(a,0); }
#else
  EVP_PKEY* k=nullptr;
  bool generate(Bytes& pub){
    k=EVP_EC_gen("P-256"); if(!k) return false; uint8_t o[65]; size_t n=0;
    if(!EVP_PKEY_get_octet_string_param(k,"pub",o,sizeof o,&n)||n!=65) return false; pub.assign(o+1,o+65); return true;
  }
  bool agree(const Bytes& peer,Bytes& out){
    uint8_t o[65]={4}; memcpy(o+1,peer.data(),64);
    EVP_PKEY* p=EVP_PKEY_new(); EVP_PKEY_copy_parameters(p,k);
    bool ok=EVP_PKEY_set1_encoded_public_key(p,o,65)==1; uint8_t x[32]; size_t n=32;
    EVP_PKEY_CTX* c=EVP_PKEY_CTX_new(k,nullptr);
    ok=ok&&EVP_PKEY_derive_init(c)==1&&EVP_PKEY_derive_set_peer(c,p)==1&&EVP_PKEY_derive(c,x,&n)==1&&n==32;
    out.resize(32); ok=ok&&EVP_Digest(x,32,out.data(),nullptr,EVP_sha256(),nullptr)==1;
    EVP_PKEY_CTX_free(c); EVP_PKEY_free(p); return ok;
  }
  ~Ecdh(){ if(k) EVP_PKEY_free(k); }
#endif
};
inline std::string hex(const Bytes& b){ static const char* d="0123456789abcdef"; std::string s; for(auto c:b){ s+=d[c>>4]; s+=d[c&15]; } return s; }
inline std::string new_code(){ uint8_t r[4]; if(!random_bytes(r,4)) exit(1); char s[8]; snprintf(s,sizeof s,"%06u",get32(r)%1000000u); return s; }
inline std::string config_path(const char* name){
  const char* o=getenv("RA_CONFIG"); std::string d;
#ifdef _WIN32
  d=o?o:std::string(getenv("APPDATA")?getenv("APPDATA"):".")+"\\RemoteAudio"; _mkdir(d.c_str()); return d+"\\"+name;
#else
  d=o?o:std::string(getenv("HOME")?getenv("HOME"):".")+"/.remote-audio"; mkdir(d.c_str(),0700); return d+"/"+name;
#endif
}
// "id token" per line.
inline std::map<std::string,std::string> load_pairs(const char* name){
  std::map<std::string,std::string> m; FILE* f=fopen(config_path(name).c_str(),"r"); if(!f) return m;
  char a[256],b[256]; while(fscanf(f,"%255s %255s",a,b)==2) m[a]=b; fclose(f); return m;
}
inline void save_pairs(const char* name,const std::map<std::string,std::string>& m){
  FILE* f=fopen(config_path(name).c_str(),"w"); if(!f) return; for(auto& p:m) fprintf(f,"%s %s\n",p.first.c_str(),p.second.c_str()); fclose(f);
#ifndef _WIN32
  chmod(config_path(name).c_str(),0600);
#endif
}
