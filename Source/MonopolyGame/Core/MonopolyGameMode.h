#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MonopolyTypes.h"
#include "MonopolyGameMode.generated.h"

class AMonopolyGameState;
class AMonopolyPlayerState;
class AMonopolyPlayerController;
class UBoardManager;
class UCardDeck;

/**
 * Authoritative game mode — runs ONLY on the server.
 * Manages turns, validates actions, enforces rules.
 */
UCLASS()
class MONOPOLYGAME_API AMonopolyGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMonopolyGameMode();

	// --- Configuration ---

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monopoly")
	FMonopolyModeConfig ModeConfig;

	// --- Game Flow ---

	UFUNCTION(BlueprintCallable, Category = "Monopoly|Game")
	void StartGame();

	UFUNCTION(BlueprintCallable, Category = "Monopoly|Game")
	void AdvanceTurn();

	UFUNCTION(BlueprintCallable, Category = "Monopoly|Game")
	void EndGame(int32 WinnerIndex);

	// --- Turn Actions (called via Server RPCs from PlayerController) ---

	/** Roll dice for the current player. Returns the result. */
	FDiceResult RollDice();

	/** Move player to a new position, handle passing Go. */
	void MovePlayer(AMonopolyPlayerState* Player, int32 NewPosition, bool bCollectGoSalary = true);

	/** Process what happens when a player lands on a tile. */
	void ProcessTileLanding(AMonopolyPlayerState* Player, int32 TilePosition, const FDiceResult& DiceResult);

	/** Player buys the property they're standing on. */
	bool TryBuyProperty(AMonopolyPlayerState* Player, int32 TilePosition);

	/** Player builds a house/hotel on a property they own. */
	bool TryBuildOnProperty(AMonopolyPlayerState* Player, int32 TilePosition);

	/** Player mortgages a property. */
	bool TryMortgageProperty(AMonopolyPlayerState* Player, int32 TilePosition);

	/** Player unmortgages a property. */
	bool TryUnmortgageProperty(AMonopolyPlayerState* Player, int32 TilePosition);

	/** Player pays jail fine or uses card to leave. */
	bool TryEscapeJail(AMonopolyPlayerState* Player, EJailEscapeMethod Method);

	/** Execute a trade between two players. */
	bool ExecuteTrade(const FTradeOffer& Offer);

	/** Player ends their turn. */
	void FinishTurn();

	// --- Queries ---

	UFUNCTION(BlueprintPure, Category = "Monopoly|Game")
	AMonopolyPlayerState* GetCurrentTurnPlayer() const;

	UFUNCTION(BlueprintPure, Category = "Monopoly|Game")
	bool IsPlayerTurn(const AMonopolyPlayerState* Player) const;

	UFUNCTION(BlueprintPure, Category = "Monopoly|Game")
	int32 GetAlivePlayerCount() const;

	/** Check if a player owns all properties in a color group. */
	bool PlayerHasMonopoly(const AMonopolyPlayerState* Player, EPropertyGroup Group) const;

	/** Get the owner of a tile, or nullptr if unowned. */
	AMonopolyPlayerState* GetTileOwner(int32 TilePosition) const;

protected:
	virtual void BeginPlay() override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;

private:
	// --- Internal ---

	void InitializeBoard();
	void InitializeCards();
	void DealStartingCash();
	void SetTurnPhase(ETurnPhase NewPhase);
	void CheckWinCondition();
	void EliminatePlayer(AMonopolyPlayerState* Player);
	void ProcessCardEffect(AMonopolyPlayerState* Player, const FCardData& Card, const FDiceResult& DiceResult);
	int32 FindNearestTileOfGroup(int32 FromPosition, EPropertyGroup Group) const;

	/** Calculate rent owed for landing on a tile. */
	int32 CalculateRent(int32 TilePosition, const AMonopolyPlayerState* Owner, const FDiceResult& DiceResult) const;

	/** Transfer money between players (or from/to bank). */
	void TransferMoney(AMonopolyPlayerState* From, AMonopolyPlayerState* To, int32 Amount);

	// --- State ---

	UPROPERTY()
	TObjectPtr<UBoardManager> BoardManager;

	UPROPERTY()
	TObjectPtr<UCardDeck> ChanceDeck;

	UPROPERTY()
	TObjectPtr<UCardDeck> CommunityChestDeck;

	int32 CurrentPlayerIndex = 0;
	int32 ConsecutiveDoubles = 0;
	ETurnPhase CurrentTurnPhase = ETurnPhase::WaitingForRoll;
	FDiceResult LastDiceResult;
};
