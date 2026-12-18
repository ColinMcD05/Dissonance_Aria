


#include "CombatSystem/CombatSystemComponent.h"
#include "Player/PlayerCharacterCombat.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Music/MusicManagerCombat.h"
#include "FMODEvent.h"
#include "FMODBlueprintStatics.h"

#pragma region General/Setup
// Sets default values for this component's properties
UCombatSystemComponent::UCombatSystemComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;
}


// Called when the game starts
void UCombatSystemComponent::BeginPlay()
{
	Super::BeginPlay();

	//Assigns owner for easier access
	owner = Cast<APlayerCharacterCombat>(GetOwner());

	//Gets world for easier access
	if (owner)
	{
		world = owner->GetWorld();
		OnComboDrop.AddUniqueDynamic(owner, &APlayerCharacterCombat::ResetCanMove);
	}
}
#pragma endregion

#pragma region Combat Setup 
void UCombatSystemComponent::SetUp(AMusicManagerCombat* music)
{
	musicManager = music;

	if (musicManager)
	{
		musicManager->OnBeat.AddUniqueDynamic(this, &UCombatSystemComponent::DownBeat);
	}


	isCharging = false;
	canCharge = true;

	comboBar = 0;
	combo = 0;
	OnComboChange.Broadcast(combo);
	OnComboBarChange.Broadcast(comboBar);
}
 
void UCombatSystemComponent::TearDown()
{
	if (musicManager)
	{
		musicManager->OnBeat.RemoveDynamic(this, &UCombatSystemComponent::DownBeat);
	}
	
	musicManager = nullptr;
}
#pragma endregion

#pragma region Input
//Reads player input
bool UCombatSystemComponent::ReadInput()
{
	if (!IsValid(musicManager))
	{
		GameInfoUtilities::PrintToScreen("Error: No Music Manager");
		return false;
	}

	goodAttack = true;

	if (!canReadInput || !canAttack)
	{
		//ameInfoUtilities::PrintToScreen("Bad");
		return false;
	}

	//GameInfoUtilities::PrintToScreen("Good");
	//Resets timer incase it was running
	GetWorld()->GetTimerManager().ClearTimer(resetComboTimer);

	//Get how close to beat input was
	float beatPosition = musicManager->GetHowCloseToBeat();

	int validity = CheckIfValidAttack(beatPosition);

	if (validity == NO_ATTACK)
	{
		return false;
	}

	//Validates attack input
	if (validity == BAD_ATTACK)
	{
		ResetCombo();
		goodAttack = false;
	}
	else
	{
		if (IsValid(shout))
			UFMODBlueprintStatics::PlayEvent2D(this, shout, true);
	}

	//Performs input
	PerformInput();

	//Set read input
	canReadInput = false;
	GetWorld()->GetTimerManager().SetTimer(readInputTimer, this, &UCombatSystemComponent::ResetReadInputs, 0.01f);

	GetWorld()->GetTimerManager().ClearTimer(resetAttackInfoTimer);
	GetWorld()->GetTimerManager().SetTimer(resetAttackInfoTimer, this, &UCombatSystemComponent::ResetAttackInfo, resetTime);

	canAttack = false;

	return true;
}

//Performs the input
void UCombatSystemComponent::PerformInput()
{
	if (!IsValid(musicManager))
		return;

	int beatPosition = musicManager->GetBeatInTimeSig(preBeatLeniency, postBeatLeniency);

	GameInfoUtilities::PrintToScreen(FString::FromInt(beatPosition));

	//Perform new combat directions
	switch (beatPosition)
	{
		case 1:
			previousDirection = E_CombatDirections::Down;
			break;
		case 2:
			previousDirection = E_CombatDirections::Right;
			break;
		case 3:
			previousDirection = E_CombatDirections::Left;
			break;
		case 4:
			previousDirection = E_CombatDirections::Up;
			break;
	}

	musicMult = MusicalMultiplier();

	UFMODBlueprintStatics::PlayEvent2D(this, attackSFX, true);

	if(goodAttack)
		combo++;

	if(combo < 5)
		UFMODBlueprintStatics::PlayEvent2D(this, comboSFX, true);
	else
		UFMODBlueprintStatics::PlayEvent2D(this, maxComboSFX, true);


	OnComboChange.Broadcast(combo);
}
#pragma endregion

