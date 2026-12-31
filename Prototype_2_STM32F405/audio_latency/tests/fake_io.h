#pragma once
#include <stdint.h>
#include <string.h>
#include <assert.h>
template<typename T> T min(T a,T b){return a<b?a:b;}
template<typename T> T max(T a,T b){return a>b?a:b;}
namespace Board { enum {d0,d1,d2,d3,sdCK,sdCMD}; }
constexpr int FA_READ=1;
struct File {
    unsigned char *p;
    uint32_t len, cursor=0;
    operator bool() const { return p; }
    bool isDirectory() const {return false;}
    uint32_t size() const {return len;}
    bool seek(unsigned n){cursor=n; return n<=len;}
    int read(void *out,uint32_t n) {
        if(cursor+n>len) return 0;
        memcpy(out,p+cursor,n); cursor+=n; return n;
    }
    void close(){}
};
struct Card {
    File pack{},marker{},numbered{};
    bool exists(const char *s){return bool(open(s,1));}
    void setDx(int,int,int,int){}
    void setCMD(int){}
    void setCK(int){}
    bool begin(){return bool(pack);}
    File open(const char *path,int){return strcmp(path,"KIT.DSB")==0?pack:strcmp(path,"CACHE.OK")==0?marker:numbered;}
};
extern Card SD;
struct Nor {
    uint8_t mem[8388608];
    int writes=0, failAt=-1;
    Nor(bool){memset(mem,0xff,sizeof mem);}
    static bool supported(uint32_t id){return id==0xef4017;}
    uint32_t init(){return 0xef4017;}
    bool erase(unsigned addr){assert(addr%4096==0 && addr<=sizeof mem-4096);memset(mem+addr,255,4096);return true;}
    bool write(unsigned addr,const void *src,unsigned n){
        if(++writes==failAt)return false;
        assert(addr+n<=sizeof mem && (addr%256)+n<=256);
        for(unsigned j=0;j<n;++j)mem[addr+j]&=((const uint8_t*)src)[j];
        return true;
    }
    bool read(unsigned addr,void *dst,unsigned n){assert(addr+n<=sizeof mem);memcpy(dst,mem+addr,n);return true;}
    uintptr_t mappedBase(){return (uintptr_t)mem;}
    bool unmap(){return true;}
    bool map(){return true;}
};
