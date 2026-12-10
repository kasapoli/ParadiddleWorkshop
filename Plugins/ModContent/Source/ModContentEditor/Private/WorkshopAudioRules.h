#pragma once

#include "CoreMinimal.h"

namespace WorkshopAudioRules
{
// Relative to Content. Includes parent-folder notifications for moves/deletions.
bool IsRelevantContentPath(FString Path);
struct FMod
{
    FString Folder;
    int32 ChunkId = -1;
    bool bDesktop = false;
    bool bMobile = false;
};

// Returns false without producing rules if a folder/chunk assignment is ambiguous.
bool Generate(TArray<FMod> Mods, TMap<FString, FString>& Blocks, FString& Error);
// Updates only our marked region. Refuses malformed/duplicate markers.
bool Merge(const FString& Existing, const FString& Block, bool bPrepend, FString& Result, FString& Error);
}
