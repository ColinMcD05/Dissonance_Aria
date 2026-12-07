

#pragma once

#include "CoreMinimal.h"
#include "Inventory/InventoryComponent.h"
#include "Player/PlayerCharacterBase.h"
#include "Camera/CameraComponent.h"
#include "Music/SongInfo.h"
#include "FMODBlueprintStatics.h"
#include "PlayerCharacterExploration.generated.h"

class AFixedCamera;
class AFogMinigame;
class APlayerControllerBase;

#define MAX_NOTES 6

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChangeMusicPlaying, bool, isPlaying);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPerformMinigame, bool, performed);

/**
 * 
 */
UCLASS()
class DISSONANCE_ARIA_API APlayerCharacterExploration : public APlayerCharacterBase
{
	GENERATED_BODY()
	
private:

#pragma region Components
	UInventoryComponent* inventory;

	APlayerControllerBase* controller;
#pragma endregion

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	float rotationSpeed = 6;

#pragma region Camera
	UCameraComponent* currentCamera;

	FVector forward;
	FVector right;
#pragma endregion

#pragma region Inputs
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inputs", meta = (AllowPrivateAccess = "true"))
	UInputAction* interactInput;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inputs", meta = (AllowPrivateAccess = "true"))
	UInputAction* startSongInput;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inputs", meta = (AllowPrivateAccess = "true"))
	UInputAction* modifySongInput;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inputs", meta = (AllowPrivateAccess = "true"))
	UInputAction* performSongInput;
#pragma endregion

#pragma region Interaction
	AActor* interactingActor;
#pragma endregion

#pragma region Music Minigame
	bool performingMinigame;

	TArray<UPDA_Notes*> notes;

	AFogMinigame* currentMinigame;

	FTimerHandle minigameDoneTimer;

	FFMODEventInstance currentSong;
#pragma endregion

#pragma region Dialogue
	bool inDialogue;
#pragma endregion

	int songModifier = 0;

protected:
	virtual void BeginPlay() override;

public:

	virtual void Move_Implementation(const FInputActionValue& value) override;

	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

#pragma region Movement
	//Set the new forward
	void SetNewForward();

	//Set the new rotation
	void SetRotation(FVector2D moveVector);
#pragma endregion

#pragma region Interaction
	UFUNCTION(BlueprintNativeEvent, Category = "Interact")
	void Interact();

	UFUNCTION(BlueprintCallable, Category = "Interact")
	void SetInteractingObject(AActor* newInteractingActor, bool leaving = false);

	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category = "Interact")
	void ChangeInteractingUI(bool on);
#pragma endregion

	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category = "Interact")
	void OpenCutscene();

#pragma region Camera
	//Set current camera
	UFUNCTION(BlueprintCallable)
	void SetCurrentCamera(UCameraComponent* newCamera);

	UFUNCTION(BlueprintCallable)
	void SetBestCamera();

	//Get the nearest camera
	//AFixedCamera* FindNearestCamera();
#pragma endregion

#pragma region Music Minigame
	void MinigameStarted();

	void MinigameStopped();

	void MinigameDone();

	UFUNCTION(BlueprintImplementableEvent, Category = "Music Minigame")
	void MinigameStateSwapped(bool state);

	void PerformSong(const FInputActionValue& value);

	UFUNCTION(BlueprintImplementableEvent, Category = "Music Minigame")
	UPDA_Notes* GetNoteFromInput(int input);

	void ModifySongOn();

	void ModifySongOff();

	void SetCurrentMinigame(AFogMinigame* newMinigame) { currentMinigame = newMinigame; }
#pragma endregion

#pragma region Dialogue
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	void SetInDialogue(bool newInDialogue);
#pragma endregion

#pragma region Delegates
	UPROPERTY(BlueprintAssignable)
	FOnChangeMusicPlaying OnChangeMusicPlaying;

	UPROPERTY(BlueprintAssignable)
	FOnPerformMinigame OnPerformMinigame;
#pragma endregion
};