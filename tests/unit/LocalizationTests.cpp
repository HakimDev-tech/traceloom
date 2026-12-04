#include "traceloom/Localization.hpp"

#include <gtest/gtest.h>

#include <array>
#include <string_view>

using traceloom::content::IsRightToLeft;
using traceloom::content::Language;
using traceloom::content::Localize;
using traceloom::content::Translate;

TEST(Localization, CoreNavigationIsTranslatedForEverySupportedLanguage) {
    constexpr std::array languages{Language::Arabic,Language::French,Language::English,Language::Spanish,Language::German,Language::Italian};
    constexpr std::array<std::string_view,6> expected{"رجوع","RETOUR","BACK","VOLVER","ZURÜCK","INDIETRO"};
    for(std::size_t i=0;i<languages.size();++i)EXPECT_EQ(Translate("BACK",languages[i]),expected[i]);
}

TEST(Localization, ArabicUsesRightToLeftLayout) {
    EXPECT_EQ(Translate("FIRST THREAD",Language::Arabic),"الخيط الأول");
    EXPECT_TRUE(IsRightToLeft(Language::Arabic));
    EXPECT_FALSE(IsRightToLeft(Language::French));
    EXPECT_FALSE(IsRightToLeft(Language::English));
}

TEST(Localization, DynamicHudCountersKeepTheirValuesAndTranslateLabels) {
    EXPECT_EQ(Localize("ACTIONS 12",Language::Arabic),"الحركات 12");
    EXPECT_EQ(Localize("ATTEMPT 3",Language::French),"TENTATIVE 3");
    EXPECT_EQ(Localize("TICK 42",Language::German),"TAKT 42");
}

TEST(Localization, CampaignNamesAreTranslatedInsideDynamicLabels) {
    EXPECT_EQ(Localize("NEXT: FIRST THREAD",Language::French),"SUIVANT: PREMIER FIL");
    EXPECT_EQ(Localize("LEVEL 2 DUAL SIGNAL",Language::Spanish),"NIVEL 2 SEÑAL DOBLE");
}

TEST(Localization, GameplayHudLabelsAreTranslatedForAllSixLanguages) {
    constexpr std::array languages{Language::Arabic,Language::French,Language::English,Language::Spanish,Language::German,Language::Italian};
    for(const auto language:languages) {
        EXPECT_NE(Translate("PLATES",language),"PLATES");
        EXPECT_NE(Translate("ECHO PLATES",language),"ECHO PLATES");
        EXPECT_NE(Translate("DOORS",language),"DOORS");
        EXPECT_NE(Translate("SWITCHES",language),"SWITCHES");
        EXPECT_NE(Translate("INTERACT",language),"INTERACT");
        EXPECT_NE(Translate("PAUSE",language),"PAUSE");
    }
    EXPECT_EQ(Localize("ECHO TRACKS: 2/3",Language::French),"PISTES D’ÉCHO: 2/3");
}

TEST(Localization, UnknownTextFallsBackWithoutCorruption) {
    constexpr std::string_view value="A future untranslated debug marker";
    EXPECT_EQ(Localize(value,Language::Italian),value);
}
