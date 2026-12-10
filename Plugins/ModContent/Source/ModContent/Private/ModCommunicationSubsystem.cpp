// Fill out your copyright notice in the Description page of Project Settings.


#include "ModCommunicationSubsystem.h"
#include "GameFramework/Actor.h"
#include "Components/PrimitiveComponent.h"

bool UModCommunicationSubsystem::GetCurrentSongJson(FJsonObjectWrapper& SongJson) const
{
	SongJson = FJsonObjectWrapper();
	// Parse a fresh object so Blueprint Set Field cannot mutate the app or another caller's data.
	return SongJsonOwner.IsValid() && !CurrentSongJsonText.IsEmpty()
		&& SongJson.JsonObjectFromString(CurrentSongJsonText);
}

void UModCommunicationSubsystem::SetCurrentSongJson(AActor* SongActor, const FString& JsonText)
{
	AActor* Previous = SongJsonOwner.Get();
	if (Previous)
	{
		Previous->OnDestroyed.RemoveDynamic(this, &UModCommunicationSubsystem::OnSongJsonOwnerDestroyed);
	}
	SongJsonOwner = SongActor;
	CurrentSongJsonText = IsValid(SongActor) ? JsonText : FString();
	if (IsValid(SongActor))
	{
		SongActor->OnDestroyed.AddUniqueDynamic(this, &UModCommunicationSubsystem::OnSongJsonOwnerDestroyed);
	}
}

void UModCommunicationSubsystem::OnSongJsonOwnerDestroyed(AActor* DestroyedActor)
{
	SetCurrentSongJson(nullptr, FString());
}

FRealtimeSongData UModCommunicationSubsystem::GetCurrentSongData()
{
	return RealtimeSongData;
	
}

void UModCommunicationSubsystem::LoadModMap(const TSoftObjectPtr<UWorld> MapToLoad)
{
	ModMapLoadCalled.Broadcast(MapToLoad);

}

void UModCommunicationSubsystem::AddModMapToMapList(const TSoftObjectPtr<UWorld>& MapToAdd, AActor* ModManagerActor,
	const FString& MapName, UTexture2D* MapIcon)
{
	if (AddMapToListRequestDelegate.IsBound())
	{
		AddMapToListRequestDelegate.Execute(MapToAdd, ModManagerActor, MapName, MapIcon);
	}
}

AActor* UModCommunicationSubsystem::SpawnModDrum(UClass* DrumClass, FVector SpawnPos)
{
	if (ModSpawnRequestDelegate.IsBound())
	{
		return ModSpawnRequestDelegate.Execute(DrumClass, SpawnPos);
	}
	return nullptr;
}

AActor* UModCommunicationSubsystem::GetModDrum(AActor* MainAppDrumActor)
{
	if (ModDrumGetRequestDelegate.IsBound())
	{
		return ModDrumGetRequestDelegate.Execute(MainAppDrumActor);
	}
	return nullptr;
}

FLinearColor UModCommunicationSubsystem::GetModDrumColor(EModDrumType ModDrumType)
{
	if (DrumColorRequestDelegate.IsBound())
	{
		return DrumColorRequestDelegate.Execute(ModDrumType);
	}
	return FLinearColor::Red;
}

ECollisionChannel UModCommunicationSubsystem::RequestLaserInteractionChannel()
{
	if (InterfaceLaserChannelRequestDelegate.IsBound())
	{
		return InterfaceLaserChannelRequestDelegate.Execute();
	}
	return ECollisionChannel::ECC_WorldDynamic;
}

bool UModCommunicationSubsystem::SetHighwayTrackOverrideClass(UClass* TrackOverrideClass, UClass* KickTrackOverrideClass)
{
	if (HighwayTrackOverrideSetDelegate.IsBound())
	{
		return HighwayTrackOverrideSetDelegate.Execute(TrackOverrideClass, KickTrackOverrideClass);
	}
	return false;
}



