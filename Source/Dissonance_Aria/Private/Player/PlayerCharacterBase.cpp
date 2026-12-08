


#include "Player/PlayerCharacterBase.h"
#include "Player/PlayerControllerBase.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "BasicFunctions/GetGameInfo.h"

// Sets default values
APlayerCharacterBase::APlayerCharacterBase()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;


}

// Called when the game starts or when spawned
void APlayerCharacterBase::BeginPlay()
{
	Super::BeginPlay();

	SetSpeedByType(E_SpeedTypes::Walking);

	controller = Cast<APlayerControllerBase>(Controller);
}

// Called every frame
void APlayerCharacterBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
void APlayerCharacterBase::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* inputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		inputComponent->BindAction(move, ETriggerEvent::Triggered, this, &APlayerCharacterBase::Move);
		inputComponent->BindAction(jumpAction, ETriggerEvent::Started, this, &APlayerCharacterBase::PlayerJump);
		inputComponent->BindAction(jumpAction, ETriggerEvent::Completed, this, &APlayerCharacterBase::StopPlayerJump);
		inputComponent->BindAction(sprint, ETriggerEvent::Started, this, &APlayerCharacterBase::Sprint);
		inputComponent->BindAction(sprint, ETriggerEvent::Canceled, this, &APlayerCharacterBase::SprintCancel);
		inputComponent->BindAction(sprint, ETriggerEvent::Completed, this, &APlayerCharacterBase::SprintCancel);
		inputComponent->BindAction(pause, ETriggerEvent::Triggered, this, &APlayerCharacterBase::PauseGame);
		PlayerInputComponent->BindKey(EKeys::AnyKey, IE_Pressed, this, &APlayerCharacterBase::ReadAnyKey);

		if (useFreeCamera)
		{
			inputComponent->BindAction(look, ETriggerEvent::Triggered, this, &APlayerCharacterBase::Look);
		}
	}
}

void APlayerCharacterBase::Move_Implementation(const FInputActionValue& value)
{
	if (!canReadInput)
		return;

	FVector2D moveVector = value.Get<FVector2D>();
	
	AddMovementInput(GetActorRightVector(), moveVector.X);
	AddMovementInput(GetActorForwardVector(), moveVector.Y);
}

void APlayerCharacterBase::Sprint_Implementation()
{
	if (!canReadInput)
		return;

	SetSpeedByType(E_SpeedTypes::Running);
}

void APlayerCharacterBase::SprintCancel_Implementation()
{
	SetSpeedByType(E_SpeedTypes::Walking);
}

void APlayerCharacterBase::PlayerJump_Implementation()
{
	if (!canReadInput)
		return;

	if (!ableToJump)
		return;

	Jump();
}

void APlayerCharacterBase::StopPlayerJump_Implementation()
{
	StopJumping();
}

void APlayerCharacterBase::Look_Implementation(const FInputActionValue& value)
{
	FVector2D lookVector = value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		AddControllerYawInput(lookVector.X);
		AddControllerPitchInput(lookVector.Y);
	}
}

void APlayerCharacterBase::PauseGame_Implementation()
{
	if (!canPause)
		return;

	Cast<APlayerControllerBase>(GetController())->PausedGame();
	//GameInfoUtilities::PrintToScreen("Paused");
}

void APlayerCharacterBase::ReadAnyKey_Implementation(FKey pressedKey)
{
	if (!IsValid(controller))
		return;

	if (KeyboardOrGamepad(pressedKey) != controllerType)
	{
		controllerType = KeyboardOrGamepad(pressedKey);
		controller->OnSwapController.Broadcast(controllerType);
	}
	else
	{
		controllerType = KeyboardOrGamepad(pressedKey);
		controller->OnSwapController.Broadcast(controllerType);
	}
}


E_ControllerType APlayerCharacterBase::KeyboardOrGamepad(FKey pressedKey)
{
	if (pressedKey.IsGamepadKey())
	{
		return E_ControllerType::Controller;
	}
	if (pressedKey.IsTouch())
	{
		return E_ControllerType::Other;
	}
	else
	{
		return E_ControllerType::Keyboard;
	}
}

void APlayerCharacterBase::SetSpeedByType(E_SpeedTypes speedType)
{
	switch (speedType)
	{
		case E_SpeedTypes::Walking:
			GetCharacterMovement()->MaxWalkSpeed = walkSpeeds.walkSpeed * 100;
			break;
		case E_SpeedTypes::Running:
			GetCharacterMovement()->MaxWalkSpeed = walkSpeeds.runSpeed * 100;
			break;
		case E_SpeedTypes::Slowed:
			GetCharacterMovement()->MaxWalkSpeed = walkSpeeds.slowed * 100;
			GetWorld()->GetTimerManager().SetTimer(resetSpeed, this, &APlayerCharacterBase::ResetSpeed, 5);
			break;
	}
	currentSpeedType = speedType;
}

void APlayerCharacterBase::UpdateWalkSpeeds(FS_PlayerWalkSpeeds newSpeeds)
{
	walkSpeeds = newSpeeds;
	SetSpeedByType(currentSpeedType);
}

void APlayerCharacterBase::ResetSpeed()
{
	SetSpeedByType(E_SpeedTypes::Walking);
}