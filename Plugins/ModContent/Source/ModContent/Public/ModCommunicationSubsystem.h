// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ModDataTypes.h"
#include "JsonObjectWrapper.h"
#include "ModCommunicationSubsystem.generated.h"

class UPrimitiveComponent;


DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FModDrumHit,const FModDrumHitStruct&,DrumHitData);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDrumCreated, AActor*, DrumActor,FActiveDrumData, DrumData);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDrumRemoved, AActor*, DrumActor);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSongCreated, const FSongCreateData&, SongData );
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSongFinished,const FModSongResultData&, SongResultData);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSongDeleted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSongTempoChanged,const FSongTempoData&, TempoData);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSongBeat,const FSongBeatData&, BeatData);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FFireModeSwitched, bool, IsFireModeOn);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSongTimeReset, float, NewSongTime);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSongPauseSwitch,bool,IsPaused);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSongNoteHit, bool, IsNoteMissed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FSongNoteHittable, FLinearColor ,NoteColor, AActor* ,ParadiddledDrumActor,AActor*, NoteActor);


DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FModMapLoadCalled,const TSoftObjectPtr<UWorld>&, ModMap);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLevelStreamCompleteDelegate,bool,IsSuccess);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLevelUnloadCompleteDelegate,bool,IsSuccess);


DECLARE_DELEGATE_RetVal_TwoParams(AActor*,FDrumSpawnRequestDelegate, UClass* ,FVector);
DECLARE_DELEGATE_RetVal_OneParam(AActor*, FModDrumGetRequestDelegate, AActor*);
DECLARE_DELEGATE_RetVal_OneParam(FLinearColor, FDrumColorRequestDelegate, EModDrumType);
DECLARE_DELEGATE_RetVal(ECollisionChannel,FInterfaceLaserChannelRequestDelegate);
DECLARE_DELEGATE_OneParam(FRequestManipulationModeSwitchDelegate,bool);
DECLARE_DELEGATE_RetVal_TwoParams(bool,FHighwayTrackOverrideSetDelegate,UClass*,UClass*);
DECLARE_DELEGATE(FDisableHighwayTrackOverride);
DECLARE_DELEGATE_RetVal_FourParams(bool,FHighwayNoteOverrideSetDelegate,UClass*,UClass*,UClass*,UClass*);
DECLARE_DELEGATE(FDisableHighwayNoteOverride);
DECLARE_DELEGATE_RetVal_OneParam(UClass*,FGetNoteOverride,EModNoteType);
DECLARE_DELEGATE_RetVal_OneParam(UClass*, FGetTrackOverride, EModTrackType);
DECLARE_DELEGATE_RetVal_OneParam(AActor*, FGetDrumActorOfTrack, AActor*);
DECLARE_DELEGATE_RetVal_TwoParams(bool, FSetTrackStartPoint, AActor*,const FTransform&);
DECLARE_DELEGATE_RetVal_TwoParams(bool, FSetTrackEndPoint, AActor*,const FTransform&);
DECLARE_DELEGATE_TwoParams(FRequestStickMeshOverride, UStaticMesh*,const FTransform&);
DECLARE_DELEGATE_TwoParams(FRequestHeadsetMeshOverride, UStaticMesh*,const FTransform&);
DECLARE_DELEGATE_TwoParams(FRequestStickMaterialOverride, UMaterialInterface*,int);
DECLARE_DELEGATE_TwoParams(FRequestHeadsetMaterialOverride, UMaterialInterface*,int);
DECLARE_DELEGATE(FDisableStickOverrides);
DECLARE_DELEGATE(FDisableHeadsetOverrides);
DECLARE_DELEGATE_RetVal(bool,FRequestDeleteCurrentSong);
DECLARE_DELEGATE_RetVal_OneParam(bool,FRequestSongPauseSwitch,bool);
DECLARE_DELEGATE_FourParams(FAddMapToListRequestDelegate,const TSoftObjectPtr<UWorld>&,AActor*,const FString&,UTexture2D*);

