#include "tle/gameplay/Echo.hpp"
#include "traceloom/content/LevelCatalog.hpp"

#include <chrono>
#include <cstdint>
#include <iostream>
#include <utility>

int main() {
    using namespace tle::gameplay;
    const auto& level=traceloom::content::Campaign().back();
    auto initialized=InitializeLevel(level.data);
    if(!initialized.Succeeded()){std::cerr<<"Level initialization failed\n";return 1;}
    auto world=std::move(initialized.world);
    EchoSystem echoes;
    tle::recording::RecordingData tape{};
    tape.initialState=tle::simulation::SimulationState{0,0};
    tape.finalTick=64;
    for(std::uint64_t tick=1;tick<=64;++tick){
        const auto action=(tick%4U==1U)?EchoAction::MoveEast:
                          (tick%4U==2U)?EchoAction::MoveSouth:
                          (tick%4U==3U)?EchoAction::MoveWest:EchoAction::MoveNorth;
        tape.commands.push_back({{tick,1,static_cast<std::int64_t>(action)}});
    }
    for(std::size_t i=0;i<kMaxEchoes;++i){
        if(!echoes.Spawn(world,tape,level.playerStart).Succeeded()){std::cerr<<"Echo spawn failed\n";return 2;}
    }
    constexpr std::uint64_t ticks=100000;
    const auto begin=std::chrono::steady_clock::now();
    for(std::uint64_t i=0;i<ticks;++i){
        if(echoes.Advance(world)!=WorldError::None){std::cerr<<"Simulation error\n";return 3;}
    }
    const auto elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count();
    std::cout<<"TRACELOOM gameplay benchmark\n";
    std::cout<<"scenario: campaign level 3, 4 Echoes, 100000 World ticks\n";
    std::cout<<"elapsed_seconds: "<<elapsed<<"\n";
    std::cout<<"ticks_per_second: "<<static_cast<double>(ticks)/elapsed<<"\n";
    std::cout<<"microseconds_per_tick: "<<elapsed*1000000.0/static_cast<double>(ticks)<<"\n";
    return 0;
}