#pragma region Attack
//Resets attack intfo
void UCombatSystemComponent::ResetAttackInfo()
{
	if (!canAttack)
		return;

	OnComboDrop.Broadcast();

	//Sets previous direction to none
	previousDirection = E_CombatDirections::None;

	GetWorld()->GetTimerManager().ClearTimer(resetAttackInfoTimer);
}

void UCombatSystemComponent::ResetOnDamage()
{
	OnComboDrop.Broadcast();

	//Sets previous direction to none
	previousDirection = E_CombatDirections::None;

	//Sets combo to 0
	combo = 0;
	OnComboChange.Broadcast(0);

	owner->ableToJump = true;

	canAttack = true;
	passedChargingBeats = 0;
	isCharging = false;
	ChangeChargeSuccess(E_ChargeState::NotCharged);
}

//Returns if the player can attack this turn
int UCombatSystemComponent::CheckIfValidAttack(float beatPosition)
{
	//Check if music manager exits
	if (!IsValid(musicManager))
		return NO_ATTACK;

	//If currently has attacked this beat, do not allow another attack
	if (lastAttackBeat == musicManager->GetFocusedBeat(preBeatLeniency, postBeatLeniency))
	{
		return NO_ATTACK;
	}

	//Set lastAttackBeat to the focus beat
	lastAttackBeat = musicManager->GetFocusedBeat(preBeatLeniency, postBeatLeniency);

	//Check song position
	if (beatPosition > preBeatLeniency && beatPosition < 1 - postBeatLeniency)
	{
		//DepleteBar(beatPosition * depletionMult);
		return BAD_ATTACK;
	}

	return GOOD_ATTACK;
}

//Deals damage to hit actor
void UCombatSystemComponent::DealDamage(AActor*& actorHit, FS_DamageInfo& damageInfo)
{
	//Gets damage actor and execute TakeDamage
	if (!actorHit || !actorHit->Implements<UDamageableInterface>())
	{
		return;
	}

	FS_DamageInfo changedDamage = damageInfo;

	if (goodAttack)
	{
		//changedDamage.damageAmount *= powerMult;
		if (musicMult > 0)
		{
			changedDamage.damageAmount *= musicMult;
		}
		if (combo > 0)
		{
			changedDamage.damageAmount += combo * 0.2f;
		}
		/*
		if (damageMults.Num() >= previousActions.Num())
		{
			//changedDamage.damageAmount *= damageMults[previousActions.Num() - 1];
		}
		if (previousActions.Num() && previousActions[previousActions.Num() - 1] == E_CombatActionType::HeavyAttack)
		{
			changedDamage.damageAmount *= 1.2f;
		}
		*/

		if (passedChargingBeats != 0)
		{
			changedDamage.damageAmount *= passedChargingBeats;
		}

		float comboBarMult = FMath::Clamp(combo / 5, 1, maxBarMult);

		RaiseBar(baseBarFill * comboBarMult * musicMult);
	}
	else
	{
		changedDamage.damageAmount = FMath::RandRange(3,8) * musicMult;
		RaiseBar(0.002f);
	}

	IDamageableInterface::Execute_TakeDamage(actorHit, changedDamage);
}

//Calculates multiplier for combos
float UCombatSystemComponent::MusicalMultiplier_Implementation()
{
	if (IsValid(musicManager))
		return 1;

	float multiplier = FMath::Abs(0.5f - musicManager->GetHowCloseToBeat());

	if (multiplier >= 0.5 - critRange)
	{
		return critDamage;
	}

	return multiplier + 0.8f;
}

bool UCombatSystemComponent::StartCharge()
{
	//Resets timer incase it was running
	GetWorld()->GetTimerManager().ClearTimer(resetAttackInfoTimer);
	GetWorld()->GetTimerManager().ClearTimer(resetComboTimer);

	//Get how close to beat input was
	float beatPosition = musicManager->GetHowCloseToBeat();

	if (isCharging || !CheckIfValidAttack(beatPosition) || !canCharge)
	{
		GameInfoUtilities::PrintToScreen("Charging");
		return false;
	}

	isCharging = true;
	canAttack = false;
	lastAttackBeat = musicManager->GetFocusedBeat(preBeatLeniency, postBeatLeniency);

	goodAttack = true;

	passedChargingBeats = 0;
	canCharge = false;
	Charge();

	GameInfoUtilities::PrintToScreen("Started");

	return true;
}

