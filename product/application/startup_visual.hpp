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
// Render once per surface. A dark crescent and layers of luminous silk
// leave the left action column and the lower dock readable.
inline void render_home(uint8_t* out,uint32_t w=kWaveWidth,uint32_t h=kWaveHeight,unsigned palette=0) noexcept {
    const bool tall=h>w;
    const float aspect=float(w)/float(h);
    auto light=[](float d){return 1.f/(1.f+d*d);};
    for(uint32_t x=0;x<w;++x){
        const float u=float(x)/float(w);
        const float dx=(u-(tall?.85f:.77f))*aspect;
        const float crest=tall?.36f-.23f*u+.055f*std::sin(5.f*u):
            .54f+.13f*std::sin(u*5.9f-1.4f)+.12f*std::sin(u*3.2f)-.26f*u;
        const float fold=.074f*std::sin(10.f*u+.5f);
        for(uint32_t y=0;y<h;++y){
            const float v=float(y)/float(h),dy=v-(tall?.21f:.395f);
            const float radius=std::sqrt(dx*dx+dy*dy)-(tall?.158f:.269f);
            const float rim=light(radius*290.f)+.45f*light(radius*46.f);
            const float halo=light(radius*8.f)*(radius<0?.16f:1.f);
            const float d=v-crest;
            const float mask=(tall?.55f:std::clamp(1.7f*u-.43f,.035f,1.f))*
                std::clamp(3.f-3.6f*v,0.f,1.f);
            const float blue=light(6.f*d)+.65f*halo;
            const float violet=light(16.f*(d-fold))+.4f*light(8.f*(dy+.16f));
            const float silk=light(130.f*d)+.53f*light(195.f*(d-fold))+
                .22f*light(245.f*(d+.45f*fold));
            const float front=std::clamp(1.f+14.f*d,0.f,1.f);
            const float arc=rim*(.22f+.78f*front);
            const float sparkle=((x*73856093u ^ y*19349663u)%2053u==0u)?85.f:0.f;
            auto channel=[&](float base,float value){
                return uint8_t(std::min(255.f,base+mask*(value+sparkle)));
            };
            auto* p=out+(size_t(y)*w+x)*4;
            p[0]=channel(6,13*blue+92*violet+61*silk+82*arc);
            p[1]=channel(9,49*blue+21*violet+111*silk+114*arc);
            p[2]=channel(23,98*blue+97*violet+121*silk+152*arc);
            const auto red=p[0],green=p[1],bChannel=p[2];
            if(palette==1){p[0]=red/2;p[1]=uint8_t((bChannel*3+green)/4);p[2]=uint8_t((green+bChannel)/2);}
            if(palette==2){p[0]=bChannel;p[1]=uint8_t((red+green)/2);p[2]=green;}
            if(palette==3){p[0]=p[1]=uint8_t((red+green+bChannel)/3);p[2]=uint8_t((p[0]*3+bChannel)/4);}
            p[3]=255;
        }
    }
}
inline void render_wave(const WaveAppearance& a,double time,uint8_t* out) noexcept {
    if(!out)return;
    const float t=static_cast<float>(std::fmod(std::max(0.,time)*a.speed,628.3185307));
    auto color=[&](size_t p,int shift){return float((a.palette[p]>>shift)&255u);};
    const float intensity=std::clamp(a.intensity,0.f,1.f);
    struct Column {float bend,secondary,third,width,envelope,fold,tint;};
    std::array<Column,kWaveWidth> columns{};
    for(uint32_t x=0;x<kWaveWidth;++x){
        const float u=float(x)/float(kWaveWidth-1);
        const float sweep=std::sin(u*5.8f+t*.81f);
        const float bend=.68f+.157f*sweep+.052f*std::sin(u*9.f-t*.6f);
        const float fold=.075f*std::sin(u*7.f+t*.55f);
        columns[x]={bend,bend+.04f+fold,.7f+.17f*std::sin(u*4.1f-t*.38f),
                    .027f+.035f*(1.f+sweep),.59f+.41f*std::sin(u*3.14159f),
                    fold,.5f+.5f*std::cos(5.1f*u+t*.4f)};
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
            const float silk=glow(d,.009f)*intensity*k.envelope;
            const float filament=glow(std::abs(v-k.bend-.36f*k.fold),.006f)*intensity;
            const float edge=glow(std::abs(v-k.third),.012f)*intensity;
            const float sky=glow(std::abs(v-.22f+k.fold),.45f)*k.tint*intensity;
            const float accent=glow(std::abs(v-k.secondary),.065f)*intensity*k.envelope;
            const float veil=glow(std::abs(v-k.third),.13f)*intensity*k.envelope;
            auto* pixel=out+(size_t(y)*kWaveWidth+x)*4;
            for(unsigned c=0;c<3;++c){
                const float value=rgb[0][c]+(.7f*sky+1.1f*haze)*rgb[1][c]+.68f*veil*rgb[2][c]
                    +(.59f*flare+.32f*silk+.17f*edge)*rgb[3][c]+(.57f*accent+.2f*filament)*rgb[4][c]
                    +(.6f*silk+.22f*filament)*rgb[k.tint>.5f?3:4][c]*std::abs(k.tint-.5f);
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
