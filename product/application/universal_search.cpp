#include "product/application/universal_search.hpp"
#include <cctype>
#include <new>
namespace postlain::product {
namespace {
std::string lower(std::string_view s){std::string out(s);for(auto& c:out)c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));return out;}
bool match(std::string_view value,const std::string& needle){return needle.empty()||lower(value).find(needle)!=std::string::npos;}
}
std::vector<SearchResult> UniversalSearch::query(std::string_view text,const ContentLibrary& library,Mode layout) const noexcept{
 std::vector<SearchResult> out;
 try{
  out.reserve(kMaxResults);const auto needle=lower(text);const auto content=library.search(text);
  for(const auto i:content){if(out.size()==kMaxResults)break;out.push_back({SearchKind::Content,i,library.entries()[i].title});}
  SettingsEntry settings[4]{};const auto count=settings_entries(layout,settings);const char* names[]={"Mode","UI scale","High contrast","Reduced motion"};
  for(size_t i=0;i<count&&out.size()<kMaxResults;++i)if(match(names[i],needle)||match(settings[i].category,needle))out.push_back({SearchKind::Setting,i,names[i]});
  const char* actions[]={"Home","Universal Library","Technology Center","Universal Hub","Settings","Game Hub","POSTLAIN MEDIA","Workspace","Notifications"};
  for(size_t i=0;i<9&&out.size()<kMaxResults;++i)if(match(actions[i],needle))out.push_back({SearchKind::Action,i,actions[i]});
 }catch(const std::bad_alloc&){out.clear();}
 return out;
}
}