void UCombatSystemComponent::Charge()
{
	if (!isCharging || lastAttackBeat == musicManager->GetFocusedBeat(preBeatLeniency, postBeatLeniency) || chargeSuccess != E_ChargeState::NotCharged)
		return;

	if (passedChargingBeats < maxChargedBeat)
	{
		passedChargingBeats++;
		GameInfoUtilities::PrintToScreen("Going");
	}
	else
	{
		GetWorld()->GetTimerManager().SetTimer(chargeFailedTimer, this, &UCombatSystemComponent::ChargeFailed, postBeatLeniency * musicManager->GetSPB());
	}
}

void UCombatSystemComponent::StopCharge()
{
	if (!isCharging)
		return;

	if (!IsValid(musicManager))
		return;

	int beatPosition = musicManager->GetHowCloseToBeat();
	lastAttackBeat = musicManager->GetBeatInTimeSig();

	if(!CheckIfValidAttack(beatPosition))
	{
		//GameInfoUtilities::PrintToScreen("Bad Time");
		ChargeFlubbed();
	}
	else
	{
		//GameInfoUtilities::PrintToScreen("Good Time");
		ChargeAttack();
	}

	GetWorld()->GetTimerManager().SetTimer(resetChargeTimer, this, &UCombatSystemComponent::CanChargeAgain, 0.5f);
}

void UCombatSystemComponent::ChargeAttack()
{
	ChangeChargeSuccess(E_ChargeState::Success);
	//GameInfoUtilities::PrintToScreen(FString::FromInt(passedChargingBeats));
}

void UCombatSystemComponent::ChargeFlubbed()
{
	ChangeChargeSuccess(E_ChargeState::Failed);
}

void UCombatSystemComponent::ChargeFailed()
{
	if (!isCharging)
		return;

	GameInfoUtilities::PrintToScreen("Failed");

	ResetAttackInfo();

	ChangeChargeSuccess(E_ChargeState::Failed);

	GetWorld()->GetTimerManager().SetTimer(resetChargeTimer, this, &UCombatSystemComponent::CanChargeAgain, 0.5f);
}

void UCombatSystemComponent::CancelCharge()
{
	if (!isCharging)
		return;

	isCharging = false;
	OnChargeSuccessChange.Broadcast(E_ChargeState::NotCharged, 0);
	GetWorld()->GetTimerManager().SetTimer(resetChargeTimer, this, &UCombatSystemComponent::CanChargeAgain, 0.5f);
}

bool UCombatSystemComponent::GetChargeInfo(int& currentChargeCount)
{
	currentChargeCount = passedChargingBeats;
	return isCharging;
}

void UCombatSystemComponent::ChangeChargeSuccess(E_ChargeState newSuccess)
{
	chargeSuccess = newSuccess;

	OnChargeSuccessChange.Broadcast(chargeSuccess, passedChargingBeats);

	if(newSuccess != E_ChargeState::Success)
	{
		passedChargingBeats = 0;
	}

	if (newSuccess == E_ChargeState::NotCharged)
	{
		canAttack = true;
		isCharging = false;
		owner->ableToJump = true;
	}
}

bool UCombatSystemComponent::CanUseSpecial(float cost)
{
	//GameInfoUtilities::PrintToScreen(FString::Format(TEXT("{0}: {1}"), { cost, comboBar }));

	if (cost <= comboBar)
	{
		comboBar = FMath::Max(comboBar - cost, 0);
		OnComboBarChange.Broadcast(comboBar);
		return true;
	}
	else
	{
		if (IsValid(notEnoughBar))
			UFMODBlueprintStatics::PlayEvent2D(this, notEnoughBar, true);
		return false;
	}
}
#pragma endregion

