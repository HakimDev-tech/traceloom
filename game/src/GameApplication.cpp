#include "tle/platform/Application.hpp"
#include "traceloom/LevelCatalog.hpp"
#include "traceloom/ProfileCodec.hpp"
#include "traceloom/Localization.hpp"
#include "traceloom/TouchControlLayout.hpp"

#include "tle/core/AtomicFile.hpp"
#include "tle/gameplay/Echo.hpp"
#include "tle/gameplay/Save.hpp"
#include "tle/simulation/SimulationState.hpp"

#include <SDL3/SDL.h>
#if defined(__ANDROID__)
#include <SDL3/SDL_system.h>
#include <jni.h>
#endif

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <iostream>
#include <limits>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include <unordered_map>
#include <SDL3_ttf/SDL_ttf.h>
#include <SDL3_mixer/SDL_mixer.h>

namespace traceloom {
namespace {
using namespace tle::gameplay;

constexpr int kWindowWidth = 1200;
constexpr int kWindowHeight = 780;
constexpr std::uint32_t kTickMilliseconds = 125;
constexpr std::size_t kMaxTracks = kMaxEchoes;

struct Color final { std::uint8_t r, g, b, a{255}; };
constexpr Color kInk{13, 19, 31}, kPanel{21, 31, 47};
constexpr Color kText{224, 234, 241}, kMuted{123, 149, 168}, kAccent{66, 221, 192};
constexpr Color kGold{255, 185, 91}, kDanger{239, 101, 114}, kEcho{84, 208, 255};

using WindowPtr = std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)>;
using RendererPtr = std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)>;

constexpr std::array<std::uint8_t, 7> Glyph(char input) noexcept {
    const char c = input >= 'a' && input <= 'z' ? static_cast<char>(input - 'a' + 'A') : input;
    switch (c) {
    case 'A': return {14,17,17,31,17,17,17}; case 'B': return {30,17,17,30,17,17,30};
    case 'C': return {14,17,16,16,16,17,14}; case 'D': return {30,17,17,17,17,17,30};
    case 'E': return {31,16,16,30,16,16,31}; case 'F': return {31,16,16,30,16,16,16};
    case 'G': return {14,17,16,23,17,17,15}; case 'H': return {17,17,17,31,17,17,17};
    case 'I': return {14,4,4,4,4,4,14}; case 'J': return {7,2,2,2,18,18,12};
    case 'K': return {17,18,20,24,20,18,17}; case 'L': return {16,16,16,16,16,16,31};
    case 'M': return {17,27,21,21,17,17,17}; case 'N': return {17,25,21,19,17,17,17};
    case 'O': return {14,17,17,17,17,17,14}; case 'P': return {30,17,17,30,16,16,16};
    case 'Q': return {14,17,17,17,21,18,13}; case 'R': return {30,17,17,30,20,18,17};
    case 'S': return {15,16,16,14,1,1,30}; case 'T': return {31,4,4,4,4,4,4};
    case 'U': return {17,17,17,17,17,17,14}; case 'V': return {17,17,17,17,17,10,4};
    case 'W': return {17,17,17,21,21,21,10}; case 'X': return {17,17,10,4,10,17,17};
    case 'Y': return {17,17,10,4,4,4,4}; case 'Z': return {31,1,2,4,8,16,31};
    case '0': return {14,17,19,21,25,17,14}; case '1': return {4,12,4,4,4,4,14};
    case '2': return {14,17,1,2,4,8,31}; case '3': return {30,1,1,14,1,1,30};
    case '4': return {2,6,10,18,31,2,2}; case '5': return {31,16,16,30,1,1,30};
    case '6': return {14,16,16,30,17,17,14}; case '7': return {31,1,2,4,8,8,8};
    case '8': return {14,17,17,14,17,17,14}; case '9': return {14,17,17,15,1,1,14};
    case ':': return {0,4,4,0,4,4,0}; case '.': return {0,0,0,0,0,6,6};
    case ',': return {0,0,0,0,6,6,4}; case '!': return {4,4,4,4,4,0,4};
    case '?': return {14,17,1,2,4,0,4}; case '-': return {0,0,0,31,0,0,0};
    case '+': return {0,4,4,31,4,4,0}; case '/': return {1,2,2,4,8,8,16};
    case 39: return {4,4,8,0,0,0,0}; case '(': return {2,4,8,8,8,4,2};
    case ')': return {8,4,2,2,2,4,8}; case '[': return {14,8,8,8,8,8,14};
    case ']': return {14,2,2,2,2,2,14}; case '_': return {0,0,0,0,0,0,31};
    case '=': return {0,31,0,31,0,0,0}; case '#': return {10,31,10,10,31,10,0};
    case ' ': return {0,0,0,0,0,0,0}; default: return {31,17,21,21,21,17,31};
    }
}
bool gHighContrast=false;
std::uint8_t gLanguage=static_cast<std::uint8_t>(content::Language::English);
#if defined(__ANDROID__)
template<class T> class JniLocalRef final {
public:
    JniLocalRef(JNIEnv* env,T reference) noexcept:env_{env},reference_{reference}{}
    ~JniLocalRef(){if(reference_)env_->DeleteLocalRef(reference_);}
    JniLocalRef(const JniLocalRef&)=delete;
    JniLocalRef& operator=(const JniLocalRef&)=delete;
    [[nodiscard]] T get() const noexcept{return reference_;}
    [[nodiscard]] explicit operator bool() const noexcept{return reference_!=nullptr;}
private:
    JNIEnv* env_{};
    T reference_{};
};
#endif
void Haptic(int durationMs) noexcept {
#if defined(__ANDROID__)
    JNIEnv* env=static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
    if(!env)return;
    const auto clearException=[env](){if(env->ExceptionCheck())env->ExceptionClear();};
    JniLocalRef<jobject> activity{env,static_cast<jobject>(SDL_GetAndroidActivity())};
    if(!activity)return;
    JniLocalRef<jclass> activityClass{env,env->GetObjectClass(activity.get())};
    if(!activityClass){clearException();return;}
    const jmethodID getSystemService=env->GetMethodID(activityClass.get(),"getSystemService","(Ljava/lang/String;)Ljava/lang/Object;");
    if(!getSystemService){clearException();return;}
    JniLocalRef<jstring> serviceName{env,env->NewStringUTF("vibrator")};
    if(!serviceName){clearException();return;}
    JniLocalRef<jobject> vibrator{env,env->CallObjectMethod(activity.get(),getSystemService,serviceName.get())};
    clearException();
    if(!vibrator)return;
    JniLocalRef<jclass> vibratorClass{env,env->GetObjectClass(vibrator.get())};
    if(!vibratorClass){clearException();return;}
    const jmethodID hasVibrator=env->GetMethodID(vibratorClass.get(),"hasVibrator","()Z");
    if(!hasVibrator){clearException();return;}
    const jboolean available=env->CallBooleanMethod(vibrator.get(),hasVibrator);
    clearException();
    if(available!=JNI_TRUE)return;
    JniLocalRef<jclass> effectClass{env,env->FindClass("android/os/VibrationEffect")};
    if(!effectClass){clearException();return;}
    const jmethodID createOneShot=env->GetStaticMethodID(effectClass.get(),"createOneShot","(JI)Landroid/os/VibrationEffect;");
    const jmethodID vibrate=env->GetMethodID(vibratorClass.get(),"vibrate","(Landroid/os/VibrationEffect;)V");
    if(!createOneShot||!vibrate){clearException();return;}
    JniLocalRef<jobject> effect{env,env->CallStaticObjectMethod(effectClass.get(),createOneShot,static_cast<jlong>(std::clamp(durationMs,8,45)),static_cast<jint>(-1))};
    clearException();
    if(effect){env->CallVoidMethod(vibrator.get(),vibrate,effect.get());clearException();}
#else
    (void)durationMs;
#endif
}
void SetColor(SDL_Renderer* renderer, Color color) { if(gHighContrast){const unsigned sum=static_cast<unsigned>(color.r)+color.g+color.b;if(sum<180U)color={0,0,0,color.a};else if(sum<390U)color={45,62,78,color.a};else color={255,255,255,color.a};}(void)SDL_SetRenderDrawColor(renderer,color.r,color.g,color.b,color.a); }
Color MixColor(Color from,Color to,float amount) noexcept {
    const float t=std::clamp(amount,0.0F,1.0F);
    const auto mix=[t](std::uint8_t a,std::uint8_t b){
        const float start=static_cast<float>(a),finish=static_cast<float>(b);
        return static_cast<std::uint8_t>(start+(finish-start)*t);
    };
    return {mix(from.r,to.r),mix(from.g,to.g),mix(from.b,to.b),mix(from.a,to.a)};
}
void Fill(SDL_Renderer* renderer, SDL_FRect rect, Color color) { SetColor(renderer,color); (void)SDL_RenderFillRect(renderer,&rect); }
void Outline(SDL_Renderer* renderer, SDL_FRect rect, Color color) { SetColor(renderer,color); (void)SDL_RenderRect(renderer,&rect); }
struct CachedText final { SDL_Texture* texture{}; int width{},height{}; std::uint64_t lastUse{}; };
std::array<TTF_Font*,6> gLatinFonts{};
std::array<TTF_Font*,6> gArabicFonts{};
SDL_Renderer* gTextRenderer{};
std::unordered_map<std::string,CachedText> gTextCache{};
std::uint64_t gTextCacheClock{};
bool gTtfInitialized{};
constexpr std::array<float,6> kFontSizes{18.0F,22.0F,28.0F,36.0F,44.0F,52.0F};

