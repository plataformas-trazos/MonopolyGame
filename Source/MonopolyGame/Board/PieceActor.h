#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PieceActor.generated.h"

/**
 * Player token that moves around the board.
 * Animated movement along tile positions.
 */
UCLASS()
class MONOPOLYGAME_API APieceActor : public AActor
{
	GENERATED_BODY()

public:
	APieceActor();

	// --- Components ---

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PieceMesh;

	// --- State ---

	UPROPERTY(BlueprintReadOnly, Category = "Monopoly")
	int32 OwnerPlayerIndex = -1;

	UPROPERTY(BlueprintReadOnly, Category = "Monopoly")
	FLinearColor PieceColor = FLinearColor::White;

	UPROPERTY(BlueprintReadOnly, Category = "Monopoly")
	int32 CurrentBoardPosition = 0;

	// --- Movement ---

	/** Move piece to a new board position with animation. */
	UFUNCTION(BlueprintCallable, Category = "Monopoly|Movement")
	void MoveToPosition(const FVector& TargetLocation, float Duration = 0.5f);

	/** Animate piece step-by-step across multiple tiles. */
	UFUNCTION(BlueprintCallable, Category = "Monopoly|Movement")
	void AnimateAlongPath(const TArray<FVector>& Path, float StepDuration = 0.15f);

	/** Set the piece color. */
	UFUNCTION(BlueprintCallable, Category = "Monopoly|Visual")
	void SetPieceColor(FLinearColor Color);

	/** Initialize this piece for a player. */
	UFUNCTION(BlueprintCallable, Category = "Monopoly")
	void InitializeForPlayer(int32 PlayerIndex, FLinearColor Color);

	/** Called when movement animation completes. */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMovementComplete);

	UPROPERTY(BlueprintAssignable, Category = "Monopoly|Events")
	FOnMovementComplete OnMovementComplete;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	// Animation state
	TArray<FVector> AnimationPath;
	int32 CurrentPathIndex = 0;
	FVector AnimStartLocation;
	FVector AnimTargetLocation;
	float AnimElapsed = 0.f;
	float AnimDuration = 0.5f;
	bool bIsAnimating = false;

	void StartNextStep();
	void FinishAnimation();

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> DynamicMaterial;
};
