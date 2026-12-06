

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputAction.h"
#include "Player/PlayerWalkSpeeds.h"
#include "Input/ControllerTypeInfo.h"
#include "PlayerCharacterBase.generated.h"

class APlayerControllerBase;

UCLASS()
class DISSONANCE_ARIA_API APlayerCharacterBase : public ACharacter
{
	GENERATED_BODY()

private:

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inputs", meta = (AllowPrivateAccess = "true"))
	UInputAction* move;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inputs", meta = (AllowPrivateAccess = "true"))
	UInputAction* sprint;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inputs", meta = (AllowPrivateAccess = "true"))
	UInputAction* jumpAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inputs", meta = (AllowPrivateAccess = "true"))
	UInputAction* pause;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inputs", meta = (AllowPrivateAccess = "true"))
	UInputAction* look;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	bool useCamera;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Speed", meta = (AllowPrivateAccess = "true"))
	FS_PlayerWalkSpeeds walkSpeeds;

	E_SpeedTypes currentSpeedType;

	FTimerHandle resetSpeed;
protected:

	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	bool canPause = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	bool useFreeCamera;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	float freeCameraRotationUpperLimit = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	float freeCameraRotationLowerLimit = -15;

	APlayerControllerBase* controller;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "GameStateInfo", meta = (AllowPrivateAccess = "true"))
	E_ControllerType controllerType = E_ControllerType::Keyboard;

public:	
	bool canReadInput = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Jumping")
	bool ableToJump = true;

	// Sets default values for this character's properties
	APlayerCharacterBase();

	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void Move(const FInputActionValue& value);

	UFUNCTION(BlueprintCallable)
	void SetCanPause(bool pauseCan) { canPause = pauseCan; }

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void Sprint();

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void SprintCancel();

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void PlayerJump();

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void StopPlayerJump();

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void Look(const FInputActionValue& value);

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void PauseGame();

	bool GetUseFreeCamera() { return useFreeCamera; }

	UFUNCTION(BlueprintCallable)
	void SetSpeedByType(E_SpeedTypes speedType);

	void UpdateWalkSpeeds(FS_PlayerWalkSpeeds newSpeeds);

	void ResetSpeed();

	UInputAction* GetMove() { return move; }

	//Read end combat
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Input")
	void ReadAnyKey(FKey pressedKey);

	E_ControllerType KeyboardOrGamepad(FKey pressedKey);

	UFUNCTION(BlueprintCallable)
	void CanMove(bool newMovement) { canReadInput = newMovement; }
};