#include "tle/simulation/Simulation.hpp"
#include <gtest/gtest.h>
#include <cstdint>
#include <limits>
namespace tle::simulation {
namespace {
TEST(Simulation, InitialState) {
    Simulation sim{};
    EXPECT_EQ(sim.GetState().GetTick(), 0U);
    EXPECT_EQ(sim.GetState().GetValue(), 0);
    EXPECT_EQ(sim.PendingCommandCount(), 0U);
    const Simulation initial{SimulationState{42}};
    EXPECT_EQ(initial.GetState().GetValue(), 42);
}
TEST(Simulation, EmptyAdvanceIsOneLogicalTick) {
    Simulation sim{};
    auto result=sim.Advance();
    EXPECT_TRUE(result.Succeeded());
    EXPECT_EQ(result.completedTick, 1U);
    EXPECT_EQ(result.appliedCommands, 0U);
}
TEST(Simulation, RepeatedTicks) {
    Simulation sim{};
    for(Tick t=1;t<=1000;++t) { auto r=sim.Advance(); ASSERT_TRUE(r.Succeeded()); EXPECT_EQ(r.completedTick,t); }
}
TEST(Simulation, CommandsExecuteAtTargetTick) {
    Simulation sim{};
    ASSERT_EQ(sim.Schedule({3,0,5}),SimulationError::None);
    EXPECT_EQ(sim.Advance().completedTick,1U); EXPECT_EQ(sim.GetState().GetValue(),0);
    EXPECT_EQ(sim.Advance().completedTick,2U); EXPECT_EQ(sim.GetState().GetValue(),0);
    auto r=sim.Advance(); EXPECT_TRUE(r.Succeeded()); EXPECT_EQ(r.appliedCommands,1U);
    EXPECT_EQ(sim.GetState().GetValue(),5); EXPECT_EQ(sim.PendingCommandCount(),0U);
}
TEST(Simulation, SameTickCommandsUseOrderKey) {
    Simulation sim{};
    ASSERT_EQ(sim.Schedule({1,30,8}),SimulationError::None);
    ASSERT_EQ(sim.Schedule({1,10,3}),SimulationError::None);
    ASSERT_EQ(sim.Schedule({1,20,-2}),SimulationError::None);
    auto r=sim.Advance(); EXPECT_TRUE(r.Succeeded()); EXPECT_EQ(r.appliedCommands,3U);
    EXPECT_EQ(sim.GetState().GetValue(),9);
}
TEST(Simulation, SchedulingInsertionOrderDoesNotAffectResults) {
    Simulation a{},b{};
    ASSERT_EQ(a.Schedule({1,5,7}),SimulationError::None); ASSERT_EQ(a.Schedule({1,1,-4}),SimulationError::None); ASSERT_EQ(a.Schedule({1,3,10}),SimulationError::None);
    ASSERT_EQ(b.Schedule({1,3,10}),SimulationError::None); ASSERT_EQ(b.Schedule({1,5,7}),SimulationError::None); ASSERT_EQ(b.Schedule({1,1,-4}),SimulationError::None);
    ASSERT_TRUE(a.Advance().Succeeded()); ASSERT_TRUE(b.Advance().Succeeded()); EXPECT_EQ(a.GetState(),b.GetState());
}
TEST(Simulation, RejectsLateAndCurrentCommands) {
    Simulation sim{};
    EXPECT_EQ(sim.Schedule({0,1,1}),SimulationError::CommandTargetsCurrentOrPastTick);
    ASSERT_TRUE(sim.Advance().Succeeded());
    EXPECT_EQ(sim.Schedule({1,1,1}),SimulationError::CommandTargetsCurrentOrPastTick);
    EXPECT_EQ(sim.PendingCommandCount(),0U);
}
TEST(Simulation, RejectsZeroDeltaAndDuplicateOrderKeys) {
    Simulation sim{};
    EXPECT_EQ(sim.Schedule({1,0,0}),SimulationError::ZeroDeltaCommand);
    ASSERT_EQ(sim.Schedule({2,4,1}),SimulationError::None);
    EXPECT_EQ(sim.Schedule({2,4,99}),SimulationError::DuplicateCommandOrder);
    EXPECT_EQ(sim.PendingCommandCount(),1U);
}
TEST(Simulation, OrderKeyMayRepeatOnDifferentTicks) {
    Simulation sim{};
    ASSERT_EQ(sim.Schedule({1,7,2}),SimulationError::None); ASSERT_EQ(sim.Schedule({2,7,3}),SimulationError::None);
    ASSERT_TRUE(sim.Advance().Succeeded()); EXPECT_EQ(sim.GetState().GetValue(),2);
    ASSERT_TRUE(sim.Advance().Succeeded()); EXPECT_EQ(sim.GetState().GetValue(),5);
}
TEST(Simulation, CancelOnlyMatchingQueuedCommand) {
    Simulation sim{};
    ASSERT_EQ(sim.Schedule({2,1,5}),SimulationError::None); ASSERT_EQ(sim.Schedule({2,2,6}),SimulationError::None);
    EXPECT_EQ(sim.Cancel(2,1),SimulationError::None); EXPECT_EQ(sim.Cancel(2,1),SimulationError::CommandNotFound);
    ASSERT_EQ(sim.PendingCommandCount(),1U); ASSERT_TRUE(sim.Advance().Succeeded()); ASSERT_TRUE(sim.Advance().Succeeded());
    EXPECT_EQ(sim.GetState().GetValue(),6);
}
TEST(Simulation, FutureCommandsRemainPendingUntilDue) {
    Simulation sim{}; ASSERT_EQ(sim.Schedule({4,1,12}),SimulationError::None);
    ASSERT_TRUE(sim.Advance().Succeeded()); ASSERT_TRUE(sim.Advance().Succeeded()); ASSERT_TRUE(sim.Advance().Succeeded());
    EXPECT_EQ(sim.PendingCommandCount(),1U); ASSERT_TRUE(sim.Advance().Succeeded());
    EXPECT_EQ(sim.GetState().GetValue(),12); EXPECT_EQ(sim.PendingCommandCount(),0U);
}
TEST(Simulation, PositiveOverflowIsAtomicAndQueueRemains) {
    Simulation sim{SimulationState{std::numeric_limits<std::int64_t>::max()}};
    ASSERT_EQ(sim.Schedule({1,1,1}),SimulationError::None); const auto before=sim.GetState();
    auto r=sim.Advance(); EXPECT_EQ(r.error,SimulationError::ValueOverflow); EXPECT_EQ(r.completedTick,before.GetTick());
    EXPECT_EQ(r.appliedCommands,0U); EXPECT_EQ(sim.GetState(),before); EXPECT_EQ(sim.PendingCommandCount(),1U);
}
TEST(Simulation, NegativeOverflowIsAtomic) {
    Simulation sim{SimulationState{std::numeric_limits<std::int64_t>::min()}};
    ASSERT_EQ(sim.Schedule({1,1,-1}),SimulationError::None); const auto before=sim.GetState();
    EXPECT_EQ(sim.Advance().error,SimulationError::ValueOverflow); EXPECT_EQ(sim.GetState(),before); EXPECT_EQ(sim.PendingCommandCount(),1U);
}
TEST(Simulation, LaterOverflowRollsBackEarlierCommands) {
    Simulation sim{SimulationState{std::numeric_limits<std::int64_t>::max()-1}};
    ASSERT_EQ(sim.Schedule({1,1,1}),SimulationError::None); ASSERT_EQ(sim.Schedule({1,2,1}),SimulationError::None);
    const auto before=sim.GetState(); EXPECT_EQ(sim.Advance().error,SimulationError::ValueOverflow);
    EXPECT_EQ(sim.GetState(),before); EXPECT_EQ(sim.PendingCommandCount(),2U);
}
TEST(Simulation, CancelAndRetryCanRecoverFailedBatch) {
    Simulation sim{SimulationState{std::numeric_limits<std::int64_t>::max()-1}};
    ASSERT_EQ(sim.Schedule({1,1,1}),SimulationError::None); ASSERT_EQ(sim.Schedule({1,2,1}),SimulationError::None);
    EXPECT_EQ(sim.Advance().error,SimulationError::ValueOverflow); ASSERT_EQ(sim.Cancel(1,2),SimulationError::None);
    auto r=sim.Advance(); EXPECT_TRUE(r.Succeeded()); EXPECT_EQ(sim.GetState().GetTick(),1U);
    EXPECT_EQ(sim.GetState().GetValue(),std::numeric_limits<std::int64_t>::max());
}
TEST(Simulation, TickMaximumDoesNotWrap) {
    Simulation sim{SimulationState{kMaxTick,0}}; const auto before=sim.GetState();
    auto r=sim.Advance(); EXPECT_EQ(r.error,SimulationError::TickOverflow); EXPECT_EQ(r.completedTick,kMaxTick);
    EXPECT_EQ(sim.GetState(),before); EXPECT_EQ(sim.PendingCommandCount(),0U);
}
TEST(Simulation, LongIndependentRunsAreDeterministic) {
    Simulation a{SimulationState{123}},b{SimulationState{123}};
    for(Tick tick=1;tick<=10000;++tick) {
        const std::int64_t delta=(tick%7U==0U)?-3:2; const std::uint64_t order=tick%5U;
        ASSERT_EQ(a.Schedule({tick,order,delta}),SimulationError::None); ASSERT_EQ(b.Schedule({tick,order,delta}),SimulationError::None);
        const auto ar=a.Advance(),br=b.Advance(); ASSERT_TRUE(ar.Succeeded()); ASSERT_TRUE(br.Succeeded());
        EXPECT_EQ(ar,br); EXPECT_EQ(a.GetState(),b.GetState());
    }
}
TEST(Simulation, CommandPermutationProducesSameState) {
    const ValueDeltaCommand cs[]{{1,3,20},{1,2,-7},{1,1,4},{1,4,1}};
    Simulation a{},b{}; for(const auto& c:cs) ASSERT_EQ(a.Schedule(c),SimulationError::None);
    ASSERT_TRUE(a.Advance().Succeeded());
    ASSERT_EQ(b.Schedule(cs[2]),SimulationError::None); ASSERT_EQ(b.Schedule(cs[0]),SimulationError::None);
    ASSERT_EQ(b.Schedule(cs[3]),SimulationError::None); ASSERT_EQ(b.Schedule(cs[1]),SimulationError::None);
    ASSERT_TRUE(b.Advance().Succeeded()); EXPECT_EQ(a.GetState(),b.GetState());
}
TEST(Simulation, StateEqualityComparesTickAndValue) {
    EXPECT_EQ(SimulationState{10},SimulationState{10}); Simulation sim{}; ASSERT_TRUE(sim.Advance().Succeeded());
    EXPECT_NE(SimulationState{10},sim.GetState());
}
} // namespace
} // namespace tle::simulation
