#include "tle/recording/Recording.hpp"
#include <algorithm>
#include <bit>
#include <fstream>
#include <iterator>
#include <utility>

namespace tle::recording {
namespace {
constexpr std::uint8_t kMagic[]={'T','L','E','R'};
constexpr std::size_t kHeaderSize=36,kRecordSize=28,kChecksumSize=4;
constexpr std::uint32_t kValueDeltaType=1;
void Put(std::vector<std::uint8_t>& out,std::uint64_t value,unsigned bytes) {
    for(unsigned i=0;i<bytes;++i) out.push_back(static_cast<std::uint8_t>((value>>(i*8U))&0xffU));
}
bool Get(std::span<const std::uint8_t> bytes,std::size_t& pos,unsigned count,std::uint64_t& value) {
    if(pos>bytes.size()||count>bytes.size()-pos) return false;
    value=0;
    for(unsigned i=0;i<count;++i) value|=static_cast<std::uint64_t>(bytes[pos++])<<(i*8U);
    return true;
}
std::uint32_t Crc32(std::span<const std::uint8_t> bytes) noexcept {
    std::uint32_t crc=0xffffffffU;
    for(auto byte:bytes) {
        crc^=byte;
        for(unsigned bit=0;bit<8;++bit) crc=(crc>>1U)^(0xedb88320U&(0U-(crc&1U)));
    }
    return ~crc;
}
RecordingError CheckCount(std::size_t count) noexcept {
    if(count>kMaxCommands) return RecordingError::ResourceLimit;
    if(count>(kMaxFileSize-kHeaderSize-kChecksumSize)/kRecordSize) return RecordingError::ResourceLimit;
    return RecordingError::None;
}
}
RecordingError Validate(const RecordingData& r) noexcept {
    if(r.formatVersion!=kFormatVersion) return RecordingError::UnsupportedVersion;
    if(r.simulationSchemaVersion!=kSimulationSchemaVersion) return RecordingError::UnsupportedSchema;
    if(r.finalTick<r.initialState.GetTick()||r.finalTick-r.initialState.GetTick()>kMaxTickSpan) return RecordingError::InvalidTick;
    if(CheckCount(r.commands.size())!=RecordingError::None) return RecordingError::ResourceLimit;
    simulation::Tick prevTick=r.initialState.GetTick();std::uint64_t prevOrder=0;bool first=true;
    for(const auto& item:r.commands) {
        const auto& c=item.command;
        if(c.targetTick<=r.initialState.GetTick()||c.targetTick>r.finalTick||
           c.targetTick-r.initialState.GetTick()>kMaxTickSpan||c.delta==0) return RecordingError::InvalidCommand;
        if(!first&&(c.targetTick<prevTick||(c.targetTick==prevTick&&c.order<=prevOrder)))
            return c.targetTick==prevTick&&c.order==prevOrder?RecordingError::DuplicateOrder:RecordingError::InvalidRecording;
        first=false;prevTick=c.targetTick;prevOrder=c.order;
    }
    return RecordingError::None;
}
RecordingError RecordingSession::Start(simulation::SimulationState initial) {
    if(state_!=SessionState::Idle) return RecordingError::InvalidState;
    data_=RecordingData{};data_.initialState=initial;data_.finalTick=initial.GetTick();state_=SessionState::Recording;
    return RecordingError::None;
}
RecordingError RecordingSession::Record(const simulation::ValueDeltaCommand& c,simulation::Tick current) {
    if(state_!=SessionState::Recording) return RecordingError::InvalidState;
    if(current<data_.initialState.GetTick()||c.targetTick<=current||
       c.targetTick-data_.initialState.GetTick()>kMaxTickSpan||c.delta==0) return RecordingError::InvalidCommand;
    if(data_.commands.size()>=kMaxCommands) return RecordingError::ResourceLimit;
    const auto found=std::find_if(data_.commands.begin(),data_.commands.end(),[&](const auto& e){
        return e.command.targetTick==c.targetTick&&e.command.order==c.order;
    });
    if(found!=data_.commands.end()) return RecordingError::DuplicateOrder;
    data_.commands.push_back({c});return RecordingError::None;
}
RecordingError RecordingSession::Finalize(simulation::Tick end) {
    if(state_!=SessionState::Recording) return RecordingError::InvalidState;
    if(end<data_.initialState.GetTick()||end-data_.initialState.GetTick()>kMaxTickSpan) {
        state_=SessionState::Failed;return RecordingError::InvalidTick;
    }
    data_.finalTick=end;
    std::sort(data_.commands.begin(),data_.commands.end(),[](const auto& a,const auto& b){
        return a.command.targetTick!=b.command.targetTick?a.command.targetTick<b.command.targetTick:a.command.order<b.command.order;
    });
    const auto error=Validate(data_);
    if(error!=RecordingError::None){state_=SessionState::Failed;return error;}
    state_=SessionState::Finalized;return RecordingError::None;
}
const RecordingData* RecordingSession::GetRecording() const noexcept {
    return state_==SessionState::Finalized?&data_:nullptr;
}
RecordingError Serialize(const RecordingData& r,std::vector<std::uint8_t>& output) {
    const auto valid=Validate(r);if(valid!=RecordingError::None)return valid;
    std::vector<std::uint8_t> bytes;bytes.reserve(kHeaderSize+r.commands.size()*kRecordSize+kChecksumSize);
    bytes.insert(bytes.end(),std::begin(kMagic),std::end(kMagic));
    Put(bytes,r.formatVersion,2);Put(bytes,r.simulationSchemaVersion,2);
    Put(bytes,r.initialState.GetTick(),8);Put(bytes,std::bit_cast<std::uint64_t>(r.initialState.GetValue()),8);
    Put(bytes,r.finalTick,8);Put(bytes,r.commands.size(),4);
    for(const auto& e:r.commands) {
        Put(bytes,e.command.targetTick,8);Put(bytes,e.command.order,8);Put(bytes,kValueDeltaType,4);
        Put(bytes,std::bit_cast<std::uint64_t>(e.command.delta),8);
    }
    Put(bytes,Crc32(bytes),4);output.swap(bytes);return RecordingError::None;
}
RecordingError Deserialize(std::span<const std::uint8_t> bytes,RecordingData& output) {
    if(bytes.size()>kMaxFileSize)return RecordingError::ResourceLimit;
    if(bytes.size()<kHeaderSize+kChecksumSize)return RecordingError::Truncated;
    if(!std::equal(std::begin(kMagic),std::end(kMagic),bytes.begin()))return RecordingError::InvalidFile;
    std::size_t pos=4;std::uint64_t v=0;RecordingData candidate{};
    if(!Get(bytes,pos,2,v))return RecordingError::Truncated;
    candidate.formatVersion=static_cast<std::uint16_t>(v);
    if(!Get(bytes,pos,2,v))return RecordingError::Truncated;
    candidate.simulationSchemaVersion=static_cast<std::uint16_t>(v);
    if(!Get(bytes,pos,8,v))return RecordingError::Truncated;
    const auto initialTick=v;
    if(!Get(bytes,pos,8,v))return RecordingError::Truncated;
    const auto initialValue=std::bit_cast<std::int64_t>(v);
    if(!Get(bytes,pos,8,v))return RecordingError::Truncated;
    candidate.finalTick=v;
    if(!Get(bytes,pos,4,v))return RecordingError::Truncated;
    const auto count=static_cast<std::uint32_t>(v);
    if(CheckCount(count)!=RecordingError::None)return RecordingError::ResourceLimit;
    const auto expected=kHeaderSize+static_cast<std::size_t>(count)*kRecordSize+kChecksumSize;
    if(bytes.size()!=expected)return bytes.size()<expected?RecordingError::Truncated:RecordingError::InvalidFile;
    const auto checksumOffset=bytes.size()-kChecksumSize;
    const auto stored=static_cast<std::uint32_t>(bytes[checksumOffset])|
        (static_cast<std::uint32_t>(bytes[checksumOffset+1])<<8U)|
        (static_cast<std::uint32_t>(bytes[checksumOffset+2])<<16U)|
        (static_cast<std::uint32_t>(bytes[checksumOffset+3])<<24U);
    if(Crc32(bytes.first(checksumOffset))!=stored)return RecordingError::IntegrityFailure;
    candidate.initialState=simulation::SimulationState{initialTick,initialValue};candidate.commands.reserve(count);
    for(std::uint32_t i=0;i<count;++i) {
        std::uint64_t tick,order,type,delta;
        if(!Get(bytes,pos,8,tick)||!Get(bytes,pos,8,order)||!Get(bytes,pos,4,type)||!Get(bytes,pos,8,delta))
            return RecordingError::Truncated;
        if(type!=kValueDeltaType)return RecordingError::UnsupportedCommand;
        candidate.commands.push_back({{tick,order,std::bit_cast<std::int64_t>(delta)}});
    }
    const auto validation=Validate(candidate);if(validation!=RecordingError::None)return validation;
    output=std::move(candidate);return RecordingError::None;
}
RecordingError SaveFile(const RecordingData& r,const std::filesystem::path& path) {
    std::vector<std::uint8_t> bytes;const auto e=Serialize(r,bytes);if(e!=RecordingError::None)return e;
    auto temp=path;temp+=".tmp";
    {std::ofstream f(temp,std::ios::binary|std::ios::trunc);if(!f)return RecordingError::FileIo;
     f.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));f.flush();
     if(!f){f.close();std::error_code ec;std::filesystem::remove(temp,ec);return RecordingError::FileIo;}}
    std::error_code ec;std::filesystem::rename(temp,path,ec);
    if(ec){std::filesystem::remove(path,ec);ec.clear();std::filesystem::rename(temp,path,ec);}
    if(ec){std::filesystem::remove(temp,ec);return RecordingError::FileIo;}
    return RecordingError::None;
}
RecordingError LoadFile(const std::filesystem::path& path,RecordingData& output) {
    std::error_code ec;const auto size=std::filesystem::file_size(path,ec);if(ec)return RecordingError::FileIo;
    if(size>kMaxFileSize)return RecordingError::ResourceLimit;
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));std::ifstream f(path,std::ios::binary);if(!f)return RecordingError::FileIo;
    if(size&&!f.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(size)))return RecordingError::Truncated;
    return Deserialize(bytes,output);
}
} // namespace tle::recording