bool ContainsArabic(std::string_view value) noexcept {
    for(std::size_t i=0;i<value.size();) {
        const auto first=static_cast<unsigned char>(value[i]);
        std::uint32_t codepoint=first;
        std::size_t continuation=0;
        if((first&0xe0U)==0xc0U){codepoint=first&0x1fU;continuation=1;}
        else if((first&0xf0U)==0xe0U){codepoint=first&0x0fU;continuation=2;}
        else if((first&0xf8U)==0xf0U){codepoint=first&0x07U;continuation=3;}
        if(i+continuation>=value.size())return false;
        bool valid=true;
        for(std::size_t j=1;j<=continuation;++j) {
            const auto next=static_cast<unsigned char>(value[i+j]);
            if((next&0xc0U)!=0x80U){valid=false;break;}
            codepoint=(codepoint<<6U)|(next&0x3fU);
        }
        if(!valid){++i;continue;}
        i+=continuation+1;
        if((codepoint>=0x0600U&&codepoint<=0x06ffU)||
           (codepoint>=0x0750U&&codepoint<=0x077fU)||
           (codepoint>=0x08a0U&&codepoint<=0x08ffU)||
           (codepoint>=0xfb50U&&codepoint<=0xfdffU)||
           (codepoint>=0xfe70U&&codepoint<=0xfeffU)||
           (codepoint>=0x1ee00U&&codepoint<=0x1eeffU))return true;
    }
    return false;
}
int FontIndex(int scale) noexcept { return std::clamp(scale-1,0,5); }
TTF_Font* SelectFont(std::string_view value,int scale) noexcept {
    const auto index=static_cast<std::size_t>(FontIndex(scale));
    return ContainsArabic(value)&&gArabicFonts[index]?gArabicFonts[index]:gLatinFonts[index];
}
void InitializeText(SDL_Renderer* renderer) {
    if(!TTF_Init()) { SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,"SDL_ttf initialization failed: %s",SDL_GetError()); return; }
    gTtfInitialized=true;gTextRenderer=renderer;
    const bool android=std::string_view(SDL_GetPlatform())=="Android";
    std::filesystem::path base;
    if(!android){
        const char* rawBase=SDL_GetBasePath();
        if(!rawBase)return;
        base=rawBase;
    }
    const auto latinPath=android?std::string{"assets/fonts/NotoSans-Variable.ttf"}:(base/"assets/fonts/NotoSans-Variable.ttf").string();
    const auto arabicPath=android?std::string{"assets/fonts/NotoSansArabic-Variable.ttf"}:(base/"assets/fonts/NotoSansArabic-Variable.ttf").string();
    for(std::size_t i=0;i<kFontSizes.size();++i) {
        gLatinFonts[i]=TTF_OpenFont(latinPath.c_str(),kFontSizes[i]);
        gArabicFonts[i]=TTF_OpenFont(arabicPath.c_str(),kFontSizes[i]);
        if(gArabicFonts[i])(void)TTF_SetFontDirection(gArabicFonts[i],TTF_DIRECTION_RTL);
    }
    if(!gLatinFonts[0])SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,"Noto Sans font unavailable; bitmap fallback will be used.");
    if(!gArabicFonts[0])SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,"Noto Sans Arabic unavailable; Arabic fallback is unavailable.");
}
void ShutdownText() noexcept {
    for(auto&[key,entry]:gTextCache){(void)key;if(entry.texture)SDL_DestroyTexture(entry.texture);}
    gTextCache.clear();
    for(auto*font:gLatinFonts)if(font)TTF_CloseFont(font);
    for(auto*font:gArabicFonts)if(font)TTF_CloseFont(font);
    gLatinFonts.fill(nullptr);gArabicFonts.fill(nullptr);
    gTextRenderer=nullptr;
    if(gTtfInitialized){TTF_Quit();gTtfInitialized=false;}
}
bool GetTextMetrics(std::string_view value,int scale,int& width,int& height) {
    const auto localized=content::Localize(value,static_cast<content::Language>(gLanguage));value=localized;
    if(auto*font=SelectFont(value,scale))
        return TTF_GetStringSize(font,value.data(),value.size(),&width,&height);
    width=static_cast<int>(value.size())*6*scale;height=7*scale;return true;
}
CachedText* GetCachedText(std::string_view value,int scale,Color color) {
    auto*font=SelectFont(value,scale);
    if(!font||!gTextRenderer||value.empty())return nullptr;
    std::string key{value};
    key.push_back('\0');
    key.push_back(static_cast<char>(FontIndex(scale)));
    key.push_back(static_cast<char>(ContainsArabic(value)));
    key.push_back(static_cast<char>(color.r));key.push_back(static_cast<char>(color.g));
    key.push_back(static_cast<char>(color.b));key.push_back(static_cast<char>(color.a));
    if(auto it=gTextCache.find(key);it!=gTextCache.end()){it->second.lastUse=++gTextCacheClock;return &it->second;}
    SDL_Surface* surface=TTF_RenderText_Blended(font,value.data(),value.size(),SDL_Color{color.r,color.g,color.b,color.a});
    if(!surface)return nullptr;
    SDL_Texture* texture=SDL_CreateTextureFromSurface(gTextRenderer,surface);
    const int width=surface->w,height=surface->h;
    SDL_DestroySurface(surface);
    if(!texture)return nullptr;
    (void)SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_BLEND);
    if(gTextCache.size()>=512U) {
        auto oldest=gTextCache.end();
        for(auto it=gTextCache.begin();it!=gTextCache.end();++it) {
            if(oldest==gTextCache.end()||it->second.lastUse<oldest->second.lastUse)
                oldest=it;
        }
        if(oldest!=gTextCache.end()) {
            if(oldest->second.texture!=nullptr)SDL_DestroyTexture(oldest->second.texture);
            gTextCache.erase(oldest);
        }
    }
    auto [it,inserted]=gTextCache.emplace(std::move(key),CachedText{texture,width,height,++gTextCacheClock});
    (void)inserted;return &it->second;
}
void Text(SDL_Renderer* renderer,std::string_view value,float x,float y,int scale,Color color,float maxWidth=10000.0F) {
    value=content::Localize(value,static_cast<content::Language>(gLanguage));
    if(value.empty())return;
    if(auto*cached=GetCachedText(value,scale,color)) {
        if(content::IsRightToLeft(static_cast<content::Language>(gLanguage))&&maxWidth<10000.0F)x+=std::max(0.0F,maxWidth-static_cast<float>(cached->width));
        SDL_FRect destination{x,y,static_cast<float>(cached->width),static_cast<float>(cached->height)};
        if(maxWidth<static_cast<float>(cached->width)) {
            SDL_Rect clip{static_cast<int>(x),static_cast<int>(y),std::max(1,static_cast<int>(maxWidth)),cached->height};
            (void)SDL_SetRenderClipRect(renderer,&clip);
        }
        (void)SDL_RenderTexture(renderer,cached->texture,nullptr,&destination);
        if(maxWidth<static_cast<float>(cached->width))(void)SDL_SetRenderClipRect(renderer,nullptr);
        return;
    }
    const float advance=6.0F*static_cast<float>(scale);float cursor=x;SetColor(renderer,color);
    for(const char ch:value){
        if(cursor+5.0F*static_cast<float>(scale)>x+maxWidth)break;
        const auto glyph=Glyph(ch);
        for(int row=0;row<7;++row)for(int col=0;col<5;++col)
            if((glyph[static_cast<std::size_t>(row)]&(1U<<(4-col)))!=0U){
                SDL_FRect pixel{cursor+static_cast<float>(col*scale),y+static_cast<float>(row*scale),static_cast<float>(scale),static_cast<float>(scale)};
                (void)SDL_RenderFillRect(renderer,&pixel);
            }
        cursor+=advance;
    }
}
float TextWidth(std::string_view value,int scale) {
    value=content::Localize(value,static_cast<content::Language>(gLanguage));
    int width=0,height=0;return GetTextMetrics(value,scale,width,height)?static_cast<float>(width):0.0F;
}
float TextLineHeight(int scale) {
    const auto index=static_cast<std::size_t>(FontIndex(scale));
    const bool rtl=content::IsRightToLeft(static_cast<content::Language>(gLanguage));
    const auto*font=rtl&&gArabicFonts[index]?gArabicFonts[index]:gLatinFonts[index];
    return font?static_cast<float>(TTF_GetFontLineSkip(font)+3):static_cast<float>(8*scale);
}
void CenterText(SDL_Renderer* renderer,std::string_view value,float center,float y,int scale,Color color) {
    Text(renderer,value,center-TextWidth(value,scale)*0.5F,y,scale,color);
}
void RemoveLastUtf8Codepoint(std::string& value) {
    if(value.empty())return;
    value.pop_back();
    while(!value.empty()&&(static_cast<unsigned char>(value.back())&0xc0U)==0x80U)value.pop_back();
}
void WrappedText(SDL_Renderer* renderer,std::string_view value,float x,float y,int scale,Color color,float maxWidth,int maxLines=2) {
    value=content::Localize(value,static_cast<content::Language>(gLanguage));
    std::string line;std::size_t cursor=0;int drawn=0;const float lineHeight=TextLineHeight(scale);
    while(cursor<value.size()) {
        while(cursor<value.size()&&value[cursor]==' ')++cursor;
        if(cursor>=value.size())break;
        const auto endWord=value.find(' ',cursor);
        const auto word=value.substr(cursor,endWord==std::string_view::npos?value.size()-cursor:endWord-cursor);
        std::string candidate=line.empty()?std::string(word):line+" "+std::string(word);
        if(line.empty()||TextWidth(candidate,scale)<=maxWidth)line=std::move(candidate);
        else {
            if(drawn+1>=maxLines) {
                line+="…";
                while(!line.empty()&&TextWidth(line,scale)>maxWidth)RemoveLastUtf8Codepoint(line);
                Text(renderer,line,x,y+static_cast<float>(drawn)*lineHeight,scale,color,maxWidth);return;
            }
            Text(renderer,line,x,y+static_cast<float>(drawn)*lineHeight,scale,color,maxWidth);
            ++drawn;line.assign(word);
        }
        cursor=endWord==std::string_view::npos?value.size():endWord+1;
    }
    if(!line.empty()&&drawn<maxLines)Text(renderer,line,x,y+static_cast<float>(drawn)*lineHeight,scale,color,maxWidth);
}
SDL_FRect ButtonRect(int x,int y,int w,int h) { return {static_cast<float>(x),static_cast<float>(y),static_cast<float>(w),static_cast<float>(h)}; }
SDL_FRect OffsetY(SDL_FRect rect,float offset) noexcept { rect.y+=offset;return rect; }
bool CompactUi(int height) noexcept { return height < 700; }
int MainMenuTop(int height) noexcept { return height < 600 ? 145 : height < 700 ? 190 : 310; }
int MainMenuStep(int height) noexcept { return height < 600 ? 43 : height < 700 ? 50 : 66; }
int MainMenuButtonHeight(int height) noexcept { return height < 600 ? 36 : height < 700 ? 40 : 46; }
int MainMenuButtonWidth(int width) noexcept { return std::max(220, std::min(340, width - 40)); }
bool CompactLevelList(int width,int height) noexcept { return height < 900 || width < 900; }
int LevelListTop(int width,int height) noexcept { return CompactLevelList(width,height) ? 50 : 82; }
int LevelListStep(int width,int height) noexcept { return CompactLevelList(width,height) ? 42 : 56; }
int LevelCardHeight(int width,int height) noexcept { return CompactLevelList(width,height) ? 36 : 48; }
int LevelVisibleCount(int width,int height,int count) noexcept {
    const bool compact=CompactLevelList(width,height);
    const int top=LevelListTop(width,height),step=LevelListStep(width,height);
    const int backTop=height-(compact?54:80);
    const int available=std::max(step,backTop-top-12);
    return std::max(1,std::min(count,available/step));
}
int LevelListOffset(int width,int height,int selected,int count) noexcept {
    const int visible=LevelVisibleCount(width,height,count);
    const int active=selected>=count?count-1:selected;
    return std::max(0,std::min(count-visible,active-visible+1));
}
int OptionsTop(int height) noexcept { return height < 700 ? 64 : 112; }
int OptionsStep(int height) noexcept { return height < 700 ? 42 : 58; }
int OptionsButtonHeight(int height) noexcept { return height < 700 ? 34 : 42; }
constexpr int kOptionCount=8;
int PausePanelTop(int height) noexcept { return height < 700 ? height / 2 - 190 : 140; }
int PausePanelHeight(int height) noexcept { return height < 700 ? 380 : 520; }
int PauseButtonTop(int height) noexcept { return height < 700 ? height / 2 - 140 : 230; }
int PauseButtonStep(int height) noexcept { return height < 700 ? 40 : 56; }
int PauseButtonHeight(int height) noexcept { return height < 700 ? 34 : 42; }
int WinButtonTop(int height) noexcept { return height < 700 ? height * 60 / 100 : 500; }
int WinButtonStep(int height) noexcept { return height < 700 ? 40 : 62; }
int WinButtonHeight(int height) noexcept { return height < 700 ? 32 : 48; }
void Button(SDL_Renderer* renderer,SDL_FRect rect,std::string_view label,bool selected,bool disabled=false,float hover=0.0F) {
    const bool pressed=hover>1.05F;
    const float hoverAmount=std::clamp(hover,0.0F,1.0F);
    const float lift=disabled?0.0F:hoverAmount*2.5F;
    const SDL_FRect visual{rect.x,rect.y-lift,rect.w,rect.h};
    const Color base=disabled?Color{22,29,39}:pressed?Color{17,43,53}:selected?Color{32,63,73}:kPanel;
    Fill(renderer,{visual.x,visual.y+4.0F,visual.w,visual.h},Color{4,9,16,static_cast<std::uint8_t>(35+hoverAmount*30)});
    Fill(renderer,visual,disabled?base:MixColor(base,Color{43,83,96},hoverAmount));
    if(!disabled&&hoverAmount>0.03F)
        Outline(renderer,{visual.x-2.0F,visual.y-2.0F,visual.w+4.0F,visual.h+4.0F},Color{kEcho.r,kEcho.g,kEcho.b,static_cast<std::uint8_t>(65+hoverAmount*115)});
    Outline(renderer,visual,pressed?kGold:selected?kAccent:MixColor(Color{49,68,87},kEcho,hoverAmount));
    if(!disabled&&(selected||pressed||hoverAmount>0.03F))
        Fill(renderer,{visual.x+4,visual.y+4,selected?5.0F:pressed?4.0F:3.0F+3.0F*hoverAmount,visual.h-8},pressed?kGold:selected?kAccent:MixColor(kAccent,kEcho,hoverAmount));
    int labelWidth=0,labelHeight=0;(void)GetTextMetrics(label,2,labelWidth,labelHeight);(void)labelWidth;
    CenterText(renderer,label,visual.x+visual.w/2,visual.y+(visual.h-static_cast<float>(labelHeight))*0.5F+(pressed?1.0F:0.0F),2,disabled?kMuted:pressed||selected||hoverAmount>0.18F?kText:kMuted);
}
void Background(SDL_Renderer* renderer,int width,int height) {
    Fill(renderer,{0,0,static_cast<float>(width),static_cast<float>(height)},kInk);
    for(int y=0;y<height;y+=4) {
        const auto shade=static_cast<std::uint8_t>(18+(y*9/std::max(height,1)));
        Fill(renderer,{0,static_cast<float>(y),static_cast<float>(width),3},Color{shade,static_cast<std::uint8_t>(shade+3U),static_cast<std::uint8_t>(shade+12U)});
    }
    for(int x=40;x<width;x+=96) Fill(renderer,{static_cast<float>(x),80,1,static_cast<float>(height-120)},Color{30,40,54});
}
void Logo(SDL_Renderer* renderer,float x,float y,int scale,bool animate=true) {
    const float u=static_cast<float>(std::max(1,scale));
    const float top=y+2*u,bottom=y+26*u;
    const float cx=x+14*u,cy=y+14*u;
    const auto stroke=[&](float x1,float y1,float x2,float y2,Color color,float thickness) {
        SetColor(renderer,color);
        for(int offset=-1;offset<=1;++offset) {
            const float shift=static_cast<float>(offset)*thickness*0.34F;
            (void)SDL_RenderLine(renderer,x1+shift,y1,x2+shift,y2);
            (void)SDL_RenderLine(renderer,x1,y1+shift,x2,y2+shift);
        }
    };
    const Color cyan=MixColor(kEcho,kAccent,0.28F);
    const Color ivory{255,244,222};
    const Color amber=kGold;
    // An interlaced diamond: two paths weave around a shared central node.
    stroke(cx,top,cx+12*u,cy,cyan,2.0F*u);
    stroke(cx+12*u,cy,cx,bottom,cyan,2.0F*u);
    stroke(cx,bottom,cx-12*u,cy,amber,2.0F*u);
    stroke(cx-12*u,cy,cx,top,amber,2.0F*u);
    stroke(x+7*u,y+8*u,x+21*u,y+8*u,ivory,1.5F*u);
    stroke(x+21*u,y+8*u,x+21*u,y+20*u,cyan,1.5F*u);
    stroke(x+21*u,y+20*u,x+7*u,y+20*u,ivory,1.5F*u);
    stroke(x+7*u,y+20*u,x+7*u,y+11*u,amber,1.5F*u);
    stroke(x+7*u,y+11*u,x+17*u,y+11*u,amber,1.5F*u);
    stroke(x+17*u,y+11*u,x+17*u,y+17*u,cyan,1.5F*u);
    stroke(x+17*u,y+17*u,x+11*u,y+17*u,ivory,1.5F*u);
    Fill(renderer,{cx-2.5F*u,cy-2.5F*u,5*u,5*u},kInk);
    Outline(renderer,{cx-3*u,cy-3*u,6*u,6*u},ivory);
    const float pulse=animate?0.65F+0.35F*std::sin(static_cast<float>(SDL_GetTicks())*0.003F):0.75F;
    Fill(renderer,{cx-1.2F*u,cy-1.2F*u,2.4F*u,2.4F*u},MixColor(kAccent,kGold,pulse));
    stroke(x+2*u,y+14*u,x+5*u,y+14*u,amber,1.0F*u);
    stroke(x+23*u,y+14*u,x+26*u,y+14*u,cyan,1.0F*u);
}
namespace profile = content::profile;
using Profile = profile::Profile;
class ProfileStore final {
public:
    bool Initialize() {
        char* raw=SDL_GetPrefPath("HK Labs","TRACELOOM");
        if(!raw)return false;
        root_=std::filesystem::path(raw);
        SDL_free(raw);
        std::error_code ec;
        std::filesystem::create_directories(root_,ec);
        if(ec){root_.clear();return false;}
        initialized_=true;
        Load();
        return true;
    }
    bool Ready()const noexcept{return initialized_;}
    const Profile& Data()const noexcept{return data_;}
    Profile& Mutable()noexcept{return data_;}
    std::filesystem::path SavePath(std::size_t level)const{return root_/("gameplay-level-"+std::to_string(level+1)+".tles");}
    bool DeleteProgress() {
        if(!initialized_)return false;
        std::error_code ec;
        std::vector<std::filesystem::path> saveFiles;
        for(std::filesystem::directory_iterator it(root_,ec),end;!ec&&it!=end;it.increment(ec)) {
            const auto name=it->path().filename().string();
            if(name.starts_with("gameplay-level-")&&it->path().extension()==".tles")
                saveFiles.push_back(it->path());
        }
        if(ec)return false;
        for(const auto&savePath:saveFiles) {
            std::filesystem::remove(savePath,ec);
            if(ec)return false;
        }
        std::filesystem::remove(root_/"profile.bin",ec);
        if(ec)return false;
        data_.unlocked=1;
        data_.lastLevel=0;
        data_.completedMask=0;
        return Save();
    }
    bool Save() {
        if(!initialized_)return false;
        std::vector<std::uint8_t> bytes;
        const auto encoded=profile::Encode(data_,bytes);
        if(encoded!=profile::CodecError::None){
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,"Profile encoding failed (%u)",static_cast<unsigned>(encoded));
            return false;
        }
        const auto written=tle::core::AtomicWriteFile(root_/"profile.bin",bytes);
        if(written!=tle::core::AtomicFileError::None){
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,"Profile write failed (%u)",static_cast<unsigned>(written));
            return false;
        }
        return true;
    }