#pragma region Combos
void UCombatSystemComponent::RaiseBar(float raiseAmount)
{
	bool notFull = true;
	if (comboBar == 1)
	{
		notFull = false;
	}
	

	comboBar = FMath::Clamp(comboBar + raiseAmount, 0, 1);
	OnComboBarChange.Broadcast(comboBar);

	if (comboBar == 1 && notFull)
	{
		UFMODBlueprintStatics::PlayEvent2D(this, comboBarFullSFX, true);
	}
}

void UCombatSystemComponent::DepleteBar(float depleteAmount)
{
	comboBar = FMath::Clamp(comboBar - depleteAmount, 0, 1);
	OnComboBarChange.Broadcast(comboBar);
}

void UCombatSystemComponent::ResetCombo()
{
	OnComboDrop.Broadcast();

	combo = 0;
	OnComboChange.Broadcast(0);
}
#pragma endregion

#pragma region Downbeat
//Looks at down beat
void UCombatSystemComponent::DownBeat()
{
	//Check if music manager exists
	if (musicManager == nullptr)
		return;

	if (isCharging && lastAttackBeat != musicManager->GetFocusedBeat(preBeatLeniency, postBeatLeniency))
	{
		Charge();
		return;
	}

	//Check if last attack equals the "focused" beat
	if (lastAttackBeat == musicManager->GetFocusedBeat(preBeatLeniency, postBeatLeniency))
	{
		return;
	}

	if(!canAttack)
		canAttack = true;

	/*
	if (previousDirection != E_CombatDirections::None)
	{
		//If last attack is different, set a timer to reset inputs
		GetWorld()->GetTimerManager().SetTimer(resetAttackInfoTimer, this, &UCombatSystemComponent::ResetAttackInfo, resetTime);
	}
	*/

	//Reset beat if timer is not active
	if (!GetWorld()->GetTimerManager().IsTimerActive(resetComboTimer))
	{
		double timeToReset = musicManager->GetSPB() * (3 + preBeatLeniency);

		GetWorld()->GetTimerManager().SetTimer(resetComboTimer, this, &UCombatSystemComponent::ResetCombo, timeToReset);
	}
}
#pragma endregion

#pragma region SetDodging
void UCombatSystemComponent::SetIsDodging(E_Directions directions)
{
	previousDirection = E_CombatDirections::None;

	if (directions == E_Directions::None)
	{
		if(IsValid(musicManager))
			lastAttackBeat = musicManager->GetFocusedBeat(preBeatLeniency, postBeatLeniency);
		
		canAttack = true;
		owner->ableToJump = true;

		ResetAttackInfo();
	}
	else
	{
		canAttack = false;
		owner->ableToJump = false;
		CancelCharge();
	}
}
#pragma endregion

