#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "MonopolyTypes.h"
#include "MonopolyPlayerState.generated.h"

/**
 * Replicated per-player state: money, position, properties, jail status.
 */
UCLASS()
class MONOPOLYGAME_API AMonopolyPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	AMonopolyPlayerState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// --- Identity ---

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Monopoly|Player")
	int32 PlayerIndex = -1;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Monopoly|Player")
	FLinearColor PlayerColor = FLinearColor::White;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Monopoly|Player")
	bool bIsBot = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Monopoly|Player")
	bool bIsEliminated = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Monopoly|Player")
	bool bIsReady = false;

	// --- Board Position ---

	UPROPERTY(ReplicatedUsing = OnRep_BoardPosition, BlueprintReadOnly, Category = "Monopoly|Player")
	int32 BoardPosition = 0;

	// --- Finances ---

	UPROPERTY(ReplicatedUsing = OnRep_Balance, BlueprintReadOnly, Category = "Monopoly|Player")
	int32 Balance = 0;

	// --- Properties ---

	UPROPERTY(ReplicatedUsing = OnRep_OwnedProperties, BlueprintReadOnly, Category = "Monopoly|Player")
	TArray<FOwnedProperty> OwnedProperties;

	// --- Jail ---

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Monopoly|Player")
	bool bIsInJail = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Monopoly|Player")
	int32 JailTurnsRemaining = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Monopoly|Player")
	int32 GetOutOfJailCards = 0;

	// --- Stats ---

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Monopoly|Stats")
	int32 TotalRentCollected = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Monopoly|Stats")
	int32 TimesPassedGo = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Monopoly|Stats")
	int32 TurnsPlayed = 0;

	// --- Delegates ---

	UPROPERTY(BlueprintAssignable, Category = "Monopoly|Events")
	FOnBalanceChanged OnBalanceChanged;

	UPROPERTY(BlueprintAssignable, Category = "Monopoly|Events")
	FOnPlayerMoved OnPlayerMoved;

	// --- Functions ---

	UFUNCTION(BlueprintPure, Category = "Monopoly|Player")
	int32 GetNetWorth() const;

	UFUNCTION(BlueprintPure, Category = "Monopoly|Player")
	bool CanAfford(int32 Amount) const { return Balance >= Amount; }

	UFUNCTION(BlueprintPure, Category = "Monopoly|Player")
	bool OwnsProperty(int32 TilePosition) const;

	UFUNCTION(BlueprintPure, Category = "Monopoly|Player")
	FOwnedProperty* FindOwnedProperty(int32 TilePosition);

	UFUNCTION(BlueprintPure, Category = "Monopoly|Player")
	int32 CountPropertiesInGroup(EPropertyGroup Group) const;

	UFUNCTION(BlueprintPure, Category = "Monopoly|Player")
	bool HasMonopoly(EPropertyGroup Group, int32 GroupSize) const;

	UFUNCTION(BlueprintPure, Category = "Monopoly|Player")
	int32 CountTotalBuildings() const;

	UFUNCTION(BlueprintPure, Category = "Monopoly|Player")
	int32 CountTotalHotels() const;

	// --- Modifiers (Server only) ---

	void AddBalance(int32 Amount);
	void SubtractBalance(int32 Amount);
	void SetBoardPosition(int32 NewPosition);
	void AddProperty(const FOwnedProperty& Property);
	void RemoveProperty(int32 TilePosition);
	void SendToJail();
	void ReleaseFromJail();
	void DecrementJailTurn();
	void AddGetOutOfJailCard();
	void UseGetOutOfJailCard();
	void Eliminate();

protected:
	UFUNCTION()
	void OnRep_BoardPosition();

	UFUNCTION()
	void OnRep_Balance();

	UFUNCTION()
	void OnRep_OwnedProperties();
};
