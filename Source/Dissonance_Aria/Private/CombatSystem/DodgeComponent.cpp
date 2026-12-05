


#include "CombatSystem/DodgeComponent.h"
#include "Player/PlayerCharacterCombat.h"
#include "KismetAnimationLibrary.h"
#include "Music/MusicManagerCombat.h"
#include "Kismet/GameplayStatics.h"
#include "FMODBlueprintStatics.h"
#include "FMODEvent.h"

// Sets default values for this component's properties
UDodgeComponent::UDodgeComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called when the game starts
void UDodgeComponent::BeginPlay()
{
	Super::BeginPlay();

	player = Cast<APlayerCharacterCombat>(GetOwner());
}

void UDodgeComponent::SetUp(AMusicManagerCombat* music)
{
	musicManager = music;
}

void UDodgeComponent::StartDodge(E_Directions direction)
{
	if (dodging || !IsValid(musicManager))
	{
		//GEngine->AddOnScreenDebugMessage(-1, 2, FColor::Yellow, FString::Printf(TEXT("dodging: %d, valid: %d"), dodging, IsValid(musicManager)));
		return;
	}

	if (direction == E_Directions::None)
		direction = E_Directions::Backward;

	dodging = true;

	if (musicManager->GetBPM() <= 0.)
	{
		EndDodge();
		return;
	}

	timeToDodge = (60 / musicManager->GetBPM()) * 0.5;

	OnDodge.Broadcast(direction);

	float timing = FMath::Abs(0.5 - musicManager->GetHowCloseToBeat()) + 0.5f;
	float distance = baseDistance;

	switch (direction)
	{
		case E_Directions::Forward:
			if (IsValid(up))
				UFMODBlueprintStatics::PlayEvent2D(this, up, true);

			endPoint = player->GetActorForwardVector();
			break;
		case E_Directions::Left:
			if (IsValid(left))
				UFMODBlueprintStatics::PlayEvent2D(this, left, true);

			endPoint = player->GetActorRightVector() * -1;
			break;
		case E_Directions::Backward:
			if (IsValid(down))
				UFMODBlueprintStatics::PlayEvent2D(this, down, true);

			endPoint = player->GetActorForwardVector() * -1;
			break;
		case E_Directions::Right:
			if (IsValid(right))
				UFMODBlueprintStatics::PlayEvent2D(this, right, true);

			endPoint = player->GetActorRightVector();
			break;
		default:
		case E_Directions::None:
			dodging = false;
			return;
			break;
	}

	if (timing < 0.5 + perfectDodgeRange)
	{
		distance = baseDistance * perfectDodgeMult;
	}
	else
	{
		distance = baseDistance * (timing + 0.2);
	}

	FVector tempEndPoint = player->GetActorLocation() + distance * endPoint;

	CalculateDodgeDistance(distance, tempEndPoint);

	endPoint = player->GetActorLocation() + distance * endPoint;

	speed = distance/timeToDodge;

	GetWorld()->GetTimerManager().SetTimer(dodgeTimer, this, &UDodgeComponent::EndDodge, timeToDodge);
	Dodge();
}

void UDodgeComponent::Dodge()
{
	if (!dodging)
		return;

	if (!IsValid(player))
	{
		EndDodge();
		return;
	}

	if (player->GetActorLocation().Equals(endPoint, 0.1f))
	{
		player->SetActorLocation(endPoint);
		EndDodge();
	}
	else 
	{
		FVector newPosition = FMath::VInterpConstantTo(player->GetActorLocation(), endPoint, GetWorld()->DeltaTimeSeconds, speed);
		
		//GEngine->AddOnScreenDebugMessage(-1, 2, FColor::Yellow, FString::SanitizeFloat(newPosition.X).Append(FString::SanitizeFloat(newPosition.Y)).Append(FString::SanitizeFloat(newPosition.Z)));

		player->SetActorLocation(newPosition);
		
		GetWorld()->GetTimerManager().SetTimerForNextTick(this, &UDodgeComponent::Dodge);
	}
}

void UDodgeComponent::CalculateDodgeDistance(float& distance, FVector tempEndPoint)
{

	FHitResult hit;

	UKismetSystemLibrary::LineTraceSingle(this, player->GetActorLocation(), tempEndPoint, UEngineTypes::ConvertToTraceType(ECC_GameTraceChannel5),
		false, {}, EDrawDebugTrace::None, hit, true);

	if (hit.bBlockingHit)
	{
		distance = hit.Distance - 50;
	}

	tempEndPoint.Z = player->GetMesh()->GetSocketLocation("Top").Z;

	UKismetSystemLibrary::LineTraceSingle(this, player->GetMesh()->GetSocketLocation("Top"), tempEndPoint, UEngineTypes::ConvertToTraceType(ECC_GameTraceChannel5),
		false, {}, EDrawDebugTrace::None, hit, true);

	if (hit.bBlockingHit && distance > hit.Distance)
		distance = hit.Distance - 50;

	tempEndPoint.Z = player->GetMesh()->GetSocketLocation("Bottom").Z;

	UKismetSystemLibrary::LineTraceSingle(this, player->GetMesh()->GetSocketLocation("Bottom"), tempEndPoint, UEngineTypes::ConvertToTraceType(ECC_GameTraceChannel5),
		false, {}, EDrawDebugTrace::None, hit, true);

	if (hit.bBlockingHit && distance > hit.Distance)
		distance = hit.Distance - 50;
}

void UDodgeComponent::EndDodge()
{
	OnDodge.Broadcast(E_Directions::None);
	dodging = false;
}

void UDodgeComponent::ResetDodge()
{
	OnDodge.Broadcast(E_Directions::None);
	dodging = false;
}