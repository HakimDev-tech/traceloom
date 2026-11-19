#include "tle/recording/Recording.hpp"
#include "tle/recording/Replay.hpp"
#include <gtest/gtest.h>
#include <algorithm>
#include <filesystem>

namespace tle::recording {
namespace {
RecordingData MakeRecording() {
    RecordingData r{};
    r.initialState=simulation::SimulationState{7,10}; r.finalTick=11;
    r.commands={RecordedCommand{{9,4,3}},RecordedCommand{{8,2,-2}},RecordedCommand{{11,1,5}},RecordedCommand{{9,1,7}}};
    std::sort(r.commands.begin(),r.commands.end(),[](const auto& a,const auto& b){
        if(a.command.targetTick!=b.command.targetTick) return a.command.targetTick<b.command.targetTick;
        return a.command.order<b.command.order;
    }); return r;
}
std::uint32_t TestCrc(const std::vector<std::uint8_t>& b) {
    std::uint32_t crc=0xffffffffU;
    for(auto byte:b){crc^=byte;for(int i=0;i<8;++i)crc=(crc>>1U)^(0xedb88320U&(0U-(crc&1U)));}
    return ~crc;
}
void RewriteCrc(std::vector<std::uint8_t>& bytes) {
    const auto crc=TestCrc(std::vector<std::uint8_t>(bytes.begin(),bytes.end()-4));
    for(unsigned i=0;i<4;++i) bytes[bytes.size()-4+i]=static_cast<std::uint8_t>(crc>>(8U*i));
}
TEST(RecordingValidation, ValidCanonicalData) { EXPECT_EQ(Validate(MakeRecording()),RecordingError::None); }
TEST(Session, StartCapturesInitialTickAndValue) {
    RecordingSession s; EXPECT_EQ(s.Start({5,42}),RecordingError::None);
    EXPECT_EQ(s.GetState(),SessionState::Recording); EXPECT_EQ(s.CommandCount(),0U); EXPECT_EQ(s.GetRecording(),nullptr);
}
TEST(Session, RejectsInvalidStateTransitions) {
    RecordingSession s; EXPECT_EQ(s.Record({1,1,2},0),RecordingError::InvalidState);
    EXPECT_EQ(s.Finalize(0),RecordingError::InvalidState); ASSERT_EQ(s.Start({}),RecordingError::None);
    EXPECT_EQ(s.Start({}),RecordingError::InvalidState);
}
TEST(Session, RecordsAndCanonicalizesCommands) {
    RecordingSession s; ASSERT_EQ(s.Start({2,0}),RecordingError::None);
    ASSERT_EQ(s.Record({5,9,1},2),RecordingError::None); ASSERT_EQ(s.Record({4,3,-2},2),RecordingError::None);
    ASSERT_EQ(s.Record({5,1,7},2),RecordingError::None); ASSERT_EQ(s.Finalize(6),RecordingError::None);
    const auto* r=s.GetRecording(); ASSERT_NE(r,nullptr); ASSERT_EQ(r->commands.size(),3U);
    EXPECT_EQ(r->commands[0].command.targetTick,4U); EXPECT_EQ(r->commands[1].command.order,1U);
    EXPECT_EQ(r->commands[2].command.order,9U);
}
TEST(Session, RejectsPastCurrentZeroAndDuplicateCommands) {
    RecordingSession s; ASSERT_EQ(s.Start({3,0}),RecordingError::None);
    EXPECT_EQ(s.Record({3,1,1},3),RecordingError::InvalidCommand);
    EXPECT_EQ(s.Record({4,1,0},3),RecordingError::InvalidCommand);
    ASSERT_EQ(s.Record({4,1,2},3),RecordingError::None);
    EXPECT_EQ(s.Record({4,1,8},3),RecordingError::DuplicateOrder);
}
TEST(Session, FinalizeRejectsCommandBeyondEndAndLocksFailedSession) {
    RecordingSession s; ASSERT_EQ(s.Start({0,0}),RecordingError::None);
    ASSERT_EQ(s.Record({5,1,2},0),RecordingError::None);
    EXPECT_EQ(s.Finalize(4),RecordingError::InvalidCommand);
    EXPECT_EQ(s.GetState(),SessionState::Failed); EXPECT_EQ(s.GetRecording(),nullptr);
    EXPECT_EQ(s.Record({3,2,1},0),RecordingError::InvalidState);
}
TEST(Session, FinalizeEmptyRecordingAtInitialTick) {
    RecordingSession s; ASSERT_EQ(s.Start({9,-4}),RecordingError::None);
    EXPECT_EQ(s.Finalize(9),RecordingError::None); ASSERT_NE(s.GetRecording(),nullptr);
    EXPECT_TRUE(s.GetRecording()->commands.empty());
}
TEST(Session, FinalizeRejectsTickRegression) {
    RecordingSession s; ASSERT_EQ(s.Start({5,0}),RecordingError::None);
    EXPECT_EQ(s.Finalize(4),RecordingError::InvalidTick);
}
TEST(Validation, RejectsOutOfRangeCommandAndTickSpan) {
    auto r=MakeRecording(); r.commands[0].command.targetTick=7;
    EXPECT_EQ(Validate(r),RecordingError::InvalidCommand);
    r=MakeRecording(); r.finalTick=r.initialState.GetTick()+kMaxTickSpan+1;
    EXPECT_EQ(Validate(r),RecordingError::InvalidTick);
}
TEST(Validation, RejectsDuplicateAndNonCanonicalOrdering) {
    auto r=MakeRecording(); r.commands[2].command.order=r.commands[1].command.order;
    EXPECT_EQ(Validate(r),RecordingError::DuplicateOrder);
    r=MakeRecording(); std::swap(r.commands[0],r.commands[1]);
    EXPECT_EQ(Validate(r),RecordingError::InvalidRecording);
}
TEST(Validation, EnforcesCommandCountLimit) {
    RecordingData r{}; r.finalTick=1; r.commands.resize(kMaxCommands+1);
    EXPECT_EQ(Validate(r),RecordingError::ResourceLimit);
}
TEST(Codec, RoundTripPreservesFields) {
    const auto input=MakeRecording(); std::vector<std::uint8_t> bytes; RecordingData output{};
    ASSERT_EQ(Serialize(input,bytes),RecordingError::None); ASSERT_EQ(Deserialize(bytes,output),RecordingError::None);
    EXPECT_EQ(output,input);
}
TEST(Codec, SerializedBytesAreDeterministic) {
    const auto r=MakeRecording(); std::vector<std::uint8_t> a,b;
    ASSERT_EQ(Serialize(r,a),RecordingError::None); ASSERT_EQ(Serialize(r,b),RecordingError::None); EXPECT_EQ(a,b);
}
TEST(Codec, EmptyRecordingRoundTrips) {
    RecordingData r{}; std::vector<std::uint8_t> b; RecordingData out{};
    ASSERT_EQ(Serialize(r,b),RecordingError::None); EXPECT_EQ(Deserialize(b,out),RecordingError::None); EXPECT_EQ(out,r);
}
TEST(Codec, MaximumSupportedCommandCountRoundTrips) {
    RecordingData r{}; r.finalTick=1; r.commands.reserve(kMaxCommands);
    for(std::uint32_t i=0;i<kMaxCommands;++i) r.commands.push_back({{1,i,1}});
    std::vector<std::uint8_t> bytes; RecordingData decoded{};
    ASSERT_EQ(Serialize(r,bytes),RecordingError::None); EXPECT_LT(bytes.size(),kMaxFileSize);
    ASSERT_EQ(Deserialize(bytes,decoded),RecordingError::None); EXPECT_EQ(decoded.commands.size(),kMaxCommands);
}
TEST(Codec, RejectsBadMagicAndTruncatedHeader) {
    auto r=MakeRecording(); std::vector<std::uint8_t> b; ASSERT_EQ(Serialize(r,b),RecordingError::None);
    b[0]='X'; EXPECT_EQ(Deserialize(b,r),RecordingError::InvalidFile);
    b.resize(10); EXPECT_EQ(Deserialize(b,r),RecordingError::Truncated);
}
TEST(Codec, DetectsTruncationAndTrailingBytes) {
    const auto r=MakeRecording(); std::vector<std::uint8_t> b; ASSERT_EQ(Serialize(r,b),RecordingError::None);
    auto truncated=b; truncated.pop_back(); RecordingData out{}; EXPECT_EQ(Deserialize(truncated,out),RecordingError::Truncated);
    b.push_back(0); EXPECT_EQ(Deserialize(b,out),RecordingError::InvalidFile);
}
TEST(Codec, DetectsChecksumCorruption) {
    auto b=std::vector<std::uint8_t>{}; ASSERT_EQ(Serialize(MakeRecording(),b),RecordingError::None);
    b[20]^=0x40; RecordingData out{}; EXPECT_EQ(Deserialize(b,out),RecordingError::IntegrityFailure);
}
TEST(Codec, UnsupportedVersionAndSchemaRejected) {
    auto b=std::vector<std::uint8_t>{}; ASSERT_EQ(Serialize(MakeRecording(),b),RecordingError::None);
    b[4]=2; RewriteCrc(b); RecordingData out{}; EXPECT_EQ(Deserialize(b,out),RecordingError::UnsupportedVersion);
    b[4]=1; b[6]=2; RewriteCrc(b); EXPECT_EQ(Deserialize(b,out),RecordingError::UnsupportedSchema);
}
TEST(Codec, UnknownCommandTypeRejected) {
    auto b=std::vector<std::uint8_t>{}; ASSERT_EQ(Serialize(MakeRecording(),b),RecordingError::None);
    b[36+16]=2; RewriteCrc(b); RecordingData out{}; EXPECT_EQ(Deserialize(b,out),RecordingError::UnsupportedCommand);
}
TEST(Codec, InvalidZeroDeltaRejectedAfterChecksum) {
    auto b=std::vector<std::uint8_t>{}; ASSERT_EQ(Serialize(MakeRecording(),b),RecordingError::None);
    for(unsigned i=0;i<8;++i) b[36+20+i]=0;
    RewriteCrc(b); RecordingData out{}; EXPECT_EQ(Deserialize(b,out),RecordingError::InvalidCommand);
}
TEST(Codec, FailedDecodeLeavesOutputUnchanged) {
    RecordingData output=MakeRecording(); auto b=std::vector<std::uint8_t>{}; ASSERT_EQ(Serialize(MakeRecording(),b),RecordingError::None);
    b[10]^=1; EXPECT_EQ(Deserialize(b,output),RecordingError::IntegrityFailure); EXPECT_EQ(output,MakeRecording());
}
TEST(Codec, RejectsOversizedBufferBeforeParsing) {
    std::vector<std::uint8_t> b(kMaxFileSize+1); RecordingData out{}; EXPECT_EQ(Deserialize(b,out),RecordingError::ResourceLimit);
}
TEST(FileIo, SaveAndLoadRoundTrip) {
    const auto path=std::filesystem::temp_directory_path()/"traceloom_recording_test.tler";
    const auto r=MakeRecording(); RecordingData loaded{};
    ASSERT_EQ(SaveFile(r,path),RecordingError::None); EXPECT_EQ(LoadFile(path,loaded),RecordingError::None);
    EXPECT_EQ(loaded,r); std::error_code ec; std::filesystem::remove(path,ec);
}
TEST(FileIo, MissingFileReturnsIoError) {
    RecordingData output{}; EXPECT_EQ(LoadFile(std::filesystem::temp_directory_path()/"tle_missing_recording.tler",output),RecordingError::FileIo);
}
TEST(Replay, StartRestoresInitialStateAndStatus) {
    Replay replay; const auto r=MakeRecording(); EXPECT_EQ(replay.Start(r),ReplayError::None);
    const auto status=replay.GetStatus(); EXPECT_EQ(status.state,ReplayState::Running);
    EXPECT_EQ(status.currentTick,7U); EXPECT_EQ(status.commandCount,4U); EXPECT_EQ(status.commandCursor,0U);
    EXPECT_EQ(replay.GetSimulationState().GetValue(),10);
}
TEST(Replay, AdvancesAndTracksCommandsUntilFinalTick) {
    Replay replay; ASSERT_EQ(replay.Start(MakeRecording()),ReplayError::None);
    auto a=replay.Advance(); ASSERT_TRUE(a.Succeeded()); EXPECT_EQ(a.simulationResult.completedTick,8U);
    EXPECT_EQ(replay.GetSimulationState().GetValue(),8); EXPECT_EQ(replay.GetStatus().commandCursor,1U);
    a=replay.Advance(); ASSERT_TRUE(a.Succeeded()); EXPECT_EQ(replay.GetSimulationState().GetValue(),18);
    EXPECT_EQ(replay.GetStatus().commandCursor,3U);
    a=replay.Advance(); ASSERT_TRUE(a.Succeeded()); EXPECT_EQ(replay.GetSimulationState().GetValue(),18);
    a=replay.Advance(); ASSERT_TRUE(a.Succeeded()); EXPECT_EQ(replay.GetSimulationState().GetValue(),23);
    EXPECT_EQ(replay.GetStatus().state,ReplayState::Completed); EXPECT_EQ(replay.GetStatus().commandCursor,4U);
    EXPECT_EQ(replay.Advance().error,ReplayError::InvalidState);
}
TEST(Replay, SameTickCommandsApplyInStableOrder) {
    Replay replay; auto r=MakeRecording(); r.finalTick=9;
    ASSERT_EQ(replay.Start(r),ReplayError::None); ASSERT_TRUE(replay.Advance().Succeeded()); ASSERT_TRUE(replay.Advance().Succeeded());
    EXPECT_EQ(replay.GetSimulationState().GetValue(),18); EXPECT_EQ(replay.GetStatus().commandCursor,3U);
}
TEST(Replay, EmptyRecordingCompletesImmediately) {
    Replay replay; RecordingData r{}; EXPECT_EQ(replay.Start(r),ReplayError::None);
    EXPECT_EQ(replay.GetStatus().state,ReplayState::Completed); EXPECT_EQ(replay.Advance().error,ReplayError::InvalidState);
}
TEST(Replay, StopAndResetRestartFromInitialState) {
    Replay replay; ASSERT_EQ(replay.Start(MakeRecording()),ReplayError::None);
    ASSERT_TRUE(replay.Advance().Succeeded()); EXPECT_EQ(replay.Stop(),ReplayError::None);
    EXPECT_EQ(replay.GetStatus().state,ReplayState::Stopped); EXPECT_EQ(replay.Advance().error,ReplayError::InvalidState);
    ASSERT_EQ(replay.Reset(),ReplayError::None); EXPECT_EQ(replay.GetStatus().currentTick,7U);
    EXPECT_EQ(replay.GetStatus().commandCursor,0U); EXPECT_EQ(replay.GetStatus().state,ReplayState::Running);
}
TEST(Replay, RejectsStartWhileRunning) {
    Replay replay; ASSERT_EQ(replay.Start(MakeRecording()),ReplayError::None);
    EXPECT_EQ(replay.Start(MakeRecording()),ReplayError::InvalidState);
}
TEST(Replay, InvalidRecordingRejected) {
    Replay replay; auto r=MakeRecording(); r.commands[0].command.delta=0;
    EXPECT_EQ(replay.Start(r),ReplayError::InvalidRecording); EXPECT_EQ(replay.GetStatus().state,ReplayState::Failed);
}
TEST(Determinism, RepeatedReplaysMatchAndReset) {
    const auto recording=MakeRecording(); Replay a,b;
    ASSERT_EQ(a.Start(recording),ReplayError::None); ASSERT_EQ(b.Start(recording),ReplayError::None);
    while(a.GetStatus().state==ReplayState::Running) {
        const auto ar=a.Advance(),br=b.Advance(); ASSERT_TRUE(ar.Succeeded()); ASSERT_TRUE(br.Succeeded());
        EXPECT_EQ(ar.simulationResult,br.simulationResult); EXPECT_EQ(a.GetSimulationState(),b.GetSimulationState());
    }
    const auto final=a.GetSimulationState(); ASSERT_EQ(a.Reset(),ReplayError::None);
    while(a.GetStatus().state==ReplayState::Running) ASSERT_TRUE(a.Advance().Succeeded());
    EXPECT_EQ(a.GetSimulationState(),final);
}
TEST(Replay, NoOpTicksAndFinalTickReplayed) {
    RecordingData r{}; r.initialState={2,5}; r.finalTick=5; Replay p; ASSERT_EQ(p.Start(r),ReplayError::None);
    while(p.GetStatus().state==ReplayState::Running) ASSERT_TRUE(p.Advance().Succeeded());
    EXPECT_EQ(p.GetSimulationState(),simulation::SimulationState{5,5});
}
} // namespace
} // namespace tle::recording