bool UModCommunicationSubsystem::SetHighwayNoteOverrideClasses(UClass* CircleNoteOverride,
                                                               UClass* RectangleClassOverride,
                                                               UClass* KickNoteOverrideClass,
                                                               UClass* BeatNoteOverrideClass)
{
	if (HighwayNoteOverrideSetDelegate.IsBound())
	{
		return HighwayNoteOverrideSetDelegate.Execute(CircleNoteOverride, RectangleClassOverride ,KickNoteOverrideClass,BeatNoteOverrideClass);
	}
	return false;
}

UClass* UModCommunicationSubsystem::GetHighwayTrackOverrideClass(EModTrackType TrackType)
{
	if (GetTrackOverrideDelegate.IsBound())
	{
		return GetTrackOverrideDelegate.Execute(TrackType);
	}
	return nullptr;
}

UClass* UModCommunicationSubsystem::GetHighwayNoteOverrideClass(EModNoteType NoteType)
{
	if (GetNoteOverrideDelegate.IsBound())
	{
		return GetNoteOverrideDelegate.Execute(NoteType);
	}
	return nullptr;
}

void UModCommunicationSubsystem::DisableHighwayTrackOverride()
{
	if (DisableHighwayTrackOverrideDelegate.IsBound())
	{
		DisableHighwayTrackOverrideDelegate.Execute();
	}
}

void UModCommunicationSubsystem::DisableHighwayNoteOverride()
{
	if (DisableHighwayNoteOverrideDelegate.IsBound())
	{
		DisableHighwayNoteOverrideDelegate.Execute();
	}
}

void UModCommunicationSubsystem::RequestManipulationModeSwitch(bool IsManipulationModeOn)
{
	if (RequestManipulationModeSwitchDelegate.IsBound())
	{
		RequestManipulationModeSwitchDelegate.Execute(IsManipulationModeOn);
	}
}

AActor* UModCommunicationSubsystem::GetDrumActorOfTrack(AActor* TrackOverrideActor)
{
	if (GetDrumActorOfTrackDelegate.IsBound())
	{
		return GetDrumActorOfTrackDelegate.Execute(TrackOverrideActor);
	}
	return nullptr;
}

bool UModCommunicationSubsystem::SetStartPointOfTrackManually(AActor* TrackOverrideActor, const FTransform& StartPoint)
{
	if (SetTrackStartPointDelegate.IsBound())
	{
		return SetTrackStartPointDelegate.Execute(TrackOverrideActor, StartPoint);
	}
	return false;
}

bool UModCommunicationSubsystem::SetEndPointOfTrackManually(AActor* TrackOverrideActor, const FTransform& EndPoint)
{
	if (SetTrackEndPointDelegate.IsBound())
	{
		return SetTrackEndPointDelegate.Execute(TrackOverrideActor, EndPoint);
	}
	return false;
}

void UModCommunicationSubsystem::SetStickMeshOverride(UStaticMesh* Mesh,const FTransform& TransformRelativeToReferenceMesh)
{
	if (RequestStickMeshOverrideDelegate.IsBound())
	{
		RequestStickMeshOverrideDelegate.Execute(Mesh,TransformRelativeToReferenceMesh);
	}
}

void UModCommunicationSubsystem::SetHeadsetMeshOverride(UStaticMesh* Mesh,
	const FTransform& TransformRelativeToReferenceMesh)
{
	if (RequestHeadsetMeshOverrideDelegate.IsBound())
	{
		RequestHeadsetMeshOverrideDelegate.Execute(Mesh,TransformRelativeToReferenceMesh);
	}
}

void UModCommunicationSubsystem::SetStickMaterialOverride(UMaterialInterface* Material, int MaterialIndex)
{
	if (RequestStickMaterialOverrideDelegate.IsBound())
	{
		RequestStickMaterialOverrideDelegate.Execute(Material, MaterialIndex);
	}
}

void UModCommunicationSubsystem::SetHeadsetMaterialOverride(UMaterialInterface* Material, int MaterialIndex)
{
	if (RequestHeadsetMaterialOverrideDelegate.IsBound())
	{
		RequestHeadsetMaterialOverrideDelegate.Execute(Material, MaterialIndex);
	}
}