private:
    std::filesystem::path root_{};
    bool initialized_{false};
    Profile data_{};

    void Load() {
        std::ifstream file(root_/"profile.bin",std::ios::binary);
        if(!file)return;
        file.seekg(0,std::ios::end);
        const auto size=file.tellg();
        if(size!=std::streampos{15}&&size!=std::streampos{16}&&size!=std::streampos{23})return;
        file.seekg(0,std::ios::beg);
        std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
        if(!file.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(bytes.size())))return;
        Profile loaded{};
        if(profile::Decode(bytes,loaded)==profile::CodecError::None)data_=loaded;
    }
};
class Audio final {
public:
    enum class Cue : std::uint8_t { Hover,Click,Move,Interact,Plate,Door,Record,Echo,Success,Blocked,Failure,Count };
    void Initialize() {
        if(!SDL_InitSubSystem(SDL_INIT_AUDIO)||!MIX_Init()) {
            SDL_LogWarn(SDL_LOG_CATEGORY_AUDIO,"SDL_mixer initialization unavailable: %s",SDL_GetError());
            return;
        }
        mixer_=MIX_CreateMixerDevice(static_cast<SDL_AudioDeviceID>(0xFFFFFFFFu),nullptr);
        if(!mixer_) {
            SDL_LogWarn(SDL_LOG_CATEGORY_AUDIO,"Audio device unavailable: %s",SDL_GetError());
            MIX_Quit();return;
        }
        const bool android=std::string_view(SDL_GetPlatform())=="Android";
        std::filesystem::path base;
        if(!android){
            const char* rawBase=SDL_GetBasePath();
            if(!rawBase)return;
            base=rawBase;
        }
        constexpr std::array<std::string_view,static_cast<std::size_t>(Cue::Count)> files{
            "hover.wav","click.wav","move.wav","interact.wav","plate.wav","door.wav","record.wav","echo.wav","success.wav","blocked.wav","failure.wav"
        };
        for(std::size_t i=0;i<files.size();++i) {
            const auto path=android?(std::string{"assets/audio/"}+std::string(files[i])):(base/"assets/audio"/files[i]).string();
            sounds_[i]=MIX_LoadAudio(mixer_,path.c_str(),true);
            if(!sounds_[i]){SDL_LogWarn(SDL_LOG_CATEGORY_AUDIO,"Could not load sound %s: %s",path.c_str(),SDL_GetError());continue;}
            for(auto&track:tracks_[i]) {
                track=MIX_CreateTrack(mixer_);
                if(track){(void)MIX_SetTrackAudio(track,sounds_[i]);(void)MIX_TagTrack(track,"sfx");}
            }
        }
        (void)MIX_SetMixerGain(mixer_,masterVolume_);
        (void)MIX_SetTagGain(mixer_,"sfx",sfxVolume_);
    }
    ~Audio() {
        for(auto&group:tracks_)for(auto*&track:group)if(track)MIX_DestroyTrack(track);
        for(auto*&sound:sounds_)if(sound)MIX_DestroyAudio(sound);
        if(mixer_)MIX_DestroyMixer(mixer_);
        if(mixer_)MIX_Quit();
    }
    void SetVolume(std::uint8_t value) noexcept {
        masterVolume_=static_cast<float>(value)/100.0F;
        if(mixer_)(void)MIX_SetMixerGain(mixer_,masterVolume_);
    }
    void SetSfxVolume(std::uint8_t value) noexcept {
        sfxVolume_=static_cast<float>(value)/100.0F;
        if(mixer_)(void)MIX_SetTagGain(mixer_,"sfx",sfxVolume_);
    }
    void Play(Cue cue) noexcept {
        if(!mixer_)return;
        const auto index=static_cast<std::size_t>(cue);
        if(index>=tracks_.size())return;
        auto&group=tracks_[index];
        for(std::size_t offset=0;offset<group.size();++offset) {
            const auto slot=(nextVoice_[index]+offset)%group.size();
            if(group[slot]&&!MIX_TrackPlaying(group[slot])) {
                (void)MIX_PlayTrack(group[slot],0);
                nextVoice_[index]=(slot+1)%group.size();
                return;
            }
        }
    }
private:
    static constexpr std::size_t kVoicesPerCue=3;
    MIX_Mixer*mixer_{};
    std::array<MIX_Audio*,static_cast<std::size_t>(Cue::Count)>sounds_{};
    std::array<std::array<MIX_Track*,kVoicesPerCue>,static_cast<std::size_t>(Cue::Count)>tracks_{};
    std::array<std::size_t,static_cast<std::size_t>(Cue::Count)>nextVoice_{};
    float masterVolume_{0.55F},sfxVolume_{0.8F};
};
enum class Screen : std::uint8_t { Main, Levels, Playing, Pause, Tutorial, Options, Credits, Win, Confirm };
enum class ConfirmAction : std::uint8_t { None, RestartLevel, LoadSave, MainMenu, DeleteSave };
struct Track final { tle::recording::RecordingData tape{}; Cell spawn{}; };
struct Pending final { CommandKind kind{CommandKind::Move}; Direction direction{Direction::North}; };
struct RectHit final { SDL_FRect rect{}; int action{0}; };

class Game final {
public:
    explicit Game(SDL_Renderer* renderer,SDL_Window* window):renderer_(renderer),window_(window){}
    ~Game() { if(pointerCursor_){(void)SDL_SetCursor(nullptr);SDL_DestroyCursor(pointerCursor_);} }
    int Run() {
        pointerCursor_=SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_POINTER);
        if(!profile_.Initialize())std::cerr<<"Could not create user profile directory; progress will remain session-only.\n";
        gHighContrast=profile_.Data().highContrast;gLanguage=profile_.Data().language;
        audio_.Initialize();audio_.SetVolume(profile_.Data().volume);audio_.SetSfxVolume(profile_.Data().sfxVolume);
        (void)ApplyDisplaySettings();
        LoadLevel(profile_.Data().lastLevel,false);
        screen_=Screen::Main;
        // Read pointer coordinates only after display mode changes: SDL reports
        // window-relative coordinates, which may have changed with the mode.
        (void)SDL_GetMouseState(&mouseX_,&mouseY_);
        hovered_=Hit(mouseX_,mouseY_);
        UpdatePointerCursor();
        Uint64 previous=SDL_GetTicks();std::uint32_t accumulator=0;
        while(running_){
            SDL_Event event{};
            while(SDL_PollEvent(&event)){
                if(event.type==SDL_EVENT_QUIT||event.type==SDL_EVENT_WINDOW_CLOSE_REQUESTED)running_=false;
                if(event.type==SDL_EVENT_KEY_DOWN&&!event.key.repeat)HandleKey(event.key.key);
                if(event.type==SDL_EVENT_MOUSE_MOTION){
                    mouseX_=event.motion.x;mouseY_=event.motion.y;
                    const int nextHover=Hit(mouseX_,mouseY_);
                    if(nextHover>=0&&nextHover!=hovered_)audio_.Play(Audio::Cue::Hover);
                    hovered_=nextHover;
                    UpdatePointerCursor();
                }
                // Android SDL may synthesize mouse events from finger input; route mobile taps only once through finger events.
                if(event.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&event.button.button==SDL_BUTTON_LEFT&&std::string_view(SDL_GetPlatform())!="Android")HandleClick(event.button.x,event.button.y);
                if(event.type==SDL_EVENT_FINGER_DOWN)HandleTouch(event.tfinger.x,event.tfinger.y);
                if(event.type==SDL_EVENT_WINDOW_FOCUS_LOST){pending_.clear();if(screen_==Screen::Playing){screen_=Screen::Pause;selected_=0;}}
                if((event.type==SDL_EVENT_WINDOW_MINIMIZED||event.type==SDL_EVENT_WINDOW_HIDDEN)&&screen_==Screen::Playing){screen_=Screen::Pause;selected_=0;pending_.clear();}
            }
            const Uint64 now=SDL_GetTicks();const auto elapsed=static_cast<std::uint32_t>(std::min<Uint64>(now-previous,500));previous=now;
            if(screen_==Screen::Playing){accumulator+=elapsed;while(accumulator>=kTickMilliseconds){accumulator-=kTickMilliseconds;Step();if(screen_!=Screen::Playing)break;}}
            else accumulator=0;
            UpdateHoverAnimation();
            Render();
            SDL_Delay(8);
        }
        return 0;
    }
