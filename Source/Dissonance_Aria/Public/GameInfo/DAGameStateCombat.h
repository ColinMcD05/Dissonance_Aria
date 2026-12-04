

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "DAGameStateCombat.generated.h"

class UPDA_InventoryPiece;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEnemyDeath, AActor*, enemy);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEnemySpawned);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnCombatEnd, int, gainedExp, int, gainedGold, const TArray<UPDA_InventoryPiece*>&, gainedEquipment);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCombatStart);

UCLASS()
class DISSONANCE_ARIA_API ADAGameStateCombat : public AGameStateBase
{
	GENERATED_BODY()
	
private:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Experience", meta = (AllowPrivateAccess = "true"))
	int totalEnemyExp;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Experience", meta = (AllowPrivateAccess = "true"))
	int totalEnemyGold;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Experience", meta = (AllowPrivateAccess = "true"))
	TArray<UPDA_InventoryPiece*> equipmentGained;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Experience", meta = (AllowPrivateAccess = "true"))
	TArray<AActor*> enemies;

	bool finished;

protected:
	virtual void BeginPlay() override;

public:
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void CombatStarted();

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Enemies")
	void AddEnemies(AActor* newEnemy);

	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category = "Enemies")
	void IncreaseTotalExpAndGold(AActor* newEnemy);

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Enemies")
	void EnemyDead(AActor* newEnemy);

	void SendLockedOn(AActor* newEnemy);
	void UnsendLockedOn(AActor* newEnemy);

	UFUNCTION(BlueprintCallable, Category = "Enemies")
	void SwapBossReference(AActor* newBoss);
#pragma region Delegates
	UPROPERTY(BlueprintCallable, BlueprintAssignable)
	FOnEnemyDeath OnEnemyDeath;

	UPROPERTY(BlueprintCallable, BlueprintAssignable)
	FOnEnemySpawned OnEnemySpawned;

	UPROPERTY(BlueprintCallable, BlueprintAssignable)
	FOnCombatEnd OnCombatEnd;

	UPROPERTY(BlueprintCallable, BlueprintAssignable)
	FOnCombatStart OnCombatStart;
#pragma endregion

#pragma region Getters
	//Get next enemy
	UFUNCTION(BlueprintCallable, Category = "Enemies")
	AActor* GetNextEnemy(int& currentIndex);

	//Get previous enemy
	UFUNCTION(BlueprintCallable, Category = "Enemies")
	AActor* GetPreviousEnemy(int& currentIndex);

	AActor* GetClosestEnemy(AActor* player, int& currentIndex);
#pragma endregion
};