#include "tle/platform/Application.hpp"
#include "tle/core/Extent2D.hpp"
#include "tle/gameplay/World.hpp"
#include "tle/platform/KeyboardInputAdapter.hpp"
#include <SDL3/SDL.h>
#include <iostream>
#include <memory>
namespace tle::platform{
namespace{
constexpr tle::core::Extent2D kWindowExtent{960U,540U};constexpr SDL_FRect kDemoRectangle{400.0F,220.0F,160.0F,100.0F};constexpr Sint32 kFrameWaitMilliseconds{16};
struct SdlLifetime final{~SdlLifetime(){SDL_Quit();}};
using WindowPtr=std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)>;using RendererPtr=std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)>;
bool RenderFrame(SDL_Renderer*r)noexcept{if(!SDL_SetRenderDrawColor(r,18,24,38,255)||!SDL_RenderClear(r)||!SDL_SetRenderDrawColor(r,104,190,170,255)||!SDL_RenderFillRect(r,&kDemoRectangle))return false;return SDL_RenderPresent(r);}
}
int Application::Run()noexcept{if(!kWindowExtent.IsValid()){std::cerr<<"Invalid window dimensions.\n";return 1;}[[maybe_unused]]const SdlLifetime lifetime{};if(!SDL_Init(SDL_INIT_VIDEO)){std::cerr<<"SDL initialization failed: "<<SDL_GetError()<<'\n';return 1;}WindowPtr window{SDL_CreateWindow("TRACELOOM - TLE game systems",static_cast<int>(kWindowExtent.width),static_cast<int>(kWindowExtent.height),SDL_WINDOW_RESIZABLE),SDL_DestroyWindow};if(!window){std::cerr<<"SDL window creation failed: "<<SDL_GetError()<<'\n';return 2;}RendererPtr renderer{SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer};if(!renderer){std::cerr<<"SDL renderer creation failed: "<<SDL_GetError()<<'\n';return 3;}
 try{gameplay::World world{60,30};gameplay::EntityDescriptor player{};player.position={2,2};player.actor=gameplay::ActorKind::Player;player.canInteract=true;player.collider={true,true,false,1,0xffffffffU};const auto spawned=world.Spawn(player);if(spawned.error!=gameplay::WorldError::None){std::cerr<<"Gameplay world initialization failed.\n";return 5;}KeyboardInputAdapter input{};bool running=true;bool focused=true;while(running){SDL_Event event{};if(SDL_WaitEventTimeout(&event,kFrameWaitMilliseconds)){do{if(event.type==SDL_EVENT_QUIT||event.type==SDL_EVENT_WINDOW_CLOSE_REQUESTED)running=false;else if(event.type==SDL_EVENT_WINDOW_FOCUS_LOST){focused=false;input.Reset();}else if(event.type==SDL_EVENT_WINDOW_FOCUS_GAINED){focused=true;input.Reset();}}while(running&&SDL_PollEvent(&event));}if(running&&focused){const auto polled=input.Poll(world,spawned.id,world.Tick()+1);if(!polled.Succeeded()){std::cerr<<"Keyboard input scheduling failed.\n";return 5;}const auto step=world.Advance();if(!step.Succeeded()){std::cerr<<"Gameplay world tick failed.\n";return 5;}if(!RenderFrame(renderer.get())){std::cerr<<"SDL rendering failed: "<<SDL_GetError()<<'\n';return 4;}}}return 0;}catch(...){std::cerr<<"Application gameplay initialization/runtime failed.\n";return 5;}}
}