private:
    void LoadLevel(std::size_t index,bool trySave,bool restart=false) {
        const auto campaign=content::Campaign();if(index>=campaign.size()||index>=profile_.Data().unlocked)index=0;
        if(restart)++levelRestarts_;else levelRestarts_=0;
        playerActions_=0;
        currentLevel_=index;profile_.Mutable().lastLevel=static_cast<std::uint8_t>(index);profile_.Save();
        tracks_.clear();motions_.clear();doorMotions_.clear();recording_=false;pending_.clear();selected_=0;
        const auto result=InitializeLevel(campaign[index].data);
        if(!result.Succeeded()){screen_=Screen::Main;return;}
        world_=result.world;echoes_=EchoSystem{};player_={};motions_.clear();doorMotions_.clear();
        for(const auto id:world_.Entities()){const auto*e=world_.Get(id);if(e&&e->actor==ActorKind::Player){player_=id;break;}}
        initialSnapshot_=world_.Snapshot();
        if(trySave&&profile_.Ready()&&std::filesystem::exists(profile_.SavePath(currentLevel_))){
            SaveData saved{};
            if(LoadFile(profile_.SavePath(currentLevel_),saved)==SaveError::None&&RestoreSave(world_,echoes_,saved)==SaveError::None){
                for(const auto id:world_.Entities()){const auto*e=world_.Get(id);if(e&&e->actor==ActorKind::Player){player_=id;break;}}
                for(const auto&echo:echoes_.Snapshot())tracks_.push_back({echo.tape,echo.spawnCell});
            }
        }
        screen_=Screen::Playing;
    }
    bool RebuildWithTracks() {
        // Build off to the side. A failed Echo spawn must never leave a partially
        // rebuilt world or silently discard the player's existing recordings.
        const auto result=InitializeLevel(content::Campaign()[currentLevel_].data);
        if(!result.Succeeded()){screen_=Screen::Main;return false;}
        World rebuiltWorld=result.world;
        EchoSystem rebuiltEchoes;
        EntityId rebuiltPlayer{};
        for(const auto id:rebuiltWorld.Entities()){
            const auto*entity=rebuiltWorld.Get(id);
            if(entity&&entity->actor==ActorKind::Player){rebuiltPlayer=id;break;}
        }
        if(!rebuiltPlayer.IsValid()){screen_=Screen::Main;return false;}
        for(const auto&track:tracks_){
            const auto spawned=rebuiltEchoes.Spawn(rebuiltWorld,track.tape,track.spawn);
            if(!spawned.Succeeded()){
                std::cerr<<"Echo creation failed while rebuilding the rehearsal.\\n";
                return false;
            }
        }
        world_=std::move(rebuiltWorld);
        echoes_=std::move(rebuiltEchoes);
        player_=rebuiltPlayer;
        pending_.clear();motions_.clear();doorMotions_.clear();
        screen_=Screen::Playing;recording_=false;recordStopRequested_=false;
        recorder_=GameplayRecorder{};
        return true;
    }
    void StartTrack() {
        if(tracks_.size()>=kMaxTracks){message_="TRACK LIMIT REACHED";messageTicks_=24;audio_.Play(Audio::Cue::Failure);return;}
        // Rebuild the baseline and replay every existing tape before recording
        // another one. Existing Echoes must remain visible and active while the
        // player records the next route.
        if(!RebuildWithTracks()||screen_!=Screen::Playing||!player_.IsValid()){
            message_="ECHO ERROR";messageTicks_=36;audio_.Play(Audio::Cue::Failure);return;
        }
        const auto*player=world_.Get(player_);if(!player)return;
        trackStart_=player->position;
        const auto error=recorder_.Start(tle::simulation::SimulationState{world_.Tick(),0},player_);
        if(error!=tle::recording::RecordingError::None){message_="RECORDER FAILED";messageTicks_=24;audio_.Play(Audio::Cue::Failure);return;}
        recording_=true;recordedActions_=0;message_="RECORDING STARTED - PRESS R TO FINISH";messageTicks_=36;Haptic(24);audio_.Play(Audio::Cue::Record);
    }
    void FinishTrack() {
        const auto error=recorder_.Finalize(world_.Tick());
        const auto*tape=recorder_.GetRecording();
        if(error!=tle::recording::RecordingError::None||!tape||tape->commands.empty()){
            recording_=false;recorder_=GameplayRecorder{};
            if(!RebuildWithTracks()){screen_=Screen::Pause;message_="ECHO ERROR";messageTicks_=36;audio_.Play(Audio::Cue::Failure);return;}
            message_="EMPTY OR INVALID TRACK";messageTicks_=36;audio_.Play(Audio::Cue::Failure);return;
        }
        tracks_.push_back({*tape,trackStart_});
        recording_=false;recorder_=GameplayRecorder{};
        if(!RebuildWithTracks()){
            tracks_.pop_back();screen_=Screen::Pause;
            message_="ECHO ERROR";messageTicks_=36;audio_.Play(Audio::Cue::Failure);return;
        }
        Haptic(24);message_="ECHO CREATED - PLAYBACK STARTED";messageTicks_=48;audio_.Play(Audio::Cue::Echo);
    }
    void Queue(CommandKind kind,Direction direction=Direction::North) {
        if(screen_!=Screen::Playing||!player_.IsValid()||!world_.Get(player_))return;
        // The fixed-step adapter consumes one player command per tick. Without
        // this guard, rapid key/touch events can be batched into the same tick,
        // allowing several grid moves to execute at once.
        if(!pending_.empty()){message_="ONE ACTION PER TICK";messageTicks_=12;audio_.Play(Audio::Cue::Failure);return;}
        pending_.push_back({kind,direction});
    }
    void Step() {
        std::vector<std::pair<EntityId,Cell>> actorPositions;
        struct MechanismBefore final {EntityId id{};MechanismKind kind{MechanismKind::None};bool active{false},open{false};};
        std::vector<MechanismBefore> mechanismsBefore;
        for(const auto id:world_.Entities())if(const auto*entity=world_.Get(id)){
            if(entity->actor!=ActorKind::None)actorPositions.emplace_back(id,entity->position);
            if(entity->mechanism!=MechanismKind::None)mechanismsBefore.push_back({id,entity->mechanism,entity->active,entity->open});
        }
        const auto tickBeforeAdvance=world_.Tick();
        const auto*playerBefore=world_.Get(player_);
        const Cell playerPositionBefore=playerBefore?playerBefore->position:Cell{};
        const std::uint32_t playerInteractionRangeBefore=playerBefore?playerBefore->interactionRange:0U;
        const bool hadPlayerAction=!pending_.empty();
        const Pending playerAction=hadPlayerAction?pending_.front():Pending{};
        GameplayCommand recordedCommand{};
        order_=1;
        for(const auto&pending:pending_){
            GameplayCommand command{tickBeforeAdvance+1,order_++,pending.kind,player_,{},pending.direction};
            const auto queued=world_.Queue(command);
            if(queued!=WorldError::None){message_="COMMAND REJECTED";messageTicks_=16;continue;}
            if(command.actor==player_)recordedCommand=command;
        }
        AdvanceResult simulationResult{};
        // Echo playback and the live player's queued command share the same
        // deterministic world tick, including while a new tape is recording.
        if(echoes_.Count()!=0){
            const auto step=echoes_.Advance(world_,&simulationResult);
            if(step!=WorldError::None){
                recording_=false;recordStopRequested_=false;recorder_=GameplayRecorder{};
                message_="ECHO ERROR";messageTicks_=36;screen_=Screen::Pause;pending_.clear();return;
            }
        }else{
            simulationResult=world_.Advance();
            if(!simulationResult.Succeeded()){
                recording_=false;recordStopRequested_=false;recorder_=GameplayRecorder{};
                message_="SIMULATION ERROR";messageTicks_=36;screen_=Screen::Pause;pending_.clear();return;
            }
        }
        pending_.clear();
        bool playerActionSucceeded=false;
        if(hadPlayerAction){
            if(playerAction.kind==CommandKind::Move){
                const auto*playerAfter=world_.Get(player_);
                playerActionSucceeded=playerAfter&&playerAfter->position!=playerPositionBefore;
            }else{
                for(const auto&before:mechanismsBefore)if(const auto*after=world_.Get(before.id)){
                    const bool interactable=before.kind==MechanismKind::Switch||
                        before.kind==MechanismKind::Door||before.kind==MechanismKind::Trigger;
                    const auto*player=world_.Get(player_);
                    if(interactable&&player&&(before.active!=after->active||before.open!=after->open)){
                        const int dx=std::abs(playerPositionBefore.x-after->position.x);
                        const int dy=std::abs(playerPositionBefore.y-after->position.y);
                        if(dx+dy<=static_cast<int>(playerInteractionRangeBefore)){
                            playerActionSucceeded=true;
                            break;
                        }
                    }
                }
            }
        }
        if(recording_&&playerActionSucceeded){
            const auto rec=recorder_.Record(recordedCommand,tickBeforeAdvance);
            if(rec!=tle::recording::RecordingError::None){
                recording_=false;recordStopRequested_=false;recorder_=GameplayRecorder{};
                message_="RECORDING ERROR";messageTicks_=36;
            }else ++recordedActions_;
        }
        if(playerActionSucceeded){
            ++playerActions_;
            Haptic(playerAction.kind==CommandKind::Interact?18:10);
            audio_.Play(playerAction.kind==CommandKind::Interact?Audio::Cue::Interact:Audio::Cue::Move);
        }
        const Uint64 motionStart=SDL_GetTicks();
        for(const auto&before:mechanismsBefore)if(const auto*entity=world_.Get(before.id)){
            if((before.kind==MechanismKind::PressurePlate||before.kind==MechanismKind::EchoPlate)&&before.active!=entity->active)
                audio_.Play(Audio::Cue::Plate);
            if(before.kind==MechanismKind::Door&&before.open!=entity->open){
                std::erase_if(doorMotions_,[&before](const DoorMotion&motion){return motion.door==before.id;});
                doorMotions_.push_back({before.id,before.open,motionStart});
                audio_.Play(Audio::Cue::Door);
            }
        }
        for(const auto&[actor,from]:actorPositions)if(const auto*entity=world_.Get(actor);entity&&entity->position!=from){
            std::erase_if(motions_,[actor](const Motion&motion){return motion.actor==actor;});
            motions_.push_back({actor,from,entity->position,motionStart});
        }
        if(simulationResult.rejectedCommands>0){message_="ACTION BLOCKED";messageTicks_=24;Haptic(32);audio_.Play(Audio::Cue::Blocked);}
        if(recordStopRequested_){recordStopRequested_=false;FinishTrack();return;}
        if(messageTicks_>0)--messageTicks_;
        const auto*player=world_.Get(player_);
        if(player&&!recording_&&player->position==content::Campaign()[currentLevel_].goal){CompleteLevel();}
    }
    void CompleteLevel() {
        SDL_Log("TRACELOOM_LEVEL_COMPLETE:%u",static_cast<unsigned>(currentLevel_+1));
        screen_=Screen::Win;recording_=false;pending_.clear();audio_.Play(Audio::Cue::Success);
        profile_.Mutable().completedMask=static_cast<std::uint16_t>(profile_.Data().completedMask|(1U<<currentLevel_));
        if(currentLevel_+1<content::Campaign().size())
            profile_.Mutable().unlocked=std::max(profile_.Data().unlocked,static_cast<std::uint8_t>(currentLevel_+2));
        profile_.Save();Haptic(40);
    }
    void SaveGame() {
        // A rehearsal is transient frontend state: the recorder/tape is not part
        // of TLES. Refuse to serialize a partial rehearsal as a resumable game.
        if(recording_){message_="FINISH RECORDING BEFORE SAVE";messageTicks_=36;return;}
        if(!profile_.Ready()){message_="SAVE UNAVAILABLE";messageTicks_=36;return;}
        SaveData save{world_.Snapshot(),echoes_.Snapshot()};
        if(SaveFile(save,profile_.SavePath(currentLevel_))==SaveError::None){message_="SAVE COMPLETE";audio_.Play(Audio::Cue::Click);}
        else {message_="SAVE FAILED";audio_.Play(Audio::Cue::Failure);}
        messageTicks_=36;
    }
    void LoadGame() {
        if(!profile_.Ready()){message_="LOAD UNAVAILABLE";messageTicks_=36;return;}
        SaveData save{};
        if(LoadFile(profile_.SavePath(currentLevel_),save)!=SaveError::None||RestoreSave(world_,echoes_,save)!=SaveError::None){message_="NO VALID SAVE";messageTicks_=36;audio_.Play(Audio::Cue::Failure);return;} recording_=false;recorder_=GameplayRecorder{};recordStopRequested_=false;
        player_={};tracks_.clear();motions_.clear();doorMotions_.clear();
        for(const auto id:world_.Entities()){const auto*e=world_.Get(id);if(e&&e->actor==ActorKind::Player){player_=id;break;}}
        for(const auto&e:echoes_.Snapshot())tracks_.push_back({e.tape,e.spawnCell});
        screen_=Screen::Playing;message_="SAVE RESTORED";messageTicks_=36;
    }
    std::vector<std::pair<int,int>> AvailableResolutions() const {
        std::vector<std::pair<int,int>> result;
        SDL_DisplayID display=SDL_GetDisplayForWindow(window_);
        if(display==0)display=SDL_GetPrimaryDisplay();
        int count=0;SDL_DisplayMode** modes=SDL_GetFullscreenDisplayModes(display,&count);
        if(!modes)return result;
        for(int i=0;i<count;++i)if(modes[i]&&modes[i]->w>=640&&modes[i]->h>=480)
            result.emplace_back(modes[i]->w,modes[i]->h);
        SDL_free(modes);
        std::sort(result.begin(),result.end());
        result.erase(std::unique(result.begin(),result.end()),result.end());
        return result;
    }
    bool ApplyDisplaySettings() {
        const auto&settings=profile_.Data();
        bool ok=false;
        if(settings.displayMode==0) {
            const bool currentlyFullscreen=(SDL_GetWindowFlags(window_)&SDL_WINDOW_FULLSCREEN)!=0;
            ok=!currentlyFullscreen||SDL_SetWindowFullscreen(window_,false);
            if(ok)ok=SDL_SetWindowBordered(window_,true);
            if(ok)ok=SDL_SetWindowSize(window_,settings.resolutionWidth?settings.resolutionWidth:1200,
                                      settings.resolutionHeight?settings.resolutionHeight:780);
            if(ok)(void)SDL_SetWindowPosition(window_,SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED);
        } else if(settings.displayMode==1) {
            ok=SDL_SetWindowFullscreenMode(window_,nullptr);
            if(ok)ok=SDL_SetWindowBordered(window_,false);
            if(ok&&(SDL_GetWindowFlags(window_)&SDL_WINDOW_FULLSCREEN)==0)ok=SDL_SetWindowFullscreen(window_,true);
        } else {
            SDL_DisplayID display=SDL_GetDisplayForWindow(window_);
            if(display==0)display=SDL_GetPrimaryDisplay();
            int count=0;SDL_DisplayMode** modes=SDL_GetFullscreenDisplayModes(display,&count);
            const SDL_DisplayMode* selected=nullptr;
            for(int i=0;modes&&i<count;++i)if(modes[i]&&modes[i]->w==settings.resolutionWidth&&modes[i]->h==settings.resolutionHeight){selected=modes[i];break;}
            if(!selected) {
                selected=SDL_GetDesktopDisplayMode(display);
                if(selected&&settings.resolutionWidth!=0&&settings.resolutionHeight!=0) {
                    profile_.Mutable().resolutionWidth=static_cast<std::uint16_t>(selected->w);
                    profile_.Mutable().resolutionHeight=static_cast<std::uint16_t>(selected->h);
                }
            }
            if(selected)ok=SDL_SetWindowFullscreenMode(window_,selected);
            if(ok&&(SDL_GetWindowFlags(window_)&SDL_WINDOW_FULLSCREEN)==0)ok=SDL_SetWindowFullscreen(window_,true);
            if(modes)SDL_free(modes);
        }
        if(!ok){SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,"Display settings rejected: %s",SDL_GetError());return false;}
        profile_.Mutable().fullscreen=profile_.Data().displayMode==2;
        profile_.Save();return true;
    }
    void ToggleFullscreen() {
        const auto previous=profile_.Data();
        profile_.Mutable().displayMode=profile_.Data().displayMode==0?2U:0U;
        if(!ApplyDisplaySettings()){profile_.Mutable()=previous;(void)ApplyDisplaySettings();}
    }
    std::string OptionValue(int index) const {
        const auto&data=profile_.Data();
        switch(index) {
        case 0: {
            constexpr std::array<std::string_view,6> names{"العربية","Français","English","Español","Deutsch","Italiano"};
            return std::string(names[std::min<std::size_t>(data.language,names.size()-1)]);
        }
        case 1: {
            constexpr std::array<std::string_view,3> names{"WINDOWED","BORDERLESS","FULLSCREEN"};
            return std::string(names[std::min<std::size_t>(data.displayMode,names.size()-1)]);
        }
        case 2:return data.resolutionWidth==0||data.resolutionHeight==0?"DESKTOP":std::to_string(data.resolutionWidth)+" x "+std::to_string(data.resolutionHeight);
        case 3:return std::to_string(data.volume)+"%";
        case 4:return std::to_string(data.sfxVolume)+"%";
        case 5:return data.highContrast?"ON":"OFF";
        case 6:return data.reducedMotion?"ON":"OFF";
        default:return {};
        }
    }
    std::vector<std::string> SelectorOptions(int option) const {
        if(option==0)return {"العربية","Français","English","Español","Deutsch","Italiano"};
        if(option==2) {
            auto modes=AvailableResolutions();
            modes.insert(modes.begin(),{0,0});
            std::vector<std::string> labels;
            labels.reserve(modes.size());
            for(const auto& mode:modes)
                labels.push_back(mode.first==0||mode.second==0?"DESKTOP":
                    std::to_string(mode.first)+" x "+std::to_string(mode.second));
            return labels;
        }
        return {};
    }
    void OpenOptionSelector(int option) {
        const auto items=SelectorOptions(option);
        if(items.empty())return;
        optionSelectorOpen_=true;
        selectorOption_=option;
        selectorIndex_=0;
        if(option==0)selectorIndex_=std::min<int>(profile_.Data().language,static_cast<int>(items.size())-1);
        else if(option==2) {
            const auto modes=AvailableResolutions();
            const std::pair<int,int> current{profile_.Data().resolutionWidth,profile_.Data().resolutionHeight};
            const auto found=std::find(modes.begin(),modes.end(),current);
            selectorIndex_=found==modes.end()?0:static_cast<int>(std::distance(modes.begin(),found))+1;
        }
        selectorScroll_=std::max(0,selectorIndex_-5);
    }
    void MoveOptionSelector(int direction) {
        const auto items=SelectorOptions(selectorOption_);
        if(items.empty())return;
        selectorIndex_=(selectorIndex_+direction+static_cast<int>(items.size()))%static_cast<int>(items.size());
        const int visible=std::min(6,static_cast<int>(items.size()));
        if(selectorIndex_<selectorScroll_)selectorScroll_=selectorIndex_;
        else if(selectorIndex_>=selectorScroll_+visible)selectorScroll_=selectorIndex_-visible+1;
    }
    void CommitOptionSelector() {
        if(!optionSelectorOpen_)return;
        const auto items=SelectorOptions(selectorOption_);
        if(selectorIndex_<0||selectorIndex_>=static_cast<int>(items.size()))return;
        if(selectorOption_==0) {
            profile_.Mutable().language=static_cast<std::uint8_t>(selectorIndex_);
            gLanguage=profile_.Data().language;
            profile_.Save();
        } else if(selectorOption_==2) {
            auto modes=AvailableResolutions();
            modes.insert(modes.begin(),{0,0});
            if(selectorIndex_>=static_cast<int>(modes.size()))return;
            const auto previous=profile_.Data();
            const auto selected=modes[static_cast<std::size_t>(selectorIndex_)];
            profile_.Mutable().resolutionWidth=static_cast<std::uint16_t>(selected.first);
            profile_.Mutable().resolutionHeight=static_cast<std::uint16_t>(selected.second);
            if(!ApplyDisplaySettings()) {
                profile_.Mutable()=previous;
                (void)ApplyDisplaySettings();
            }
        }
        optionSelectorOpen_=false;
        audio_.Play(Audio::Cue::Click);
    }
    struct OptionSelectorLayout final {int x{},y{},width{},rowHeight{32},visible{},first{},height{};};
    OptionSelectorLayout GetOptionSelectorLayout(int width,int height) const {
        const auto items=SelectorOptions(selectorOption_);
        OptionSelectorLayout layout{};
        layout.width=std::min(360,width-32);
        layout.visible=std::min(6,static_cast<int>(items.size()));
        layout.first=std::clamp(selectorScroll_,0,std::max(0,static_cast<int>(items.size())-layout.visible));
        layout.height=36+layout.visible*layout.rowHeight;
        layout.x=(width-layout.width)/2;
        const int rowTop=OptionsTop(height)+selectorOption_*OptionsStep(height)+static_cast<int>(ScreenEnterOffset());
        layout.y=rowTop+OptionsButtonHeight(height)+6;
        if(layout.y+layout.height>height-24)layout.y=rowTop-layout.height-6;
        layout.y=std::max(12,layout.y);
        return layout;
    }
    void DrawOptionSelector(int width,int height) {
        if(!optionSelectorOpen_)return;
        const auto items=SelectorOptions(selectorOption_);
        if(items.empty())return;
        const auto layout=GetOptionSelectorLayout(width,height);
        const SDL_FRect panel{static_cast<float>(layout.x),static_cast<float>(layout.y),
            static_cast<float>(layout.width),static_cast<float>(layout.height)};
        Fill(renderer_,panel,Color{8,14,23,250});
        Outline(renderer_,panel,kAccent);
        Text(renderer_,selectorOption_==0?"SELECT LANGUAGE":"SELECT RESOLUTION",
            static_cast<float>(layout.x+14),static_cast<float>(layout.y+9),1,kMuted,
            static_cast<float>(layout.width-28));
        for(int row=0;row<layout.visible;++row) {
            const int index=layout.first+row;
            const int y=layout.y+34+row*layout.rowHeight;
            Button(renderer_,ButtonRect(layout.x+8,y,layout.width-16,layout.rowHeight-2),
                items[static_cast<std::size_t>(index)],selectorIndex_==index,false,0.0F);
        }
    }
    void AdjustOption(int direction) {
        if(selected_==0||selected_==2){OpenOptionSelector(selected_);return;}
        const auto previous=profile_.Data();
        auto&data=profile_.Mutable();
        switch(selected_) {
        case 0:
            return;
        case 1:
            data.displayMode=static_cast<std::uint8_t>((static_cast<int>(data.displayMode)+direction+3)%3);
            if(!ApplyDisplaySettings()){data=previous;gLanguage=data.language;(void)ApplyDisplaySettings();}
            return;
        case 2:
            return;
        case 3:
            data.volume=static_cast<std::uint8_t>(std::clamp(static_cast<int>(data.volume)+direction*5,0,100));
            audio_.SetVolume(data.volume);profile_.Save();return;
        case 4:
            data.sfxVolume=static_cast<std::uint8_t>(std::clamp(static_cast<int>(data.sfxVolume)+direction*5,0,100));
            audio_.SetSfxVolume(data.sfxVolume);profile_.Save();return;
        case 5:data.highContrast=!data.highContrast;gHighContrast=data.highContrast;profile_.Save();return;
        case 6:data.reducedMotion=!data.reducedMotion;profile_.Save();return;
        default:return;
        }
    }
    void HandleKey(SDL_Keycode key) {
        if(screen_==Screen::Main){MenuKey(key,6);return;}
        if(screen_==Screen::Levels){MenuKey(key,static_cast<int>(profile_.Data().unlocked)+1);return;}
        if(screen_==Screen::Tutorial){
            if(key==SDLK_ESCAPE||key==SDLK_BACKSPACE){screen_=Screen::Main;selected_=0;}
            else if(key==SDLK_LEFT||key==SDLK_A||key==SDLK_RIGHT||key==SDLK_D){
                const bool rtl=content::IsRightToLeft(static_cast<content::Language>(gLanguage));
                const bool forward=(key==SDLK_LEFT||key==SDLK_A)?rtl:!rtl;
                if(forward){if(tutorialPage_+1<tutorialPages_.size())++tutorialPage_;else{screen_=Screen::Main;selected_=0;}}
                else tutorialPage_=tutorialPage_>0?tutorialPage_-1:0;
            }else if(key==SDLK_RETURN||key==SDLK_SPACE){if(tutorialPage_+1<tutorialPages_.size())++tutorialPage_;else{screen_=Screen::Main;selected_=0;}}
            return;
        }
        if(screen_==Screen::Options){
            if(optionSelectorOpen_) {
                if(key==SDLK_ESCAPE||key==SDLK_BACKSPACE)optionSelectorOpen_=false;
                else if(key==SDLK_UP||key==SDLK_W||key==SDLK_LEFT||key==SDLK_A)MoveOptionSelector(-1);
                else if(key==SDLK_DOWN||key==SDLK_S||key==SDLK_RIGHT||key==SDLK_D)MoveOptionSelector(1);
                else if(key==SDLK_RETURN||key==SDLK_SPACE)CommitOptionSelector();
                return;
            }
            if(key==SDLK_ESCAPE||key==SDLK_BACKSPACE){screen_=previousScreen_;selected_=0;}
            else if(key==SDLK_UP||key==SDLK_W)selected_=(selected_+kOptionCount-1)%kOptionCount;
            else if(key==SDLK_DOWN||key==SDLK_S)selected_=(selected_+1)%kOptionCount;
            else if(key==SDLK_RETURN||key==SDLK_SPACE){audio_.Play(Audio::Cue::Click);Activate(selected_);}
            else if(key==SDLK_LEFT||key==SDLK_MINUS)AdjustOption(-1);
            else if(key==SDLK_RIGHT||key==SDLK_EQUALS)AdjustOption(1);
            else if(key==SDLK_F11)ToggleFullscreen();
            return;
        }
        if(screen_==Screen::Credits){if(key==SDLK_ESCAPE||key==SDLK_BACKSPACE){screen_=Screen::Main;selected_=0;}return;}
        if(screen_==Screen::Pause){MenuKey(key,7);return;}
        if(screen_==Screen::Confirm){MenuKey(key,2);return;}
        if(screen_==Screen::Win){MenuKey(key,3);return;}
        if(screen_!=Screen::Playing)return;
        if(key==SDLK_ESCAPE||key==SDLK_P){screen_=Screen::Pause;selected_=0;pending_.clear();audio_.Play(Audio::Cue::Click);return;}
        if(key==SDLK_R){if(recording_){recordStopRequested_=true;message_="FINALIZING RECORDING";messageTicks_=36;}else StartTrack();return;}
        if(key==SDLK_F11){ToggleFullscreen();return;}
        if(key==SDLK_X){AskConfirmation(ConfirmAction::RestartLevel);return;}
        if(key==SDLK_E||key==SDLK_SPACE||key==SDLK_F)Queue(CommandKind::Interact);
        else if(key==SDLK_W||key==SDLK_UP)Queue(CommandKind::Move,Direction::North);
        else if(key==SDLK_D||key==SDLK_RIGHT)Queue(CommandKind::Move,Direction::East);
        else if(key==SDLK_S||key==SDLK_DOWN)Queue(CommandKind::Move,Direction::South);
        else if(key==SDLK_A||key==SDLK_LEFT)Queue(CommandKind::Move,Direction::West);
    }
    void AskConfirmation(ConfirmAction action){confirmAction_=action;screen_=Screen::Confirm;selected_=0;}
    void MenuKey(SDL_Keycode key,int count) {
        if(screen_==Screen::Confirm) {
            // The confirmation dialog is horizontal: arrows map to the
            // corresponding visible button, never to a cyclic toggle.
            if(key==SDLK_LEFT||key==SDLK_A)selected_=0;
            else if(key==SDLK_RIGHT||key==SDLK_D)selected_=1;
            else if(key==SDLK_RETURN||key==SDLK_SPACE){audio_.Play(Audio::Cue::Click);Activate(selected_);}
            else if(key==SDLK_ESCAPE||key==SDLK_BACKSPACE){screen_=Screen::Pause;confirmAction_=ConfirmAction::None;selected_=0;}
            return;
        }
        if(key==SDLK_UP||key==SDLK_W||key==SDLK_LEFT||key==SDLK_A)selected_=(selected_+count-1)%count;
        else if(key==SDLK_DOWN||key==SDLK_S||key==SDLK_RIGHT||key==SDLK_D)selected_=(selected_+1)%count;
        else if(key==SDLK_RETURN||key==SDLK_SPACE){audio_.Play(Audio::Cue::Click);Activate(selected_);}
        else if(key==SDLK_ESCAPE||key==SDLK_BACKSPACE){if(screen_==Screen::Pause)screen_=Screen::Playing;else screen_=Screen::Main;}
    }
    void Activate(int action) {
        if(screen_==Screen::Options&&(action==200||action==201)) {
            selected_=1;
            AdjustOption(action==200?-1:1);
            return;
        }
        if(screen_==Screen::Options&&optionSelectorOpen_&&action>=100) {
            selectorIndex_=action-100;
            CommitOptionSelector();
            return;
        }
        const Screen activatedOn=screen_;
        switch(screen_){
        case Screen::Main:
            if(action==0)LoadLevel(profile_.Data().lastLevel,true);
            else if(action==1){screen_=Screen::Tutorial;tutorialPage_=0;selected_=0;}
            else if(action==2){screen_=Screen::Levels;selected_=0;}
            else if(action==3){previousScreen_=Screen::Main;screen_=Screen::Options;selected_=0;}
            else if(action==4)screen_=Screen::Credits;
            else if(action==5)running_=false;
            break;
        case Screen::Tutorial:
            if(action==0&&tutorialPage_>0)--tutorialPage_;
            else if(action==1){if(tutorialPage_+1<tutorialPages_.size())++tutorialPage_;else{screen_=Screen::Main;selected_=0;}}
            else if(action==2){screen_=Screen::Main;selected_=0;}
            break;
        case Screen::Levels:
            if(action<static_cast<int>(content::Campaign().size())&&action<profile_.Data().unlocked)LoadLevel(static_cast<std::size_t>(action),false);
            else if(action==static_cast<int>(content::Campaign().size())){screen_=Screen::Main;selected_=0;}
            break;
        case Screen::Pause:
            if(action==0)screen_=Screen::Playing;
            else if(action==1)AskConfirmation(ConfirmAction::RestartLevel);
            else if(action==2)SaveGame();
            else if(action==3)AskConfirmation(ConfirmAction::LoadSave);
            else if(action==4){previousScreen_=Screen::Pause;screen_=Screen::Options;selected_=0;}
            else if(action==5)AskConfirmation(ConfirmAction::MainMenu);
            else if(action==6)AskConfirmation(ConfirmAction::DeleteSave);
            break;
        case Screen::Confirm:
            if(action==0){screen_=Screen::Pause;confirmAction_=ConfirmAction::None;selected_=0;}
            else if(action==1){const auto pending=confirmAction_;confirmAction_=ConfirmAction::None;selected_=0;
                if(pending==ConfirmAction::RestartLevel)LoadLevel(currentLevel_,false,true);
                else if(pending==ConfirmAction::MainMenu)screen_=Screen::Main;
                else if(pending==ConfirmAction::LoadSave){screen_=Screen::Pause;LoadGame();}
                else if(pending==ConfirmAction::DeleteSave){
                    if(profile_.DeleteProgress()){
                        LoadLevel(0,false);
                        screen_=Screen::Main;
                        message_="SAVE DATA DELETED";messageTicks_=48;
                    }else{
                        screen_=Screen::Pause;
                        message_="SAVE DELETION FAILED";messageTicks_=48;
                    }
                }
            }
            break;
        case Screen::Options:
            if(action==kOptionCount-1){optionSelectorOpen_=false;screen_=previousScreen_;selected_=0;}
            else {selected_=action;if(action!=1)AdjustOption(1);}
            break;
        case Screen::Credits:
            if(action==0){screen_=Screen::Main;selected_=0;}
            break;
        case Screen::Win:
            if(action==0){
                if(currentLevel_+1<content::Campaign().size()&&currentLevel_+1<profile_.Data().unlocked)
                    LoadLevel(currentLevel_+1,false);
            }else if(action==1)LoadLevel(currentLevel_,false,true);
            else if(action==2)screen_=Screen::Levels;
            break;
        default:break;
        }
        if(screen_==activatedOn&&action>=0&&static_cast<std::size_t>(action)<hoverWeights_.size())
            hoverWeights_[static_cast<std::size_t>(action)]=1.75F;
    }
    void UpdatePointerCursor() noexcept {
        if(pointerCursor_)(void)SDL_SetCursor(Hit(mouseX_,mouseY_)>=0?pointerCursor_:nullptr);
    }
    void UpdateHoverAnimation() noexcept {
        // Re-hit-test every frame so a stationary pointer stays synchronized
        // when a menu, modal, or screen changes beneath it.
        hovered_=Hit(mouseX_,mouseY_);
        UpdatePointerCursor();
        const Uint64 now=SDL_GetTicks();
        const float delta=lastHoverUpdate_==0?0.016F:std::clamp(static_cast<float>(now-lastHoverUpdate_)/1000.0F,0.0F,0.05F);
        lastHoverUpdate_=now;
        const float blend=profile_.Data().reducedMotion?1.0F:1.0F-std::exp(-delta*18.0F);
        for(std::size_t i=0;i<hoverWeights_.size();++i){
            const float target=hovered_==static_cast<int>(i)?1.0F:0.0F;
            hoverWeights_[i]+=(target-hoverWeights_[i])*blend;
        }
    }
    void HandleClick(float x,float y) {
        mouseX_=x;mouseY_=y;
        const int action=Hit(x,y);
        if(optionSelectorOpen_&&(action<100||action>=200)) {
            const bool clickedSameSelector=action==selectorOption_;
            optionSelectorOpen_=false;
            if(clickedSameSelector){hovered_=Hit(mouseX_,mouseY_);return;}
        }
        if(action>=0){Haptic(8);audio_.Play(Audio::Cue::Click);Activate(action);}
        hovered_=Hit(mouseX_,mouseY_);
    }
    void HandleTouch(float nx,float ny) {
        int width=kWindowWidth,height=kWindowHeight;SDL_GetWindowSize(window_,&width,&height);
        const float x=nx*static_cast<float>(width),y=ny*static_cast<float>(height);
        if(screen_!=Screen::Playing){HandleClick(x,y);return;}
        const auto layout=ui::TouchControlLayout(ui::IsCompactGameplayViewport(width,height));
        for(std::size_t i=0;i<layout.size();++i){
            if(!ui::Contains(layout[i],nx,ny))continue;
            switch(static_cast<ui::TouchAction>(i)){
            case ui::TouchAction::Left:Queue(CommandKind::Move,Direction::West);break;
            case ui::TouchAction::Right:Queue(CommandKind::Move,Direction::East);break;
            case ui::TouchAction::Up:Queue(CommandKind::Move,Direction::North);break;
            case ui::TouchAction::Down:Queue(CommandKind::Move,Direction::South);break;
            case ui::TouchAction::Interact:Queue(CommandKind::Interact);break;
            case ui::TouchAction::Record:if(recording_)recordStopRequested_=true;else StartTrack();break;
            case ui::TouchAction::Pause:screen_=Screen::Pause;selected_=0;pending_.clear();break;
            }
            return;
        }
    }
    int Hit(float x,float y)const {
        int width=1200,height=780;SDL_GetWindowSize(window_,&width,&height);
        const auto inside=[x,y](int left,int top,int right,int bottom,bool includeRight=true){
            const float leftF=static_cast<float>(left),topF=static_cast<float>(top);
            const float rightF=static_cast<float>(right),bottomF=static_cast<float>(bottom);
            return x>=leftF&&(includeRight?x<=rightF:x<rightF)&&y>=topF&&y<bottomF;
        };
        if(screen_==Screen::Main){
            const int top=MainMenuTop(height)+static_cast<int>(ScreenEnterOffset()),step=MainMenuStep(height),buttonH=MainMenuButtonHeight(height),buttonW=MainMenuButtonWidth(width);
            for(int i=0;i<6;++i)if(inside(width/2-buttonW/2,top+i*step,width/2+buttonW/2,top+i*step+buttonH))return i;
        }
        if(screen_==Screen::Tutorial){
            const int panelW=std::min(760,width-32),panelH=std::min(440,height-100),left=width/2-panelW/2,top=height/2-panelH/2+static_cast<int>(ScreenEnterOffset());
            const int buttonW=std::min(150,(panelW-48)/3),buttonH=38,buttonY=top+panelH-58;
            const bool rtl=content::IsRightToLeft(static_cast<content::Language>(gLanguage));
            const int menuX=rtl?left+panelW-buttonW-16:left+16,nextX=rtl?left+16:left+panelW-buttonW-16;
            if(inside(menuX,buttonY,menuX+buttonW,buttonY+buttonH))return 2;
            if(inside(width/2-buttonW/2,buttonY,width/2+buttonW/2,buttonY+buttonH))return 0;
            if(inside(nextX,buttonY,nextX+buttonW,buttonY+buttonH))return 1;
        }
        if(screen_==Screen::Levels){
            const bool compact=CompactLevelList(width,height);
            const int top=LevelListTop(width,height)+static_cast<int>(ScreenEnterOffset()),step=LevelListStep(width,height),cardH=LevelCardHeight(width,height),margin=compact?20:130;
            const int count=static_cast<int>(content::Campaign().size()),offset=LevelListOffset(width,height,selected_,count),visible=LevelVisibleCount(width,height,count);
            for(int row=0;row<visible;++row){const int index=offset+row;if(index<count&&inside(margin,top+row*step,width-margin,top+row*step+cardH))return index;}
            if(inside(width/2-100,height-(compact?54:80)+static_cast<int>(ScreenEnterOffset()),width/2+100,height-(compact?18:32)+static_cast<int>(ScreenEnterOffset())))return count;
        }
        if(screen_==Screen::Pause){
            const int top=PauseButtonTop(height)+static_cast<int>(ScreenEnterOffset()),step=PauseButtonStep(height),buttonH=PauseButtonHeight(height),buttonW=std::min(360,width-60);
            for(int i=0;i<7;++i)if(inside(width/2-buttonW/2,top+i*step,width/2+buttonW/2,top+i*step+buttonH))return i;
        }
        if(screen_==Screen::Options){
            if(optionSelectorOpen_) {
                const auto layout=GetOptionSelectorLayout(width,height);
                for(int row=0;row<layout.visible;++row) {
                    const int index=layout.first+row;
                    const int selectorRowY=layout.y+34+row*layout.rowHeight;
                    if(inside(layout.x+8,selectorRowY,layout.x+layout.width-8,selectorRowY+layout.rowHeight-2))return 100+index;
                }
            }
            const int top=OptionsTop(height)+static_cast<int>(ScreenEnterOffset()),step=OptionsStep(height),buttonH=OptionsButtonHeight(height),buttonW=std::min(560,width-32),left=width/2-buttonW/2;
            for(int i=0;i<kOptionCount;++i) {
                const int rowTop=top+i*step;
                if(!inside(left,rowTop,left+buttonW,rowTop+buttonH))continue;
                if(i==1) {
                    const bool rtl=content::IsRightToLeft(static_cast<content::Language>(gLanguage));
                    const int valueX=rtl?left+16:left+buttonW-166;
                    if(x>=static_cast<float>(valueX)&&x<=static_cast<float>(valueX+150))
                        return (x<static_cast<float>(valueX+75))?200:201;
                }
                return i;
            }
        }
        if(screen_==Screen::Confirm){
            const int cy=height/2+static_cast<int>(ScreenEnterOffset()),buttonW=height<700?140:160,gap=20,buttonH=height<700?36:40;
            if(inside(width/2-buttonW-gap/2,cy+20,width/2-gap/2,cy+20+buttonH,false))return 0;
            if(inside(width/2+gap/2,cy+20,width/2+gap/2+buttonW,cy+20+buttonH,false))return 1;
        }
        if(screen_==Screen::Credits&&inside(width/2-100,height-80,width/2+100,height-32))return 0;
        if(screen_==Screen::Win){
            const int top=WinButtonTop(height),step=WinButtonStep(height),buttonH=WinButtonHeight(height),buttonW=std::min(400,width-40);
            for(int i=0;i<3;++i)if(inside(width/2-buttonW/2,top+i*step,width/2+buttonW/2,top+i*step+buttonH))return i;
        }
        return -1;
    }
    std::pair<float,float> InterpolatedPosition(EntityId actor,Cell current) const noexcept {
        if(profile_.Data().reducedMotion)return {static_cast<float>(current.x),static_cast<float>(current.y)};
        for(const auto&motion:motions_)if(motion.actor==actor){
            const float t=std::clamp(static_cast<float>(SDL_GetTicks()-motion.start)/static_cast<float>(kTickMilliseconds),0.0F,1.0F);
            const float eased=t*t*(3.0F-2.0F*t);
            return {static_cast<float>(motion.from.x)+(static_cast<float>(motion.to.x-motion.from.x)*eased),
                    static_cast<float>(motion.from.y)+(static_cast<float>(motion.to.y-motion.from.y)*eased)};
        }
        return {static_cast<float>(current.x),static_cast<float>(current.y)};
    }
    float DrawKeyHint(float x,float y,std::string_view key,std::string_view action,Color accent) {
        const float keyWidth=key.size()>2?52.0F:key.size()==2?38.0F:26.0F;
        const float actionWidth=TextWidth(action,1);
        Fill(renderer_,{x,y,keyWidth,26.0F},Color{24,35,49});
        Outline(renderer_,{x,y,keyWidth,26.0F},accent);
        CenterText(renderer_,key,x+keyWidth*0.5F,y+4.0F,1,kText);
        Text(renderer_,action,x+keyWidth+8.0F,y+4.0F,1,kMuted,actionWidth+2.0F);
        return keyWidth+8.0F+actionWidth;
    }
    float DrawMoveKeycaps(float x,float y) {
        constexpr std::array<std::string_view,4> keys{"W","A","S","D"};
        for(const auto key:keys) {
            Fill(renderer_,{x,y,26.0F,26.0F},Color{24,35,49});
            Outline(renderer_,{x,y,26.0F,26.0F},kEcho);
            CenterText(renderer_,key,x+13.0F,y+4.0F,1,kText);
            x+=30.0F;
        }
        const float labelWidth=TextWidth("MOVE / ARROWS",1);
        Text(renderer_,"MOVE / ARROWS",x+4.0F,y+4.0F,1,kMuted,labelWidth+2.0F);
        return 120.0F+4.0F+labelWidth;
    }
    void DrawKeyboardHints(int width,int height) {
        if(width<900||height<680)return;
        const float gap=12.0F;
        const float moveWidth=120.0F+4.0F+TextWidth("MOVE / ARROWS",1);
        const float totalWidth=moveWidth+
            26.0F+8.0F+TextWidth("INTERACT",1)+
            26.0F+8.0F+TextWidth("RECORD",1)+
            26.0F+8.0F+TextWidth("RESTART",1)+
            52.0F+8.0F+TextWidth("PAUSE",1)+gap*4.0F;
        float x=(static_cast<float>(width)-totalWidth)*0.5F;
        const float y=static_cast<float>(height)-36.0F;
        x+=DrawMoveKeycaps(x,y)+gap;
        x+=DrawKeyHint(x,y,"E","INTERACT",kGold)+gap;
        x+=DrawKeyHint(x,y,"R","RECORD",kDanger)+gap;
        x+=DrawKeyHint(x,y,"X","RESTART",kGold)+gap;
        (void)DrawKeyHint(x,y,"ESC","PAUSE",kAccent);
    }
    void DrawBoard(int width,int height) {
        const auto&level=content::Campaign()[currentLevel_];
        const bool integratedHud=true;
        const bool android=std::string_view(SDL_GetPlatform())=="Android";
        const bool narrowHud=width<720;
        const int gridW=static_cast<int>(level.data.width),gridH=static_cast<int>(level.data.height);
        const int boardTop=integratedHud?(narrowHud?264:224):96;
        const int touchZonePercent=integratedHud?41:45;
        const int bottomReserve=android?(height*touchZonePercent+99)/100+28:(height>=680?56:16);
        const int availableW=integratedHud?width-24:width-440;
        const int availableH=height-boardTop-bottomReserve-24;
        const int fitCell=std::min(availableW/gridW,availableH/gridH);
        const int cell=std::clamp(fitCell,integratedHud?5:6,42);
        const float cellF=static_cast<float>(cell);
        const int boardW=cell*gridW,boardH=cell*gridH;
        const int ox=integratedHud?std::max(12,(width-boardW)/2):36;
        const int oy=integratedHud?boardTop+std::max(0,(availableH-boardH)/2):96;
        Fill(renderer_,{static_cast<float>(ox-12),static_cast<float>(oy-12),static_cast<float>(boardW+24),static_cast<float>(boardH+24)},Color{19,28,41});
        for(int y=0;y<static_cast<int>(level.data.height);++y)for(int x=0;x<static_cast<int>(level.data.width);++x){
            const SDL_FRect tile{static_cast<float>(ox+x*cell),static_cast<float>(oy+y*cell),static_cast<float>(cell-2),static_cast<float>(cell-2)};
            Fill(renderer_,tile,((x+y)%2)==0?Color{33,45,60}:Color{29,40,54});
            Fill(renderer_,{tile.x+2,tile.y+2,tile.w-4,2},Color{42,58,72});
            if(world_.IsBlocked({x,y})){Fill(renderer_,tile,Color{11,16,25});Outline(renderer_,tile,Color{45,61,76});Fill(renderer_,{tile.x+4,tile.y+4,tile.w-8,tile.h-8},Color{22,31,43});}
        }
        std::erase_if(doorMotions_,[](const DoorMotion&motion){return SDL_GetTicks()-motion.start>=260;});
        for(int layer=0;layer<2;++layer){
        for(const auto id:world_.Entities()){
            const auto*e=world_.Get(id);if(!e)continue;
            if((e->actor!=ActorKind::None)!=(layer==1))continue;
            const auto visual=InterpolatedPosition(e->id,e->position);
            const SDL_FRect tile{static_cast<float>(ox)+visual.first*static_cast<float>(cell),static_cast<float>(oy)+visual.second*static_cast<float>(cell),static_cast<float>(cell-2),static_cast<float>(cell-2)};
            if(e->mechanism==MechanismKind::Door){
                float openBlend=e->open?1.0F:0.0F;
                if(!profile_.Data().reducedMotion)for(const auto&motion:doorMotions_)if(motion.door==e->id){
                    const float t=std::clamp(static_cast<float>(SDL_GetTicks()-motion.start)/240.0F,0.0F,1.0F);
                    const float eased=t*t*(3.0F-2.0F*t);
                    openBlend=motion.wasOpen?1.0F-eased:eased;
                    break;
                }
                Fill(renderer_,tile,MixColor(Color{122,54,63},Color{30,95,80},openBlend));
                Outline(renderer_,tile,MixColor(kDanger,kAccent,openBlend));
                const float shutterWidth=tile.w*0.44F*(1.0F-openBlend);
                if(shutterWidth>0.5F)Fill(renderer_,{tile.x+(tile.w-shutterWidth)*0.5F,tile.y+3,shutterWidth,tile.h-6},MixColor(Color{170,75,82},Color{60,150,125},openBlend));
                {
                    const std::string_view glyph=e->open?"O":"X";
                    int glyphWidth=0,glyphHeight=0;
                    (void)GetTextMetrics(glyph,1,glyphWidth,glyphHeight);
                    Text(renderer_,glyph,tile.x+(tile.w-static_cast<float>(glyphWidth))*0.5F,
                         tile.y+(tile.h-static_cast<float>(glyphHeight))*0.5F,1,kText);
                }
            }
            else if(e->mechanism==MechanismKind::Switch){Fill(renderer_,tile,Color{65,61,49});Outline(renderer_,tile,e->active?kAccent:kGold);if(e->active){const float pulse=profile_.Data().reducedMotion?0.75F:0.5F+0.5F*std::sin(static_cast<float>(SDL_GetTicks())*0.004F);const auto alpha=static_cast<std::uint8_t>(75.0F+145.0F*pulse);Outline(renderer_,{tile.x-cellF*0.06F,tile.y-cellF*0.06F,tile.w+cellF*0.12F,tile.h+cellF*0.12F},Color{kAccent.r,kAccent.g,kAccent.b,alpha});}Fill(renderer_,{tile.x+cellF*0.2F,tile.y+cellF*0.48F,tile.w*0.6F,tile.h*0.18F},e->active?kAccent:kGold);Fill(renderer_,{tile.x+cellF*0.46F,tile.y+cellF*0.2F,tile.w*0.13F,tile.h*0.5F},Color{225,217,187});}
            else if(e->mechanism==MechanismKind::EchoPlate){Fill(renderer_,tile,Color{46,44,72});Outline(renderer_,tile,e->active?kAccent:Color{190,130,255});Fill(renderer_,{tile.x+cellF*0.18F,tile.y+cellF*0.35F,tile.w*0.64F,tile.h*0.3F},e->active?kAccent:Color{120,82,155});{
                    int glyphWidth=0,glyphHeight=0;
                    (void)GetTextMetrics("E",1,glyphWidth,glyphHeight);
                    Text(renderer_,"E",tile.x+(tile.w-static_cast<float>(glyphWidth))*0.5F,
                         tile.y+(tile.h-static_cast<float>(glyphHeight))*0.5F,1,kText);
                }if(e->active){const float pulse=profile_.Data().reducedMotion?0.75F:0.5F+0.5F*std::sin(static_cast<float>(SDL_GetTicks())*0.006F);const auto alpha=static_cast<std::uint8_t>(110.0F+120.0F*pulse);Outline(renderer_,{tile.x+cellF*0.05F,tile.y+cellF*0.05F,tile.w-cellF*0.1F,tile.h-cellF*0.1F},Color{kAccent.r,kAccent.g,kAccent.b,alpha});}}
            else if(e->mechanism==MechanismKind::PressurePlate){Fill(renderer_,tile,Color{38,62,76});Outline(renderer_,tile,e->active?kAccent:kEcho);Fill(renderer_,{tile.x+cellF*0.18F,tile.y+cellF*0.35F,tile.w*0.64F,tile.h*0.3F},e->active?kAccent:Color{67,106,127});if(e->active){const float pulse=profile_.Data().reducedMotion?0.75F:0.5F+0.5F*std::sin(static_cast<float>(SDL_GetTicks())*0.006F);const auto alpha=static_cast<std::uint8_t>(110.0F+120.0F*pulse);Outline(renderer_,{tile.x+cellF*0.05F,tile.y+cellF*0.05F,tile.w-cellF*0.1F,tile.h-cellF*0.1F},Color{kAccent.r,kAccent.g,kAccent.b,alpha});}}
            else if(e->mechanism==MechanismKind::Trigger){const float pulse=profile_.Data().reducedMotion?0.75F:0.5F+0.5F*std::sin(static_cast<float>(SDL_GetTicks())*0.0035F);const auto alpha=static_cast<std::uint8_t>(70.0F+150.0F*pulse);Fill(renderer_,tile,Color{46,60,64});Outline(renderer_,tile,kGold);Outline(renderer_,{tile.x-cellF*0.08F,tile.y-cellF*0.08F,tile.w+cellF*0.16F,tile.h+cellF*0.16F},Color{kGold.r,kGold.g,kGold.b,alpha});Fill(renderer_,{tile.x+cellF*0.28F,tile.y+cellF*0.28F,tile.w*0.44F,tile.h*0.44F},Color{94,125,95});Outline(renderer_,{tile.x+cellF*0.34F,tile.y+cellF*0.34F,tile.w*0.32F,tile.h*0.32F},kGold);}
            if(e->actor==ActorKind::Player){Fill(renderer_,{tile.x+cellF*0.24F,tile.y+cellF*0.22F,tile.w*0.52F,tile.h*0.58F},kGold);Outline(renderer_,{tile.x+cellF*0.2F,tile.y+cellF*0.18F,tile.w*0.6F,tile.h*0.66F},Color{255,227,165});Fill(renderer_,{tile.x+cellF*0.33F,tile.y+cellF*0.31F,tile.w*0.12F,tile.h*0.12F},kInk);Fill(renderer_,{tile.x+cellF*0.55F,tile.y+cellF*0.31F,tile.w*0.12F,tile.h*0.12F},kInk);}
            else if(e->actor==ActorKind::Echo){const float pulse=profile_.Data().reducedMotion?0.75F:0.5F+0.5F*std::sin(static_cast<float>(SDL_GetTicks())*0.008F);const auto alpha=static_cast<std::uint8_t>(100.0F+130.0F*pulse);Fill(renderer_,{tile.x+cellF*0.2F,tile.y+cellF*0.2F,tile.w*0.6F,tile.h*0.6F},Color{38,126,160});Outline(renderer_,{tile.x+cellF*0.1F,tile.y+cellF*0.1F,tile.w*0.8F,tile.h*0.8F},Color{kEcho.r,kEcho.g,kEcho.b,alpha});Fill(renderer_,{tile.x+cellF*0.34F,tile.y+cellF*0.34F,tile.w*0.32F,tile.h*0.32F},Color{130,231,255});}
        }
        }
        Outline(renderer_,{static_cast<float>(ox-12),static_cast<float>(oy-12),static_cast<float>(cell*static_cast<int>(level.data.width)+24),static_cast<float>(cell*static_cast<int>(level.data.height)+24)},Color{54,81,102});
        const int panelX=integratedHud?width+20:ox+boardW+36;
        const int panelTop=80,panelH=height-panelTop-112,panelW=integratedHud?0:width-panelX-28;
        if(!integratedHud)Fill(renderer_,{static_cast<float>(panelX),static_cast<float>(panelTop),static_cast<float>(panelW),static_cast<float>(panelH)},kPanel);
        std::size_t activePlates=0,totalPlates=0,activeEchoPlates=0,totalEchoPlates=0,openDoors=0,totalDoors=0,activeSwitches=0,totalSwitches=0;
        std::size_t playingEchoes=0,holdingEchoes=0;
        for(const auto& echo:echoes_.Snapshot()) {
            if(echo.state==EchoState::Running)++playingEchoes;
            else if(echo.state==EchoState::Completed)++holdingEchoes;
        }
        for(const auto id:world_.Entities()){
            const auto*entity=world_.Get(id);if(!entity)continue;
            if(entity->mechanism==MechanismKind::PressurePlate){++totalPlates;if(entity->active)++activePlates;}
            else if(entity->mechanism==MechanismKind::EchoPlate){++totalEchoPlates;if(entity->active)++activeEchoPlates;}
            else if(entity->mechanism==MechanismKind::Door){++totalDoors;if(entity->open)++openDoors;}
            else if(entity->mechanism==MechanismKind::Switch){++totalSwitches;if(entity->active)++activeSwitches;}
        }
        const auto language=static_cast<content::Language>(gLanguage);
        const bool recordBlink=profile_.Data().reducedMotion||(SDL_GetTicks()/350U)%2U==0U;
        const std::string mechanismStatus=std::string(content::Translate("PLATES",language))+" "+std::to_string(activePlates)+"/"+std::to_string(totalPlates)+"  |  "+std::string(content::Translate("ECHO PLATES",language))+" "+std::to_string(activeEchoPlates)+"/"+std::to_string(totalEchoPlates)+"  |  "+std::string(content::Translate("DOORS",language))+" "+std::to_string(openDoors)+"/"+std::to_string(totalDoors)+"  |  "+std::string(content::Translate("SWITCHES",language))+" "+std::to_string(activeSwitches)+"/"+std::to_string(totalSwitches);
        if(integratedHud){
            Fill(renderer_,{12.0F,62.0F,static_cast<float>(width-24),static_cast<float>(narrowHud?200:160)},Color{21,31,47,245});
            Outline(renderer_,{12.0F,62.0F,static_cast<float>(width-24),static_cast<float>(narrowHud?200:160)},Color{49,68,87});
            Text(renderer_,"LEVEL "+std::to_string(currentLevel_+1)+" "+level.data.name,20,66,1,kAccent,static_cast<float>(std::max(1,width-140)));
            WrappedText(renderer_,level.objective,20,88,1,kText,static_cast<float>(width-40),narrowHud?3:2);
            const std::string statusLine=std::string(content::Translate("ECHOES",language))+" "+std::to_string(echoes_.Count())+"/"+std::to_string(kMaxTracks)+
                "  |  "+std::string(content::Translate("PLAY",language))+" "+std::to_string(playingEchoes)+
                "  |  "+std::string(content::Translate("HOLD",language))+" "+std::to_string(holdingEchoes);
            Text(renderer_,statusLine,20,narrowHud?162:140,1,kEcho,static_cast<float>(width-40));
            const std::string hintLine=messageTicks_>0?message_:level.hint;
            WrappedText(renderer_,hintLine,20,narrowHud?188:166,1,messageTicks_>0?kGold:kMuted,static_cast<float>(width-40),narrowHud?3:2);
            const bool rtl=content::IsRightToLeft(static_cast<content::Language>(gLanguage));
            const auto recWord=content::Translate("REC",language);
            if(recording_) {
                const std::string recordLabel=std::string(recWord)+"  "+std::to_string(recordedActions_);
                const float recordWidth=96.0F;
                const float recordX=static_cast<float>(rtl?20:std::max(20,width-static_cast<int>(recordWidth)-20));
                Fill(renderer_,{recordX-10.0F,66.0F,recordWidth+14.0F,22.0F},Color{67,31,39,210});
                Text(renderer_,recordLabel,recordX,68,1,recordBlink?kDanger:kMuted,recordWidth);
            }
        }else{
            Text(renderer_,"LEVEL "+std::to_string(currentLevel_+1),static_cast<float>(panelX+18),100,2,kAccent,static_cast<float>(panelW-42));
            Text(renderer_,level.data.name,static_cast<float>(panelX+18),128,2,kText,static_cast<float>(panelW-42));
            Text(renderer_,"OBJECTIVE",static_cast<float>(panelX+18),174,2,kGold,static_cast<float>(panelW-42));
            WrappedText(renderer_,level.objective,static_cast<float>(panelX+18),200,1,kText,static_cast<float>(panelW-42),3);
            WrappedText(renderer_,level.hint,static_cast<float>(panelX+18),274,1,kMuted,static_cast<float>(panelW-42),3);
            Text(renderer_,"ECHO TRACKS: "+std::to_string(tracks_.size())+"/"+std::to_string(kMaxTracks),static_cast<float>(panelX+18),348,2,kEcho,static_cast<float>(panelW-42));
            Text(renderer_,recording_?"REC ON":"REC OFF",static_cast<float>(panelX+18),378,2,recording_&&recordBlink?kDanger:kMuted,static_cast<float>(panelW-42));
            Text(renderer_,mechanismStatus,static_cast<float>(panelX+18),408,1,kGold,static_cast<float>(panelW-40));
            Text(renderer_,"ECHOES",static_cast<float>(panelX+18),438,2,kEcho,static_cast<float>(panelW-42));
            int row=464;
            for(const auto&track:echoes_.Snapshot()){
                const auto state=track.state==EchoState::Running?"PLAY":track.state==EchoState::Completed?"HOLD":"STOP";
                Text(renderer_,state,static_cast<float>(panelX+18),static_cast<float>(row),1,track.state==EchoState::Completed?kAccent:kEcho,static_cast<float>(panelW-42));
                row+=20;
            }
            if(tracks_.empty())Text(renderer_,"NO TRACK RECORDED",static_cast<float>(panelX+18),static_cast<float>(row),1,kMuted,static_cast<float>(panelW-42));
            if(messageTicks_>0)Text(renderer_,message_,static_cast<float>(panelX+18),static_cast<float>(height-94),1,kGold,static_cast<float>(panelW-40));
        }
        if(android)DrawTouchControls(width,height);
        Fill(renderer_,{0,0,static_cast<float>(width),56},Color{13,20,31});
        Logo(renderer_,22,17,1,!profile_.Data().reducedMotion);Text(renderer_,"TRACELOOM",52,18,2,kText);
        DrawKeyboardHints(width,height);
    }
    std::array<SDL_FRect,7> TouchControlRects(int width,int height) const {
        const bool compact=ui::IsCompactGameplayViewport(width,height);
        const auto layout=ui::TouchControlLayout(compact);
        std::array<SDL_FRect,7> buttons{};
        for(std::size_t i=0;i<layout.size();++i){
            buttons[i]={layout[i].x*static_cast<float>(width),
                        layout[i].y*static_cast<float>(height),
                        layout[i].width*static_cast<float>(width),
                        layout[i].height*static_cast<float>(height)};
        }
        return buttons;
    }
    void DrawTouchControls(int width,int height) {
        const auto buttons=TouchControlRects(width,height);
        const char*labels[]={"A / LEFT","D / RIGHT","W / UP","S / DOWN","E","R","ESC"};
        for(std::size_t i=0;i<buttons.size();++i){Fill(renderer_,buttons[i],Color{11,22,34,230});Outline(renderer_,buttons[i],i==4?kGold:i==5?kDanger:kEcho);CenterText(renderer_,labels[i],buttons[i].x+buttons[i].w/2,buttons[i].y+buttons[i].h/2-5,1,kText);}
    }
    float ScreenEnterOffset() const noexcept {
        if(profile_.Data().reducedMotion)return 0.0F;
        if(!hasRenderedScreen_||lastRenderedScreen_!=screen_)return 18.0F;
        const float t=std::clamp(static_cast<float>(SDL_GetTicks()-transitionStarted_)/320.0F,0.0F,1.0F);
        const float eased=t*t*(3.0F-2.0F*t);
        return (1.0F-eased)*18.0F;
    }
    void PresentScreen() {
        if(profile_.Data().reducedMotion){SDL_RenderPresent(renderer_);return;}
        const Uint64 now=SDL_GetTicks();
        if(!hasRenderedScreen_||lastRenderedScreen_!=screen_){
            lastRenderedScreen_=screen_;transitionStarted_=now;hasRenderedScreen_=true;
        }
        const float t=std::clamp(static_cast<float>(now-transitionStarted_)/260.0F,0.0F,1.0F);
        const float eased=t*t*(3.0F-2.0F*t);
        const auto alpha=static_cast<std::uint8_t>(220.0F*(1.0F-eased));
        int width=kWindowWidth,height=kWindowHeight;SDL_GetWindowSize(window_,&width,&height);
        if(alpha>0)Fill(renderer_,{0.0F,0.0F,static_cast<float>(width),static_cast<float>(height)},Color{5,10,18,alpha});
        if(t<1.0F&&!profile_.Data().reducedMotion) {
            const float sweepY=static_cast<float>(height)*(1.0F-eased);
            const auto sweepAlpha=static_cast<std::uint8_t>(190.0F*(1.0F-eased));
            Fill(renderer_,{0.0F,sweepY,static_cast<float>(width),2.0F},Color{kAccent.r,kAccent.g,kAccent.b,sweepAlpha});
        }
        SDL_RenderPresent(renderer_);
    }
    void Render() {
        int width=kWindowWidth,height=kWindowHeight;SDL_GetWindowSize(window_,&width,&height);
        const float enterOffset=ScreenEnterOffset();
        Background(renderer_,width,height);
        if(screen_==Screen::Playing){DrawBoard(width,height);PresentScreen();return;}
        if(screen_==Screen::Pause){DrawBoard(width,height);const int panelW=std::min(460,width-30),panelTop=PausePanelTop(height),panelH=PausePanelHeight(height),buttonW=std::min(360,width-60),buttonTop=PauseButtonTop(height),buttonStep=PauseButtonStep(height),buttonH=PauseButtonHeight(height);Fill(renderer_,{static_cast<float>(width/2-panelW/2),static_cast<float>(panelTop)+enterOffset,static_cast<float>(panelW),static_cast<float>(panelH)},Color{10,15,23,240});Outline(renderer_,{static_cast<float>(width/2-panelW/2),static_cast<float>(panelTop)+enterOffset,static_cast<float>(panelW),static_cast<float>(panelH)},kAccent);CenterText(renderer_,"PAUSED",static_cast<float>(width)/2,static_cast<float>(panelTop+(height<700?20:30))+enterOffset,height<700?3:4,kText);const char*labels[]{"RESUME","RESTART LEVEL","SAVE GAME","LOAD GAME","OPTIONS","MAIN MENU","DELETE SAVE DATA"};for(int i=0;i<7;++i)Button(renderer_,OffsetY(ButtonRect(width/2-buttonW/2,buttonTop+i*buttonStep,buttonW,buttonH),enterOffset),labels[i],selected_==i,false,hoverWeights_[static_cast<std::size_t>(i)]);PresentScreen();return;}
        if(screen_==Screen::Confirm){DrawBoard(width,height);const int cx=width/2,cy=height/2,panelW=std::min(440,width-20),panelH=height<700?200:220,buttonW=height<700?140:160,gap=20,buttonH=height<700?36:40;Fill(renderer_,{static_cast<float>(cx-panelW/2),static_cast<float>(cy-panelH/2)+enterOffset,static_cast<float>(panelW),static_cast<float>(panelH)},Color{10,15,23,240});Outline(renderer_,{static_cast<float>(cx-panelW/2),static_cast<float>(cy-panelH/2)+enterOffset,static_cast<float>(panelW),static_cast<float>(panelH)},kDanger);const char*title=confirmAction_==ConfirmAction::RestartLevel?"RESTART THIS LEVEL?":confirmAction_==ConfirmAction::LoadSave?"LOAD SAVED GAME?":confirmAction_==ConfirmAction::DeleteSave?"DELETE ALL SAVE DATA?":"RETURN TO MAIN MENU?";CenterText(renderer_,title,static_cast<float>(cx),static_cast<float>(cy-55)+enterOffset,height<700?1:2,kText);Button(renderer_,OffsetY(ButtonRect(cx-buttonW-gap/2,cy+20,buttonW,buttonH),enterOffset),"CANCEL",selected_==0,false,hoverWeights_[0]);Button(renderer_,OffsetY(ButtonRect(cx+gap/2,cy+20,buttonW,buttonH),enterOffset),"CONFIRM",selected_==1,false,hoverWeights_[1]);PresentScreen();return;}
        if(screen_==Screen::Main){const bool compact=CompactUi(height);const int top=MainMenuTop(height),step=MainMenuStep(height),buttonH=MainMenuButtonHeight(height),buttonW=MainMenuButtonWidth(width);Logo(renderer_,static_cast<float>(width/2-(compact?56:140)),static_cast<float>(compact?35:122)+enterOffset,compact?2:4,!profile_.Data().reducedMotion);CenterText(renderer_,"TRACELOOM",static_cast<float>(width)/2,(compact?75:165)+enterOffset,compact?3:5,kText);CenterText(renderer_,"A PUZZLE OF TIME, MEMORY AND MOTION",static_cast<float>(width)/2,(compact?120:225)+enterOffset,compact?1:2,kAccent);const char*labels[]{"CONTINUE","HOW TO PLAY","LEVEL SELECT","OPTIONS","CREDITS","QUIT"};for(int i=0;i<6;++i)Button(renderer_,OffsetY(ButtonRect(width/2-buttonW/2,top+i*step,buttonW,buttonH),enterOffset),labels[i],selected_==i,false,hoverWeights_[static_cast<std::size_t>(i)]);if(!compact)CenterText(renderer_,"RECORD A PATH. LET IT BECOME YOUR PARTNER.",static_cast<float>(width)/2,static_cast<float>(height-48)+enterOffset,1,kMuted);PresentScreen();return;}
        if(screen_==Screen::Levels){const bool compact=CompactLevelList(width,height);const int top=LevelListTop(width,height),step=LevelListStep(width,height),cardH=LevelCardHeight(width,height),margin=compact?20:130;CenterText(renderer_,"CHAPTER SELECT",static_cast<float>(width)/2,(compact?28:92)+enterOffset,compact?3:4,kText);const auto levels=content::Campaign();const int count=static_cast<int>(levels.size()),offset=LevelListOffset(width,height,selected_,count),visible=LevelVisibleCount(width,height,count);for(int row=0;row<visible;++row){const int i=offset+row;if(i>=count)break;const bool unlocked=static_cast<std::size_t>(i)<profile_.Data().unlocked;const int y=top+row*step+static_cast<int>(enterOffset);const float hover=hoverWeights_[static_cast<std::size_t>(i)];const bool pressed=hover>1.05F;const float hoverAmount=std::clamp(hover,0.0F,1.0F);const bool focused=selected_==i;const bool rtl=content::IsRightToLeft(static_cast<content::Language>(gLanguage));const auto rowRect=ButtonRect(margin,y,width-2*margin,cardH);const float rowLift=hoverAmount*2.5F;const SDL_FRect rowVisual{rowRect.x,rowRect.y-rowLift,rowRect.w,rowRect.h};Fill(renderer_,{rowVisual.x,rowVisual.y+4.0F,rowVisual.w,rowVisual.h},Color{4,9,16,static_cast<std::uint8_t>(35+hoverAmount*30)});Fill(renderer_,rowVisual,MixColor(pressed?Color{17,43,53}:unlocked?kPanel:Color{18,24,34},Color{43,83,96},hoverAmount));if(hoverAmount>0.03F)Outline(renderer_,{rowVisual.x-2,rowVisual.y-2,rowVisual.w+4,rowVisual.h+4},Color{kEcho.r,kEcho.g,kEcho.b,static_cast<std::uint8_t>(65+hoverAmount*115)});Outline(renderer_,rowVisual,pressed?kGold:focused?kAccent:MixColor(Color{48,67,87},kEcho,hoverAmount));if(pressed||(hoverAmount>0.03F&&!focused))Fill(renderer_,{rowVisual.x+4,rowVisual.y+4,pressed?4.0F:3.0F+3.0F*hoverAmount,rowVisual.h-8},pressed?kGold:kEcho);const int numberW=compact?52:72,statusW=compact?82:92;const int numberX=rtl?width-margin-numberW:margin+12;const int statusX=rtl?margin+12:width-margin-statusW;const int nameW=width-2*margin-numberW-statusW-44;const int nameX=rtl?margin+statusW+24:margin+numberW+24;Text(renderer_,unlocked?"0"+std::to_string(i+1):"LOCKED",static_cast<float>(numberX),static_cast<float>(y+(compact?14:22))-rowLift,compact?1:3,unlocked?kAccent:kMuted,static_cast<float>(numberW));Text(renderer_,levels[static_cast<std::size_t>(i)].data.name,static_cast<float>(nameX),static_cast<float>(y+(compact?10:22))-rowLift,compact?1:3,kText,static_cast<float>(nameW));const bool completed=(profile_.Data().completedMask&(1U<<static_cast<unsigned>(i)))!=0U;const std::string status=completed?"CLEARED":unlocked?"AVAILABLE":"LOCKED";Text(renderer_,levels[static_cast<std::size_t>(i)].objective,static_cast<float>(nameX),static_cast<float>(y+(compact?32:54))-rowLift,1,unlocked?kMuted:Color{65,79,95},static_cast<float>(nameW));Text(renderer_,status,static_cast<float>(statusX),static_cast<float>(y+(compact?14:24))-rowLift,1,completed?kAccent:unlocked?kGold:kMuted,static_cast<float>(statusW));}Button(renderer_,OffsetY(ButtonRect(width/2-100,height-(compact?54:80),200,compact?36:48),enterOffset),"BACK",selected_==static_cast<int>(levels.size()),false,hoverWeights_[std::min<std::size_t>(levels.size(),hoverWeights_.size()-1)]);if(!compact)CenterText(renderer_,"ESC BACK  |  ENTER PLAY",static_cast<float>(width)/2,static_cast<float>(height-24)+enterOffset,2,kMuted);PresentScreen();return;}
        if(screen_==Screen::Tutorial){
            const int panelW=std::min(760,width-32),panelH=std::min(440,height-100),left=width/2-panelW/2,top=height/2-panelH/2;const float panelY=static_cast<float>(top)+enterOffset;
            Fill(renderer_,{static_cast<float>(left),panelY,static_cast<float>(panelW),static_cast<float>(panelH)},Color{10,16,25,245});
            Outline(renderer_,{static_cast<float>(left),panelY,static_cast<float>(panelW),static_cast<float>(panelH)},kAccent);
            CenterText(renderer_,"HOW TO PLAY",static_cast<float>(width)/2,static_cast<float>(top+26)+enterOffset,height<600?2:3,kText);
            CenterText(renderer_,tutorialPages_[tutorialPage_].title,static_cast<float>(width)/2,static_cast<float>(top+72)+enterOffset,2,kGold);
            WrappedText(renderer_,tutorialPages_[tutorialPage_].body,static_cast<float>(left+34),static_cast<float>(top+112)+enterOffset,height<600?1:2,kText,static_cast<float>(panelW-68),4);
            CenterText(renderer_,"PAGE "+std::to_string(tutorialPage_+1)+" / "+std::to_string(tutorialPages_.size()),static_cast<float>(width)/2,static_cast<float>(top+panelH-94)+enterOffset,1,kMuted);
            const int buttonW=std::min(150,(panelW-48)/3),buttonH=38,buttonY=top+panelH-58;
            const bool rtl=content::IsRightToLeft(static_cast<content::Language>(gLanguage));
            const int menuX=rtl?left+panelW-buttonW-16:left+16,nextX=rtl?left+16:left+panelW-buttonW-16;
            Button(renderer_,OffsetY(ButtonRect(menuX,buttonY,buttonW,buttonH),enterOffset),"MENU",selected_==2,false,hoverWeights_[2]);
            Button(renderer_,OffsetY(ButtonRect(width/2-buttonW/2,buttonY,buttonW,buttonH),enterOffset),"PREV",selected_==0,tutorialPage_==0,hoverWeights_[0]);
            Button(renderer_,OffsetY(ButtonRect(nextX,buttonY,buttonW,buttonH),enterOffset),tutorialPage_+1<tutorialPages_.size()?"NEXT":"FINISH",selected_==1,false,hoverWeights_[1]);
            CenterText(renderer_,"LEFT / RIGHT OR ENTER TO NAVIGATE  |  ESC MENU",static_cast<float>(width)/2,static_cast<float>(top+panelH-18)+enterOffset,1,kMuted);
            PresentScreen();return;
        }
        if(screen_==Screen::Options){
            const bool compact=height<700;const int top=OptionsTop(height),step=OptionsStep(height),buttonH=OptionsButtonHeight(height),buttonW=std::min(560,width-32),left=width/2-buttonW/2;
            CenterText(renderer_,"OPTIONS",static_cast<float>(width)/2,(compact?24:48)+enterOffset,compact?3:4,kText);
            constexpr std::array<std::string_view,kOptionCount> labels{"LANGUAGE","DISPLAY MODE","RESOLUTION","MASTER VOLUME","SFX VOLUME","HIGH CONTRAST","REDUCED MOTION","BACK"};
            for(int i=0;i<kOptionCount;++i){
                const float y=static_cast<float>(top+i*step)+enterOffset;const bool focused=selected_==i;const float hover=hoverWeights_[static_cast<std::size_t>(i)];const bool pressed=hover>1.05F;const float hoverAmount=std::clamp(hover,0.0F,1.0F);
                const SDL_FRect rect{static_cast<float>(left),y,static_cast<float>(buttonW),static_cast<float>(buttonH)};
                const float lift=hoverAmount*2.5F;const SDL_FRect visual{rect.x,rect.y-lift,rect.w,rect.h};
                Fill(renderer_,{visual.x,visual.y+4.0F,visual.w,visual.h},Color{4,9,16,static_cast<std::uint8_t>(35+hoverAmount*30)});
                Fill(renderer_,visual,MixColor(pressed?Color{17,43,53}:focused?Color{32,63,73}:kPanel,Color{43,83,96},hoverAmount));
                if(hoverAmount>0.03F)Outline(renderer_,{visual.x-2.0F,visual.y-2.0F,visual.w+4.0F,visual.h+4.0F},Color{kEcho.r,kEcho.g,kEcho.b,static_cast<std::uint8_t>(65+hoverAmount*115)});
                Outline(renderer_,visual,pressed?kGold:focused?kAccent:MixColor(Color{49,68,87},kEcho,hoverAmount));
                if(focused||pressed||hoverAmount>0.03F)Fill(renderer_,{visual.x+4,visual.y+4,focused?5.0F:pressed?4.0F:3.0F+3.0F*hoverAmount,visual.h-8},pressed?kGold:focused?kAccent:kEcho);
                const bool rtl=content::IsRightToLeft(static_cast<content::Language>(gLanguage));
                const int labelX=rtl?left+190:left+16,valueX=rtl?left+16:left+buttonW-166;
                Text(renderer_,labels[static_cast<std::size_t>(i)],static_cast<float>(labelX),static_cast<float>(y+8)-lift,2,focused||hover>0.18F?kText:kMuted,static_cast<float>(buttonW-206));
                const auto value=OptionValue(i);
                if(!value.empty()) {
                    if(i==1) {
                        Text(renderer_,"<",static_cast<float>(valueX),static_cast<float>(y+10)-lift,1,kAccent,12.0F);
                        CenterText(renderer_,value,static_cast<float>(valueX+75),static_cast<float>(y+10)-lift,1,kAccent);
                        Text(renderer_,">",static_cast<float>(valueX+140),static_cast<float>(y+10)-lift,1,kAccent,12.0F);
                    } else {
                        const std::string shown=(i==0||i==2?value+"  v":value);
                        Text(renderer_,shown,static_cast<float>(valueX),static_cast<float>(y+10)-lift,1,kAccent,150.0F);
                    }
                }
            }
            CenterText(renderer_,"UP / DOWN: NAVIGATE  |  ENTER: OPEN / SELECT  |  LEFT / RIGHT: ADJUST",static_cast<float>(width)/2,static_cast<float>(height-22)+enterOffset,1,kMuted);
            DrawOptionSelector(width,height);
            PresentScreen();return;
        }
        if(screen_==Screen::Credits){const bool compact=height<700;CenterText(renderer_,"TRACELOOM",static_cast<float>(width)/2,compact?40:160,compact?3:4,kText);CenterText(renderer_,"A GAME ABOUT COOPERATING WITH YOUR PAST",static_cast<float>(width)/2,compact?90:235,compact?1:2,kAccent);CenterText(renderer_,"DESIGNED AND BUILT BY HK LABS",static_cast<float>(width)/2,compact?130:330,compact?1:2,kText);CenterText(renderer_,"TLE DETERMINISTIC SIMULATION",static_cast<float>(width)/2,compact?170:380,compact?1:2,kMuted);CenterText(renderer_,"SDL3  |  C++20  |  ORIGINAL PROCEDURAL VISUALS",static_cast<float>(width)/2,compact?200:430,1,kMuted);Button(renderer_,ButtonRect(width/2-100,height-80,200,48),"BACK",selected_==0,false,hoverWeights_[0]);CenterText(renderer_,"PRESS ESC TO RETURN",static_cast<float>(width)/2,static_cast<float>(height-24),compact?1:2,kMuted);PresentScreen();return;}
        if(screen_==Screen::Win){const bool compact=height<700;const int top=WinButtonTop(height),step=WinButtonStep(height),buttonH=WinButtonHeight(height),buttonW=std::min(400,width-40);const auto campaign=content::Campaign();const auto completed=static_cast<unsigned>(std::popcount(static_cast<unsigned>(profile_.Data().completedMask)));CenterText(renderer_,"THREAD COMPLETE",static_cast<float>(width)/2,compact?48:150,compact?3:4,kAccent);CenterText(renderer_,campaign[currentLevel_].data.name,static_cast<float>(width)/2,compact?94:218,compact?2:3,kText);CenterText(renderer_,"CHAPTER "+std::to_string(currentLevel_+1)+" / "+std::to_string(campaign.size()),static_cast<float>(width)/2,compact?124:262,1,kGold);CenterText(renderer_,"ECHOES SYNCHRONIZED",static_cast<float>(width)/2,compact?146:300,compact?1:2,kMuted);
            CenterText(renderer_,"ACTIONS "+std::to_string(playerActions_)+"  |  ATTEMPT "+std::to_string(levelRestarts_+1),static_cast<float>(width)/2,compact?168:324,1,kMuted);Fill(renderer_,{static_cast<float>(width/2-90),static_cast<float>(compact?194:340),180.0F,6.0F},Color{36,55,70});Fill(renderer_,{static_cast<float>(width/2-90),static_cast<float>(compact?194:340),180.0F*static_cast<float>(completed)/static_cast<float>(campaign.size()),6.0F},kAccent);if(currentLevel_+1<campaign.size()&&currentLevel_+1<profile_.Data().unlocked)CenterText(renderer_,"NEXT: "+std::string(campaign[currentLevel_+1].data.name),static_cast<float>(width)/2,compact?214:366,1,kText);else if(currentLevel_+1>=campaign.size())CenterText(renderer_,"CAMPAIGN COMPLETE",static_cast<float>(width)/2,compact?190:366,1,kGold);const char*labels[]{"NEXT LEVEL","REPLAY","LEVEL SELECT"};for(int i=0;i<3;++i)Button(renderer_,ButtonRect(width/2-buttonW/2,top+i*step,buttonW,buttonH),labels[i],selected_==i,i==0&&(currentLevel_+1>=campaign.size()||currentLevel_+1>=profile_.Data().unlocked),hoverWeights_[static_cast<std::size_t>(i)]);PresentScreen();return;}
    }
    SDL_Renderer*renderer_{};SDL_Window*window_{};SDL_Cursor*pointerCursor_{};Screen screen_{Screen::Main},previousScreen_{Screen::Main};bool running_{true};
    float mouseX_{-1.0F},mouseY_{-1.0F};int hovered_{-1};
    Screen lastRenderedScreen_{Screen::Main};Uint64 transitionStarted_{0};bool hasRenderedScreen_{false};
    struct Motion final { EntityId actor{};Cell from{},to{};Uint64 start{}; };
    struct DoorMotion final { EntityId door{};bool wasOpen{false};Uint64 start{}; };
    std::vector<Motion> motions_{};
    std::vector<DoorMotion> doorMotions_{};
    std::uint32_t playerActions_{0},levelRestarts_{0},recordedActions_{0};
    bool optionSelectorOpen_{false};
    int selectorOption_{-1},selectorIndex_{0},selectorScroll_{0};
    std::array<float,32> hoverWeights_{};Uint64 lastHoverUpdate_{0};
    struct TutorialPage final { std::string_view title; std::string_view body; };
    static constexpr std::array<TutorialPage,5> tutorialPages_{{
        {"REACH THE EXIT","Find the glowing exit tile. Walls block movement. Doors marked X are closed; doors marked O are open. Each level has a puzzle objective."},
        {"RECORD A PATH","Press R to start recording. Move or interact, then press R again to finish. The Echo replays that sequence from its starting tile."},
        {"ECHOES REMAIN","A finished Echo stays where its recording ends. Use it to hold a pressure plate or Echo-only plate while you take another route."},
        {"SWITCHES & DOORS","Stand next to a switch and press E, SPACE, or F. Echoes can interact too. Active mechanisms open their linked doors."},
        {"PLAN IN LAYERS","Build short recordings first, then add another track and move yourself. Up to four Echo tracks can cooperate. X restarts the level."}
    }};
    std::size_t tutorialPage_{0};

    ProfileStore profile_{};Audio audio_{};World world_{};EchoSystem echoes_{};EntityId player_{};WorldSnapshot initialSnapshot_{};
    std::vector<Track>tracks_{};GameplayRecorder recorder_{};Cell trackStart_{};bool recording_{false},recordStopRequested_{false};
    std::vector<Pending>pending_{};std::size_t currentLevel_{0};int selected_{0};ConfirmAction confirmAction_{ConfirmAction::None};std::uint64_t order_{1};std::string message_{};int messageTicks_{0};
};

} // namespace