void UModCommunicationSubsystem::ClearStickOverrides()
{
	if (DisableStickOverridesDelegate.IsBound())
	{
		DisableStickOverridesDelegate.Execute();
	}
}

void UModCommunicationSubsystem::ClearHeadsetOverrides()
{
	if (DisableHeadsetOverridesDelegate.IsBound())
	{
		DisableHeadsetOverridesDelegate.Execute();
	}
}

bool UModCommunicationSubsystem::RequestDeleteCurrentSong()
{
	if (RequestDeleteCurrentSongDelegate.IsBound())
	{
		return RequestDeleteCurrentSongDelegate.Execute();
	}
	return false;
}

bool UModCommunicationSubsystem::RequestSongPauseSwitch(bool IsPaused)
{
	if (RequestSongPauseSwitchDelegate.IsBound())
	{
		return RequestSongPauseSwitchDelegate.Execute(IsPaused);
	}
	return false;
}

void UModCommunicationSubsystem::RegisterStickComponents(AActor* Provider,
	UPrimitiveComponent* LeftStick, UPrimitiveComponent* LeftTip,
	UPrimitiveComponent* RightStick, UPrimitiveComponent* RightTip, bool bUsingSticks)
{
	if (!IsValid(Provider) || Provider->GetWorld() != GetWorld()) return;
	StickProvider = Provider;
	LeftStickComponent = LeftStick;
	LeftTipComponent = LeftTip;
	RightStickComponent = RightStick;
	RightTipComponent = RightTip;
	bPlayerUsingSticks = bUsingSticks;
}

void UModCommunicationSubsystem::SetUsingSticks(AActor* Provider, bool bUsingSticks)
{
	if (IsValid(Provider) && StickProvider.Get() == Provider) bPlayerUsingSticks = bUsingSticks;
}

void UModCommunicationSubsystem::UnregisterStickComponents(AActor* Provider)
{
	if (!Provider || StickProvider.Get() != Provider) return;
	StickProvider.Reset();
	LeftStickComponent.Reset();
	LeftTipComponent.Reset();
	RightStickComponent.Reset();
	RightTipComponent.Reset();
	bPlayerUsingSticks = false;
}

UPrimitiveComponent* UModCommunicationSubsystem::GetStickComponent(EModHand Hand) const
{
	if (!bPlayerUsingSticks || !StickProvider.IsValid()) return nullptr;
	UPrimitiveComponent* Component = nullptr;
	switch (Hand)
	{
	case EModHand::Left: Component = LeftStickComponent.Get(); break;
	case EModHand::Right: Component = RightStickComponent.Get(); break;
	default: return nullptr;
	}
	return Component && Component->GetWorld() == GetWorld() ? Component : nullptr;
}

UPrimitiveComponent* UModCommunicationSubsystem::GetStickTipComponent(EModHand Hand) const
{
	if (!bPlayerUsingSticks || !StickProvider.IsValid()) return nullptr;
	UPrimitiveComponent* Component = nullptr;
	switch (Hand)
	{
	case EModHand::Left: Component = LeftTipComponent.Get(); break;
	case EModHand::Right: Component = RightTipComponent.Get(); break;
	default: return nullptr;
	}
	return Component && Component->GetWorld() == GetWorld() ? Component : nullptr;
}

bool UModCommunicationSubsystem::GetStickPose(EModHand Hand, FTransform& StickWorldTransform,
	FVector& TipWorldPosition) const
{
	StickWorldTransform = FTransform::Identity;
	TipWorldPosition = FVector::ZeroVector;
	const UPrimitiveComponent* Stick = GetStickComponent(Hand);
	const UPrimitiveComponent* Tip = GetStickTipComponent(Hand);
	if (!Stick || !Tip) return false;
	StickWorldTransform = Stick->GetComponentTransform();
	TipWorldPosition = Tip->GetComponentLocation();
	return true;
}
