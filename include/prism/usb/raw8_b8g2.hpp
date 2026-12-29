#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <stdexcept>

namespace prism::capture {
namespace b8g2 {
constexpr unsigned width=5120, height=3072, pixels=width*height;
constexpr unsigned tile=2048, bits=15, scale=1u<<bits;
struct Symbol {uint16_t frequency, start;};
struct Tables {
  Symbol symbols[256][256];
  uint8_t value[256][scale];
};
struct Prediction {unsigned mean, context;};
inline unsigned distance(int a,int b) {return unsigned(a<b?b-a:a-b);}
// Encode and decode on the native Bayer grid. Only earlier pixels of the
// same CFA phase may be referenced, even across entropy tile boundaries.
inline Prediction predict(const uint8_t* p,int anchor) {
  constexpr int w=int(width);
  int l=p[-2],u=p[-2*w],a=p[-2*w-2],b=p[-2*w+2];
  int ll=p[-4],aa=p[-2*w-4],bb=p[-2*w+4],uu=p[-4*w];
  int sum=l+u+a+b+ll+aa+bb+uu+4;
  unsigned d=distance(l,u)+distance(l,ll)+distance(u,a)+distance(u,b)+
             distance(u,uu)+distance(a,aa)+distance(b,bb)+distance(l,a);
  unsigned texture=(d>0)+(d>2)+(d>4)+(d>8)+(d>16)+(d>32)+(d>64);
  int v=(sum>>3)-anchor+1;
  unsigned light=v<0?0u:(v>7?7u:unsigned(v));
  return {unsigned(sum>>3),(light<<5)|(texture<<2)|unsigned((sum>>1)&3)};
}
inline void need(bool condition){
  if(!condition)throw std::runtime_error("Invalid B8G2 RAW8 payload");
}
inline unsigned le16(const uint8_t* p){return p[0]|(unsigned(p[1])<<8);}
inline uint32_t le32(const uint8_t* p){return le16(p)|(uint32_t(le16(p+2))<<16);}
} // namespace b8g2

// Only the caller owns output. No allocation or reads based on untrusted
// lengths before checking them. Never return a partial frame on malformed input.
template<class Check>
inline void decodeRaw8B8G2Payload(const uint8_t* p,size_t bytes,uint8_t* out,size_t count,Check check) {
  using namespace b8g2;
  need(p&&out&&count==pixels&&bytes>=4&&bytes<=pixels+4);
  const uint8_t* end=p+bytes;
  unsigned model=p[0],anchor=p[1];
  need(!p[2]&&!p[3]);p+=4;
  check();
  if(!model) {
    // A literal B8G2 frame bounds expansion for incompressible scenes.
    need(!anchor&&bytes==pixels+4);std::memcpy(out,p,pixels);check();return;
  }
  need(model==5&&bytes>=4+512+10*(pixels/tile)&&bytes<pixels+4);
  std::unique_ptr<Tables> tables(new Tables);
  for(unsigned context=0;context<256;++context){
    need(end-p>=2);unsigned n=le16(p);p+=2;
    need(n<=256&&size_t(end-p)>=3*n);
    unsigned frequencies[256];
    for(auto& f:frequencies)f=n?1:scale/256;
    int previous=-1;
    for(unsigned i=0;i<n;++i) {
      int value=*p++;unsigned freq=le16(p);p+=2;
      need(value>previous&&freq>=2);previous=value;
      frequencies[value]=freq;
    }
    unsigned start=0;
    for(unsigned v=0;v<256;++v) {
      const unsigned f=frequencies[v];
      need(f<=scale-start);
      tables->symbols[context][v]={uint16_t(f),uint16_t(start)};
      std::memset(tables->value[context]+start,int(v),f);
      start+=f;
    }
    need(start==scale);
  }
  for(unsigned first=0;first<pixels;first+=tile) {
    if(!(first%(tile*32)))check();
    need(end-p>=2);unsigned n=le16(p);p+=2;
    need(n>=8&&n<=2*tile+8&&!(n&1)&&size_t(end-p)>=n);
    const auto stop=p+n;
    uint32_t state[]={le32(p),le32(p+4)};p+=8;
    for(auto x:state)need(x>=scale&&x<(scale<<16));
    for(unsigned i=first;i<first+tile;++i) {
      unsigned x=i%width;
      Prediction m=(i<6*width||x<4||x>=width-4)?Prediction{0,255}:predict(out+i,int(anchor));
      auto& s=state[i&1];unsigned slot=s&(scale-1);
      unsigned value=tables->value[m.context][slot];
      auto symbol=tables->symbols[m.context][value];
      s=(s>>bits)*symbol.frequency+slot-symbol.start;
      if(s<scale){
        need(stop-p>=2);s=(s<<16)|le16(p);p+=2;need(s>=scale);
      }
      out[i]=uint8_t(m.mean+value);
    }
    need(p==stop&&state[0]==scale&&state[1]==scale);
  }
  need(p==end);check();
}
inline void decodeRaw8B8G2Payload(const uint8_t* p,size_t n,uint8_t* out,size_t count){
  decodeRaw8B8G2Payload(p,n,out,count,[]{});
}
} // namespace prism::capture
