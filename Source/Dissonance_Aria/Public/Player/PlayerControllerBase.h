

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputMappingContext.h"
#include "Camera/CameraComponent.h"
#include "PlayerControllerBase.generated.h"

class APlayerCharacterBase;
class UPDA_Notes;
class UPDA_SongInfo;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSwapController, E_ControllerType, newController);

/**
 * 
 */
UCLASS()
class DISSONANCE_ARIA_API APlayerControllerBase : public APlayerController
{
	GENERATED_BODY()
	
protected:
#pragma region Inputs
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UInputMappingContext* basicMapping;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UInputMappingContext* freeLookMapping;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UInputMappingContext* explorationMapping;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UInputMappingContext* combatMapping;
#pragma endregion

	APlayerCharacterBase* playerBase;

	bool canGoBack;

	FTimerHandle canGoBackTimer;

public:
	virtual void BeginPlay() override;

	//Pause the game
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent)
	void PausedGame();

	//Set the current camera
	UFUNCTION(BlueprintCallable)
	void SetCurrentCamera(UCameraComponent* newCamera);

#pragma region Setup and down Combat Character
	UFUNCTION()
	void CombatStart();

	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category = "SetUp")
	void SwapUI(E_GameStateType newState);

	UFUNCTION(BlueprintCallable, Category = "Input")
	void DisconnentPlayerInput(int exp, int gold, const TArray<UPDA_InventoryPiece*>& equipment);

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Death")
	void PlayerDeath();
#pragma endregion

	UFUNCTION(BlueprintImplementableEvent)
	void PlayEndSequence();

#pragma region Music Minigame
	UFUNCTION(BlueprintImplementableEvent)
	void StartMinigame(UPDA_SongInfo* interactingSong);

	UFUNCTION(BlueprintImplementableEvent)
	void StopMinigame();
#pragma endregion

	UFUNCTION(BlueprintCallable)
	void CanGoBackToLevel();

	void BackToLevel();

	UFUNCTION(BlueprintImplementableEvent, Category = "Music Minigame")
	void SendNoteInput(UPDA_Notes* note);

	UFUNCTION(BlueprintImplementableEvent, Category = "Music Minigame")
	void SendPlayedSong(UPDA_SongInfo* playedSong);

	UPROPERTY(BlueprintCallable, BlueprintAssignable)
	FOnSwapController OnSwapController;
};
