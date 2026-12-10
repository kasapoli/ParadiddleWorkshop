#include "WorkshopAudioRules.h"

namespace WorkshopAudioRules
{
static const FString Begin = TEXT("; BEGIN PARADIDDLE WORKSHOP AUDIO - GENERATED");
static const FString End = TEXT("; END PARADIDDLE WORKSHOP AUDIO - GENERATED");

bool IsRelevantContentPath(FString Path)
{
    Path.ReplaceInline(TEXT("\\"), TEXT("/"));
    TArray<FString> Parts;
    Path.ParseIntoArray(Parts, TEXT("/"), true);
    if (Parts.IsEmpty() || Parts.Contains(TEXT(".."))) return false;
    // A top-level folder may have been moved/deleted, including its Audio child.
    if (Parts.Num() == 1) return !Parts[0].Contains(TEXT("."));
    return Parts[1].Equals(TEXT("Audio"), ESearchCase::IgnoreCase);
}

bool Generate(TArray<FMod> Mods, TMap<FString, FString>& Blocks, FString& Error)
{
    Blocks.Empty();
    Error.Empty();
    Mods.Sort([](const FMod& A, const FMod& B) { return A.Folder < B.Folder; });
    TSet<FString> Folders;
    TSet<int32> Chunks;
    for (const FMod& Mod : Mods)
    {
        // Loader expects /Game/<ModName>/Audio, not arbitrary nested package paths.
        bool bSafeName = !Mod.Folder.IsEmpty();
        for (TCHAR C : Mod.Folder)
        {
            bSafeName &= FChar::IsAlnum(C) || C == TEXT('_') || C == TEXT('-');
        }
        if (!bSafeName || Mod.ChunkId <= 0 || Folders.Contains(Mod.Folder.ToLower()) || Chunks.Contains(Mod.ChunkId))
        {
            Error = FString::Printf(TEXT("Invalid or ambiguous audio mod '%s' (chunk %d). Use one directory label per mod, a unique positive chunk ID, and an alphanumeric/underscore/hyphen mod name."), *Mod.Folder, Mod.ChunkId);
            return false;
        }
        Folders.Add(Mod.Folder.ToLower());
        Chunks.Add(Mod.ChunkId);
    }

    FString Desktop, Mobile, Paks;
    for (const FMod& Mod : Mods)
    {
        if (Mod.bDesktop)
        {
            Desktop += FString::Printf(TEXT("+DirectoriesToAlwaysStageAsUFS=(Path=\"%s/Audio/Desktop\")\n"), *Mod.Folder);
        }
        if (Mod.bMobile)
        {
            Mobile += FString::Printf(TEXT("+DirectoriesToAlwaysStageAsUFS=(Path=\"%s/Audio/Mobile\")\n"), *Mod.Folder);
        }
        // Exclusions also protect against a manual rule staging the whole Audio folder.
        Paks += FString::Printf(TEXT("[PDWorkshopAudio_%d_ExcludeMobile]\nPlatforms=\"Windows\"\nbOverrideChunkManifest=true\nbExcludeFromPaks=true\n+Files=\".../Content/%s/Audio/Mobile/...\"\n\n"), Mod.ChunkId, *Mod.Folder);
        Paks += FString::Printf(TEXT("[PDWorkshopAudio_%d_ExcludeDesktop]\nPlatforms=\"Android\"\nbOverrideChunkManifest=true\nbExcludeFromPaks=true\n+Files=\".../Content/%s/Audio/Desktop/...\"\n\n"), Mod.ChunkId, *Mod.Folder);
        Paks += FString::Printf(TEXT("[PDWorkshopAudio_%d]\nPlatforms=\"Windows,Android\"\nbOnlyChunkedBuilds=true\nbOverrideChunkManifest=true\nbExcludeFromPaks=false\nOverridePaks=\"pakchunk%d\"\n+Files=\".../Content/%s/Audio/...\"\n\n"), Mod.ChunkId, Mod.ChunkId, *Mod.Folder);
    }
    const FString Section = TEXT("[/Script/UnrealEd.ProjectPackagingSettings]\n");
    Blocks.Add(TEXT("Windows/WindowsGame.ini"), Desktop.IsEmpty() ? FString() : Section + Desktop);
    Blocks.Add(TEXT("Android/AndroidGame.ini"), Mobile.IsEmpty() ? FString() : Section + Mobile);
    Blocks.Add(TEXT("DefaultPakFileRules.ini"), Paks);
    return true;
}

bool Merge(const FString& Existing, const FString& Block, bool bPrepend, FString& Result, FString& Error)
{
    FString Manual = Existing;
    const int32 Start = Manual.Find(Begin, ESearchCase::CaseSensitive);
    const int32 Finish = Manual.Find(End, ESearchCase::CaseSensitive);
    if ((Start == INDEX_NONE) != (Finish == INDEX_NONE) ||
        (Start != INDEX_NONE && (Finish < Start ||
        Manual.Find(Begin, ESearchCase::CaseSensitive, ESearchDir::FromStart, Start + Begin.Len()) != INDEX_NONE ||
        Manual.Find(End, ESearchCase::CaseSensitive, ESearchDir::FromStart, Finish + End.Len()) != INDEX_NONE)))
    {
        Error = TEXT("Malformed or duplicate generated audio markers; repair the configuration before regenerating.");
        return false;
    }
    if (Start != INDEX_NONE)
    {
        int32 After = Finish + End.Len();
        if (After < Manual.Len() && Manual[After] == TEXT('\r')) ++After;
        if (After < Manual.Len() && Manual[After] == TEXT('\n')) ++After;
        Manual.RemoveAt(Start, After - Start);
    }
    if (Block.IsEmpty())
    {
        Result = Manual;
        return true;
    }
    const FString Newline = Existing.Contains(TEXT("\r\n")) ? TEXT("\r\n") : TEXT("\n");
    FString Generated = Begin + TEXT("\n") + Block + End + TEXT("\n");
    Generated.ReplaceInline(TEXT("\n"), *Newline);
    // Keep generated regions self-contained; repeated runs must not add blank lines.
    if (bPrepend)
    {
        Result = Generated + Manual;
    }
    else
    {
        if (!Manual.IsEmpty() && !Manual.EndsWith(TEXT("\n"))) Manual += Newline;
        Result = Manual + Generated;
    }
    return true;
}
}
