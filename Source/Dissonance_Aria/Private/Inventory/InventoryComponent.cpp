


#include "Inventory/InventoryComponent.h"

#pragma region General adn Setup
// Sets default values for this component's properties
UInventoryComponent::UInventoryComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;
}


// Called when the game starts
void UInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
}

// Called every frame
void UInventoryComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

}

void UInventoryComponent::SettingInventory()
{
	expMult = 1;
	goldMult = 1;

	foundSongs = startingSongs;

	inventory.Append(startingTunings);
	inventory.Append(foundSongs);
	inventory.Append(gainedEquipment);
}
#pragma endregion

void UInventoryComponent::CombatEnd(int gainedExp, int gainedGold, const TArray<UPDA_InventoryPiece*>& equipment)
{
	weapon.exp.currentExperience += gainedExp * expMult;
	LevelUp(&weapon, MAX_LEVEL);
	AddGold(gainedGold);

	for (UPDA_InventoryPiece* newItem : equipment)
	{
		GainItem(newItem);
	}
}

#pragma region Inventory
void UInventoryComponent::GainItem(UPDA_InventoryPiece* newItem)
{
	E_ItemType gainedType = newItem->itemType;

	if (inventory.Contains(newItem))
	{
		if (gainedType == E_ItemType::Potion)
		{
			return;
		}
		//return;
	}

	switch (gainedType)
	{
	case  E_ItemType::Equipment:
		if(UPDA_Equipment* newEquipment = Cast<UPDA_Equipment>(newItem))
			GainEquipment(newEquipment);
		break;
	case E_ItemType::Tuning:
		if (UPDA_Tuning* newTuning = Cast<UPDA_Tuning>(newItem))
			GainTuning(newTuning);
		break;
	case E_ItemType::Song:
		if (UPDA_SongInfo* newSong = Cast<UPDA_SongInfo>(newItem))
		{
			foundSongs.AddUnique(newSong);
			inventory.AddUnique(newSong);
		}
		break;
	case E_ItemType::Potion:
		break;
	}
}

void UInventoryComponent::RemoveItem(UPDA_InventoryPiece* lostItem)
{
	E_ItemType gainedType = lostItem->itemType;

	switch (gainedType)
	{
	case  E_ItemType::Equipment:
		if (UPDA_Equipment* lostEquipment = Cast<UPDA_Equipment>(lostItem))
		{
			gainedEquipment.RemoveSingle(lostEquipment);
			inventory.RemoveSingle(lostEquipment);
		}
	}
}
#pragma endregion

#pragma region Weapon and Tunings
void UInventoryComponent::UpdateWeaponInfo(FS_WeaponInfo updatedInfo, int maxLevel)
{
	weapon = updatedInfo;
	LevelUp(&weapon, maxLevel);
}

void UInventoryComponent::GainTuning(UPDA_Tuning* newTuning)
{
	if (equippedTunings.Num() < MAX_TUNING_AMOUNT)
		equippedTunings.AddUnique(newTuning);
	else
	{
		for (int i = 0; i < equippedTunings.Num(); i++)
		{
			if (equippedTunings[i]->itemType == E_ItemType::None)
			{
				equippedTunings[i] = newTuning;
				break;
			}
		}

		inventory.AddUnique(newTuning);
	}
}
#pragma endregion

#pragma region Level up
bool UInventoryComponent::CheckLevelUp(FS_WeaponInfo* info, int maxLevel)
{
	if (info->level == MAX_LEVEL || info->level >= levelsTable->GetRowNames().Num() || info->level >= maxLevel)
	{
		return false;
	}

	FS_LevelData* expRequired = levelsTable->FindRow<FS_LevelData>(FName(*FString::FromInt(info->level + 1)), "", true);
	if (expRequired)
	{
		if (info->exp.currentExperience >= expRequired->requiredExp)
		{
			return true;
		}
	}
	return false;
}

void UInventoryComponent::LevelUp(FS_WeaponInfo* info, int maxLevel)
{
	while (CheckLevelUp(info, maxLevel))
	{
		info->level++;
		OnWeaponLevelUp.Broadcast(*info);
	}
}
#pragma endregion

#pragma region Equipment
void UInventoryComponent::GainEquipment(UPDA_Equipment* newEquipment)
{
	inventory.Add(newEquipment);
	gainedEquipment.Add(newEquipment);
}

