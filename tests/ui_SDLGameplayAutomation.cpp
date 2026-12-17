#include "tle/platform/Application.hpp"
#include <SDL3/SDL_main.h>
#include <SDL3/SDL.h>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>
#include <vector>
#include <string_view>
#include <utility>
#if !defined(_WIN32)
#include <unistd.h>
#endif
namespace {
using namespace std::chrono_literals;
bool PushKey(SDL_Keycode key) { SDL_Event event{}; event.type=SDL_EVENT_KEY_DOWN; event.key.key=key; event.key.repeat=false; return SDL_PushEvent(&event)==1; }
bool PushQuit() { SDL_Event event{}; event.type=SDL_EVENT_QUIT; return SDL_PushEvent(&event)==1; }
void WaitForTick() { std::this_thread::sleep_for(180ms); }
void ConfigureSDL() {
#if defined(_WIN32)
    _putenv_s("SDL_VIDEODRIVER","dummy"); _putenv_s("SDL_AUDIODRIVER","dummy"); _putenv_s("SDL_RENDER_DRIVER","software");
#else
    setenv("SDL_VIDEODRIVER","dummy",1); setenv("SDL_AUDIODRIVER","dummy",1); setenv("SDL_RENDER_DRIVER","software",1);
#endif
}
std::filesystem::path ProfileDirectory() {
    char* raw=SDL_GetPrefPath("HK Labs","TRACELOOM");
    if(raw==nullptr)return {};
    const std::filesystem::path path{raw};
    SDL_free(raw);
    return path;
}
std::uint32_t ProfileCrc32(const std::uint8_t* bytes,std::size_t count) {
    std::uint32_t crc=0xffffffffU;
    for(std::size_t i=0;i<count;++i){
        crc^=bytes[i];
        for(unsigned bit=0;bit<8;++bit)crc=(crc>>1U)^(0xedb88320U&(0U-(crc&1U)));
    }
    return ~crc;
}
template <typename Script> int RunApplicationWithDriver(Script script) {
    std::atomic<bool> eventsAccepted{true};
    std::thread driver([&eventsAccepted,script=std::move(script)] {
        const auto deadline=std::chrono::steady_clock::now()+5s;
        while(SDL_WasInit(SDL_INIT_VIDEO)==0&&std::chrono::steady_clock::now()<deadline)std::this_thread::sleep_for(10ms);
        if(SDL_WasInit(SDL_INIT_VIDEO)==0){eventsAccepted.store(false);return;}
        std::this_thread::sleep_for(250ms);
        const auto send=[&eventsAccepted](SDL_Keycode key){if(!PushKey(key))eventsAccepted.store(false);WaitForTick();};
        script(send,eventsAccepted);
    });
    tle::platform::Application application;
    const int result=application.Run(); driver.join();
    if(result!=0){std::cerr<<"Application exited with code "<<result<<'\n';return 1;}
    if(!eventsAccepted.load()){std::cerr<<"SDL rejected scripted events\n";return 2;}
    return 0;
}
bool ReadProfile(const std::filesystem::path& path,std::array<std::uint8_t,23>& bytes) {
    std::ifstream profile(path,std::ios::binary);
    profile.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
    if(profile.gcount()!=static_cast<std::streamsize>(bytes.size()))return false;
    if(bytes[0]!='T'||bytes[1]!='L'||bytes[2]!='P'||bytes[3]!='R'||bytes[4]!=3)return false;
    const auto expected=static_cast<std::uint32_t>(bytes[19])|
        (static_cast<std::uint32_t>(bytes[20])<<8U)|
        (static_cast<std::uint32_t>(bytes[21])<<16U)|
        (static_cast<std::uint32_t>(bytes[22])<<24U);
    return ProfileCrc32(bytes.data(),19)==expected;
}
int RunProgressionAfterRestart(const std::filesystem::path& path) {
    ConfigureSDL();
    const int result=RunApplicationWithDriver([](const auto& send,auto& accepted){
        send(SDLK_DOWN); send(SDLK_DOWN); send(SDLK_RETURN); // Main menu -> Level Selection.
        send(SDLK_DOWN); send(SDLK_RETURN); // Select unlocked level 2.
        std::this_thread::sleep_for(250ms);
        if(!PushQuit())accepted.store(false);
    });
    if(result!=0)return result;
    std::array<std::uint8_t,23> bytes{};
    if(!ReadProfile(path,bytes)){std::cerr<<"Profile missing/corrupt after process restart\n";return 3;}
    if(bytes[5]<2U||bytes[6]!=1U||(bytes[7]&1U)==0U){std::cerr<<"Restarted progression mismatch: unlocked="<<static_cast<unsigned>(bytes[5])<<", lastLevel="<<static_cast<unsigned>(bytes[6])<<", completedMaskLow="<<static_cast<unsigned>(bytes[7])<<", completedMaskHigh="<<static_cast<unsigned>(bytes[8])<<"\n";return 4;}
    return 0;
}
}
int main(int argc,char** argv) {
    if(argc>1&&std::string_view{argv[1]}=="--phase=progression"){
        ConfigureSDL();
        const auto directory=ProfileDirectory(); if(directory.empty()){std::cerr<<"SDL profile directory is unavailable\n";return 5;}
        return RunProgressionAfterRestart(directory/"profile.bin");
    }
#if defined(_WIN32)
    const auto root=std::filesystem::temp_directory_path()/"traceloom-ui-automation";
    std::filesystem::remove_all(root); _putenv_s("APPDATA",root.string().c_str());
#else
    std::string pattern=(std::filesystem::temp_directory_path()/"traceloom-ui-automation-XXXXXX").string();
    std::vector<char> writable(pattern.begin(),pattern.end()); writable.push_back('\0');
    char* created=mkdtemp(writable.data()); if(created==nullptr){std::cerr<<"Could not create isolated profile directory\n";return 10;}
    const std::filesystem::path root{created}; setenv("XDG_DATA_HOME",root.c_str(),1);
#endif
    std::filesystem::create_directories(root); ConfigureSDL();
    const auto profileDirectory=ProfileDirectory();
    if(profileDirectory.empty()){std::cerr<<"SDL profile directory is unavailable before application run\n";return 10;}
    std::filesystem::create_directories(profileDirectory);
    const int first=RunApplicationWithDriver([](const auto& send,auto& accepted){
        send(SDLK_RETURN); std::this_thread::sleep_for(250ms);
        send(SDLK_R); send(SDLK_D); send(SDLK_D); send(SDLK_D); send(SDLK_S); send(SDLK_R);
        std::this_thread::sleep_for(350ms); send(SDLK_Z); // Undo the first committed Echo.
        send(SDLK_R); send(SDLK_D); send(SDLK_D); send(SDLK_D); send(SDLK_S); send(SDLK_R); // Re-record it.
        std::this_thread::sleep_for(350ms);
        send(SDLK_P); send(SDLK_DOWN); send(SDLK_DOWN); send(SDLK_RETURN); // Save typed TLES v2.
        send(SDLK_ESCAPE);
        send(SDLK_S); // Mutate a different cell while the Echo advances, so Load must restore it.
        send(SDLK_P); send(SDLK_DOWN); send(SDLK_DOWN); send(SDLK_DOWN); send(SDLK_RETURN); // Open Load confirmation.
        send(SDLK_DOWN); send(SDLK_RETURN); // Restore the typed save.
        for(int i=0;i<5;++i)send(SDLK_D);
        for(int i=0;i<2;++i)send(SDLK_S);
        send(SDLK_D); // Cross the divider at the open door's column.
        for(int i=0;i<4;++i)send(SDLK_S);
        for(int i=0;i<6;++i)send(SDLK_D);
        std::this_thread::sleep_for(500ms); if(!PushQuit())accepted.store(false);
    });
    if(first!=0)return 11;
    const auto profilePath=profileDirectory/"profile.bin";
    std::array<std::uint8_t,23> bytes{};
    if(!ReadProfile(profilePath,bytes)){std::cerr<<"Expected valid TLP profile was not written\n";return 12;}
    if(!std::filesystem::exists(profileDirectory/"gameplay-level-1.v2.tles")){std::cerr<<"Typed TLES v2 runtime save was not created\\n";return 15;}
    if((bytes[7]&1U)==0U||bytes[5]<2U){std::cerr<<"First Thread completion/unlock was not persisted\n";return 13;}
    const std::string command="\""+std::filesystem::absolute(argv[0]).string()+"\" --phase=progression";
    const int child=std::system(command.c_str());
    if(child!=0){std::cerr<<"Separate application process failed progression verification; status="<<child<<'\n';return 14;}
    std::cout<<"UI automation passed: typed Echo record -> undo -> re-record -> TLES v2 save/load -> First Thread victory -> persisted unlock -> OS process restart -> Level Selection -> level 2\n";
    return 0;
}
