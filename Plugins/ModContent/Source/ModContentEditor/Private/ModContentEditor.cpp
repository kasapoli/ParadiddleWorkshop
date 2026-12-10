#include "WorkshopAudioRules.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Containers/Ticker.h"
#include "DirectoryWatcherModule.h"
#include "Engine/PrimaryAssetLabel.h"
#include "HAL/FileManager.h"
#include "IDirectoryWatcher.h"
#include "Logging/MessageLog.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "UObject/ObjectSaveContext.h"
#include "UObject/UObjectIterator.h"

DEFINE_LOG_CATEGORY_STATIC(LogWorkshopAudioPackaging, Log, All);

class FModContentEditorModule : public IModuleInterface
{
public:
    virtual void StartupModule() override
    {
        // Shared plugin is also in the main app: never edit its packaging configuration.
        if (IsRunningCommandlet() || FString(FApp::GetProjectName()) != TEXT("ParadiddleWorkshop")) return;
        Registry = &FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
        Added = Registry->OnAssetAdded().AddRaw(this, &FModContentEditorModule::AssetChanged);
        Removed = Registry->OnAssetRemoved().AddRaw(this, &FModContentEditorModule::AssetChanged);
        Renamed = Registry->OnAssetRenamed().AddLambda([this](const FAssetData& Asset, const FString&) { AssetChanged(Asset); });
        FilesLoaded = Registry->OnFilesLoaded().AddLambda([this]() { bDirty = true; });
        PreSave = FCoreUObjectDelegates::OnObjectPreSave.AddLambda([this](UObject* Object, FObjectPreSaveContext Context)
        {
            if (!Context.IsCooking() && Object->IsA<UPrimaryAssetLabel>()) Refresh();
        });
        PropertyChanged = FCoreUObjectDelegates::OnObjectPropertyChanged.AddLambda([this](UObject* Object, FPropertyChangedEvent&)
        {
            if (Object && Object->IsA<UPrimaryAssetLabel>()) Refresh();
        });
        WatchRoot = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir());
        if (IDirectoryWatcher* Watcher = FModuleManager::LoadModuleChecked<FDirectoryWatcherModule>(TEXT("DirectoryWatcher")).Get())
        {
            Watcher->RegisterDirectoryChangedCallback_Handle(WatchRoot,
                IDirectoryWatcher::FDirectoryChanged::CreateLambda([this](const TArray<FFileChangeData>& Changes)
                {
                    for (const FFileChangeData& Change : Changes)
                    {
                        FString Relative = FPaths::ConvertRelativePathToFull(Change.Filename);
                        if (FPaths::MakePathRelativeTo(Relative, *(WatchRoot + TEXT("/"))) &&
                            WorkshopAudioRules::IsRelevantContentPath(Relative))
                        {
                            bDirty = true;
                            break;
                        }
                    }
                }),
                DirectoryChanged, IDirectoryWatcher::WatchOptions::IncludeDirectoryChanges);
        }
        Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([this](float)
        {
            if (bDirty && Registry && !Registry->IsLoadingAssets()) Refresh();
            return true;
        }), 0.5f);
        bDirty = true;
    }

    virtual void ShutdownModule() override
    {
        FTSTicker::GetCoreTicker().RemoveTicker(Ticker);
        FCoreUObjectDelegates::OnObjectPreSave.Remove(PreSave);
        FCoreUObjectDelegates::OnObjectPropertyChanged.Remove(PropertyChanged);
        if (Registry && FModuleManager::Get().IsModuleLoaded(TEXT("AssetRegistry")))
        {
            Registry->OnAssetAdded().Remove(Added);
            Registry->OnAssetRemoved().Remove(Removed);
            Registry->OnAssetRenamed().Remove(Renamed);
            Registry->OnFilesLoaded().Remove(FilesLoaded);
        }
        if (auto* Module = FModuleManager::GetModulePtr<FDirectoryWatcherModule>(TEXT("DirectoryWatcher")))
        {
            if (auto* Watcher = Module->Get()) Watcher->UnregisterDirectoryChangedCallback_Handle(WatchRoot, DirectoryChanged);
        }
    }

