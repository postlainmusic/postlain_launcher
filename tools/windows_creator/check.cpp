#include "wave.hpp"
#include <sstream>
#include <iostream>
using namespace postlain::creator;
static std::string wave(unsigned bits,unsigned format,unsigned channels,std::vector<unsigned> samples){
    auto pack=[](unsigned v,unsigned n){
        std::string s;for(unsigned i=0;i<n;++i)s+=char((v>>(8*i))&255);return s;
    };
    const unsigned stride=channels*bits/8;
    std::string data;for(auto raw:samples)data+=pack(raw,bits/8);
    std::string body="WAVEfmt "+pack(16,4)+pack(format,2)+pack(channels,2)+pack(48000,4)+pack(48000*stride,4)
        +pack(stride,2)+pack(bits,2)+"data"+pack(unsigned(data.size()),4)+data;
    if(body.size()%2)body+='\0';
    return "RIFF"+pack(unsigned(body.size()),4)+body;
}
static Analysis parse(std::string s){std::istringstream in(s);return analyze(in);}
int main(){
    auto stereo=wave(16,1,2,{16384,49152,49152,16384});
    auto a=parse(stereo);
    if(a.frames!=2||a.channels[0].rms(2)!=.5||a.correlation!=-1)return 1;
    if(parse(wave(24,1,1,{8388607,8388607,8388608})).channels[0].longest!=3)return 2;
    if(parse(wave(8,1,1,{128})).channels[0].peak!=0)return 3;
    if(parse(wave(32,3,1,{0x3f000000})).channels[0].peak!=.5)return 4;
    if(parse(wave(32,1,1,{0x80000000})).channels[0].dc(1)!=-1)return 5;
    for(size_t n=0;n<stereo.size();++n){
        try{parse(stereo.substr(0,n));return 6;}catch(const std::runtime_error&){}
    }
    try{parse(wave(32,3,1,{0x7fc00000}));return 7;}catch(const std::runtime_error&){}
    std::cout<<"WAV test vectors and truncation checks passed\n";
}
