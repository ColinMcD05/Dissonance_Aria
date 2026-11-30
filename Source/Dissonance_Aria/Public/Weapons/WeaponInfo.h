// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Music/MusicInfo.h"
#include "Player/PlayerWalkSpeeds.h"
#include "Inventory/PDA_Equipment.h"
#include "Engine/DataAsset.h"
#include "WeaponInfo.generated.h"

class AWeaponActor;

UENUM(BlueprintType)
enum class E_QTEInput : uint8
{
	Cancel = 0 UMETA(DisplayName = "Cancel QTE"),
	Input1 = 1 UMETA(DisplayName = "West Gamepad Button/Left Click"),
	Input2 = 2 UMETA(DisplayName = "North Gamepad Button/Right Click"),
	Input3 = 3 UMETA(DisplayName = "South Gamepad Button/Space")
};

//Struct to hold all the experience
USTRUCT(BlueprintType)
struct FS_Experience
{
	GENERATED_BODY();
public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Experience")
	int currentExperience;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Experience")
	int storedExperience;
};

//Struct holding the important stats for weapons
USTRUCT(BlueprintType)
struct FS_Stats : public FTableRowBase
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int maxHP;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float damage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float specialDamage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	FS_PlayerWalkSpeeds speeds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float sidestepDistance;
};

//Struct holding the tuning information
UCLASS()
class DISSONANCE_ARIA_API UPDA_Tuning : public UPDA_InventoryPiece
{
	GENERATED_BODY()

public:
	UPDA_Tuning()
	{
		itemType = E_ItemType::Tuning;
	}

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tunings")
	E_Genre genre;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tunings")
	UDataTable* statsTable;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tunings", meta = (ClampMin = "0", ClampMax = "1"))
	float comboCost;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tunings")
	TArray<E_QTEInput> qteInputs;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tunings")
	TArray<UTexture2D*> icons;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tunings")
	FColor color;
};

//Struct for all important weapon info. This is what weapons reference
USTRUCT(BlueprintType)
struct FS_WeaponInfo
{
	GENERATED_BODY();
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapons")
	int level;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapons")
	FS_Experience exp;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapons")
	TSubclassOf<AWeaponActor> weaponActor;
};

//Struct for levels
USTRUCT(BlueprintType)
struct FS_LevelData : public FTableRowBase
{
	GENERATED_BODY();
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exp")
	int requiredExp;
};