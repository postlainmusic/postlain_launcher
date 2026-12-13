#include "experience/composition/src/composition_internal.hpp"
namespace composition {
namespace {
struct Color {float r,g,b,a;};
Color decode(uint32_t value){
  return {static_cast<float>((value>>24)&255)/255.f,
          static_cast<float>((value>>16)&255)/255.f,
          static_cast<float>((value>>8)&255)/255.f,
          static_cast<float>(value&255)/255.f};
}
Color lerp(Color a,Color b,float t){
  const float u=1.f-t;
  return {a.r*u+b.r*t,a.g*u+b.g*t,a.b*u+b.b*t,a.a*u+b.a*t};
}
void blend(Runtime& r,uint32_t x,uint32_t y,Color src,float opacity){
  if(x>=r.width||y>=r.height)return;
  const size_t offset=(static_cast<size_t>(y)*r.width+x)*4;
  uint8_t* pixel=r.pixels.get()+offset;
  const float alpha=clamp(src.a*opacity,0.f,1.f);
  const float one=1.f-alpha;
  float rgb[3]={src.r,src.g,src.b};
  visual_transform(r,x,y,rgb[0],rgb[1],rgb[2]);
  for(uint32_t c=0;c<3;++c){
    const float mixed=clamp(rgb[c],0.f,1.f)*alpha+
                      (static_cast<float>(pixel[c])/255.f)*one;
    pixel[c]=static_cast<uint8_t>(clamp(mixed,0.f,1.f)*255.f+0.5f);
  }
  pixel[3]=255; /* fully composited framebuffer */
}
float round_coverage(float px,float py,Rect r,float radius){
  radius=clamp(radius,0.f,0.5f*std::min(r.w,r.h));
  if(radius==0.f)return 1.f;
  const float cx=r.x+r.w*0.5f,cy=r.y+r.h*0.5f;
  const float dx=std::fabs(px-cx)-(r.w*0.5f-radius);
  const float dy=std::fabs(py-cy)-(r.h*0.5f-radius);
  const float outside=std::sqrt(std::max(dx,0.f)*std::max(dx,0.f)+
                                std::max(dy,0.f)*std::max(dy,0.f));
  const float sdf=outside+std::min(std::max(dx,dy),0.f)-radius;
  return clamp(0.5f-sdf,0.f,1.f);
}
const Texture* texture(const Runtime& r,uint64_t id){
  for(const auto& t:r.textures)if(t.id==id && t.pixels)return &t;
  return nullptr;
}
void draw_shadow(Runtime& r,const Node& node,const pxc_style* style){
  if(!style || style->shadow<=0 || r.quality<2 ||
     node.world.w<=0 || node.world.h<=0)return;
  const float reach=std::min(24.f,4.f+style->shadow*20.f);
  const Rect bounds=intersect(node.clip,{node.world.x-reach,
    node.world.y-reach,node.world.w+2*reach,node.world.h+2*reach});
  const int x0=static_cast<int>(clamp(std::floor(bounds.x),0.f,static_cast<float>(r.width)));
  const int y0=static_cast<int>(clamp(std::floor(bounds.y),0.f,static_cast<float>(r.height)));
  const int x1=static_cast<int>(clamp(std::ceil(bounds.x+bounds.w),0.f,static_cast<float>(r.width)));
  const int y1=static_cast<int>(clamp(std::ceil(bounds.y+bounds.h),0.f,static_cast<float>(r.height)));
  const float inner=node.world.x,top=node.world.y;
  for(int y=y0;y<y1;++y)for(int x=x0;x<x1;++x){
    const float fx=static_cast<float>(x)+0.5f,fy=static_cast<float>(y)+0.5f;
    if(inside(node.world,fx,fy))continue;
    const float dx=std::max(std::max(inner-fx,fx-(inner+node.world.w)),0.f);
    const float dy=std::max(std::max(top-fy,fy-(top+node.world.h)),0.f);
    const float distance=std::sqrt(dx*dx+dy*dy);
    const float alpha=style->shadow*0.28f*clamp(1.f-distance/reach,0.f,1.f);
    if(alpha>0)blend(r,static_cast<uint32_t>(x),static_cast<uint32_t>(y),
                    {0,0,0,alpha},node.effective_opacity);
  }
}
void draw_panel(Runtime& r,const Node& node,const pxc_style* style){
  const Rect box=intersect(node.world,node.clip);
  if(box.w<=0.f||box.h<=0.f)return;
  const int x0=static_cast<int>(clamp(std::floor(box.x),0.f,static_cast<float>(r.width)));
  const int y0=static_cast<int>(clamp(std::floor(box.y),0.f,static_cast<float>(r.height)));
  const int x1=static_cast<int>(clamp(std::ceil(box.x+box.w),0.f,static_cast<float>(r.width)));
  const int y1=static_cast<int>(clamp(std::ceil(box.y+box.h),0.f,static_cast<float>(r.height)));
  const Texture* tex=texture(r,node.desc.texture_id);
  const Color base=decode(node.desc.rgba);
  const Color first=style?decode(style->color_start):base;
  const Color last=style?decode(style->color_end):base;
  const float angle=style?style->gradient_angle:0.f;
  const float sn=std::sin(angle),cs=std::cos(angle);
  const float radius=std::max(node.desc.corner_radius,
                              style?style->corner_radius:0.f);
  const uint32_t scale=r.quality==0?4u:r.quality==1?2u:1u;
  for(int y=y0;y<y1;y+=static_cast<int>(scale)){
    for(int x=x0;x<x1;x+=static_cast<int>(scale)){
      const float fx=static_cast<float>(x)+0.5f;
      const float fy=static_cast<float>(y)+0.5f;
      const float coverage=round_coverage(fx,fy,node.world,radius);
      if(coverage<=0)continue;
      const float nx=clamp((fx-node.world.x)/std::max(1.f,node.world.w),0.f,1.f);
      const float ny=clamp((fy-node.world.y)/std::max(1.f,node.world.h),0.f,1.f);
      const float gradient=clamp(0.5f+((nx-0.5f)*cs+(ny-0.5f)*sn),0.f,1.f);
      Color color=lerp(first,last,gradient);
      if(style){
        const float light=style->highlight*
          (0.2f+0.8f*(1.f-ny))*(r.quality>=2?1.f:0.5f);
        color.r=clamp(color.r+light,0.f,1.f);
        color.g=clamp(color.g+light,0.f,1.f);
        color.b=clamp(color.b+light,0.f,1.f);
      }
      if(tex){
        const uint32_t tx=std::min(tex->width-1,
          static_cast<uint32_t>(nx*static_cast<float>(tex->width)));
        const uint32_t ty=std::min(tex->height-1,
          static_cast<uint32_t>(ny*static_cast<float>(tex->height)));
        const auto* sample=tex->pixels.get()+
                           static_cast<size_t>(ty)*tex->stride+tx*4;
        const Color t={sample[0]/255.f,sample[1]/255.f,
                       sample[2]/255.f,sample[3]/255.f};
        color=lerp(color,t,t.a);
      }
      for(uint32_t yy=static_cast<uint32_t>(y);yy<static_cast<uint32_t>(y1)&&
                       yy<static_cast<uint32_t>(y)+scale;++yy){
        for(uint32_t xx=static_cast<uint32_t>(x);xx<static_cast<uint32_t>(x1)&&
                         xx<static_cast<uint32_t>(x)+scale;++xx){
          const float cov=scale>1?round_coverage(xx+0.5f,yy+0.5f,node.world,radius):coverage;
          if(cov>0)blend(r,xx,yy,color,node.effective_opacity*cov);
        }
      }
    }
  }
}
void draw_text(Runtime& r,const Node& n){
  if(!r.font || !r.font_info.glyph_width || !r.font_info.glyph_height)return;
  const auto& font=r.font_info;
  const bool startup=n.desc.style_id>=2&&n.desc.style_id<=4;
  const Color ink=decode(startup?(n.desc.style_id==3?0x101525ffu:0xf1f4ffffu):n.desc.rgba);
  float x=n.world.x,y=n.world.y;
  float scale=clamp(n.desc.scale,0.25f,8.f);
  if(startup){
    size_t count=0;
    for(const auto* p=reinterpret_cast<const uint8_t*>(n.text);*p;++p)if((*p&0xc0u)!=0x80u)++count;
    if(count){
      scale=clamp(std::min(n.world.w*.94f/(float(count)*font.glyph_width),n.world.h*.92f/font.glyph_height),.25f,4.f);
      x+=(n.world.w-float(count)*font.glyph_width*scale)*.5f;
      y+=(n.world.h-font.glyph_height*scale)*.5f;
    }
  }
  const uint32_t row_width=font.stride_bytes;
  /* Decode UTF-8 codepoints rather than rendering each multibyte byte
   * as an unrelated glyph. A supplied bitmap atlas owns coverage; missing
   * glyphs fall back to '?' when available, without making a shaping claim. */
  const auto* ch=reinterpret_cast<const uint8_t*>(n.text);
  while(*ch){
    uint32_t c=*ch++;
    if(c>=0xc2u && c<=0xf4u){
      const unsigned need=c<0xe0u?1u:c<0xf0u?2u:3u;
      uint32_t cp=c&(need==1?0x1fu:need==2?0x0fu:0x07u);
      bool valid=true;
      for(unsigned k=0;k<need;++k){
        if(!*ch || (*ch&0xc0u)!=0x80u){valid=false;break;}
        cp=(cp<<6)|(*ch++&0x3fu);
      }
      if(!valid || cp>0x10ffffu || ((cp>>11)==0x1bu) ||
         (need==2 && cp<0x800u) || (need==3 && cp<0x10000u))
        c='?';
      else c=cp;
    }else if(c>=0x80u)c='?';
    if(c=='\n'){x=n.world.x;y+=font.glyph_height*scale;continue;}
    const uint8_t* glyph_pixels=r.font.get();uint32_t glyph_stride=row_width;
    uint32_t glyph_width=font.glyph_width,glyph_height=font.glyph_height,index=UINT32_MAX,columns=font.columns;
    if(c>=font.first_codepoint&&c<font.first_codepoint+font.glyph_count)index=c-font.first_codepoint;
    else if(r.fallback_font&&r.fallback_codepoints){for(uint32_t i=0;i<r.fallback_info.glyph_count;++i)if(r.fallback_codepoints[i]==c){index=i;glyph_pixels=r.fallback_font.get();glyph_stride=r.fallback_info.stride_bytes;glyph_width=r.fallback_info.glyph_width;glyph_height=r.fallback_info.glyph_height;columns=r.fallback_info.columns;break;}}
    if(index==UINT32_MAX){if('?' >=font.first_codepoint&&'?' <font.first_codepoint+font.glyph_count)index='?'-font.first_codepoint;else{x+=font.glyph_width*scale;continue;}}
    const uint32_t atlas_x=(index%columns)*glyph_width;
    const uint32_t atlas_y=(index/columns)*glyph_height;
    for(uint32_t gy=0;gy<glyph_height;++gy){
      for(uint32_t gx=0;gx<glyph_width;++gx){
        const float opacity=static_cast<float>(
          glyph_pixels[static_cast<size_t>(atlas_y+gy)*glyph_stride+atlas_x+gx])/255.f;
        if(opacity<=0)continue;
        const int px=static_cast<int>(x+gx*scale);
        const int py=static_cast<int>(y+gy*scale);
        const int ex=static_cast<int>(x+(gx+1)*scale);
        const int ey=static_cast<int>(y+(gy+1)*scale);
        for(int iy=py;iy<ey;++iy)for(int ix=px;ix<ex;++ix){
          if(ix>=0&&iy>=0&&ix<static_cast<int>(r.width)&&
             iy<static_cast<int>(r.height)&&
             inside(n.clip,ix+0.5f,iy+0.5f)&&
             inside(n.world,ix+0.5f,iy+0.5f))
            blend(r,static_cast<uint32_t>(ix),static_cast<uint32_t>(iy),
                  ink,opacity*n.effective_opacity);
        }
      }
    }
    x+=font.glyph_width*scale;
    if(x>=n.world.x+n.world.w)break;
  }
}
void draw_focus(Runtime& r,const Node& n){
  if(r.focus!=n.desc.id)return;
  const Rect b=intersect(n.clip,n.world);
  if(b.w<=0 || b.h<=0)return;
  const int x0=static_cast<int>(clamp(b.x,0.f,static_cast<float>(r.width)));
  const int y0=static_cast<int>(clamp(b.y,0.f,static_cast<float>(r.height)));
  const int x1=static_cast<int>(clamp(b.x+b.w,0.f,static_cast<float>(r.width)));
  const int y1=static_cast<int>(clamp(b.y+b.h,0.f,static_cast<float>(r.height)));
  const Color accent=r.prefs.high_contrast?Color{1,1,0,1}:Color{0.6f,0.8f,1,1};
  for(int y=y0;y<y1;++y)for(int x=x0;x<x1;++x){
    if(x<x0+2||x>=x1-2||y<y0+2||y>=y1-2)
      blend(r,static_cast<uint32_t>(x),static_cast<uint32_t>(y),accent,0.85f);
  }
}
bool less(const Runtime& r,uint32_t a,uint32_t b){
  const auto& lhs=r.nodes[a],&rhs=r.nodes[b];
  if(lhs.desc.z!=rhs.desc.z)return lhs.desc.z<rhs.desc.z;
  if(lhs.depth!=rhs.depth)return lhs.depth<rhs.depth;
  return a<b;
}
}
plf_status render(Runtime& r,pxc_frame* out){
  if(!out || out->struct_size!=sizeof(*out))return PLF_INVALID_ARGUMENT;
  /* Static retained scenes are reused without rebuilding geometry or
   * touching a single framebuffer pixel. No CPU polling/worker needed. */
  if(r.frame.cached_revision==r.scene_revision &&
     r.frame.cached_quality==r.quality && r.frame.serial){
    ++r.frame.serial;++r.reused_frames;++r.frames_drawn;
    r.frame.composed=true;
    pxc_frame frame{};frame.struct_size=sizeof(frame);
    frame.width=r.width;frame.height=r.height;frame.stride_bytes=r.width*4;
    frame.rgba8=r.render_backend==PXC_RENDER_CPU?r.pixels.get():nullptr;
    frame.frame_serial=r.frame.serial;frame.scene_revision=r.scene_revision;
    frame.draw_items=r.frame.items;frame.batches=r.frame.batches;
    frame.quality_level=r.quality;
    *out=frame;return PLF_OK;
  }
  const auto laid=layout(r);
  if(laid!=PLF_OK)return laid;
  uint32_t count=0;
  for(uint32_t i=0;i<r.max_nodes;++i){
    const auto& n=r.nodes[i];
    if(n.live && n.effective_visible && n.world.w>0 &&
       n.world.h>0 && n.clip.w>0 && n.clip.h>0 &&
       intersect(n.world,n.clip).w>0 &&
       intersect(n.world,n.clip).h>0 &&
       n.desc.kind!=PXC_NODE_LAYER){
      uint32_t j=count;
      while(j>0 && less(r,i,r.order[j-1])){
        r.order[j]=r.order[j-1];--j;
      }
      r.order[j]=i;++count;
    }
  }
  if(r.render_mode!=PXC_RENDER_CPU){
    const auto gpu=prepare_gpu_scene(r,count);
    if(gpu==PLF_OK){
      r.render_backend=PXC_RENDER_GPU_AUTO;
      r.frame.cached_revision=r.scene_revision;
      r.frame.cached_quality=r.quality;
      r.frame.cached_backend=r.render_backend;
      r.frame.items=count;r.frame.batches=count?1u:0u;
      r.frame.scene_revision=r.scene_revision;r.frame.composed=true;
      ++r.frame.serial;++r.frames_drawn;++r.gpu_scene_frames;
      pxc_frame frame{};
      frame.struct_size=sizeof(frame);frame.width=r.width;frame.height=r.height;
      frame.stride_bytes=r.width*4;
      frame.rgba8=nullptr;frame.frame_serial=r.frame.serial;
      frame.scene_revision=r.scene_revision;frame.draw_items=count;
      frame.batches=r.frame.batches;frame.quality_level=r.quality;
      *out=frame;return PLF_OK;
    }
    if(r.render_mode==PXC_RENDER_GPU_REQUIRED)return gpu;
  }
  r.render_backend=PXC_RENDER_CPU;
  /* Bounded framegraph: deterministic resource dependencies for the actual
   * CPU-backed scene buffer, with the final transfer/present owned by Vulkan.
   * Passes execute once and in an explicitly compiled dependency order. */
  enum : uint32_t{CLEAR=1,COMPOSE=2,OVERLAY=4};
  struct Pass {uint32_t id,after;};
  constexpr Pass graph[3]={{CLEAR,0},{COMPOSE,CLEAR},{OVERLAY,COMPOSE}};
  uint32_t completed=0;
  for(const auto& pass:graph){
    if((pass.after&completed)!=pass.after)return PLF_INVALID_STATE;
    completed|=pass.id;
  }
  r.render_pass_count=3;
  const size_t total=static_cast<size_t>(r.width)*r.height*4;
  const uint32_t bg=r.visual.background_rgba;
  for(size_t i=0;i<total;i+=4){
    r.pixels[i]=static_cast<uint8_t>(bg>>24);
    r.pixels[i+1]=static_cast<uint8_t>(bg>>16);
    r.pixels[i+2]=static_cast<uint8_t>(bg>>8);
    r.pixels[i+3]=255;
  }
  uint32_t batches=0;
  uint64_t material=UINT64_MAX;
  for(uint32_t i=0;i<count;++i){
    auto& node=r.nodes[r.order[i]];
    const pxc_style* style=nullptr;
    if(node.desc.style_id && r.style_used[node.desc.style_id-1])
      style=&r.styles[node.desc.style_id-1];
    const uint64_t key=(static_cast<uint64_t>(node.desc.kind)<<56)|
      (static_cast<uint64_t>(node.desc.style_id)<<48)|
      (node.desc.texture_id&0xffffffffffffull);
    if(key!=material){++batches;material=key;}
    draw_shadow(r,node,style);
    if(node.desc.kind!=PXC_NODE_TEXT)draw_panel(r,node,style);
    if(node.desc.kind==PXC_NODE_TEXT||node.desc.kind==PXC_NODE_BUTTON)
      draw_text(r,node);
  }
  for(uint32_t i=0;i<count;++i)draw_focus(r,r.nodes[r.order[i]]);
  ++r.frame.serial;
  r.frame.cached_revision=r.scene_revision;
  r.frame.cached_quality=r.quality;
  r.frame.cached_backend=r.render_backend;
  ++r.cpu_raster_frames;
  r.frame.scene_revision=r.scene_revision;
  r.frame.items=count;r.frame.batches=batches;r.frame.composed=true;
  ++r.frames_drawn;
  pxc_frame result{};
  result.struct_size=sizeof(result);result.width=r.width;
  result.height=r.height;result.stride_bytes=r.width*4;
  result.rgba8=r.pixels.get();result.frame_serial=r.frame.serial;
  result.scene_revision=r.scene_revision;
  result.draw_items=count;result.batches=batches;result.quality_level=r.quality;
  *out=result;return PLF_OK;
}
plf_status present(Runtime& r,uint64_t now){
  if(!r.bridge)return PLF_NOT_FOUND;
  if(!r.frame.composed)return PLF_INVALID_STATE;
  if(now<r.now_ns)return PLF_INVALID_ARGUMENT;
  const uint64_t frame_interval=1000000000ull/r.prefs.target_fps;
  /* Cooperative frame pacing: no sleeping on owner/render thread. FIFO or
   * MAILBOX presentation mode remains selected by the native bridge.
   * The application schedules the next call using its own frame callback. */
  if(r.frames_submitted && now>=r.last_present_ns &&
     now-r.last_present_ns<frame_interval*9/10){
    ++r.frames_throttled;
    return PLF_TIMEOUT;
  }
  plt_snapshot snapshot{};snapshot.struct_size=sizeof(snapshot);
  auto status=r.tech->snapshot(r.bridge,&snapshot);
  if(status!=PLF_OK)return status;
  if(!snapshot.surface_attached)return PLF_INVALID_STATE;
  if(r.render_backend==PXC_RENDER_GPU_AUTO){
    plt_scene_frame frame{};
    frame.struct_size=sizeof(frame);frame.now_ns=now;
    frame.width=r.width;frame.height=r.height;
    frame.background_rgba=r.visual.background_rgba;
    frame.instance_count=r.gpu_instance_count;
    frame.instances=r.gpu_instances.data();
    status=r.tech->present_scene(r.bridge,&frame);
    if(status==PLF_NOT_FOUND && r.render_mode==PXC_RENDER_GPU_AUTO){
      /* A resize or unsupported driver feature may invalidate the GPU
       * capability AFTER the render call. AUTO must preserve the complete
       * frame, not drop the content or falsely count a GPU present. */
      r.render_mode=PXC_RENDER_CPU;
      r.frame.cached_revision=UINT64_MAX;
      pxc_frame software{};software.struct_size=sizeof(software);
      const auto converted=render(r,&software);
      if(converted!=PLF_OK)return converted;
      plt_image_frame image{};
      image.struct_size=sizeof(image);image.now_ns=now;
      image.pixels_rgba8=software.rgba8;
      image.width=r.width;image.height=r.height;image.stride_bytes=r.width*4;
      status=r.tech->present_image(r.bridge,&image);
    }
  }else{
    plt_image_frame image{};
    image.struct_size=sizeof(image);image.now_ns=now;
    image.pixels_rgba8=r.pixels.get();
    image.width=r.width;image.height=r.height;image.stride_bytes=r.width*4;
    status=r.tech->present_image(r.bridge,&image);
  }
  if(status==PLF_OK){++r.frames_submitted;r.last_present_ns=now;r.frame.composed=false;}
  else ++r.frames_failed;
  return status;
}
} // namespace composition
