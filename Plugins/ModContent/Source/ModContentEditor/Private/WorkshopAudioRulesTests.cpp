#include "WorkshopAudioRules.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorkshopAudioRulesTest, "Paradiddle.Workshop.AudioPackagingRules",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWorkshopAudioRulesTest::RunTest(const FString&)
{
    TestTrue(TEXT("Mod folder removal"), WorkshopAudioRules::IsRelevantContentPath(TEXT("TestMod")));
    TestTrue(TEXT("Audio folder creation"), WorkshopAudioRules::IsRelevantContentPath(TEXT("TestMod/Audio/Desktop")));
    TestTrue(TEXT("Bank change"), WorkshopAudioRules::IsRelevantContentPath(TEXT("TestMod\\Audio\\Mobile\\Drums.bank")));
    TestFalse(TEXT("Unrelated asset"), WorkshopAudioRules::IsRelevantContentPath(TEXT("TestMod/Textures/Icon.uasset")));
    TestFalse(TEXT("Root asset"), WorkshopAudioRules::IsRelevantContentPath(TEXT("DemoMap.umap")));
    TestFalse(TEXT("Outside content"), WorkshopAudioRules::IsRelevantContentPath(TEXT("../Other/Audio")));
    TMap<FString, FString> Blocks;
    FString Error;
    TestTrue(TEXT("Valid audio mod"), WorkshopAudioRules::Generate({{TEXT("TestMod"), 1001, true, true}}, Blocks, Error));
    TestTrue(TEXT("Desktop is staged on Windows"), Blocks[TEXT("Windows/WindowsGame.ini")].Contains(TEXT("TestMod/Audio/Desktop")));
    TestFalse(TEXT("Mobile is not staged on Windows"), Blocks[TEXT("Windows/WindowsGame.ini")].Contains(TEXT("TestMod/Audio/Mobile")));
    TestTrue(TEXT("Mobile is staged on Android"), Blocks[TEXT("Android/AndroidGame.ini")].Contains(TEXT("TestMod/Audio/Mobile")));
    TestTrue(TEXT("Chunk matches label"), Blocks[TEXT("DefaultPakFileRules.ini")].Contains(TEXT("OverridePaks=\"pakchunk1001\"")));

    const FString Manual = TEXT("; Manual settings\r\n[Other]\r\nValue=PreserveMe\r\n");
    FString First, Second, Removed;
    TestTrue(TEXT("Merge"), WorkshopAudioRules::Merge(Manual, Blocks[TEXT("DefaultPakFileRules.ini")], true, First, Error));
    TestTrue(TEXT("Manual content preserved"), First.EndsWith(Manual));
    TestTrue(TEXT("Repeat merge"), WorkshopAudioRules::Merge(First, Blocks[TEXT("DefaultPakFileRules.ini")], true, Second, Error));
    TestEqual(TEXT("Idempotent"), First, Second);
    TestTrue(TEXT("Remove generated rules"), WorkshopAudioRules::Merge(First, TEXT(""), true, Removed, Error));
    TestEqual(TEXT("Original content restored"), Manual, Removed);
    TestTrue(TEXT("Append staging"), WorkshopAudioRules::Merge(Manual, Blocks[TEXT("Windows/WindowsGame.ini")], false, First, Error));
    WorkshopAudioRules::Merge(First, Blocks[TEXT("Windows/WindowsGame.ini")], false, Second, Error);
    TestEqual(TEXT("Staging is idempotent"), First, Second);

    TestFalse(TEXT("Malformed marker rejected"), WorkshopAudioRules::Merge(TEXT("; BEGIN PARADIDDLE WORKSHOP AUDIO - GENERATED\n"), TEXT("test"), true, First, Error));
    TestFalse(TEXT("Duplicate chunk rejected"), WorkshopAudioRules::Generate({{TEXT("A"), 1, true, false}, {TEXT("B"), 1, false, true}}, Blocks, Error));
    TestFalse(TEXT("Duplicate folder rejected"), WorkshopAudioRules::Generate({{TEXT("A"), 1, true, false}, {TEXT("a"), 2, false, true}}, Blocks, Error));
    TestFalse(TEXT("Chunk zero rejected"), WorkshopAudioRules::Generate({{TEXT("A"), 0, true, false}}, Blocks, Error));
    TestFalse(TEXT("Unassigned chunk rejected"), WorkshopAudioRules::Generate({{TEXT("A"), -1, true, false}}, Blocks, Error));
    TestFalse(TEXT("Nested folder rejected"), WorkshopAudioRules::Generate({{TEXT("A/B"), 1, true, false}}, Blocks, Error));
    TestTrue(TEXT("No audio clears all blocks"), WorkshopAudioRules::Generate({}, Blocks, Error));
    for (const auto& Pair : Blocks) TestTrue(TEXT("Empty block"), Pair.Value.IsEmpty());
    return true;
}
#endif