bool UInventoryComponent::SwapEquipment(UPDA_Equipment* itemOne, UPDA_Equipment* itemTwo)
{
	if (!IsValid(itemOne) && !IsValid(itemTwo))
	{
		return false;
	}

	UPDA_Equipment* toInventory = nullptr;
	UPDA_Equipment* toEquipped = nullptr;

	if (IsValid(itemOne))
	{
		if (gainedEquipment.Contains(itemOne))
		{
			toEquipped = itemOne;
		}
		else if (equippedEquipment.Contains(itemOne))
		{
			toInventory = itemOne;
		}
	}
	
	if (IsValid(itemTwo))
	{
		if (gainedEquipment.Contains(itemTwo))
		{
			if (toEquipped == itemOne)
				return false;

			toEquipped = itemTwo;
		}
		else if (equippedEquipment.Contains(itemTwo))
		{
			if (toInventory == itemOne)
				return false;

			toInventory = itemTwo;
		}
	}

	if (toEquipped == nullptr)
	{
		GameInfoUtilities::PrintToScreen("NoEquipped");
		return false;
	}

	int index = -1;
	gainedEquipment.Find(toEquipped, index);

	if (toInventory != nullptr)
	{
		gainedEquipment[index] = toInventory;

		inventory.Find(toEquipped, index);

		inventory[index] = toInventory;

		equippedEquipment.Find(toInventory, index);
	}
	else
		index = -1;

	if (equippedEquipment.Num() > MAX_EQUIPMENT)
		return false;

	if (index == -1)
	{
		equippedEquipment.Add(toEquipped);

		gainedEquipment.RemoveSingle(toEquipped);
		inventory.RemoveSingle(toEquipped);
	}
	else
	{
		equippedEquipment[index] = toEquipped;
	}
	return true;
}

void UInventoryComponent::CheckForEquipmentMults()
{
	goldMult = 1;
	expMult = 1;

	for (UPDA_Equipment* equipment : equippedEquipment)
	{
		for (FS_StatAffected stat : equipment->affectedStats)
		{

			switch (stat.affectedStat)
			{
			case E_StatType::Gold:
				goldMult *= stat.affectedAmount;
				break;
			case E_StatType::Experience:
				expMult *= stat.affectedAmount;
				break;
			}
		}
	}
}
#pragma endregion

#pragma region Songs
void UInventoryComponent::GainSong(UPDA_SongInfo* newSong)
{
	foundSongs.AddUnique(newSong);
}

UPDA_SongInfo* UInventoryComponent::CompareSong(const TArray<UPDA_Notes*>& notes)
{
	UPDA_SongInfo* foundSong = nullptr;

	for (UPDA_SongInfo* song : foundSongs)
	{
		if (notes.Num() != song->notes.Num())
			continue;

		for (int i = 0; i < notes.Num(); i++)
		{
			if (!IsValid(song->notes[i]))
				break;

			if (song->notes[i]->note.Compare(notes[i]->note, ESearchCase::IgnoreCase) != 0)
			{
				break;
			}

			if (i + 1 >= notes.Num())
				return song;

		}
	}
	return foundSong;
}
#pragma endregion

#pragma region Gold
bool UInventoryComponent::SpendGold(int spendAmount)
{
	if (!CanBuy(spendAmount))
		return false;

	gold -= FMath::Max(spendAmount, 0);
	return true;
}

bool UInventoryComponent::CanBuy(int spendAmount)
{
	return gold >= spendAmount;
}
#pragma endregion

#pragma region Save
void UInventoryComponent::ResetInventory()
{
	equippedTunings.Empty();
	allTunings.Empty();

	inventory.Empty();

	gainedEquipment.Empty();
	equippedEquipment.Empty();

	foundSongs = startingSongs;

	for (int i = 0; i < startingTunings.Num(); i++)
	{
		if (i < MAX_TUNING_AMOUNT)
		{
			equippedTunings.Add(startingTunings[i]);
		}
		else
		{
			allTunings.Add(startingTunings[i]);
		}
	}

	inventory.Append(equippedTunings);
	inventory.Append(foundSongs);

	weapon.exp.currentExperience = 0;
	weapon.exp.storedExperience = 0;
	weapon.level = 1;

	gold = 0;
}

FS_InventorySave UInventoryComponent::SaveInventory()
{
	FS_InventorySave newSave;

	FS_WeaponSave weaponSave;
	weaponSave.level = weapon.level;
	weaponSave.experience = weapon.exp;
	newSave.weapons.Add(weaponSave);

	newSave.inventory = inventory;

	newSave.allTunings = allTunings;
	newSave.equppiedTunings = equippedTunings;

	newSave.gainedEquipment = gainedEquipment;
	newSave.equipedEquipment = equippedEquipment;

	newSave.foundSongs = foundSongs;

	newSave.gold = gold;

	return newSave;
}

