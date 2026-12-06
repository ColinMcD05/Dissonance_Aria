

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable/InteractableInterface.h"
#include "Chest.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UPDA_InventoryPiece;

UCLASS()
class DISSONANCE_ARIA_API AChest : public AActor, public IInteractableInterface
{
	GENERATED_BODY()
	
private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mesh", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* chestMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mesh", meta = (AllowPrivateAccess = "true"))
	UBoxComponent* boxComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest", meta = (AllowPrivateAccess = "true"))
	bool pickedUp = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest", meta = (AllowPrivateAccess = "true"))
	UPDA_InventoryPiece* item;
public:	
	// Sets default values for this actor's properties
	AChest();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	virtual void Interact_Implementation(APlayerCharacterExploration* player) override;

	UFUNCTION(BlueprintCallable, Category = "SetUp")
	void SetUp(bool newPickedUp);

	UFUNCTION(BlueprintImplementableEvent, Category = "SetUp")
	void startedPickedUp();
#pragma region Overlap
	UFUNCTION()
	void StartedOverlap(UPrimitiveComponent* overlappedComponent, AActor* otherActor,
		UPrimitiveComponent* otherComp, int32 otherBodyIndex, bool bFromSweep, const FHitResult& sweepResult);

	UFUNCTION()
	void EndOverlap(UPrimitiveComponent* overlappedComponent, AActor* otherActor,
		UPrimitiveComponent* otherComp, int32 otherBodyIndex);
#pragma endregion
};