private:
    void AssetChanged(const FAssetData& Asset)
    {
        const UClass* Class = Asset.GetClass();
        if (Asset.AssetClassPath == UPrimaryAssetLabel::StaticClass()->GetClassPathName() ||
            (Class && Class->IsChildOf(UPrimaryAssetLabel::StaticClass()))) bDirty = true;
    }

    void Report(const FString& Error)
    {
        if (LastError != Error)
        {
            UE_LOG(LogWorkshopAudioPackaging, Error, TEXT("%s"), *Error);
            FMessageLog Log(TEXT("PackagingResults"));
            Log.Error(FText::FromString(Error));
            Log.Notify(FText::FromString(TEXT("Workshop audio packaging needs attention")), EMessageSeverity::Error, true);
            LastError = Error;
        }
    }

    void Refresh()
    {
        if (!Registry || Registry->IsLoadingAssets() || bRefreshing) { bDirty = true; return; }
        TGuardValue<bool> Guard(bRefreshing, true);
        bDirty = false;
        TArray<FAssetData> Assets;
        Registry->GetAssetsByClass(UPrimaryAssetLabel::StaticClass()->GetClassPathName(), Assets, true);
        TSet<UPrimaryAssetLabel*> Labels;
        for (const FAssetData& Asset : Assets)
        {
            if (Asset.PackagePath.ToString().StartsWith(TEXT("/Game/")))
            {
                if (auto* Label = Cast<UPrimaryAssetLabel>(Asset.GetAsset())) Labels.Add(Label);
            }
        }
        // Include labels being saved/edited before the registry has recorded them.
        for (TObjectIterator<UPrimaryAssetLabel> It; It; ++It)
        {
            if (!It->IsTemplate() && IsValid(*It) && It->GetOutermost()->GetName().StartsWith(TEXT("/Game/"))) Labels.Add(*It);
        }
        TArray<WorkshopAudioRules::FMod> Mods;
        FString Error;
        for (UPrimaryAssetLabel* Label : Labels)
        {
            const FString PackageFolder = FPackageName::GetLongPackagePath(Label->GetOutermost()->GetName());
            const FString Folder = PackageFolder.RightChop(6); // /Game/
            const FString Audio = FPaths::Combine(FPaths::ProjectContentDir(), Folder, TEXT("Audio"));
            const bool bDesktop = IFileManager::Get().DirectoryExists(*FPaths::Combine(Audio, TEXT("Desktop")));
            const bool bMobile = IFileManager::Get().DirectoryExists(*FPaths::Combine(Audio, TEXT("Mobile")));
            if (!bDesktop && !bMobile) continue;
            if (!Label->bLabelAssetsInMyDirectory)
            {
                Error = FString::Printf(TEXT("Audio label '%s' must enable Label Assets In My Directory."), *Label->GetPathName());
                break;
            }
            Mods.Add({Folder, Label->Rules.ChunkId, bDesktop, bMobile});
        }
        TMap<FString, FString> Blocks;
        if (Error.IsEmpty()) WorkshopAudioRules::Generate(Mods, Blocks, Error);
        if (!Error.IsEmpty())
        {
            // Remove stale generated assignments rather than retain a previous chunk ID.
            Report(Error);
            FString Ignored;
            WorkshopAudioRules::Generate({}, Blocks, Ignored);
        }
        TMap<FString, FString> Writes;
        for (const auto& Pair : Blocks)
        {
            const FString Path = FPaths::Combine(FPaths::ProjectConfigDir(), Pair.Key);
            FString Existing, Merged, MergeError;
            if (IFileManager::Get().FileExists(*Path) && !FFileHelper::LoadFileToString(Existing, *Path))
            {
                Report(TEXT("Cannot read ") + Path); return;
            }
            if (!WorkshopAudioRules::Merge(Existing, Pair.Value, Pair.Key == TEXT("DefaultPakFileRules.ini"), Merged, MergeError))
            {
                Report(Path + TEXT(": ") + MergeError); return;
            }
            if (Existing != Merged)
            {
                if (IFileManager::Get().IsReadOnly(*Path)) { Report(TEXT("Configuration is read-only: ") + Path); return; }
                Writes.Add(Path, Merged);
            }
        }
        for (const auto& Pair : Writes)
        {
            IFileManager::Get().MakeDirectory(*FPaths::GetPath(Pair.Key), true);
            const FString Temp = Pair.Key + TEXT(".workshop-audio.tmp");
            if (!FFileHelper::SaveStringToFile(Pair.Value, *Temp, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) ||
                !IFileManager::Get().Move(*Pair.Key, *Temp, true, false))
            {
                Report(TEXT("Cannot update ") + Pair.Key); return;
            }
            UE_LOG(LogWorkshopAudioPackaging, Display, TEXT("Updated %s"), *Pair.Key);
        }
        if (Error.IsEmpty()) LastError.Empty();
    }

    IAssetRegistry* Registry = nullptr;
    TAtomic<bool> bDirty{false};
    bool bRefreshing = false;
    FString WatchRoot, LastError;
    FDelegateHandle Added, Removed, Renamed, FilesLoaded, PreSave, PropertyChanged, DirectoryChanged;
    FTSTicker::FDelegateHandle Ticker;
};

IMPLEMENT_MODULE(FModContentEditorModule, ModContentEditor)
