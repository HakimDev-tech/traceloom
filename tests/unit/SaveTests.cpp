#include "tle/gameplay/Save.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <vector>
namespace tle::gameplay{namespace{
recording::RecordingData Tape(){recording::RecordingData r{};r.initialState=simulation::SimulationState{0,0};r.finalTick=1;r.commands.push_back({simulation::ValueDeltaCommand{1,1,static_cast<std::int64_t>(EchoAction::MoveEast)}});return r;}
SaveData MakeData(){World w{5,3};EntityDescriptor p{};p.position={0,0};p.actor=ActorKind::Player;p.collider={true,true,false,1,0xffffffffU};(void)w.Spawn(p);EchoSystem es;(void)es.Spawn(w,Tape(),{1,1});return{w.Snapshot(),es.Snapshot()};}
std::uint32_t Crc(const std::vector<std::uint8_t>&b){std::uint32_t c=0xffffffffU;for(auto x:b){c^=x;for(int i=0;i<8;++i)c=(c>>1U)^(0xedb88320U&(0U-(c&1U)));}return~c;}
void FixCrc(std::vector<std::uint8_t>&b){const auto c=Crc(std::vector<std::uint8_t>(b.begin(),b.end()-4));for(unsigned i=0;i<4;++i)b[b.size()-4+i]=static_cast<std::uint8_t>(c>>(8U*i));}
TEST(SaveCodec, CanonicalRoundTripAndStableBytes){auto data=MakeData();std::vector<std::uint8_t>a,b;ASSERT_EQ(SerializeSave(data,a),SaveError::None);ASSERT_EQ(SerializeSave(data,b),SaveError::None);EXPECT_EQ(a,b);SaveData loaded{};ASSERT_EQ(DeserializeSave(a,loaded),SaveError::None);EXPECT_EQ(loaded,data);}
TEST(SaveCodec, RejectsCorruptionAndPreservesOutput){auto data=MakeData();std::vector<std::uint8_t>b;ASSERT_EQ(SerializeSave(data,b),SaveError::None);SaveData out=MakeData();const auto original=out;b[12]^=0x10;EXPECT_EQ(DeserializeSave(b,out),SaveError::IntegrityFailure);EXPECT_EQ(out,original);}
TEST(SaveCodec, RejectsTruncationUnsupportedVersionAndOversize){auto data=MakeData();std::vector<std::uint8_t>b;ASSERT_EQ(SerializeSave(data,b),SaveError::None);SaveData out{};auto shortBytes=b;shortBytes.resize(20);EXPECT_EQ(DeserializeSave(shortBytes,out),SaveError::Truncated);b[4]=2;FixCrc(b);EXPECT_EQ(DeserializeSave(b,out),SaveError::UnsupportedVersion);std::vector<std::uint8_t>huge(kMaxSaveSize+1);EXPECT_EQ(DeserializeSave(huge,out),SaveError::ResourceLimit);}
TEST(SaveCodec, InvalidEntityGenerationIsRejected){auto data=MakeData();data.world.slots[0].generation=7;std::vector<std::uint8_t>b;EXPECT_EQ(SerializeSave(data,b),SaveError::InvalidSnapshot);}
TEST(SaveFile, SaveLoadAndRestoreEchoes){auto data=MakeData();const auto path=std::filesystem::temp_directory_path()/"traceloom_gameplay_save.tles";ASSERT_EQ(SaveFile(data,path),SaveError::None);SaveData loaded{};ASSERT_EQ(LoadFile(path,loaded),SaveError::None);EXPECT_EQ(loaded,data);World world{2,2};EchoSystem echoes;ASSERT_EQ(RestoreSave(world,echoes,loaded),SaveError::None);EXPECT_EQ(world.Snapshot(),loaded.world);EXPECT_EQ(echoes.Snapshot(),loaded.echoes);std::error_code ec;std::filesystem::remove(path,ec);}
}}
