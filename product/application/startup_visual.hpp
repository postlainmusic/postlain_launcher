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
inline constexpr uint32_t kWaveWidth=320,kWaveHeight=180;
inline constexpr size_t kWaveBytes=size_t(kWaveWidth)*kWaveHeight*4;
inline void render_wave(const WaveAppearance& a,double time,uint8_t* out) noexcept {
    if(!out)return;
    const float t=static_cast<float>(std::fmod(std::max(0.,time)*a.speed,628.3185307));
    auto color=[&](size_t p,int shift){return float((a.palette[p]>>shift)&255u);};
    const float intensity=std::clamp(a.intensity,0.f,1.f);
    struct Column {float bend,secondary,third,width,envelope;};
    std::array<Column,kWaveWidth> columns{};
    for(uint32_t x=0;x<kWaveWidth;++x){
        const float u=float(x)/float(kWaveWidth-1);
        const float bend=.73f+.17f*std::sin(u*5.1f+t)+.065f*std::sin(u*10.f-t*.6f);
        columns[x]={bend,bend+.10f+.045f*std::sin(u*7.f+t),bend-.10f-.035f*std::sin(u*9.f-t),.055f+.035f*std::sin(u*3.14159f),.50f+.50f*std::sin(u*3.14159f)};
    }
    auto glow=[](float d,float w){const float q=std::max(0.f,1.f-d/w);return q*q*(3.f-2.f*q);};
    float rgb[5][3]{};
    for(size_t p=0;p<5;++p)for(int c=0;c<3;++c)rgb[p][c]=color(p,24-c*8);
    for(uint32_t y=0;y<kWaveHeight;++y){
        const float v=float(y)/float(kWaveHeight-1);
        for(uint32_t x=0;x<kWaveWidth;++x){
            const auto& k=columns[x];
            const float d=std::abs(v-k.bend);
            const float haze=glow(d,.34f)*intensity*k.envelope;
            const float flare=glow(d,k.width)*intensity*k.envelope;
            const float accent=glow(std::abs(v-k.secondary),.065f)*intensity*k.envelope;
            const float veil=glow(std::abs(v-k.third),.13f)*intensity*k.envelope;
            auto* pixel=out+(size_t(y)*kWaveWidth+x)*4;
            for(unsigned c=0;c<3;++c){
                const float value=rgb[0][c]+.65f*haze*rgb[1][c]+.42f*veil*rgb[2][c]+.72f*flare*rgb[3][c]+.53f*accent*rgb[4][c];
                pixel[c]=static_cast<uint8_t>(std::clamp(value,0.f,255.f)+.5f);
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
