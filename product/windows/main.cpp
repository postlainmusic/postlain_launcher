#define UNICODE
#define _UNICODE
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <commdlg.h>
#include <xinput.h>
#include <filesystem>
#include <fstream>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>
#include <string>
#include "product/application/startup_visual.hpp"
#pragma comment(lib,"User32.lib")
#pragma comment(lib,"Gdi32.lib")
#pragma comment(lib,"Shell32.lib")
#pragma comment(lib,"Comdlg32.lib")
#pragma comment(lib,"Ole32.lib")
#pragma comment(lib,"Xinput.lib")
namespace fs=std::filesystem;
namespace {
namespace continuity {
constexpr uint16_t kDefaultPort=47800;
constexpr uint8_t kVersion=1;
constexpr uint8_t kTypeInput=1;
constexpr uint8_t kTypeHandoff=2;
constexpr size_t kTagSize=16;
constexpr size_t kInputPayloadSize=18;
constexpr size_t kMaxTypeLen=32;
constexpr size_t kMaxIdLen=160;

struct InputPacket {
  uint32_t sequence=0;
  uint32_t buttonsMask=0;
  int16_t lx=0,ly=0,rx=0,ry=0;
};
struct HandoffPacket {
  uint32_t sequence=0;
  std::string targetType;
  std::string targetId;
};
struct ParsedPacket {
  uint8_t type=0;
  InputPacket input{};
  HandoffPacket handoff{};
  const uint8_t* payload=nullptr;
  size_t payloadSize=0;
  const uint8_t* tag=nullptr;
};

inline uint16_t read_u16_be(const uint8_t* p){
  return static_cast<uint16_t>((static_cast<uint16_t>(p[0])<<8)|static_cast<uint16_t>(p[1]));
}
inline int16_t read_i16_be(const uint8_t* p){
  return static_cast<int16_t>(read_u16_be(p));
}
inline uint32_t read_u32_be(const uint8_t* p){
  return (static_cast<uint32_t>(p[0])<<24)|(static_cast<uint32_t>(p[1])<<16)|
         (static_cast<uint32_t>(p[2])<<8)|static_cast<uint32_t>(p[3]);
}

// Parses a ContinuityLanClient v1 UDP packet and splits payload/HMAC-SHA256(16) tag.
// Callers must authenticate [payload, payload + payloadSize) against tag before dispatching.
inline bool parse_packet(const uint8_t* data,size_t len,ParsedPacket& out){
  if(!data||len<6+kTagSize)return false;
  const size_t bodyLen=len-kTagSize;
  if(data[0]!=kVersion)return false;
  const uint8_t type=data[1];
  out={};
  out.type=type;
  out.payload=data;
  out.payloadSize=bodyLen;
  out.tag=data+bodyLen;
  if(type==kTypeInput){
    if(bodyLen!=kInputPayloadSize)return false;
    out.input.sequence=read_u32_be(data+2);
    out.input.buttonsMask=read_u32_be(data+6);
    out.input.lx=read_i16_be(data+10);
    out.input.ly=read_i16_be(data+12);
    out.input.rx=read_i16_be(data+14);
    out.input.ry=read_i16_be(data+16);
    return true;
  }
  if(type==kTypeHandoff){
    if(bodyLen<9)return false;
    out.handoff.sequence=read_u32_be(data+2);
    const size_t typeLen=data[6];
    if(typeLen>kMaxTypeLen||7+typeLen+2>bodyLen)return false;
    const size_t idLenOffset=7+typeLen;
    const size_t idLen=read_u16_be(data+idLenOffset);
    if(idLen>kMaxIdLen||idLenOffset+2+idLen!=bodyLen)return false;
    out.handoff.targetType.assign(reinterpret_cast<const char*>(data+7),typeLen);
    out.handoff.targetId.assign(reinterpret_cast<const char*>(data+idLenOffset+2),idLen);
    return true;
  }
  return false;
}
} // namespace continuity
struct Launcher {
 HWND window{};
 std::vector<fs::path> games;
 fs::path file;
 std::vector<size_t> filtered;
 std::wstring query;
 size_t selected=0;
 int width=0,height=0;
 bool full=false;
 WINDOWPLACEMENT restore{sizeof(WINDOWPLACEMENT)};
 std::vector<unsigned char> pixels;
 WORD held=0;
 bool modal=false;