void UInventoryComponent::LoadInventory(const FS_InventorySave& loadedInventory)
{
	gold = loadedInventory.gold;

	for (FS_WeaponSave currentInfo : loadedInventory.weapons)
	{
		weapon.level = FMath::Clamp(currentInfo.level, 1, levelsTable->GetRowNames().Num());
		weapon.exp = currentInfo.experience;
		break;
	}

	if (loadedInventory.inventory.Num() != 0)
		inventory = loadedInventory.inventory;

	if(loadedInventory.allTunings.Num() != 0)
		allTunings = loadedInventory.allTunings;

	if (loadedInventory.equppiedTunings.Num() != 0)
		equippedTunings = loadedInventory.equppiedTunings;

	if (loadedInventory.gainedEquipment.Num() != 0)
		gainedEquipment = loadedInventory.gainedEquipment;

	if (loadedInventory.equipedEquipment.Num() != 0)
		equippedEquipment = loadedInventory.equipedEquipment;

	if (loadedInventory.foundSongs.Num() != 0)
		foundSongs = loadedInventory.foundSongs;

	CheckForEquipmentMults();
}
#pragma endregion

#pragma region Old
/*

void UInventoryComponent::AddNewWeapon(const FS_WeaponInfo newWeapon)
{
	for (int i = 0; i < MAX_WEAPONS_AMOUNT; i++)
	{
		if (weapons[i].weaponType == newWeapon.weaponType && !weapons[i].acquired)
		{
			weapons[i] = newWeapon;
			return;
		}
	}
}

FS_WeaponInfo* UInventoryComponent::GetWeaponAtIndex(int index)
{
	if (weapons.IsEmpty() || index >= weapons.Num() || index < 0)
	{
		return NULL;
	}
	if (!weapons[index].acquired)
	{
		return NULL;
	}
	return &weapons[index];
}

FS_WeaponInfo* UInventoryComponent::GetWeaponByType(E_WeaponType weaponType)
{
	for (int i = 0; i < MAX_WEAPONS_AMOUNT; i++)
	{
		if (weapons[i].weaponType == weaponType)
		{
			return &weapons[i];
		}
	}
	return NULL;
}

FS_WeaponInfo* UInventoryComponent::GetWeaponOne()
{
	return GetWeaponAtIndex(weaponOneIndex);
}

FS_WeaponInfo* UInventoryComponent::GetWeaponTwo()
{
	return GetWeaponAtIndex(weaponTwoIndex);
}

bool UInventoryComponent::SwapEquipedWeapons(E_WeaponType weaponToEquip, E_WeaponType weaponToUnequip)
{
	//Checks if both items are in the inventory
	if (!CheckIfWeaponInInventory(weaponToEquip) || !CheckIfWeaponInInventory(weaponToUnequip))
	{
		return false;
	}

	//Checks if the weapon to unequip is currently equipped
	if(CheckIfWeaponEquipped(weaponToUnequip))
	{
		return false;
	}

	//Checks if the weapon to equip is currently equipped
	if (CheckIfWeaponEquipped(weaponToEquip))
	{
		//Swaps weapon indexes
		int tempIndex = weaponOneIndex;
		weaponOneIndex = weaponTwoIndex;
		weaponTwoIndex = tempIndex;
		return true;
	}

	if (WhichEquippedWeapon(weaponToUnequip) == 1)
	{
		weaponOneIndex = GetIndexByWeaponType(weaponToEquip);
		return true;
	}
	else if (WhichEquippedWeapon(weaponToUnequip) == 2)
	{
		weaponTwoIndex = GetIndexByWeaponType(weaponToEquip);
		return true;
	}
	return false;
}

bool UInventoryComponent::CheckIfWeaponEquipped(E_WeaponType weaponType)
{
	if (weapons[weaponOneIndex].weaponType == weaponType)
	{
		return true;
	}
	else if (weapons[weaponTwoIndex].weaponType == weaponType)
	{
		return true;
	}
	return false;
}

bool UInventoryComponent::CheckIfWeaponInInventory(E_WeaponType weaponType)
{
	for (FS_WeaponInfo info : weapons)
	{
		if (info.weaponType == weaponType)
		{
			return info.acquired;
		}
	}
	return false;
}

int UInventoryComponent::WhichEquippedWeapon(E_WeaponType weaponType)
{
	if (weapons[weaponOneIndex].weaponType == weaponType)
	{
		return 1;
	}
	if (weapons[weaponTwoIndex].weaponType == weaponType)
	{
		return 2;
	}

	return -1;
}

int UInventoryComponent::GetIndexByWeaponType(E_WeaponType weaponType)
{
	for (int i = 0; i < MAX_WEAPONS_AMOUNT; i++)
	{
		if (weapons[i].weaponType == weaponType)
		{
			return i;
		}
	}
	return -1;
}
*/
#pragma endregion