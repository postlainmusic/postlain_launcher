#include "experience/composition/src/composition_internal.hpp"
namespace composition {
plf_status upsert(Runtime& r,pxc_node* desc){
  if(!desc || !valid_node(*desc))return PLF_INVALID_ARGUMENT;
  if(desc->style_id>PXC_MAX_STYLES)return PLF_INVALID_ARGUMENT;
  Node* slot=nullptr;
  uint32_t index=0;
  if(desc->id){
    slot=lookup(r,desc->id);
    if(!slot)return PLF_NOT_FOUND;
    index=static_cast<uint32_t>(desc->id)-1;
  }else{
    for(uint32_t i=0;i<r.max_nodes;++i)if(!r.nodes[i].live &&
        r.nodes[i].generation!=0 && r.nodes[i].generation!=UINT32_MAX){
      slot=&r.nodes[i];index=i;break;
    }
    if(!slot)return PLF_QUEUE_FULL;
  }
  if(desc->parent){
    if(!lookup(r,desc->parent))return PLF_NOT_FOUND;
    uint64_t parent=desc->parent;
    for(uint32_t i=0;i<r.max_nodes&&parent;++i){
      if(parent==handle(index,slot->generation))return PLF_INVALID_ARGUMENT;
      const auto* ancestor=lookup(r,parent);
      if(!ancestor)return PLF_NOT_FOUND;
      parent=ancestor->desc.parent;
      if(i+1==r.max_nodes && parent)return PLF_INVALID_STATE;
    }
  }
  pxc_node value=*desc;
  value.id=handle(index,slot->generation);
  slot->desc=value;slot->live=true;
  if(slot->desc.kind!=PXC_NODE_TEXT &&
     slot->desc.kind!=PXC_NODE_BUTTON)slot->text[0]='\0';
  *desc=value;
  ++r.scene_revision;r.frame.composed=false;
  return PLF_OK;
}
plf_status remove(Runtime& r,uint64_t id){
  if(!lookup(r,id))return PLF_NOT_FOUND;
  /* Descendant closure: remove root then every child of a removed parent.
   * No dynamic allocations, stable generation handles invalidate old IDs. */
  /* Compute descendant closure before any mutation. A child that appears
   * earlier in storage than its parent is still correctly removed. */
  std::array<bool,PXC_MAX_NODES> doomed{};
  doomed[static_cast<uint32_t>(id)-1]=true;
  for(uint32_t pass=0;pass<r.max_nodes;++pass){
    bool changed=false;
    for(uint32_t i=0;i<r.max_nodes;++i){
      const auto& n=r.nodes[i];
      if(!n.live || doomed[i] || !n.desc.parent)continue;
      const uint32_t parent_index=static_cast<uint32_t>(n.desc.parent)-1;
      if(parent_index<r.max_nodes && doomed[parent_index]){
        doomed[i]=true;changed=true;
      }
    }
    if(!changed)break;
  }
  for(uint32_t i=0;i<r.max_nodes;++i){
    if(!doomed[i])continue;
    auto& n=r.nodes[i];
    if(!n.live)continue;
    if(r.focus==n.desc.id)r.focus=0;
    for(uint32_t j=0;j<r.max_motions;++j)
      if(r.motions[j].live && r.motions[j].config.node==n.desc.id)
        r.motions[j].live=false;
    n.live=false;
    if(n.generation!=UINT32_MAX)++n.generation;
  }
  ++r.scene_revision;r.frame.composed=false;
  return PLF_OK;
}
plf_status get(Runtime& r,uint64_t id,pxc_node* out){
  if(!out || out->struct_size!=sizeof(*out))return PLF_INVALID_ARGUMENT;
  const auto* node=lookup(r,id);
  if(!node)return PLF_NOT_FOUND;
  *out=node->desc;return PLF_OK;
}
plf_status style_set(Runtime& r,const pxc_style* value){
  if(!value || value->struct_size!=sizeof(*value) ||
     value->token_id<1 || value->token_id>PXC_MAX_STYLES ||
     !finite(value->gradient_angle)||!finite(value->highlight)||
     !finite(value->shadow)||!finite(value->corner_radius)||
     value->highlight<0||value->highlight>1||
     value->shadow<0||value->shadow>1||value->corner_radius<0)
    return PLF_INVALID_ARGUMENT;
  const uint32_t i=value->token_id-1;
  r.styles[i]=*value;r.style_used[i]=true;
  ++r.scene_revision;r.frame.composed=false;
  return PLF_OK;
}
plf_status texture_set(Runtime& r,const pxc_texture* image){
  if(!image || image->struct_size!=sizeof(*image)||!image->id||
     !image->rgba8||!image->width||!image->height||
     image->width>4096||image->height>4096||
     static_cast<uint64_t>(image->width)*4u>image->stride_bytes)
    return PLF_INVALID_ARGUMENT;
  const uint64_t bytes=static_cast<uint64_t>(image->width)*image->height*4u;
  Texture* slot=nullptr;
  for(auto& tex:r.textures)if(tex.id==image->id){slot=&tex;break;}
  if(!slot)for(auto& tex:r.textures)if(!tex.id){slot=&tex;break;}
  if(!slot)return PLF_QUEUE_FULL;
  if(r.owned-slot->bytes>r.limit || bytes>r.limit-(r.owned-slot->bytes))
    return PLF_OUT_OF_MEMORY;
  std::unique_ptr<uint8_t[]> data;
  if(slot->bytes!=bytes||!slot->pixels){data.reset(new(std::nothrow) uint8_t[static_cast<size_t>(bytes)]);if(!data)return PLF_OUT_OF_MEMORY;}
  auto* destination=data?data.get():slot->pixels.get();
  for(uint32_t y=0;y<image->height;++y){
    std::memcpy(destination+static_cast<size_t>(y)*image->width*4,
                image->rgba8+static_cast<size_t>(y)*image->stride_bytes,
                static_cast<size_t>(image->width)*4);
  }
  r.owned=r.owned-slot->bytes+bytes;
  slot->opaque=true;for(uint64_t i=3;i<bytes;i+=4)if(destination[i]!=255){slot->opaque=false;break;}
  slot->id=image->id;slot->width=image->width;slot->height=image->height;
  slot->stride=image->width*4;slot->bytes=bytes;
  if(data)slot->pixels=std::move(data);
  ++r.scene_revision;r.frame.composed=false;
  return PLF_OK;
}
plf_status texture_remove(Runtime& r,uint64_t id){
  if(!id)return PLF_INVALID_ARGUMENT;
  for(auto& tex:r.textures)if(tex.id==id){
    r.owned-=tex.bytes;tex={};
    ++r.scene_revision;r.frame.composed=false;
    return PLF_OK;
  }
  return PLF_NOT_FOUND;
}
plf_status font_set(Runtime& r,const pxc_bitmap_font* font){
  if(!font||font->struct_size!=sizeof(*font)||font->reserved||
     !font->alpha8||!font->glyph_width||!font->glyph_height||
     !font->columns||!font->glyph_count||font->glyph_count>256||
     font->glyph_width>128||font->glyph_height>128||
     font->columns>256 || font->first_codepoint>0x10ffffu ||
     static_cast<uint64_t>(font->columns)*font->glyph_width>font->stride_bytes)
    return PLF_INVALID_ARGUMENT;
  const uint64_t rows=(font->glyph_count+font->columns-1u)/font->columns;
  const uint64_t row_bytes=static_cast<uint64_t>(font->columns)*font->glyph_width;
  const uint64_t height=rows*font->glyph_height;
  const uint64_t bytes=row_bytes*height;
  if(bytes>4ull*1024*1024 || r.owned<r.font_bytes ||
     r.owned-r.font_bytes>r.limit ||
     bytes>r.limit-(r.owned-r.font_bytes))return PLF_OUT_OF_MEMORY;
  std::unique_ptr<uint8_t[]> pixels(new(std::nothrow) uint8_t[static_cast<size_t>(bytes)]);
  if(!pixels)return PLF_OUT_OF_MEMORY;
  for(uint64_t y=0;y<height;++y)
    std::memcpy(pixels.get()+y*row_bytes,
                font->alpha8+y*font->stride_bytes,static_cast<size_t>(row_bytes));
  const uint64_t previous_bytes=r.font_bytes;
  r.font=std::move(pixels);r.font_bytes=bytes;
  r.font_info=*font;r.font_info.alpha8=nullptr;
  r.font_info.stride_bytes=static_cast<uint32_t>(row_bytes);
  r.owned=r.owned-previous_bytes+bytes;
  ++r.scene_revision;r.frame.composed=false;
  return PLF_OK;
}
namespace {
bool valid_utf8_text(const char* text,size_t length){
  const auto* p=reinterpret_cast<const uint8_t*>(text);size_t i=0;
  while(i<length){uint32_t c=p[i++];if(c<0x80u)continue;
    unsigned need=0;uint32_t cp=0,min=0;
    if(c>=0xc2u&&c<=0xdfu){need=1;cp=c&0x1fu;min=0x80u;}
    else if(c>=0xe0u&&c<=0xefu){need=2;cp=c&0x0fu;min=0x800u;}
    else if(c>=0xf0u&&c<=0xf4u){need=3;cp=c&0x07u;min=0x10000u;}
    else return false;
    if(i+need>length)return false;
    for(unsigned k=0;k<need;++k){const uint8_t tail=p[i++];if((tail&0xc0u)!=0x80u)return false;cp=(cp<<6)|(tail&0x3fu);}
    if(cp<min||cp>0x10ffffu||(cp>=0xd800u&&cp<=0xdfffu))return false;
  }return true;
}
}
plf_status glyph_atlas_set(Runtime& r,const pxc_glyph_atlas* atlas){
  if(!atlas||atlas->struct_size!=sizeof(*atlas)||atlas->reserved[0]||atlas->reserved[1]||
     !atlas->alpha8||!atlas->codepoints||!atlas->glyph_width||!atlas->glyph_height||
     !atlas->columns||!atlas->glyph_count||atlas->glyph_count>256||atlas->columns>256||
     atlas->glyph_width>128||atlas->glyph_height>128||
     static_cast<uint64_t>(atlas->columns)*atlas->glyph_width>atlas->stride_bytes)return PLF_INVALID_ARGUMENT;
  for(uint32_t i=0;i<atlas->glyph_count;++i){const uint32_t cp=atlas->codepoints[i];
    if(cp>0x10ffffu||(cp>=0xd800u&&cp<=0xdfffu))return PLF_INVALID_ARGUMENT;
    for(uint32_t j=0;j<i;++j)if(atlas->codepoints[j]==cp)return PLF_INVALID_ARGUMENT;
  }
  const uint64_t rows=(atlas->glyph_count+atlas->columns-1u)/atlas->columns;
  const uint64_t row_bytes=static_cast<uint64_t>(atlas->columns)*atlas->glyph_width;
  const uint64_t bytes=row_bytes*rows*atlas->glyph_height;
  const uint64_t base=r.owned-r.fallback_font_bytes;
  if(bytes>4ull*1024*1024||base>r.limit||bytes>r.limit-base)return PLF_OUT_OF_MEMORY;
  auto pixels=std::unique_ptr<uint8_t[]>(new(std::nothrow) uint8_t[static_cast<size_t>(bytes)]);
  auto cps=std::unique_ptr<uint32_t[]>(new(std::nothrow) uint32_t[atlas->glyph_count]);
  if(!pixels||!cps)return PLF_OUT_OF_MEMORY;
  for(uint64_t y=0;y<rows*atlas->glyph_height;++y)std::memcpy(pixels.get()+y*row_bytes,atlas->alpha8+y*atlas->stride_bytes,static_cast<size_t>(row_bytes));
  std::memcpy(cps.get(),atlas->codepoints,atlas->glyph_count*sizeof(uint32_t));
  r.fallback_font=std::move(pixels);r.fallback_codepoints=std::move(cps);r.fallback_font_bytes=bytes;
  r.fallback_info=*atlas;r.fallback_info.alpha8=nullptr;r.fallback_info.codepoints=nullptr;r.fallback_info.stride_bytes=static_cast<uint32_t>(row_bytes);
  r.owned=base+bytes;++r.scene_revision;r.frame.composed=false;return PLF_OK;
}
plf_status text_set(Runtime& r,uint64_t id,const char* text,size_t length){
  if(!text || length>127 || !valid_utf8_text(text,length))return PLF_INVALID_ARGUMENT;
  auto* node=lookup(r,id);
  if(!node)return PLF_NOT_FOUND;
  if(node->desc.kind!=PXC_NODE_TEXT && node->desc.kind!=PXC_NODE_BUTTON)
    return PLF_INVALID_STATE;
  std::memset(node->text,0,sizeof(node->text));
  if(length)std::memcpy(node->text,text,length);
  ++r.scene_revision;r.frame.composed=false;
  return PLF_OK;
}
namespace {
plf_status layout_one(Runtime& r,uint32_t idx,std::array<uint8_t,512>& visit){
  auto& n=r.nodes[idx];
  if(!n.live)return PLF_OK;
  if(visit[idx]==2)return PLF_OK;
  if(visit[idx]==1)return PLF_INVALID_STATE;
  visit[idx]=1;
  Rect parent_world{0,0,static_cast<float>(r.width),static_cast<float>(r.height)};
  Rect clip=parent_world;
  float parent_opacity=1.f;
  bool parent_visible=true;
  uint32_t depth=0;
  if(n.desc.parent){
    const auto* p=lookup(r,n.desc.parent);
    if(!p)return PLF_NOT_FOUND;
    const uint32_t pi=static_cast<uint32_t>(n.desc.parent)-1;
    const auto status=layout_one(r,pi,visit);
    if(status!=PLF_OK)return status;
    parent_world=p->world;parent_opacity=p->effective_opacity;depth=p->depth+1;
    parent_visible=p->effective_visible;
    clip=p->clip;
    if(p->desc.flags&PXC_CLIP_CHILDREN)clip=intersect(clip,p->world);
  }
  n.world={parent_world.x+n.desc.x,parent_world.y+n.desc.y,
           n.desc.width*n.desc.scale,n.desc.height*n.desc.scale};
  n.clip=intersect(clip,{0,0,static_cast<float>(r.width),
                       static_cast<float>(r.height)});
  n.effective_opacity=clamp(parent_opacity*n.desc.opacity,0.f,1.f);
  n.effective_visible=parent_visible && is_visible(n) && n.effective_opacity>0.f;
  n.depth=depth;
  visit[idx]=2;
  return PLF_OK;
}
}
plf_status layout(Runtime& r){
  if(r.layout_revision==r.scene_revision)return PLF_OK;
  std::array<uint8_t,512> seen{};
  for(uint32_t i=0;i<r.max_nodes;++i)if(r.nodes[i].live){
    const auto status=layout_one(r,i,seen);
    if(status!=PLF_OK)return status;
  }
  r.layout_revision=r.scene_revision;
  return PLF_OK;
}
} // namespace composition
