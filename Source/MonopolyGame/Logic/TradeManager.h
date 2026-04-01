#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "Core/MonopolyTypes.h"
#include "TradeManager.generated.h"

class AMonopolyPlayerState;

/**
 * Manages trade negotiations between players.
 * Validates and executes trade offers.
 */
UCLASS()
class MONOPOLYGAME_API UTradeManager : public UObject
{
	GENERATED_BODY()

public:
	/** Validate that a trade offer is legal. */
	static bool ValidateOffer(const FTradeOffer& Offer,
		const AMonopolyPlayerState* Offerer,
		const AMonopolyPlayerState* Receiver);

	/** Execute a validated trade. Transfers money and properties. */
	static bool ExecuteTrade(const FTradeOffer& Offer,
		AMonopolyPlayerState* Offerer,
		AMonopolyPlayerState* Receiver);

	/** Check if a property can be traded (no buildings on it or its group). */
	static bool CanTradeProperty(const AMonopolyPlayerState* Owner, int32 TilePosition);
};
