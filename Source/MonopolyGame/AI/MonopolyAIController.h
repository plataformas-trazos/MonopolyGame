#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Core/MonopolyTypes.h"
#include "MonopolyAIController.generated.h"

class AMonopolyPlayerState;
class UBoardManager;

/**
 * AI controller for bot players.
 * Makes decisions based on game state heuristics.
 */
UCLASS()
class MONOPOLYGAME_API AMonopolyAIController : public AAIController
{
	GENERATED_BODY()

public:
	AMonopolyAIController();

	/** Called when it's this bot's turn. Decides what to do. */
	UFUNCTION(BlueprintCallable, Category = "Monopoly|AI")
	void ProcessTurn();

	/** Decide whether to buy a property. */
	UFUNCTION(BlueprintCallable, Category = "Monopoly|AI")
	bool ShouldBuyProperty(int32 TilePosition) const;

	/** Decide whether to build on a property. Returns the tile position to build on, or -1. */
	UFUNCTION(BlueprintCallable, Category = "Monopoly|AI")
	int32 ChoosePropertyToBuild() const;

	/** Decide jail escape method. */
	UFUNCTION(BlueprintCallable, Category = "Monopoly|AI")
	EJailEscapeMethod ChooseJailEscapeMethod() const;

	// --- Configuration ---

	/** How aggressive the AI is with buying (0.0 = never buy, 1.0 = always buy). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monopoly|AI", meta = (ClampMin = 0.0, ClampMax = 1.0))
	float BuyAggressiveness = 0.7f;

	/** How aggressive the AI is with building (0.0 = never build, 1.0 = build whenever possible). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monopoly|AI", meta = (ClampMin = 0.0, ClampMax = 1.0))
	float BuildAggressiveness = 0.6f;

	/** Minimum cash reserve the AI tries to maintain. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monopoly|AI")
	int32 MinCashReserve = 200;

protected:
	AMonopolyPlayerState* GetBotPlayerState() const;

private:
	/** Evaluate how valuable a property is (0.0 - 1.0). */
	float EvaluatePropertyValue(int32 TilePosition) const;

	/** Check if buying would complete a monopoly. */
	bool WouldCompleteMonopoly(int32 TilePosition) const;
};