#pragma region Old
/*
//Adds action type to combat queue
void UCombatSystemComponent::AddToCombatQueue(E_CombatActionType action)
{
	//Checks if can add input, then add input
	if (canReadInput)
	{
		if (queueCount < MAX_COMBO_LENGTH)
		{
			combatQueue.Enqueue(action);
			queueCount++;

			//Read input
			ReadCombatQueue();
			if (owner)
			{
				musicMults.Add(owner->MusicalMultiplier());
			}

			timeBetweenInput = 0;
			canReadInput = false;
			world->GetTimerManager().SetTimer(readInputOnlyTimer, this, &UCombatSystemComponent::ResetReadInputsOnly, 0.1f, false);
		}
	}
}

//Reads the combat queue and performs actions based on it
void UCombatSystemComponent::ReadCombatQueue()
{
	//Checks if the player is currently able to attack
	if (!canAttack)
	{
		//Ensures that the timer has started or not. If it hasn't, start the timer.
		if (world->GetTimerManager().IsTimerActive(combatTimer))
		{
			return;
		}
		world->GetTimerManager().SetTimer(combatTimer, this, &UCombatSystemComponent::ResetCanAttack, 0.1f, false);

		return;
	}

	//Check if the combat queue is empty
	if (combatQueue.IsEmpty())
	{
		return;
	}

	tickUp = false;

	//Inizialize some variables
	IAttacksInterface* attacker = Cast<IAttacksInterface>(owner);
	E_CombatActionType nextAction;
	combatQueue.Dequeue(nextAction);

	//Looks at the tail of queue and perform correlated actions. Then Pop
	switch (nextAction)
	{
		case E_CombatActionType::HeavyAttack:

			if (attacker)
			{

				//waitTime = attacker->Execute_HeavyAttack(Cast<UObject>(attacker), previousActions, false);
				if (previousActions.Num() == 0)
				{
					downSwing = true;
				}
				else
				{
					E_CombatActionType prev = previousActions[previousActions.Num() - 1];
					switch (prev)
					{
						case E_CombatActionType::HeavyAttack:
							if(previousActions.Num() == 2 && previousActions[0] == E_CombatActionType::HeavyAttack)
							{
								downSwing = true;
							}
							else
							{
								upSwing = true;
							}
							break;
						case E_CombatActionType::LightAttack:
							downSwing = true;
							break;
					}
				}
				previousActions.Add(E_CombatActionType::HeavyAttack);

			}
			break;
		case E_CombatActionType::LightAttack:
			if (attacker)
			{
				//waitTime = attacker->Execute_LightAttack(Cast<UObject>(attacker), previousActions);

				if (previousActions.Num() == 0)
				{
					leftSwing = true;
				}
				else
				{
					E_CombatActionType prev = previousActions[previousActions.Num() - 1];
					switch (prev)
					{
						case E_CombatActionType::HeavyAttack:
							rightSwing = true;
							break;
						case E_CombatActionType::LightAttack:
							if (previousActions.Num() == 1)
							{
								rightSwing = true;
							}
							else
							{
								leftSwing = true;
							}
							break;
					}
				}

				previousActions.Add(E_CombatActionType::LightAttack);

			}
			break;
	}

	//Ensures players can no longer attack
	canAttack = false;
}
*/
/*
//Resets ability to read inputs
void UCombatSystemComponent::ResetReadInputs()
{
	//Allows player to attack
	canReadInput = true;
	canAttack = true;
	didCharge = false;

	//Empty queue
	combatQueue.Empty();
	queueCount = 0;
	previousActions.Empty();
	powerMult = 1;
	musicMults.Empty();
}

void UCombatSystemComponent::QueueCountUp()
{
	if (timeBetweenInput < maxTimeBetweenInput && tickUp)
	{
		timeBetweenInput += world->DeltaTimeSeconds;
		GetWorld()->GetTimerManager().SetTimerForNextTick(this, &UCombatSystemComponent::QueueCountUp);
	}
	else if (tickUp)
	{
		ResetQueue(0.1f);
	}
}

//Resets the can attack variable to true
void UCombatSystemComponent::ResetCanAttack()
{
	//Lets player attack and recall read combat
	canAttack = true;
	//ReadCombatQueue();
}
*/

/*Emptys the queue and waits to let players attack
* @param waitTime The time the animation takes to play before player can attack again
*/
/*
void UCombatSystemComponent::ResetQueue(float waitTime)
{
	//Clears timer
	world->GetTimerManager().ClearTimer(combatTimer);

	//Prevents player from attack of inpit reading
	canReadInput = false;
	canAttack = false;

	//Empty queue
	combatQueue.Empty();
	queueCount = 0;
	previousActions.Empty();
	powerMult = 1;

	musicMults.Empty();

	//Sets timer
	world->GetTimerManager().SetTimer(queueTimer, this, &UCombatSystemComponent::ResetReadInputs, waitTime, false);
}

void UCombatSystemComponent::AttackFinished()
{
	//Set all bool values for animation to 0
	upSwing = false;
	downSwing = false;
	leftSwing = false;
	rightSwing = false;

	if (previousActions.Num() >= MAX_COMBO_LENGTH)
	{
		//Prevents player from attack of inpit reading

		canReadInput = false;
		canAttack = false;

		/*
		world->GetTimerManager().ClearTimer(readInputOnlyTimer);
		world->GetTimerManager().ClearTimer(queueTimer);
		world->GetTimerManager().SetTimer(queueTimer, this, &UCombatSystemComponent::ResetReadInputs, .5f, false);
	}
	else
	{
		canAttack = true;
		//ReadCombatQueue();
		//timeBetweenInput = 0; 
		//tickUp = true;
		//QueueCountUp();
	}
	didCharge = false;
}
*/
#pragma endregion