int Run() {
    if(!SDL_Init(SDL_INIT_VIDEO)){std::cerr<<"SDL init failed: "<<SDL_GetError()<<"\n";return 1;}
    WindowPtr window{SDL_CreateWindow("TRACELOOM",kWindowWidth,kWindowHeight,SDL_WINDOW_RESIZABLE),SDL_DestroyWindow};
    if(!window){std::cerr<<"Window creation failed: "<<SDL_GetError()<<"\n";SDL_Quit();return 2;}
    RendererPtr renderer{SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer};
    if(!renderer){std::cerr<<"Renderer creation failed: "<<SDL_GetError()<<"\n";SDL_Quit();return 3;}
    (void)SDL_SetRenderDrawBlendMode(renderer.get(),SDL_BLENDMODE_BLEND);
    InitializeText(renderer.get());
    int result=0;
    {
        Game game{renderer.get(),window.get()};
        result=game.Run();
    } // Destroy Audio streams before SDL_Quit tears down the audio subsystem.
    ShutdownText();renderer.reset();window.reset();SDL_Quit();return result;
}
} // namespace traceloom

int tle::platform::Application::Run() noexcept {
    try { return traceloom::Run(); }
    catch(const std::exception& error){std::cerr<<"TRACELOOM fatal: "<<error.what()<<"\n";return 4;}
    catch(...){std::cerr<<"TRACELOOM fatal: unknown exception\n";return 4;}
}
