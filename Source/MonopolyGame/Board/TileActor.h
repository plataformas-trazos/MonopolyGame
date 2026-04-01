#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/MonopolyTypes.h"
#include "TileActor.generated.h"

/**
 * Visual representation of a board tile in the 3D world.
 * Placed in the level, one per tile position.
 */
UCLASS()
class MONOPOLYGAME_API ATileActor : public AActor
{
	GENERATED_BODY()

public:
	ATileActor();

	// --- Components ---

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> TileMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BuildingMesh;

	// --- Data ---

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Monopoly")
	int32 BoardPosition = 0;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Monopoly")
	FTileData TileData;

	/** Where player pieces should stand when on this tile. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monopoly")
	TArray<FVector> PieceStandPositions;

	// --- Visual State ---

	/** Highlight this tile (e.g. current player position). */
	UFUNCTION(BlueprintCallable, Category = "Monopoly|Visual")
	void SetHighlighted(bool bHighlight);

	/** Show ownership color. */
	UFUNCTION(BlueprintCallable, Category = "Monopoly|Visual")
	void SetOwnerColor(FLinearColor Color);

	/** Update building visuals (houses/hotel). */
	UFUNCTION(BlueprintCallable, Category = "Monopoly|Visual")
	void UpdateBuildings(int32 BuildingCount);

	/** Get world position for a piece at a given offset index. */
	UFUNCTION(BlueprintPure, Category = "Monopoly")
	FVector GetPiecePosition(int32 OffsetIndex) const;

	UFUNCTION(BlueprintCallable, Category = "Monopoly")
	void InitializeFromData(const FTileData& InData);

protected:
	virtual void BeginPlay() override;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> DynamicMaterial;
};
