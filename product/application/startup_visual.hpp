#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstddef>

namespace postlain::product {
// Generic, bounded procedural background texture. The module supplies palette,
// speed and intensity. No video, independent clock, or per-frame allocations.
struct WaveAppearance {
    bool enabled=false;
    std::array<uint32_t,5> palette{0x050509ff,0x102b72ff,0x3c2b9aff,0x5267ffff,0x6b3df0ff};
    float intensity=.42f;
    float speed=.18f;
};
inline constexpr uint32_t kWaveWidth=256,kWaveHeight=144;
inline constexpr size_t kWaveBytes=size_t(kWaveWidth)*kWaveHeight*4;
inline void render_wave(const WaveAppearance& a,double time,uint8_t* out) noexcept {
    if(!out)return;
    const float t=static_cast<float>(std::fmod(std::max(0.,time)*a.speed,628.3185307));
    auto color=[&](size_t p,int shift){return float((a.palette[p]>>shift)&255u);};
    const float intensity=std::clamp(a.intensity,0.f,1.f);
    for(uint32_t x=0;x<kWaveWidth;++x){
        const float u=float(x)/float(kWaveWidth-1);
        const float bend=.58f+.16f*std::sin(u*5.4f+t)+.08f*std::sin(u*11.f-t*.7f);
        const float secondary=bend+.10f+.065f*std::sin(u*8.f+t*.6f);
        const float envelope=.42f+.58f*std::sin(u*3.14159265f);
        for(uint32_t y=0;y<kWaveHeight;++y){
            const float v=float(y)/float(kWaveHeight-1);
            const float d=std::abs(v-bend),e=std::abs(v-secondary);
            const float outer=std::max(0.f,1.f-d/.30f),core=std::max(0.f,1.f-d/.065f);
            const float rim=std::max(0.f,1.f-e/.045f);
            const float flare=core*core*intensity*envelope;
            const float haze=outer*outer*intensity*envelope;
            const float accent=rim*rim*intensity*envelope;
            auto* pixel=out+(size_t(y)*kWaveWidth+x)*4;
            for(unsigned c=0;c<3;++c){
                const int shift=24-int(c)*8;
                const float rgb=color(0,shift)+.42f*haze*color(1,shift)+.38f*haze*color(2,shift)
                    +flare*color(3,shift)+.70f*accent*color(4,shift);
                pixel[c]=static_cast<uint8_t>(std::clamp(rgb,0.f,255.f)+.5f);
            }
            pixel[3]=255;
        }
    }
}
struct StartupBounds {float x,y,w,h;};
// Minor 1 uses fractions of a safe region for both axes, including size.
inline StartupBounds startup_bounds(float W,float H,float x,float y,float w,float h,bool centered) {
    const float safeW=W*.90f,safeH=H*.90f;
    const float ww=std::min(safeW,w<=1.f?w*safeW:w);
    const float hh=std::min(safeH,h<=1.f?h*safeH:h);
    const float xx=x<=1.f?W*.05f+x*safeW:x;
    const float yy=y<=1.f?H*.05f+y*safeH:y;
    return {std::clamp(xx-(centered?ww*.5f:0.f),W*.05f,W*.95f-ww),
            std::clamp(yy,H*.05f,H*.95f-hh),ww,hh};
}
}
