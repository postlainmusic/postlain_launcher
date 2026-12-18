#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <istream>
#include <stdexcept>
#include <cstring>
#include <limits>
#include <vector>

namespace postlain::creator {
struct Channel {
    double peak{}, squares{}, sum{};
    uint64_t rails{}, longest{}, run{};
    void sample(double value,bool rail) {
        peak=std::max(peak,std::abs(value));
        sum+=value;squares+=value*value;
        if(rail){++rails;longest=std::max(longest,++run);}else run=0;
    }
    double rms(uint64_t count) const{return std::sqrt(squares/double(count));}
    double dc(uint64_t count) const{return sum/double(count);}
};
struct Analysis {
    unsigned rate{},bits{};
    uint64_t frames{};
    std::vector<Channel> channels;
    double correlation{},delta{};
    bool stereoMeasured=false;
};
inline unsigned little(const unsigned char* p,unsigned bytes){
    unsigned value=0;
    for(unsigned i=0;i<bytes;++i)value|=unsigned(p[i])<<(8*i);
    return value;
}
inline Analysis analyze(std::istream& input){
    auto require=[](bool valid,const char* message){if(!valid)throw std::runtime_error(message);};
    auto read=[&](unsigned char* p,unsigned length){
        require(bool(input.read(reinterpret_cast<char*>(p),length)),"Truncated WAV");
    };
    input.seekg(0,std::ios::end);
    const auto actual=input.tellg();
    require(actual>=std::streampos(12),"Missing WAV header");
    input.seekg(0);
    unsigned char header[16]{};
    read(header,12);
    require(!std::memcmp(header,"RIFF",4)&&!std::memcmp(header+8,"WAVE",4),"Expected a RIFF WAVE file");
    const uint64_t end=uint64_t(little(header+4,4))+8;
    require(end<=uint64_t(std::streamoff(actual))&&end>=12,"Invalid RIFF size");
    uint64_t offset=0,bytes=0;
    unsigned count=0,bits=0,rate=0,align=0,format=0;
    uint64_t pos=12;
    for(unsigned chunks=0;pos<end;++chunks){
        require(chunks<65536&&end-pos>=8,"Invalid chunk directory");
        input.seekg(std::streamoff(pos));read(header,8);
        const uint64_t size=little(header+4,4);
        pos+=8;
        require(size+(size&1)<=end-pos,"Invalid chunk length");
        if(!std::memcmp(header,"fmt ",4)){
            require(!format&&size>=16,"Invalid format chunk");
            read(header,16);
            format=little(header,2);count=little(header+2,2);rate=little(header+4,4);
            align=little(header+12,2);bits=little(header+14,2);
            require((format==1&&(bits==8||bits==16||bits==24||bits==32))||
                    (format==3&&bits==32),"Expected PCM 8/16/24/32 or IEEE float32");
            require(count>0&&count<=32&&rate>=1000&&rate<=768000&&align==count*(bits/8)
                &&little(header+8,4)==rate*align,"Invalid audio parameters");
        }else if(!std::memcmp(header,"data",4)){
            require(!offset,"Multiple data regions are unsupported");
            offset=pos;bytes=size;
        }
        pos+=size+(size&1);
    }
    require(format&&offset&&bytes&&bytes%align==0,"Missing or incomplete audio frames");
    Analysis a;
    a.bits=bits;a.rate=rate;a.frames=bytes/align;a.channels.resize(count);
    const int64_t midpoint=int64_t(1)<<(bits-1);
    input.seekg(std::streamoff(offset));
    std::array<unsigned char,65536> block{};
    double cross=0,difference=0;
    while(bytes){
        unsigned n=unsigned(std::min<uint64_t>(block.size()/align*align,bytes));
        read(block.data(),n);bytes-=n;
        for(unsigned i=0;i<n;i+=align){
            double left=0;
            for(unsigned j=0;j<count;++j){
                const uint32_t raw=little(block.data()+i+j*(bits/8),bits/8);
                double value;bool rail;
                if(format==3){
                    float f;static_assert(sizeof(f)==4&&std::numeric_limits<float>::is_iec559);
                    std::memcpy(&f,&raw,sizeof f);require(std::isfinite(f),"Non-finite audio sample");
                    value=f;rail=std::abs(value)>=1;
                }else{
                    int64_t v=raw;
                    if(bits==8)v-=128;
                    else if(v>=midpoint)v-=2*midpoint;
                    value=double(v)/double(midpoint);rail=v==-midpoint||v==midpoint-1;
                }
                a.channels[j].sample(value,rail);
                if(j==0)left=value;
                if(count==2&&j==1){cross+=left*value;difference+=(left-value)*(left-value);}
            }
        }
    }
    if(count==2){
        a.delta=std::sqrt(difference/double(a.frames));
        const auto &l=a.channels[0],&r=a.channels[1];
        const double ll=l.squares-l.sum*l.dc(a.frames),rr=r.squares-r.sum*r.dc(a.frames);
        if(ll>0&&rr>0){
            a.correlation=std::clamp((cross-l.sum*r.dc(a.frames))/std::sqrt(ll*rr),-1.,1.);
            a.stereoMeasured=true;
        }
    }
    return a;
}
}
