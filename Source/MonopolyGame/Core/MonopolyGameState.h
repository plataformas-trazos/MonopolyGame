#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "MonopolyTypes.h"
#include "MonopolyGameState.generated.h"

/**
 * Replicated game state — visible to all clients.
 * Holds shared info: game phase, board ownership, turn info.
 */
UCLASS()
class MONOPOLYGAME_API AMonopolyGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	AMonopolyGameState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// --- Game Phase ---

	UPROPERTY(ReplicatedUsing = OnRep_GamePhase, BlueprintReadOnly, Category = "Monopoly")
	EGamePhase GamePhase = EGamePhase::Lobby;

	UPROPERTY(ReplicatedUsing = OnRep_TurnPhase, BlueprintReadOnly, Category = "Monopoly")
	ETurnPhase TurnPhase = ETurnPhase::WaitingForRoll;

	UPROPERTY(ReplicatedUsing = OnRep_CurrentTurnIndex, BlueprintReadOnly, Category = "Monopoly")
	int32 CurrentTurnPlayerIndex = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Monopoly")
	FMonopolyModeConfig ActiveModeConfig;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Monopoly")
	int32 WinnerPlayerIndex = -1;

	// --- Dice ---

	UPROPERTY(ReplicatedUsing = OnRep_LastDiceResult, BlueprintReadOnly, Category = "Monopoly")
	FDiceResult LastDiceResult;

	// --- Last Drawn Card ---

	UPROPERTY(ReplicatedUsing = OnRep_LastDrawnCard, BlueprintReadOnly, Category = "Monopoly")
	FCardData LastDrawnCard;

	// --- Building Supply ---

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Monopoly")
	int32 AvailableHouses = MonopolyConstants::TOTAL_HOUSES;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Monopoly")
	int32 AvailableHotels = MonopolyConstants::TOTAL_HOTELS;

	// --- Delegates ---

	UPROPERTY(BlueprintAssignable, Category = "Monopoly|Events")
	FOnGamePhaseChanged OnGamePhaseChanged;

	UPROPERTY(BlueprintAssignable, Category = "Monopoly|Events")
	FOnTurnPhaseChanged OnTurnPhaseChanged;

	UPROPERTY(BlueprintAssignable, Category = "Monopoly|Events")
	FOnTurnChanged OnTurnChanged;

	UPROPERTY(BlueprintAssignable, Category = "Monopoly|Events")
	FOnDiceRolled OnDiceRolled;

	UPROPERTY(BlueprintAssignable, Category = "Monopoly|Events")
	FOnCardDrawn OnCardDrawn;

	UPROPERTY(BlueprintAssignable, Category = "Monopoly|Events")
	FOnPlayerEliminated OnPlayerEliminated;

	UPROPERTY(BlueprintAssignable, Category = "Monopoly|Events")
	FOnGameWon OnGameWon;

	// --- Setters (Server only) ---

	void SetGamePhase(EGamePhase NewPhase);
	void SetTurnPhase(ETurnPhase NewPhase);
	void SetCurrentTurnPlayer(int32 PlayerIndex);
	void SetLastDiceResult(const FDiceResult& Result);
	void SetLastDrawnCard(const FCardData& Card);

protected:
	UFUNCTION()
	void OnRep_GamePhase();

	UFUNCTION()
	void OnRep_TurnPhase();

	UFUNCTION()
	void OnRep_CurrentTurnIndex();

	UFUNCTION()
	void OnRep_LastDiceResult();

	UFUNCTION()
	void OnRep_LastDrawnCard();
};
