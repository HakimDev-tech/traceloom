#include "tle/recording/Recording.hpp"
#include "tle/recording/Replay.hpp"
#include <gtest/gtest.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
#include <limits>

namespace tle::recording {
namespace {
RecordingData MakeRecording() {
    RecordingData r{};
    r.initialState=simulation::SimulationState{7,10};r.finalTick=11;
    r.commands={RecordedCommand{{9,4,3}},RecordedCommand{{8,2,-2}},RecordedCommand{{11,1,5}},RecordedCommand{{9,1,7}}};
    std::sort(r.commands.begin(),r.commands.end(),[](const auto& a,const auto& b){
        return a.command.targetTick!=b.command.targetTick?a.command.targetTick<b.command.targetTick:a.command.order<b.command.order;
    });
    return r;
}
std::uint32_t TestCrc(const std::vector<std::uint8_t>& b) {
    std::uint32_t crc=0xffffffffU;
    for(auto byte:b){crc^=byte;for(int i=0;i<8;++i)crc=(crc>>1U)^(0xedb88320U&(0U-(crc&1U)));}
    return ~crc;
}
void RewriteCrc(std::vector<std::uint8_t>& bytes) {
    const auto crc=TestCrc(std::vector<std::uint8_t>(bytes.begin(),bytes.end()-4));
    for(unsigned i=0;i<4;++i)bytes[bytes.size()-4+i]=static_cast<std::uint8_t>(crc>>(8U*i));
}
TEST(RecordingValidation, ValidCanonicalData){EXPECT_EQ(Validate(MakeRecording()),RecordingError::None);}
TEST(Session, CapturesInitialStateAndLifecycle){
    RecordingSession s;EXPECT_EQ(s.Record({1,1,2},0),RecordingError::InvalidState);
    EXPECT_EQ(s.Finalize(0),RecordingError::InvalidState);
    EXPECT_EQ(s.Start({5,42}),RecordingError::None);EXPECT_EQ(s.GetState(),SessionState::Recording);
    EXPECT_EQ(s.CommandCount(),0U);EXPECT_EQ(s.GetRecording(),nullptr);EXPECT_EQ(s.Start({}),RecordingError::InvalidState);
}
TEST(Session, RecordsAndCanonicalizesCommands){
    RecordingSession s;ASSERT_EQ(s.Start({2,0}),RecordingError::None);
    ASSERT_EQ(s.Record({5,9,1},2),RecordingError::None);ASSERT_EQ(s.Record({4,3,-2},2),RecordingError::None);
    ASSERT_EQ(s.Record({5,1,7},2),RecordingError::None);ASSERT_EQ(s.Finalize(6),RecordingError::None);
    const auto* r=s.GetRecording();ASSERT_NE(r,nullptr);ASSERT_EQ(r->commands.size(),3U);
    EXPECT_EQ(r->commands[0].command.targetTick,4U);EXPECT_EQ(r->commands[1].command.order,1U);EXPECT_EQ(r->commands[2].command.order,9U);
}
TEST(Session, RejectsInvalidAndDuplicateCommands){
    RecordingSession s;ASSERT_EQ(s.Start({3,0}),RecordingError::None);
    EXPECT_EQ(s.Record({3,1,1},3),RecordingError::InvalidCommand);EXPECT_EQ(s.Record({4,1,0},3),RecordingError::InvalidCommand);
    EXPECT_EQ(s.Record({kMaxTickSpan+4,1,1},3),RecordingError::InvalidCommand);
    ASSERT_EQ(s.Record({4,1,2},3),RecordingError::None);EXPECT_EQ(s.Record({4,1,8},3),RecordingError::DuplicateOrder);
}
TEST(Session, InvalidFinalizationMarksFailedAndPreventsAccess){
    RecordingSession s;ASSERT_EQ(s.Start({0,0}),RecordingError::None);ASSERT_EQ(s.Record({5,1,2},0),RecordingError::None);
    EXPECT_EQ(s.Finalize(4),RecordingError::InvalidCommand);EXPECT_EQ(s.GetState(),SessionState::Failed);
    EXPECT_EQ(s.GetRecording(),nullptr);EXPECT_EQ(s.Record({3,2,1},0),RecordingError::InvalidState);
}
TEST(Session, AllowsEmptyRecordingAndRejectsTickRegression){
    RecordingSession empty;ASSERT_EQ(empty.Start({9,-4}),RecordingError::None);EXPECT_EQ(empty.Finalize(9),RecordingError::None);
    ASSERT_NE(empty.GetRecording(),nullptr);EXPECT_TRUE(empty.GetRecording()->commands.empty());
    RecordingSession bad;ASSERT_EQ(bad.Start({5,0}),RecordingError::None);EXPECT_EQ(bad.Finalize(4),RecordingError::InvalidTick);
    EXPECT_EQ(bad.GetState(),SessionState::Failed);
}
TEST(Validation, RejectsBadTickSpanCommandAndFinalTick){
    auto r=MakeRecording();r.commands[0].command.targetTick=7;EXPECT_EQ(Validate(r),RecordingError::InvalidCommand);
    r=MakeRecording();r.commands[0].command.targetTick=r.initialState.GetTick()+kMaxTickSpan+1;
    EXPECT_EQ(Validate(r),RecordingError::InvalidCommand);
    r=MakeRecording();r.finalTick=r.initialState.GetTick()+kMaxTickSpan+1;EXPECT_EQ(Validate(r),RecordingError::InvalidTick);
}
TEST(Validation, RejectsDuplicateKeysAndUnsortedCommands){
    auto r=MakeRecording();r.commands[2].command.order=r.commands[1].command.order;EXPECT_EQ(Validate(r),RecordingError::DuplicateOrder);
    r=MakeRecording();std::swap(r.commands[0],r.commands[1]);EXPECT_EQ(Validate(r),RecordingError::InvalidRecording);
}
TEST(Validation, EnforcesCountLimit){RecordingData r{};r.finalTick=1;r.commands.resize(kMaxCommands+1);EXPECT_EQ(Validate(r),RecordingError::ResourceLimit);}
TEST(Codec, RoundTripAndDeterministicBytes){
    const auto r=MakeRecording();std::vector<std::uint8_t> a,b;RecordingData out{};
    ASSERT_EQ(Serialize(r,a),RecordingError::None);ASSERT_EQ(Serialize(r,b),RecordingError::None);EXPECT_EQ(a,b);
    ASSERT_EQ(Deserialize(a,out),RecordingError::None);EXPECT_EQ(out,r);
}
TEST(Codec, EmptyRecordingRoundTrips){RecordingData r{};std::vector<std::uint8_t> b;RecordingData out{};
    ASSERT_EQ(Serialize(r,b),RecordingError::None);EXPECT_EQ(Deserialize(b,out),RecordingError::None);EXPECT_EQ(out,r);}
TEST(Codec, MaxCommandCountRoundTrips){
    RecordingData r{};r.finalTick=1;r.commands.reserve(kMaxCommands);
    for(std::uint32_t i=0;i<kMaxCommands;++i)r.commands.push_back({{1,i,1}});
    std::vector<std::uint8_t> bytes;RecordingData decoded{};
    ASSERT_EQ(Serialize(r,bytes),RecordingError::None);EXPECT_LT(bytes.size(),kMaxFileSize);
    ASSERT_EQ(Deserialize(bytes,decoded),RecordingError::None);EXPECT_EQ(decoded.commands.size(),kMaxCommands);
}
TEST(Codec, RejectsMagicAndShortHeader){
    auto r=MakeRecording();std::vector<std::uint8_t> bytes;ASSERT_EQ(Serialize(r,bytes),RecordingError::None);
    bytes[0]='X';EXPECT_EQ(Deserialize(bytes,r),RecordingError::InvalidFile);
    bytes.resize(12);EXPECT_EQ(Deserialize(bytes,r),RecordingError::Truncated);
}
TEST(Codec, TruncatedPayloadAndExtraBytes){
    std::vector<std::uint8_t> bytes;ASSERT_EQ(Serialize(MakeRecording(),bytes),RecordingError::None);
    auto shortData=bytes;shortData.pop_back();RecordingData out{};EXPECT_EQ(Deserialize(shortData,out),RecordingError::Truncated);
    bytes.push_back(0);EXPECT_EQ(Deserialize(bytes,out),RecordingError::InvalidFile);
}
TEST(Codec, ChecksumFailure){
    std::vector<std::uint8_t> bytes;ASSERT_EQ(Serialize(MakeRecording(),bytes),RecordingError::None);
    bytes[20]^=0x40;RecordingData out{};EXPECT_EQ(Deserialize(bytes,out),RecordingError::IntegrityFailure);
}
TEST(Codec, RejectsUnsupportedVersionAndSchema){
    std::vector<std::uint8_t> bytes;ASSERT_EQ(Serialize(MakeRecording(),bytes),RecordingError::None);RecordingData out{};
    bytes[4]=2;RewriteCrc(bytes);EXPECT_EQ(Deserialize(bytes,out),RecordingError::UnsupportedVersion);
    bytes[4]=1;bytes[6]=2;RewriteCrc(bytes);EXPECT_EQ(Deserialize(bytes,out),RecordingError::UnsupportedSchema);
}
TEST(Codec, RejectsUnknownCommandIdAndInvalidPayload){
    std::vector<std::uint8_t> bytes;ASSERT_EQ(Serialize(MakeRecording(),bytes),RecordingError::None);RecordingData out{};
    bytes[36+16]=2;RewriteCrc(bytes);EXPECT_EQ(Deserialize(bytes,out),RecordingError::UnsupportedCommand);
    ASSERT_EQ(Serialize(MakeRecording(),bytes),RecordingError::None);
    for(unsigned i=0;i<8;++i)bytes[36+20+i]=0;
    RewriteCrc(bytes);EXPECT_EQ(Deserialize(bytes,out),RecordingError::InvalidCommand);
}
TEST(Codec, FailedDecodeDoesNotMutateDestination){
    RecordingData dest=MakeRecording();std::vector<std::uint8_t> bytes;ASSERT_EQ(Serialize(MakeRecording(),bytes),RecordingError::None);
    bytes[10]^=1;EXPECT_EQ(Deserialize(bytes,dest),RecordingError::IntegrityFailure);EXPECT_EQ(dest,MakeRecording());
}
TEST(Codec, FileSizeLimitBeforeParse){std::vector<std::uint8_t> bytes(kMaxFileSize+1);RecordingData out{};EXPECT_EQ(Deserialize(bytes,out),RecordingError::ResourceLimit);}
TEST(File, SaveLoadRoundTrip){
    const auto path=std::filesystem::temp_directory_path()/"traceloom_recording_test.tler";const auto r=MakeRecording();RecordingData loaded{};
    ASSERT_EQ(SaveFile(r,path),RecordingError::None);EXPECT_EQ(LoadFile(path,loaded),RecordingError::None);EXPECT_EQ(loaded,r);
    std::error_code ec;std::filesystem::remove(path,ec);
}
TEST(File, ReplacesExistingRecordingFile) {
    const auto path = std::filesystem::temp_directory_path() / "traceloom_recording_replace.tler";
    auto first = MakeRecording(); ASSERT_EQ(SaveFile(first, path), RecordingError::None);
    auto second = first; second.initialState = simulation::SimulationState{7, 99};
    ASSERT_EQ(SaveFile(second, path), RecordingError::None);
    RecordingData loaded{}; ASSERT_EQ(LoadFile(path, loaded), RecordingError::None); EXPECT_EQ(loaded, second);
    std::error_code ec; std::filesystem::remove(path, ec);
}
TEST(File, FailedReplacementPreservesDirectoryTarget) {
    const auto path = std::filesystem::temp_directory_path() / "traceloom_recording_failure_target";
    std::error_code ec; std::filesystem::remove_all(path, ec); ASSERT_TRUE(std::filesystem::create_directory(path));
    const auto sentinel = path / "sentinel"; { std::ofstream file(sentinel); file << "keep"; }
    EXPECT_EQ(SaveFile(MakeRecording(), path), RecordingError::FileIo); EXPECT_TRUE(std::filesystem::is_directory(path));
    std::ifstream file(sentinel); std::string value; file >> value; EXPECT_EQ(value, "keep");
    std::filesystem::remove_all(path, ec);
}
TEST(File, OversizedFileIsRejectedBeforeParsing) {
    const auto path = std::filesystem::temp_directory_path() / "traceloom_recording_oversize.tler";
    std::vector<std::uint8_t> oversized(kMaxFileSize + 1U);
    { std::ofstream file(path, std::ios::binary); ASSERT_TRUE(file); file.write(reinterpret_cast<const char*>(oversized.data()), static_cast<std::streamsize>(oversized.size())); ASSERT_TRUE(file); }
    RecordingData output = MakeRecording();
    EXPECT_EQ(LoadFile(path, output), RecordingError::ResourceLimit);
    std::error_code ec; std::filesystem::remove(path, ec);
}
TEST(File, MissingFileError){RecordingData out{};EXPECT_EQ(LoadFile(std::filesystem::temp_directory_path()/"tle_missing_recording.tler",out),RecordingError::FileIo);}
TEST(Replay, InitializesFromCapturedState){
    Replay p;ASSERT_EQ(p.Start(MakeRecording()),ReplayError::None);const auto st=p.GetStatus();
    EXPECT_EQ(st.state,ReplayState::Running);EXPECT_EQ(st.initialTick,7U);EXPECT_EQ(st.currentTick,7U);
    EXPECT_EQ(st.commandCursor,0U);EXPECT_EQ(st.commandCount,4U);EXPECT_EQ(p.GetSimulationState().GetValue(),10);
}
TEST(Replay, StepsTickwiseAndFinishesOnFinalTick){
    Replay p;ASSERT_EQ(p.Start(MakeRecording()),ReplayError::None);auto a=p.Advance();ASSERT_TRUE(a.Succeeded());
    EXPECT_EQ(a.simulationResult.completedTick,8U);EXPECT_EQ(p.GetSimulationState().GetValue(),8);EXPECT_EQ(p.GetStatus().commandCursor,1U);
    a=p.Advance();ASSERT_TRUE(a.Succeeded());EXPECT_EQ(p.GetSimulationState().GetValue(),18);EXPECT_EQ(p.GetStatus().commandCursor,3U);
    a=p.Advance();ASSERT_TRUE(a.Succeeded());EXPECT_EQ(p.GetSimulationState().GetValue(),18);
    a=p.Advance();ASSERT_TRUE(a.Succeeded());EXPECT_EQ(p.GetSimulationState().GetValue(),23);
    EXPECT_EQ(p.GetStatus().state,ReplayState::Completed);EXPECT_EQ(p.GetStatus().commandCursor,4U);
    EXPECT_EQ(p.Advance().error,ReplayError::InvalidState);
}
TEST(Replay, SameTickOrderAppliedExactlyOnce){
    Replay p;auto r=MakeRecording();r.finalTick=9;r.commands.erase(r.commands.begin()+3);ASSERT_EQ(p.Start(r),ReplayError::None);
    ASSERT_TRUE(p.Advance().Succeeded());ASSERT_TRUE(p.Advance().Succeeded());
    EXPECT_EQ(p.GetSimulationState().GetValue(),18);EXPECT_EQ(p.GetStatus().commandCursor,3U);
}
TEST(Replay, EmptyRecordingCompletesAtStart){
    Replay p;RecordingData r{};EXPECT_EQ(p.Start(r),ReplayError::None);EXPECT_EQ(p.GetStatus().state,ReplayState::Completed);
    EXPECT_EQ(p.Advance().error,ReplayError::InvalidState);
}
TEST(Replay, StopResetRestart){
    Replay p;ASSERT_EQ(p.Start(MakeRecording()),ReplayError::None);ASSERT_TRUE(p.Advance().Succeeded());
    EXPECT_EQ(p.Stop(),ReplayError::None);EXPECT_EQ(p.GetStatus().state,ReplayState::Stopped);
    EXPECT_EQ(p.Advance().error,ReplayError::InvalidState);ASSERT_EQ(p.Reset(),ReplayError::None);
    EXPECT_EQ(p.GetStatus().currentTick,7U);EXPECT_EQ(p.GetStatus().commandCursor,0U);EXPECT_EQ(p.GetStatus().state,ReplayState::Running);
}
TEST(Replay, StartWhileRunningRejected){Replay p;ASSERT_EQ(p.Start(MakeRecording()),ReplayError::None);EXPECT_EQ(p.Start(MakeRecording()),ReplayError::InvalidState);}
TEST(Replay, InvalidRecordingRejected){Replay p;auto r=MakeRecording();r.commands[0].command.delta=0;EXPECT_EQ(p.Start(r),ReplayError::InvalidRecording);EXPECT_EQ(p.GetStatus().state,ReplayState::Failed);}
TEST(Codec, RejectsSerializedNonCanonicalCommandOrder){
    std::vector<std::uint8_t> bytes;ASSERT_EQ(Serialize(MakeRecording(),bytes),RecordingError::None);
    constexpr std::size_t recordStart=36,recordSize=28;
    for(std::size_t i=0;i<recordSize;++i)std::swap(bytes[recordStart+i],bytes[recordStart+recordSize+i]);
    RewriteCrc(bytes);RecordingData decoded{};EXPECT_EQ(Deserialize(bytes,decoded),RecordingError::InvalidRecording);
}
TEST(Determinism, CapturedLiveSimulationReplaysIdenticalIntermediateStates){
    simulation::Simulation live{simulation::SimulationState{0,-7}};
    RecordingSession session;ASSERT_EQ(session.Start(live.GetState()),RecordingError::None);
    const simulation::ValueDeltaCommand commands[]={{1,2,4},{2,1,5},{2,2,-3},{4,1,-8}};
    for(const auto& command:commands){
        ASSERT_EQ(live.Schedule(command),simulation::SimulationError::None);
        ASSERT_EQ(session.Record(command,live.GetState().GetTick()),RecordingError::None);
    }
    std::vector<simulation::SimulationState> expected{live.GetState()};
    for(simulation::Tick tick=1;tick<=4;++tick){ASSERT_TRUE(live.Advance().Succeeded());expected.push_back(live.GetState());}
    ASSERT_EQ(session.Finalize(4),RecordingError::None);const auto* data=session.GetRecording();ASSERT_NE(data,nullptr);
    Replay replay;ASSERT_EQ(replay.Start(*data),ReplayError::None);
    for(std::size_t i=1;i<expected.size();++i){ASSERT_TRUE(replay.Advance().Succeeded());EXPECT_EQ(replay.GetSimulationState(),expected[i]);}
    EXPECT_EQ(replay.GetStatus().state,ReplayState::Completed);
}
TEST(Replay, SimulationOverflowFailsWithoutMutation){
    RecordingData r{};r.initialState=simulation::SimulationState{0,std::numeric_limits<std::int64_t>::max()};
    r.finalTick=1;r.commands={RecordedCommand{{1,1,1}}};
    Replay replay;ASSERT_EQ(replay.Start(r),ReplayError::None);const auto before=replay.GetSimulationState();
    const auto step=replay.Advance();EXPECT_EQ(step.error,ReplayError::SimulationFailure);
    EXPECT_EQ(step.simulationResult.error,simulation::SimulationError::ValueOverflow);
    EXPECT_EQ(replay.GetSimulationState(),before);EXPECT_EQ(replay.GetStatus().state,ReplayState::Failed);
}
TEST(Determinism, RepeatedRunAndResetProduceSameTickStates){
    const auto r=MakeRecording();Replay a,b;ASSERT_EQ(a.Start(r),ReplayError::None);ASSERT_EQ(b.Start(r),ReplayError::None);
    while(a.GetStatus().state==ReplayState::Running){auto ar=a.Advance(),br=b.Advance();ASSERT_TRUE(ar.Succeeded());ASSERT_TRUE(br.Succeeded());EXPECT_EQ(ar.simulationResult,br.simulationResult);EXPECT_EQ(a.GetSimulationState(),b.GetSimulationState());}
    const auto final=a.GetSimulationState();ASSERT_EQ(a.Reset(),ReplayError::None);
    while(a.GetStatus().state==ReplayState::Running) {
        ASSERT_TRUE(a.Advance().Succeeded());
    }
    EXPECT_EQ(a.GetSimulationState(),final);
}
TEST(Replay, NoCommandTicksStillAdvanceToFinal){
    RecordingData r{};r.initialState=simulation::SimulationState{2,5};r.finalTick=5;Replay p;ASSERT_EQ(p.Start(r),ReplayError::None);
    while(p.GetStatus().state==ReplayState::Running)ASSERT_TRUE(p.Advance().Succeeded());
    EXPECT_EQ(p.GetSimulationState(),(simulation::SimulationState{5,5}));
}
} // namespace
} // namespace tle::recording