 static bool supported(const fs::path& path){
   std::wstring s=path.native();
   return s.size()>3&&s.size()<32760&&s[1]==L':'&&s[2]==L'\\'&&s.find_first_of(L"\r\n\"<>|")==s.npos
     &&s.find(L':',2)==s.npos&&_wcsicmp(path.extension().c_str(),L".exe")==0;
 }
 void filter(){
   filtered.clear();
   for(size_t i=0;i<games.size();i++){
     const auto title=games[i].stem().wstring();
     if(query.empty()||FindNLSStringEx(LOCALE_NAME_USER_DEFAULT,FIND_FROMSTART|NORM_IGNORECASE,
        title.c_str(),-1,query.c_str(),-1,nullptr,nullptr,nullptr,0)>=0)filtered.push_back(i);
   }
   selected=0;
 }
 void load(){
   PWSTR dir=nullptr;
   if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&dir)))return;
   file=fs::path(dir)/L"POSTLAIN"/L"library.bin";
   CoTaskMemFree(dir);
   std::ifstream in(file,std::ios::binary);
   unsigned len;
   while(games.size()<256&&in.read(reinterpret_cast<char*>(&len),sizeof len)&&len>0&&len<32760){
     std::wstring s(len,L'\0');
     if(!in.read(reinterpret_cast<char*>(s.data()),sizeof(wchar_t)*len))break;
     if(s.find(L'\0')==s.npos&&supported(s))games.emplace_back(s);
   }
   filter();
 }
 bool save(){
   if(file.empty())return false;
   std::error_code ec;fs::create_directories(file.parent_path(),ec);
   if(ec)return false;
   auto tmp=file;tmp+=L".tmp";
   std::ofstream out(tmp,std::ios::binary|std::ios::trunc);
   for(auto& game:games){
     unsigned n=static_cast<unsigned>(game.native().size());
     out.write(reinterpret_cast<char*>(&n),sizeof n);
     out.write(reinterpret_cast<const char*>(game.c_str()),sizeof(wchar_t)*n);
   }
   out.close();
   return out&&MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
 }
 void modify(bool add){
   auto before=games;
   if(add){
     wchar_t path[32768]{};
     OPENFILENAMEW dialog{sizeof(OPENFILENAMEW)};
     dialog.hwndOwner=window;dialog.lpstrFile=path;dialog.nMaxFile=32768;
     dialog.lpstrFilter=L"Windows games (*.exe)\0*.exe\0\0";
     dialog.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_DONTADDTORECENT;
     if(!GetOpenFileNameW(&dialog))return;
     if(!supported(path)||games.size()>=256){
       MessageBoxW(window,L"Choose a local Windows .exe. Library limit is 256.",L"POSTLAIN",MB_OK);return;
     }
     for(const auto& g:games)if(_wcsicmp(g.c_str(),path)==0)return;
     games.insert(games.begin(),path);query.clear();
   }else if(!filtered.empty()){
     if(MessageBoxW(window,L"Remove this shortcut? The game stays on disk.",L"Library",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return;
     games.erase(games.begin()+filtered[selected]);
   }else return;
   if(!save()){games=before;MessageBoxW(window,L"Could not save the library.",L"POSTLAIN",MB_OK);}
   filter();
 }
 void launch(){
   if(filtered.empty()){if(query.empty())modify(true);return;}
   const auto path=games[filtered[selected]];
   std::error_code ec;
   if(!supported(path)||!fs::is_regular_file(path,ec)){
     MessageBoxW(window,L"File unavailable. Check the shortcut.",L"POSTLAIN",MB_OK);return;
   }
   const auto prompt=L"Open this program?\n\n"+path.native();
   if(MessageBoxW(window,prompt.c_str(),L"POSTLAIN",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES)return;
   STARTUPINFOW info{sizeof(STARTUPINFOW)};PROCESS_INFORMATION proc{};
   if(!CreateProcessW(path.c_str(),nullptr,nullptr,nullptr,FALSE,0,nullptr,path.parent_path().c_str(),&info,&proc)){
     MessageBoxW(window,L"Windows could not launch this game.",L"POSTLAIN",MB_OK);return;
   }
   CloseHandle(proc.hThread);CloseHandle(proc.hProcess);
 }
 void fullscreen(){
   if(!full){
     GetWindowPlacement(window,&restore);
     MONITORINFO m{sizeof(MONITORINFO)};
     if(!GetMonitorInfoW(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&m))return;
     RECT r=m.rcMonitor;
     SetWindowLongPtrW(window,GWL_STYLE,WS_POPUP|WS_VISIBLE);
     SetWindowPos(window,HWND_TOP,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_FRAMECHANGED);
   }else{
     SetWindowLongPtrW(window,GWL_STYLE,WS_OVERLAPPEDWINDOW|WS_VISIBLE);
     SetWindowPlacement(window,&restore);
     SetWindowPos(window,nullptr,0,0,0,0,SWP_FRAMECHANGED|SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER);
   }
   full=!full;
 }
 void key(unsigned v){
   if(modal)return;
   modal=true;
   if(v==VK_INSERT)modify(true);
   if(v==VK_DELETE)modify(false);
   if(v==VK_RETURN)launch();
   if(v==VK_F11)fullscreen();
   if(v==VK_ESCAPE){if(!query.empty()){query.clear();filter();}else if(full)fullscreen();}
   if(v==VK_BACK&&!query.empty()){query.pop_back();filter();}
   if(v==VK_UP&&selected)selected--;
   if(v==VK_DOWN&&selected+1<filtered.size())selected++;
   modal=false;InvalidateRect(window,nullptr,FALSE);
 }
 void pad(){
   if(modal||GetForegroundWindow()!=window)return;
   XINPUT_STATE state{};
   if(XInputGetState(0,&state)!=ERROR_SUCCESS){held=0;return;}
   WORD now=state.Gamepad.wButtons,rising=now&~held;held=now;
   if(rising&XINPUT_GAMEPAD_DPAD_UP)key(VK_UP);
   else if(rising&XINPUT_GAMEPAD_DPAD_DOWN)key(VK_DOWN);
   else if(rising&XINPUT_GAMEPAD_A)key(VK_RETURN);
   else if(rising&XINPUT_GAMEPAD_B)key(VK_ESCAPE);
   else if(rising&XINPUT_GAMEPAD_X)key(VK_INSERT);
 }
 void paint(){
   PAINTSTRUCT ps{};HDC dc=BeginPaint(window,&ps);
   RECT bounds{};GetClientRect(window,&bounds);
   int w=bounds.right,h=bounds.bottom;
   if(w<1||h<1){EndPaint(window,&ps);return;}
   int bw=std::min(1440,w),bh=std::clamp(int(double(h)*bw/w),1,1440);
   if(width!=bw||height!=bh){
     width=bw;height=bh;pixels.resize(size_t(bw)*bh*4);
     postlain::product::render_home(pixels.data(),bw,bh);
     for(size_t i=0;i<pixels.size();i+=4)std::swap(pixels[i],pixels[i+2]);
   }
   BITMAPINFO bitmap{};auto& hdr=bitmap.bmiHeader;
   hdr.biSize=sizeof hdr;hdr.biWidth=bw;hdr.biHeight=-bh;hdr.biPlanes=1;hdr.biBitCount=32;
   SetStretchBltMode(dc,HALFTONE);SetBrushOrgEx(dc,0,0,nullptr);
   StretchDIBits(dc,0,0,w,h,0,0,bw,bh,pixels.data(),&bitmap,DIB_RGB_COLORS,SRCCOPY);
   SetBkMode(dc,TRANSPARENT);
   auto label=[&](std::wstring text,int top,int bottom,int size,bool accent=false,int right=62){
     RECT box{w*6/100,top*h/100,right*w/100,bottom*h/100};
     HFONT font=CreateFontW(-std::max(14,h*size/1000),0,0,0,accent?600:400,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
       OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
     auto old=SelectObject(dc,font);SetTextColor(dc,accent?RGB(255,255,255):RGB(173,199,239));
     DrawTextW(dc,text.c_str(),-1,&box,DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
     SelectObject(dc,old);DeleteObject(font);
   };
   label(L"P O S T L A I N      /      WINDOWS",4,12,25,true);
   label(query.empty()?L"Library     + Add a game":L"Search     "+query,14,21,30);
   label(filtered.empty()?(query.empty()?L"Add your first game":L"No matches"):games[filtered[selected]].stem().wstring(),22,36,74,true);
   size_t first=(selected/6)*6;
   for(size_t i=first;i<std::min(first+6,filtered.size());++i){
     int y=40+int(i-first)*7;
     label((i==selected?L"▶    ":L"      ")+games[filtered[i]].stem().wstring(),y,y+7,34,i==selected);
   }
   label(L"Enter   Play      Insert   Add      Delete   Remove      Type to search      F11   Full screen",88,98,24,false,98);
   EndPaint(window,&ps);
 }
} app;
LRESULT CALLBACK route(HWND window,UINT msg,WPARAM w,LPARAM l){
 switch(msg){
 case WM_CREATE:app.window=window;app.load();return 0;
 case WM_ACTIVATE:if(LOWORD(w)==WA_INACTIVE)KillTimer(window,1);else SetTimer(window,1,60,nullptr);return 0;
 case WM_TIMER:app.pad();return 0;
 case WM_KEYDOWN:if(!(l&(1L<<30))||w==VK_UP||w==VK_DOWN||w==VK_BACK)app.key(unsigned(w));return 0;
 case WM_CHAR:if(w>=32&&w!=127&&app.query.size()<64){app.query+=wchar_t(w);app.filter();InvalidateRect(window,nullptr,FALSE);}return 0;
 case WM_LBUTTONUP:{
    RECT r{};GetClientRect(window,&r);
    int y=HIWORD(l)*100/std::max(1L,r.bottom);
    if(LOWORD(l)>r.right*62/100)return 0;
    if(y>=14&&y<21)app.key(VK_INSERT);
    if(y>=22&&y<36)app.key(VK_RETURN);
    if(y>=40&&y<82){size_t i=(app.selected/6)*6+(y-40)/7;if(i<app.filtered.size()){app.selected=i;InvalidateRect(window,nullptr,FALSE);}}
    return 0;
 }
 case WM_SIZE:InvalidateRect(window,nullptr,FALSE);return 0;
 case WM_PAINT:app.paint();return 0;
 case WM_DESTROY:PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(window,msg,w,l);
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR args,int show){
 if(std::wstring(args)==L"--self-test"){
   app.games={L"C:\\Games\\Alpha.exe",L"C:\\Games\\Beta.exe"};
   app.query=L"alp";app.filter();
   uint8_t inputPkt[34]{1,1,0,0,0,7,0,0,0,5,0x7f,0xff,0x80,0x01,0,0,0,0};
   continuity::ParsedPacket parsedInput{};
   uint8_t handoffPkt[34]{1,2,0,0,0,9,4,'g','a','m','e',0,5,'h','a','l','o','1'};
   continuity::ParsedPacket parsedHandoff{};
   uint8_t badVersion[34]{2,1,0,0,0,1};
   continuity::ParsedPacket parsedBad{};
   bool continuityOk=continuity::parse_packet(inputPkt,sizeof inputPkt,parsedInput)
     &&parsedInput.type==continuity::kTypeInput&&parsedInput.input.sequence==7
     &&parsedInput.input.buttonsMask==5&&parsedInput.input.lx==32767&&parsedInput.input.ly==-32767
     &&continuity::parse_packet(handoffPkt,sizeof handoffPkt,parsedHandoff)
     &&parsedHandoff.type==continuity::kTypeHandoff&&parsedHandoff.handoff.sequence==9
     &&parsedHandoff.handoff.targetType=="game"&&parsedHandoff.handoff.targetId=="halo1"
     &&!continuity::parse_packet(badVersion,sizeof badVersion,parsedBad);
   return continuityOk&&app.filtered.size()==1&&Launcher::supported(app.games[0])&&!Launcher::supported(L"C:\\x.cmd")?0:1;
 }
 SetProcessDPIAware();
 WNDCLASSW cls{};cls.hInstance=instance;cls.lpfnWndProc=route;cls.lpszClassName=L"PostlainLocal";
 cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);
 if(!RegisterClassW(&cls))return 2;
 HWND window=CreateWindowW(cls.lpszClassName,L"POSTLAIN | Windows development",WS_OVERLAPPEDWINDOW,
    CW_USEDEFAULT,CW_USEDEFAULT,1280,760,nullptr,nullptr,instance,nullptr);
 if(!window)return 3;
 ShowWindow(window,show);MSG msg{};
 while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
 return 0;
}