/**
 * 
 */
UCLASS()
class MODCONTENT_API UModCommunicationSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:

	//FUNCTIONS, VARIABLES AND DELEGATES TO BE USED BY MODDERS
	UFUNCTION(BlueprintCallable)
	FRealtimeSongData GetCurrentSongData();

	/** Reads the current world-space stick pose on demand. Available only while using sticks.
	 * On failure returns identity transform and zero tip position.
	 */
	UFUNCTION(BlueprintCallable, Category = "Modding|Sticks", meta = (ReturnDisplayName = "Is Available"))
	bool GetStickPose(EModHand Hand, FTransform& StickWorldTransform, FVector& TipWorldPosition) const;

	/** @return Returns a primitive component for the stick, and null outside stick mode.
	 */
	UFUNCTION(BlueprintPure, Category = "Modding|Sticks")
	UPrimitiveComponent* GetStickComponent(EModHand Hand) const;

	/** @return Returns the registered tip component while using sticks, otherwise null.
	 * This is not necessarily the stick's collision component.
	 */
	UFUNCTION(BlueprintPure, Category = "Modding|Sticks")
	UPrimitiveComponent* GetStickTipComponent(EModHand Hand) const;

	/** Returns a JSON snapshot of the most recently loaded song's .rlrr file. Includes unknown/custom fields.
	 * We recommend calling once after song creation and caching the result.
	 * Modifying the returned JSON does not affect the actual song data.
	 * 
	 * @return False when no song is active. 
	 */
	UFUNCTION(BlueprintCallable, Category = "Modding|Song", meta = (DisplayName = "Get Current Song JSON", ReturnDisplayName = "Found"))
	bool GetCurrentSongJson(FJsonObjectWrapper& SongJson) const;
	
	/** Call this function to load a mod map, Paradiddle uses level streaming to switch between environments
	 * @param MapToLoad Pointer to the Unreal Engine Level to be loaded
	 */
	UFUNCTION(BlueprintCallable)
	void LoadModMap(const TSoftObjectPtr<UWorld> MapToLoad);

	/** Call this function to add your mod map to the map list of the main app. This way, it will be possible to use
	 * Paradiddle's UI to load your mod maps. This is useful if you would like skip creating your own UI and utilize the existing features.
	 *@param MapToAdd pointer to the Unreal Engine Level desired to be added.
	 *@param ModManagerActor pointer to the manager actor of the mod, to be used for mapping
	 *@param MapName Name to be shown to the users
	 *@param MapIcon Icon to be shown to the users
	 */
	UFUNCTION(BlueprintCallable)
	void AddModMapToMapList(const TSoftObjectPtr<UWorld>& MapToAdd, AActor* ModManagerActor, const FString& MapName, UTexture2D* MapIcon);

	/**  Call this  to spawn a mod drum, spawning and registering to Communication Subsystem will be handled by the main app
	*
	*  @return Returns the spawned drum actor based on the drum actor class defined in the main app. DO NOT cast to
	*  your custom class.
	*/
	UFUNCTION(BlueprintCallable, Category = "ModDrums")
	AActor* SpawnModDrum(UClass* DrumClass, FVector SpawnPos);

	/**  Call this  to get the actor spawned from mod class. This can be cast to the mod drum class.
	* 
	*  MainAppDrumActor: Drum Actor spawned by the main application.
	*  @return Returns the mod drum actor associated with the main app actor.
	*  
	*/
	UFUNCTION(BlueprintCallable, Category = "ModDrums")
	AActor* GetModDrum(AActor* MainAppDrumActor);

	/**  Call this  to get the map of all currently active drums
	* 
	*  @return This map contains references to all the active drum actors in the app
	* The referenced actors are based on classes that belong to the main app.
	* DrumHit Delegate will be broadcasted referring to these actors.
	* Values of the map contain information on Drum Type and Color
	* Use GetModDrum function with these actors to access your custom classes
	* DO NOT MODIFY - HANDLED BY THE MAIN APP
	*/
	UFUNCTION(BlueprintCallable)
	const TMap<AActor*, FActiveDrumData>& GetActiveDrums() {return ActiveDrums;};

	/**  Call this function to get the  color used by the main app for the given drum type. Using matching colors
	 *  is recommended but not compulsory
	* 
	*  @return color for the drum type
	*/
	UFUNCTION(BlueprintCallable)
	FLinearColor GetModDrumColor(EModDrumType ModDrumType);

	/**  Call this function to get the collision channel of the UI interaction laser to set response
	 *  Main app will try to access PDModInteractionInterface functions once collision has been triggered
	* 
	*  @return Collision channel of the UI Interaction laser used in the main app
	*/
	UFUNCTION(BlueprintCallable)
	ECollisionChannel RequestLaserInteractionChannel();
	
	/**  Call this function to set the class to override the highway track
	 *  Beware that this class should be a child class of PDMHighwayTrackOverride class
	 *
	 *  @return returns true if override is successful, override will fail if track has already
	 *  been overridden
	*/
	UFUNCTION(BlueprintCallable)
	bool SetHighwayTrackOverrideClass(UClass* DefaultTrackOverrideClass, UClass* KickTrackOverrideClass);

	/**  Call this function to set the class to override the highway notes
	*  Beware that this class should be a child class of PDMHighwayNoteOverride class
	*	If you wish to override only one class, you can pass nullptr as an argument for the other.
	*	
	*  @return returns true if override is successful, override will fail if any one of the notes has already
	*  been overridden
	*/
	UFUNCTION(BlueprintCallable)
	bool SetHighwayNoteOverrideClasses(UClass* CircleNoteOverride , UClass* RectangleClassOverride, UClass* KickNoteOverrideClass, UClass* BeatNoteOverrideClass);

	/**  Call this function to get the current Track Override class
	*  It will return nullptr if there is no active override
	*	Might return override classes of other active mods. Beware when casting.
	*	
	*  @return current active track override  class, nullptr if none
	*/
	UFUNCTION(BlueprintCallable)
	UClass* GetHighwayTrackOverrideClass(EModTrackType TrackType);
	
	/**  Call this function to get the current Note Override class
	*  It will return nullptr if there is no active override
	*	Might return override classes of other active mods. Beware when casting.
	*	
	*  @return current active note override  class, nullptr if none
	*/
	UFUNCTION(BlueprintCallable)
	UClass* GetHighwayNoteOverrideClass(EModNoteType NoteType);

	/**  Call this function to disable Highway Track override
	*  
	*/
	UFUNCTION(BlueprintCallable)
	void DisableHighwayTrackOverride();
	
	/**  Call this function to disable Highway Note override
    *  
    */
	UFUNCTION(BlueprintCallable)
	void DisableHighwayNoteOverride();

	/**  Call this function to switch between play mode and manipulation mdoe
	*  Play Mode refers to player having drumsticks in hands and manipulation mode
	*  is the state in which player has controllers to manipulate the environment
	*/
	UFUNCTION(BlueprintCallable)
	void RequestManipulationModeSwitch(bool IsManipulationModeOn);

	/**  Call this function to get the Drum Actor with which the track is associated.
	 *  @return : Returns the drum actor defined in the main app. DO NOT cast to any drum override classes.
	 *  Use GetModDrum() function to access the actor, which can be cast
	*/
	UFUNCTION(BlueprintCallable)
	AActor* GetDrumActorOfTrack(AActor* TrackOverrideActor);

	/**  Call this function to set the start point of a track manually. Start point refers to the position from which
	 *  notes start moving on the highway. Setting a track position manually will prohibit some highway functions such as
	 *  automatic lane reordering based on drum positions. 
	*  @return : Returns true if the track position is set. 
	*/
	UFUNCTION(BlueprintCallable)
	bool SetStartPointOfTrackManually(AActor* TrackOverrideActor, const FTransform& StartPoint);

	/**  Call this function to set the end point of a track manually. End point refers to the position, to which notes move to get hit.
	 *  Setting a track position manually will prohibit some highway functions such as automatic lane reordering based on drum positions. 
	*  @return : Returns true if the track position is set. 
	*/
	UFUNCTION(BlueprintCallable)
	bool SetEndPointOfTrackManually(AActor* TrackOverrideActor, const FTransform& EndPoint);

	/**  Call this function to override the mesh used for drum sticks
	 *  @param  Mesh to be used as override mesh
	 *  @param TransformRelativeToReferenceMesh relative transform to the reference mesh provided in the ParadiddleWorkshop project
	*/
	UFUNCTION(BlueprintCallable)
	void SetStickMeshOverride(UStaticMesh* Mesh, const FTransform& TransformRelativeToReferenceMesh);

	/**  Call this function to override the mesh used for headset
	*  @param  Mesh to be used as override mesh
	*  @param TransformRelativeToReferenceMesh relative transform to the reference mesh provided in the ParadiddleWorkshop project
	*/
	UFUNCTION(BlueprintCallable)
	void SetHeadsetMeshOverride(UStaticMesh* Mesh, const FTransform& TransformRelativeToReferenceMesh);

	/**  Call this function to override the material of the drum sticks at the given index. Index 0 will be used if
	 *  the given index is out of the bounds of the material array of the stick mesh.
	 *  @param Material material to be applied
	 *  @param MaterialIndex index of the material to which new material will be applied. 0 by default
	*/
	UFUNCTION(BlueprintCallable)
	void SetStickMaterialOverride(UMaterialInterface* Material, int MaterialIndex = 0);

	/**  Call this function to override the material of the drum sticks at the given index.
	 *  @param Material material to be applied
	 *  @param MaterialIndex index of the material to which new material will be applied. 0 by default
	*/
	UFUNCTION(BlueprintCallable)
	void SetHeadsetMaterialOverride(UMaterialInterface* Material, int MaterialIndex = 0);

	/**  Call this function to clear all overrides applied to the drum sticks and revert to the basic skin.
	 *  Can be useful when switching between to overrides.
	*/
	UFUNCTION(BlueprintCallable)
	void ClearStickOverrides();
	
	/**  Call this function to clear all overrides applied to the headset mesh.
	 *  Can be useful when switching between to overrides.
	*/
	UFUNCTION(BlueprintCallable)
	void ClearHeadsetOverrides();
	
	/**  Call this function to delete the active song.
	*  @return Returns true if a song has been found and successfully deleted
	*/
	UFUNCTION(BlueprintCallable)
	bool RequestDeleteCurrentSong();

	/**  Call this switch the pause state of the current song.
	 *  @param IsPaused the desired pause state. True for paused. 
	*  @return Returns true if a song has been found and the pause state has been successfully switched
	*/
	UFUNCTION(BlueprintCallable)
	bool RequestSongPauseSwitch(bool IsPaused);

	/**  --- DO NOT CALL--- HANDLED BY MAIN APP
	*/
	/** MAIN APP ONLY: register once after pawn components exist; register again if replaced.
	 */
	UFUNCTION(BlueprintCallable, Category = "Modding|Internal")
	void RegisterStickComponents(AActor* Provider, UPrimitiveComponent* LeftStick, UPrimitiveComponent* LeftTip,
		UPrimitiveComponent* RightStick, UPrimitiveComponent* RightTip, bool bUsingSticks);

	/**  --- DO NOT CALL--- HANDLED BY MAIN APP
	*/
	UFUNCTION(BlueprintCallable, Category = "Modding|Internal")
	void SetUsingSticks(AActor* Provider, bool bUsingSticks);

	/**  --- DO NOT CALL--- HANDLED BY MAIN APP
	*/
	/** MAIN APP ONLY: Call on the registering pawn's EndPlay. */
	UFUNCTION(BlueprintCallable, Category = "Modding|Internal")
	void UnregisterStickComponents(AActor* Provider);

	
	/**  --- DO NOT CALL--- HANDLED BY MAIN APP
	*/
	UFUNCTION(BlueprintCallable)
	void AddActiveDrumForMod(AActor* DrumActor, FActiveDrumData DrumData)
	{
		ActiveDrums.Add(DrumActor, DrumData);
		DrumCreated.Broadcast(DrumActor,DrumData);
	};

	/**  --- DO NOT CALL--- HANDLED BY MAIN APP
	*/
	UFUNCTION(BlueprintCallable)
	void RemoveActiveDrumForMod(AActor* DrumActor)
	{
		ActiveDrums.Remove(DrumActor);
		DrumRemoved.Broadcast(DrumActor);
	};
	
	/** Subscribe to this to listen to drum hits including hits from the drums that does not belong to your mod. 
	 *	ONLY SUBSCRIBE, DO NOT BROADCAST - Only called from the main app both for mod and non-mod drums
	 */
	UPROPERTY(BlueprintAssignable, BlueprintCallable)
	FModDrumHit DrumHit;
	
	/** Broadcasted when a new drum is introduced to the scene. 
	 *	ONLY SUBSCRIBE, DO NOT BROADCAST - Only called from the main app both for mod and non-mod drums
	 */
	UPROPERTY(BlueprintAssignable, BlueprintCallable)
	FDrumCreated DrumCreated;
	
	/** Broadcasted when a drum is removed from the scene
	 *	ONLY SUBSCRIBE, DO NOT BROADCAST - Only called from the main app both for mod and non-mod drums
	 */
	UPROPERTY(BlueprintAssignable, BlueprintCallable)
	FDrumRemoved DrumRemoved;

	/** Broadcasted when a song gets created
	*	ONLY SUBSCRIBE, DO NOT BROADCAST - Only called from the main app 
	*/
	UPROPERTY(BlueprintAssignable, BlueprintCallable)
	FSongCreated SongCreated;
	
	/** Broadcasted when a song is completed (not deleted)
	*	ONLY SUBSCRIBE, DO NOT BROADCAST - Only called from the main app 
	*/
	UPROPERTY(BlueprintAssignable, BlueprintCallable)
	FSongFinished SongFinished;

	/** Broadcasted when a song is deleted (it may not be completed)
	*	ONLY SUBSCRIBE, DO NOT BROADCAST - Only called from the main app 
	*/
	UPROPERTY(BlueprintAssignable, BlueprintCallable)
	FSongDeleted SongDeleted;

	/** Broadcasted on every main and half beat during a song.
	*   ONLY SUBSCRIBE, DO NOT BROADCAST - Only called from the main app
	*/
	UPROPERTY(BlueprintAssignable, BlueprintCallable)
	FSongBeat SongBeat;
	
	/** Broadcasted every time the song tempo changes.
	*   ONLY SUBSCRIBE, DO NOT BROADCAST - Only called from the main app
	*/
	UPROPERTY(BlueprintAssignable, BlueprintCallable)
	FSongTempoChanged SongTempoChanged;
	
	/** Broadcasted when fire mode is enabled/disabled due to consecutive successful hits or a miss
	*	ONLY SUBSCRIBE, DO NOT BROADCAST - Only called from the main app 
	*/
	UPROPERTY(BlueprintAssignable, BlueprintCallable)
	FFireModeSwitched FireModeSwitched;
	
	/** Broadcasted when the song time is reset due to an event such as rewind, fast-forward etc.
	*	ONLY SUBSCRIBE, DO NOT BROADCAST - Only called from the main app 
	*/
	UPROPERTY(BlueprintAssignable, BlueprintCallable)
	FSongTimeReset SongTimeReset;

	/** Broadcasted when the song time is reset due to an event such as rewind, fast-forward etc.
	*	ONLY SUBSCRIBE, DO NOT BROADCAST - Only called from the main app 
	*/
	UPROPERTY(BlueprintAssignable, BlueprintCallable)
	FSongPauseSwitch SongPauseSwitch;

	/** Broadcasted when a song note has completed its lifetime, either by being hit successfully or by
	 * being missed
	*	ONLY SUBSCRIBE, DO NOT BROADCAST - Only called from the main app 
	*/
	UPROPERTY(BlueprintAssignable, BlueprintCallable)
	FSongNoteHit SongNoteHit;

	/** Broadcasted when a song note has entered the hit window 
	*	ONLY SUBSCRIBE, DO NOT BROADCAST - Only called from the main app 
	*/
	UPROPERTY(BlueprintAssignable, BlueprintCallable)
	FSongNoteHittable SongNoteHittable;

	//MAIN GAME FUNCTIONS VARIABLES AND DELEGATES

	UPROPERTY(BlueprintReadWrite)
	FRealtimeSongData RealtimeSongData;
	
	UPROPERTY(BlueprintAssignable, BlueprintCallable)
	FModMapLoadCalled ModMapLoadCalled;

	UPROPERTY(BlueprintAssignable, BlueprintCallable)
	FLevelStreamCompleteDelegate LevelStreamCompleteDelegate;

	UPROPERTY(BlueprintAssignable, BlueprintCallable)
	FLevelUnloadCompleteDelegate LevelUnloadCompleteDelegate;

	/**  This delegate is used to communicate with the main app package by the main app
	*  DO NOT BIND OR CALL MANUALLY
	*/
	FDrumSpawnRequestDelegate ModSpawnRequestDelegate;

	/**  This delegate is used to communicate with the main app package by the main app
	*  DO NOT BIND OR CALL MANUALLY
	*/
	FModDrumGetRequestDelegate ModDrumGetRequestDelegate;
	
	/**  This delegate is used to communicate with the main app package by the main app
	*  DO NOT BIND OR CALL MANUALLY
	*/
	FDrumColorRequestDelegate DrumColorRequestDelegate;

	/**  This delegate is used to communicate with the main app package by the main app
	*  DO NOT BIND OR CALL MANUALLY
	*/
	FInterfaceLaserChannelRequestDelegate InterfaceLaserChannelRequestDelegate;

	/**  This delegate is used to communicate with the main app package by the main app
	*  DO NOT BIND OR CALL MANUALLY
	*/
	FHighwayTrackOverrideSetDelegate HighwayTrackOverrideSetDelegate;

	/**  This delegate is used to communicate with the main app package by the main app
	*  DO NOT BIND OR CALL MANUALLY
	*/
	FDisableHighwayTrackOverride DisableHighwayTrackOverrideDelegate;

	/**  This delegate is used to communicate with the main app package by the main app
	*  DO NOT BIND OR CALL MANUALLY
	*/
	FRequestManipulationModeSwitchDelegate RequestManipulationModeSwitchDelegate;

	/**  This delegate is used to communicate with the main app package by the main app
	*  DO NOT BIND OR CALL MANUALLY
	*/
	FHighwayNoteOverrideSetDelegate HighwayNoteOverrideSetDelegate;

	/**  This delegate is used to communicate with the main app package by the main app
	*  DO NOT BIND OR CALL MANUALLY
	*/
	FDisableHighwayNoteOverride DisableHighwayNoteOverrideDelegate;

	/**  This delegate is used to communicate with the main app package by the main app
	*  DO NOT BIND OR CALL MANUALLY
	*/
	FGetNoteOverride GetNoteOverrideDelegate;

	/**  This delegate is used to communicate with the main app package by the main app
	*  DO NOT BIND OR CALL MANUALLY
	*/
	FGetTrackOverride GetTrackOverrideDelegate;

	/**  This delegate is used to communicate with the main app package by the main app
	*  DO NOT BIND OR CALL MANUALLY
	*/
	FGetDrumActorOfTrack GetDrumActorOfTrackDelegate;

	/**  This delegate is used to communicate with the main app package by the main app
	*  DO NOT BIND OR CALL MANUALLY
	*/
	FSetTrackEndPoint SetTrackEndPointDelegate;

	/**  This delegate is used to communicate with the main app package by the main app
	*  DO NOT BIND OR CALL MANUALLY
	*/
	FSetTrackStartPoint SetTrackStartPointDelegate;

	/**  This delegate is used to communicate with the main app package by the main app
	*  DO NOT BIND OR CALL MANUALLY
	*/
	FRequestStickMaterialOverride RequestStickMaterialOverrideDelegate;

	/**  This delegate is used to communicate with the main app package by the main app
	*  DO NOT BIND OR CALL MANUALLY
	*/
	FRequestStickMeshOverride RequestStickMeshOverrideDelegate;

	/**  This delegate is used to communicate with the main app package by the main app
	*  DO NOT BIND OR CALL MANUALLY
	*/
	FDisableStickOverrides DisableStickOverridesDelegate;

	/**  This delegate is used to communicate with the main app package by the main app
	*  DO NOT BIND OR CALL MANUALLY
	*/
	FRequestHeadsetMeshOverride RequestHeadsetMeshOverrideDelegate;

	/**  This delegate is used to communicate with the main app package by the main app
	*  DO NOT BIND OR CALL MANUALLY
	*/
	FRequestHeadsetMaterialOverride RequestHeadsetMaterialOverrideDelegate;

	/**  This delegate is used to communicate with the main app package by the main app
	*  DO NOT BIND OR CALL MANUALLY
	*/
	FDisableHeadsetOverrides DisableHeadsetOverridesDelegate;

	/**  This delegate is used to communicate with the main app package by the main app
	*  DO NOT BIND OR CALL MANUALLY
	*/
	FRequestDeleteCurrentSong RequestDeleteCurrentSongDelegate;

	/**  This delegate is used to communicate with the main app package by the main app
	*  DO NOT BIND OR CALL MANUALLY
	*/
	FRequestSongPauseSwitch RequestSongPauseSwitchDelegate;

	/**  This delegate is used to communicate with the main app package by the main app
	*  DO NOT BIND OR CALL MANUALLY
	*/
	FAddMapToListRequestDelegate AddMapToListRequestDelegate;
	
	/** Used by main app when a new song starts.
	*	DO NOT CALL MANUALLY 
	*/
	void SetCurrentSongJson(AActor* SongActor, const FString& JsonText);
private:

	/**  This map contains references to all the active drum actors in the app
	* The referenced actors are based on classes that belong to the main app.
	* DrumHit Delegate will be broadcasted referring to these actors.
	* Values of the map contain information on Drum Type and Color
	* Use GetModDrum function with these actors to access your custom classes
	*
	* DO NOT MODIFY - HANDLED BY THE MAIN APP
	*/
	UPROPERTY()
	TMap<AActor*, FActiveDrumData> ActiveDrums;

private:
	TWeakObjectPtr<AActor> SongJsonOwner;
	TWeakObjectPtr<AActor> StickProvider;
	TWeakObjectPtr<UPrimitiveComponent> LeftStickComponent;
	TWeakObjectPtr<UPrimitiveComponent> LeftTipComponent;
	TWeakObjectPtr<UPrimitiveComponent> RightStickComponent;
	TWeakObjectPtr<UPrimitiveComponent> RightTipComponent;
	bool bPlayerUsingSticks = false;
	FString CurrentSongJsonText;

	UFUNCTION()
	void OnSongJsonOwnerDestroyed(AActor* DestroyedActor);


};
