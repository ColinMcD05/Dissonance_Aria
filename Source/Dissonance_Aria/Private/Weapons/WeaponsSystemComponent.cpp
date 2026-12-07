


#include "Weapons/WeaponsSystemComponent.h"
#include "Player/PlayerCharacterCombat.h"

// Sets default values for this component's properties
UWeaponsSystemComponent::UWeaponsSystemComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bTickEvenWhenPaused = false;
}


// Called when the game starts
void UWeaponsSystemComponent::BeginPlay()
{
	Super::BeginPlay();
}


// Called every frame
void UWeaponsSystemComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

#pragma region Weapons
//Spawns in the weapons
void UWeaponsSystemComponent::SpawnWeapons(UInventoryComponent* inventory, APlayerCharacterCombat* thisPlayer)
{
	if (!IsValid(inventory))
		return;

	player = thisPlayer;

	//Collect the inventory weapon
	FS_WeaponInfo* weaponOne = inventory->GetWeapon();
	//Create first weapon
	if (weaponOne)
	{
		//Create the spawn parameters
		FActorSpawnParameters spawnParams;
		spawnParams.Owner = player;
		spawnParams.Instigator = player->GetInstigator();

		//Spawn and initialize weapons
		if (weaponOne->weaponActor)
		{
			currentHeldWeapon = GetWorld()->SpawnActor<AWeaponActor>(weaponOne->weaponActor, player->GetActorTransform(), spawnParams);
			currentHeldWeapon->InitializeWeapon(player, *weaponOne);

			//Attach to component
			currentHeldWeapon->AttachToComponent(player->GetMesh(), FAttachmentTransformRules::SnapToTargetIncludingScale, "Weapon");
			currentHeldWeapon->Activate();
			player->UpdateWalkSpeeds(currentHeldWeapon->GetStats().speeds);
		}
	}

	//Setup Tunings
	equippedTunings = inventory->GetEquippedTunings();

	currentTuning = baseTuning;
	OnChangeMusic.Broadcast(static_cast<int8>(currentTuning->genre));
	GiveTuningInfo();

	GetWorld()->GetTimerManager().SetTimer(swapTuningTimer, this, &UWeaponsSystemComponent::ResetCanSwapTuning, 3, false);

	inventory->GetInventory().AddUnique(baseTuning);
}
#pragma endregion

void UWeaponsSystemComponent::CombatEntered(UInventoryComponent* inventory)
{
	if (!IsValid(inventory))
		return;

	//Setup Tunings
	equippedTunings = inventory->GetEquippedTunings();
	currentTuning = baseTuning;
	OnChangeMusic.Broadcast(static_cast<int8>(currentTuning->genre));
	GiveTuningInfo();

	GetWorld()->GetTimerManager().SetTimer(swapTuningTimer, this, &UWeaponsSystemComponent::ResetCanSwapTuning, 3, false);
	player->UpdateWalkSpeeds(currentHeldWeapon->GetStats().speeds);
}

#pragma region Tuning
//Swap weapon tunings
void UWeaponsSystemComponent::SwapTunings(int tuning)
{
	if (tuning == -1)
	{
		currentTuning = baseTuning;
	}
	else
	{
		currentTuning = equippedTunings[tuning];
	}

	//GameInfoUtilities::PrintToScreen(FString::SanitizeFloat(static_cast<int8>(currentTuning->genre)));
	//GameInfoUtilities::PrintToScreen(currentTuning->name);

	OnChangeMusic.Broadcast(static_cast<int8>(currentTuning->genre));
	OnTuningSwapped.Broadcast(tuning);
	GiveTuningInfo();

	canSwapTuning = false;
	GetWorld()->GetTimerManager().SetTimer(swapTuningTimer, this, &UWeaponsSystemComponent::ResetCanSwapTuning, 1, false);
}

