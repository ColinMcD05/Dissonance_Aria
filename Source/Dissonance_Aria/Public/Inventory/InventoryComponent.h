

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Weapons/WeaponInfo.h"
#include "Saving/SaveInfo.h"
#include "BasicFunctions/GetGameInfo.h"
#include "Music/SongInfo.h"
#include "InventoryComponent.generated.h"

class UPDA_Equipment;

#define MAX_TUNING_AMOUNT 4
#define MAX_LEVEL 10
#define MAX_EQUIPMENT 2

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWeaponLevelUp, FS_WeaponInfo, weapon);

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class DISSONANCE_ARIA_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

private:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
	UDataTable* levelsTable;

#pragma region Weapons
	UPROPERTY(EditAnywhere)
	FS_WeaponInfo weapon;
#pragma endregion

#pragma region Inventory
	TArray<UPDA_InventoryPiece*> inventory;
#pragma endregion

#pragma region Tunings
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
	TArray<UPDA_Tuning*> startingTunings;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
	TArray<UPDA_Tuning*> equippedTunings;

	TArray<UPDA_Tuning*> allTunings;
#pragma endregion

#pragma region Songs
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
	TArray<UPDA_SongInfo*> startingSongs;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
	TArray<UPDA_SongInfo*> foundSongs;
#pragma endregion

#pragma region Gold
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
	int gold;
#pragma endregion

#pragma region Equipment
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
	TArray<UPDA_Equipment*> gainedEquipment;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment", meta = (AllowPrivateAccess = "true"))
	TArray<UPDA_Equipment*> equippedEquipment;

	float expMult = 1;
	float goldMult = 1;
#pragma endregion

#pragma region Old
/*
	UPROPERTY(EditAnywhere)
	TArray<FS_WeaponInfo> weapons;

	int weaponOneIndex = 0;
	int weaponTwoIndex = 1;
*/
#pragma endregion
protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
#pragma region General/Set up
	// Sets default values for this component's properties
	UInventoryComponent();

	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SettingInventory();
#pragma endregion

#pragma region Inventory
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	TArray<UPDA_InventoryPiece*>& GetInventory() { return inventory; }

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void GainItem(UPDA_InventoryPiece* newItem);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void RemoveItem(UPDA_InventoryPiece* lostItem);
#pragma endregion

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Inventory")
	int GetLevel() { return weapon.exp.currentExperience; }

#pragma region Weapon and Tunings
	void UpdateWeaponInfo(FS_WeaponInfo updatedInfo, int maxLevel);

	void SetWeapon(FS_WeaponInfo* newWeapon) { weapon = *newWeapon; }

	FS_WeaponInfo* GetWeapon() { return &weapon; }

	TArray<UPDA_Tuning*>& GetEquippedTunings() { return equippedTunings; }

	void GainTuning(UPDA_Tuning* newTuning);
#pragma endregion

#pragma region Levelup
	bool CheckLevelUp(FS_WeaponInfo* info, int maxLevel);

	void LevelUp(FS_WeaponInfo* info, int maxLevel);
#pragma endregion

#pragma region Equipment
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	TArray<UPDA_Equipment*>& GetEquippedEquipment() { return equippedEquipment; }

	UFUNCTION(BlueprintCallable, Category = "Equipment")
	TArray<UPDA_Equipment*>& GetGainedEquipment() { return gainedEquipment; }

	void GainEquipment(UPDA_Equipment* newEquipment);

	UFUNCTION(BlueprintCallable, Category = "Equipment")
	bool SwapEquipment(UPDA_Equipment* itemOne, UPDA_Equipment* itemTwo);

	void CheckForEquipmentMults();
#pragma endregion

#pragma region Songs
	void GainSong(UPDA_SongInfo* newSong);

	UPDA_SongInfo* CompareSong(const TArray<UPDA_Notes*>& notes);
#pragma endregion

#pragma region Delegate
	UPROPERTY(BlueprintAssignable)
	FOnWeaponLevelUp OnWeaponLevelUp;
#pragma endregion

#pragma region EXP
	UFUNCTION()
	void CombatEnd(int gainedExp, int gainedGold, const TArray<UPDA_InventoryPiece*>& equipment);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "EXP")
	int GetEXP() { return weapon.exp.currentExperience; }
#pragma endregion

#pragma region Gold
	int GetGold() { return gold; }

	UFUNCTION(BlueprintCallable, Category = "Gold")
	void AddGold(int addAmount) {gold += addAmount * goldMult;  GameInfoUtilities::PrintToScreen(FString::SanitizeFloat(addAmount));}

	UFUNCTION(BlueprintCallable, Category = "Gold")
	bool SpendGold(int spendAmount);

	bool CanBuy(int spendAmount);
#pragma endregion

#pragma region Saving and Loading
	void ResetInventory();

	//Returns an InventorySace struct for saving.
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	FS_InventorySave SaveInventory();

	//Takes an InventorySace struct for loading
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void LoadInventory(const FS_InventorySave& loadedInventory);
#pragma endregion

#pragma region Old
/*
	//Returns negative one if there is no equppied weapon at this spot
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	int GetEquippedWeaponOneIndex() { return weaponOneIndex; }

	//Returns negative one if there is no equppied weapon at this spot
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	int GetEquippedWeaponTwoIndex() { return weaponTwoIndex; }

	//Checks if the weapon is currently equipped
	bool CheckIfWeaponEquipped(E_WeaponType weaponType);

	//Checks if the weapon if currently in the inventory
	bool CheckIfWeaponInInventory(E_WeaponType weaponType);

	/*Finds whether weapon is equipped weapon 1 or 2. returns - 1 for failure
	int WhichEquippedWeapon(E_WeaponType weaponType);

	//Returns the index of the weapon base on type -1 for failure
	int GetIndexByWeaponType(E_WeaponType weaponType);

	int GetWeaponsLength() { return MAX_WEAPONS_AMOUNT; }

		//Getters
	//Returns weapon struct based on the index
	FS_WeaponInfo* GetWeaponAtIndex(int index);

	//Returns weapon struct based on the type
	FS_WeaponInfo* GetWeaponByType(E_WeaponType weaponType);

	//Returns weapon one
	FS_WeaponInfo* GetWeaponOne();

	//Returns weapon two
	FS_WeaponInfo* GetWeaponTwo();

	//Returns the whole weapon array
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	TArray<FS_WeaponInfo>& GetWeaponsArray() { return weapons; }

	//Swaps what weapons are equipped
	UFUNCTION(BlueprintCallable, Category = "Swap")
	bool SwapEquipedWeapons(E_WeaponType weaponToEquip, E_WeaponType weaponToUnequip);

	void SetWeaponOne(int newWeaponOne) { weaponOneIndex = newWeaponOne; }
	void SetWeaponTwo(int newWeaponTwo) { weaponTwoIndex = newWeaponTwo; }

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void AddNewWeapon(const FS_WeaponInfo newWeapon);
*/
#pragma endregion
};