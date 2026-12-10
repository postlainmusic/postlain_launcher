#include "experience/composition/src/composition_internal.hpp"
namespace composition {
plf_status component_create(Runtime& r,const pxc_component* c,uint64_t* out){
  if(!c || c->struct_size!=sizeof(*c) || !out ||
     c->kind<PXC_COMPONENT_BUTTON || c->kind>PXC_COMPONENT_IMAGE ||
     (c->flags&~31u) || c->style_id>PXC_MAX_STYLES ||
     !finite(c->x)||!finite(c->y)||!finite(c->width)||!finite(c->height)||
     c->width<=0||c->height<=0)return PLF_INVALID_ARGUMENT;
  size_t length=0;
  if(c->label_utf8){while(length<96 && c->label_utf8[length])++length;if(length==96)return PLF_INVALID_ARGUMENT;}
  pxc_node node{};
  node.struct_size=sizeof(node);node.parent=c->parent;
  node.style_id=c->style_id;
  node.x=c->x;node.y=c->y;node.width=c->width;node.height=c->height;
  node.scale=1.f;node.opacity=1.f;
  node.corner_radius=c->kind==PXC_COMPONENT_BUTTON?12.f:c->kind==PXC_COMPONENT_IMAGE?0.f:8.f;
  node.rgba=c->kind==PXC_COMPONENT_BUTTON?0x354b76ffu:
            c->kind==PXC_COMPONENT_LABEL?0xe7efffffu:
            c->kind==PXC_COMPONENT_IMAGE?0xffffffffu:0x19253bffu;
  node.kind=c->kind==PXC_COMPONENT_BUTTON?PXC_NODE_BUTTON:
            c->kind==PXC_COMPONENT_LABEL?PXC_NODE_TEXT:
            c->kind==PXC_COMPONENT_IMAGE?PXC_NODE_IMAGE:PXC_NODE_PANEL;
  node.flags=PXC_VISIBLE|PXC_ACCESSIBLE|(c->flags&PXC_CLIP_CHILDREN);
  if(c->kind==PXC_COMPONENT_BUTTON && !(c->flags&PXC_DISABLED))
    node.flags|=PXC_FOCUSABLE;
  if(c->flags&PXC_DISABLED)node.flags|=PXC_DISABLED;
  if(length)std::memcpy(node.accessible_name,c->label_utf8,length);
  const auto status=upsert(r,&node);
  if(status!=PLF_OK)return status;
  if(length && (node.kind==PXC_NODE_TEXT||node.kind==PXC_NODE_BUTTON)){
    const auto txt=text_set(r,node.id,c->label_utf8,length);
    if(txt!=PLF_OK){(void)remove(r,node.id);return txt;}
  }
  *out=node.id;return PLF_OK;
}
plf_status accessibility_get(Runtime& r,uint64_t id,pxc_accessibility* out){
  if(!out || out->struct_size!=sizeof(*out))return PLF_INVALID_ARGUMENT;
  auto* node=lookup(r,id);
  if(!node)return PLF_NOT_FOUND;
  if(!(node->desc.flags&PXC_ACCESSIBLE))return PLF_NOT_FOUND;
  const auto status=layout(r);
  if(status!=PLF_OK)return status;
  pxc_accessibility item{};
  item.struct_size=sizeof(item);item.node=node->desc.id;
  item.role=node->desc.kind;item.focusable=(node->desc.flags&PXC_FOCUSABLE)?1u:0u;
  item.focused=r.focus==id?1u:0u;
  item.x=node->world.x;item.y=node->world.y;
  item.width=node->world.w;item.height=node->world.h;
  std::memcpy(item.name,node->desc.accessible_name,sizeof(item.name));
  *out=item;return PLF_OK;
}
} // namespace composition
