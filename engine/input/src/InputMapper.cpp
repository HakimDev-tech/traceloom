#include "tle/input/InputMapper.hpp"
#include <algorithm>
#include <limits>
#include <utility>
namespace tle::input{
InputError InputMapper::SetMappings(std::span<const Mapping>mappings){if(mappings.size()>kActionCount)return InputError::MappingLimit;std::array<PhysicalKey,kActionCount>next{};std::array<bool,kActionCount>used{};for(const auto&m:mappings){const auto a=static_cast<std::size_t>(m.action);if(m.key==PhysicalKey::Unknown||static_cast<std::uint16_t>(m.key)>static_cast<std::uint16_t>(PhysicalKey::E)||a>=kActionCount)return InputError::InvalidMapping;if(used[a])return InputError::DuplicateAction;if(std::find(next.begin(),next.end(),m.key)!=next.end())return InputError::DuplicateKey;used[a]=true;next[a]=m.key;}keys_=next;previous_.fill(false);configured_=true;return InputError::None;}
InputFrame InputMapper::Update(std::span<const PhysicalKey>down)noexcept{InputFrame f{};if(!configured_)return f;for(std::size_t i=0;i<kActionCount;++i){f.held[i]=keys_[i]!=PhysicalKey::Unknown&&std::find(down.begin(),down.end(),keys_[i])!=down.end();f.pressed[i]=f.held[i]&&!previous_[i];f.released[i]=!f.held[i]&&previous_[i];}previous_=f.held;return f;}
InputCommandsResult InputMapper::Commands(const InputFrame&f,gameplay::EntityId actor,std::uint64_t tick,std::uint64_t order)const{std::vector<gameplay::GameplayCommand>out;std::size_t count=0;for(const bool pressed:f.pressed)if(pressed)++count;if(count>0&&order>std::numeric_limits<std::uint64_t>::max()-(count-1))return{InputError::OrderOverflow,{}};constexpr Action actions[]{Action::MoveNorth,Action::MoveEast,Action::MoveSouth,Action::MoveWest};constexpr gameplay::Direction dirs[]{gameplay::Direction::North,gameplay::Direction::East,gameplay::Direction::South,gameplay::Direction::West};for(std::size_t i=0;i<4;++i)if(f.WasPressed(actions[i]))out.push_back({tick,order++,gameplay::CommandKind::Move,actor,{},dirs[i]});if(f.WasPressed(Action::Interact))out.push_back({tick,order,gameplay::CommandKind::Interact,actor,{},gameplay::Direction::North});return{InputError::None,std::move(out)};}
QueueCommandsResult QueueCommandsAtomically(gameplay::World& world,std::span<const gameplay::GameplayCommand>commands){
    if(commands.empty())return{};
    // Stage against a copy so rollback remains valid even when invoked from a
    // system callback (Restore is intentionally forbidden during an active tick).
    gameplay::World candidate=world;
    QueueCommandsResult result{};
    for(const auto&command:commands){
        const auto error=candidate.Queue(command);
        if(error!=gameplay::WorldError::None){result.error=error;result.queued=0;return result;}
        ++result.queued;
    }
    world=std::move(candidate);
    return result;
}
void InputMapper::Reset()noexcept{previous_.fill(false);}
}