//Check if can tune. -1 return to basic tuning. -2 no tuning
int UWeaponsSystemComponent::CanTune(int tuning, TArray<E_QTEInput>& qteInputs)
{
	if (!canSwapTuning || equippedTunings.Num() <= tuning || tuning < -1)
		return -2;

	if (tuning < 0)
	{
		if (currentTuning == baseTuning)
			return -2;

		qteInputs = baseTuning->qteInputs;
		return -1;
	}
	if (currentTuning == equippedTunings[tuning] || equippedTunings[tuning]->genre == E_Genre::None)
	{
		return -2;
	}

	qteInputs = equippedTunings[tuning]->qteInputs;
	return tuning;
}

void UWeaponsSystemComponent::GiveTuningInfo()
{
	int level = FMath::Clamp(currentHeldWeapon->GetWeaponInfo().level, 0, currentTuning->statsTable->GetRowNames().Num());

	FS_Stats* stats = currentTuning->statsTable->FindRow<FS_Stats>(FName(*FString::FromInt(level)), "", true);

	currentHeldWeapon->ChangeWeaponStats(stats);

	player->UpdateHealth(stats->maxHP);
	player->UpdateWalkSpeeds(stats->speeds);
}
#pragma endregion

#pragma region Resetters
//Resets if tuning can swap
void  UWeaponsSystemComponent::ResetCanSwapTuning()
{
	canSwapTuning = true;
}
#pragma endregion

void UWeaponsSystemComponent::CopyTunings(UInventoryComponent* inventory)
{
	TArray <UPDA_Tuning*>& tunings = inventory->GetEquippedTunings();

	for (int i = 0; i < inventory->GetEquippedTunings().Num(); i++)
	{

	}
}

#pragma region Specials
float UWeaponsSystemComponent::GetSpecialCost()
{
	if (IsValid(currentTuning))
		return currentTuning->comboCost;

	else
		return -1;
}

float UWeaponsSystemComponent::GetSpecialAttackDamage()
{
	if (!IsValid(currentTuning) || !IsValid(currentTuning->statsTable) || !IsValid(currentHeldWeapon))
		return 0;

	FS_Stats* stats = currentTuning->statsTable->FindRow<FS_Stats>(FName(*FString::FromInt(currentHeldWeapon->GetWeaponInfo().level)), "", true);

	if (stats == nullptr)
		return 0;

	return stats->specialDamage;
}
#pragma endregion

#pragma region Old
/*
//Get current weapon type
E_WeaponType UWeaponsSystemComponent::GetCurrentWeaponType()
{
	if (currentHeldWeapon)
	{
		return currentHeldWeapon->GetWeaponInfo().weaponType;
	}
	else
	{
		return E_WeaponType::Greatsword;
	}
}

//Swaps weapons
bool UWeaponsSystemComponent::SwapWeapons(AWeaponActor*& swapTo, int whichWeapon)
{
	//Check if can swap weapon
	if (canSwapWeapon)
	{
		//Check if weapon to swap to is not current weapon
		if (swapTo != currentHeldWeapon)
		{
			//Temporarily hold info
			AWeaponActor* tempWeapon = currentHeldWeapon;

			//swap weapons
			currentHeldWeapon = storedWeapon;
			currentHeldWeapon->Activate();
			//change stats
			if (APlayerCharacterCombat* player = Cast<APlayerCharacterCombat>(GetOwner()))
			{
				player->UpdateWalkSpeeds(currentHeldWeapon->GetStats().speeds);
			}

			storedWeapon = tempWeapon;
			storedWeapon->Deactivate();
			canSwapWeapon = false;

			//Timer to hold swap weapons
			GetWorld()->GetTimerManager().SetTimer(swapWeaponsTimer, this, &UWeaponsSystemComponent::ResetCanSwapWeapon, 2, false);

			//Broadcast tuning and weapons
			OnWeaponSwapped.Broadcast(whichWeapon);
			OnTuningSwapped.Broadcast(0);
			OnChangeMusic.Broadcast(static_cast<int32>(currentHeldWeapon->GetWeaponInfo().genre));

			return true;
		}
		return false;
	}

	return false;
}
*/
#pragma endregion