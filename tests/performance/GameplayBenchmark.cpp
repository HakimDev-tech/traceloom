#include "tle/gameplay/Echo.hpp"
#include "traceloom/LevelCatalog.hpp"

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
    constexpr std::uint64_t ticks=100000;
    tape.finalTick=ticks;
    for(std::uint64_t tick=20;tick<=ticks;tick+=20){
        const auto action=(tick%80U==20U)?EchoAction::MoveEast:
                          (tick%80U==40U)?EchoAction::MoveSouth:
                          (tick%80U==60U)?EchoAction::MoveWest:EchoAction::MoveNorth;
        tape.commands.push_back({{tick,1,static_cast<std::int64_t>(action)}});
    }
    for(std::size_t i=0;i<kMaxEchoes;++i){
        // Keep the benchmark loop in an unobstructed 2x2 area. Returning to
        // the player spawn would correctly be rejected by the authoritative World.
        if(!echoes.Spawn(world,tape,Cell{3,2}).Succeeded()){std::cerr<<"Echo spawn failed\n";return 2;}
    }
    const auto begin=std::chrono::steady_clock::now();
    for(std::uint64_t i=0;i<ticks;++i){
        const auto error=echoes.Advance(world);
        if(error!=WorldError::None){std::cerr<<"Simulation error at tick "<<(world.Tick()+1)<<" (WorldError "<<static_cast<unsigned>(error)<<")\n";return 3;}
    }
    const auto elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count();
    std::cout<<"TRACELOOM gameplay benchmark\n";
    std::cout<<"scenario: campaign level 3, 4 Echoes, 5000 replay commands each, 100000 World ticks\n";
    std::cout<<"elapsed_seconds: "<<elapsed<<"\n";
    std::cout<<"ticks_per_second: "<<static_cast<double>(ticks)/elapsed<<"\n";
    std::cout<<"microseconds_per_tick: "<<elapsed*1000000.0/static_cast<double>(ticks)<<"\n";
    return 0;
}
