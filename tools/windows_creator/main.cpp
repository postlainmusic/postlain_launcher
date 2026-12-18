#include "wave.hpp"
#include <fstream>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <sstream>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#pragma comment(lib,"Comdlg32.lib")
#pragma comment(lib,"User32.lib")
#endif
static std::string report(const std::filesystem::path& path){
    std::ifstream input(path,std::ios::binary);
    const auto a=postlain::creator::analyze(input);
    std::ostringstream out;
    out<<std::fixed<<std::setprecision(2);
    out<<a.rate<<" Hz   /   "<<a.bits<<" bit   /   "<<a.channels.size()<<" channels   /   "<<double(a.frames)/a.rate<<" s\n";
    auto db=[](double v){return 20*std::log10(v);};
    unsigned index=0;
    for(const auto& c:a.channels){
        out<<"\nCH "<<++index<<"   Peak "<<db(c.peak)<<" dBFS   RMS "<<db(c.rms(a.frames))<<" dBFS\n"
           <<"DC "<<100*c.dc(a.frames)<<"%   Full scale "<<c.rails<<" samples   Longest run "<<c.longest<<"\n";
        if(c.peak==0)out<<"Silent channel. Check the source routing.\n";
        if(c.longest>=3)out<<"Inspect consecutive full-scale samples for possible clipping.\n";
        if(std::abs(c.dc(a.frames))>.01)out<<"Review the DC offset before mastering.\n";
    }
    if(a.stereoMeasured){
        out<<"\nStereo correlation "<<a.correlation<<"\n";
        if(a.correlation<-.5)out<<"Check the mono mix for cancellation.\n";
    }
    out<<"\nSample measurements only. No true peak or LUFS measurement.\nNo changes made to the file.";
    return out.str();
}
#ifdef _WIN32
int WINAPI wWinMain(HINSTANCE,HINSTANCE,LPWSTR,int){
    wchar_t path[32768]{};
    OPENFILENAMEW pick{sizeof(OPENFILENAMEW)};
    pick.lpstrFile=path;pick.nMaxFile=32768;pick.lpstrFilter=L"WAV audio\0*.wav\0\0";
    pick.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR|OFN_DONTADDTORECENT;
    if(!GetOpenFileNameW(&pick))return 0;
    try{MessageBoxA(nullptr,report(path).c_str(),"POSTLAIN Creator | WAV",MB_OK);return 0;}
    catch(const std::exception& e){MessageBoxA(nullptr,e.what(),"POSTLAIN Creator",MB_ICONWARNING);return 1;}
}
#else
int main(int argc,char** argv){
    if(argc!=2)return 2;
    try{std::cout<<report(argv[1])<<'\n';return 0;}
    catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
#endif
