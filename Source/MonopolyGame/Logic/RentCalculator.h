#pragma once

#include "CoreMinimal.h"
#include "Core/MonopolyTypes.h"

/**
 * Static utility class for rent calculations.
 * Pure functions — no state, no UObject.
 */
class MONOPOLYGAME_API FRentCalculator
{
public:
	/** Calculate rent for a regular property. */
	static int32 CalculatePropertyRent(const FTileData& Tile, const FOwnedProperty& OwnedProp, bool bHasMonopoly);

	/** Calculate rent for a railroad based on how many the owner has. */
	static int32 CalculateRailroadRent(int32 OwnedRailroadCount);

	/** Calculate rent for a utility based on dice roll and count owned. */
	static int32 CalculateUtilityRent(int32 DiceTotal, int32 OwnedUtilityCount);

	/** Get the mortgage value of a property. */
	static int32 GetMortgageValue(const FTileData& Tile);

	/** Get the unmortgage cost (mortgage value + 10% interest). */
	static int32 GetUnmortgageCost(const FTileData& Tile);

	/** Get the cost to build the next house/hotel on a property. */
	static int32 GetBuildCost(const FTileData& Tile, int32 CurrentBuildingCount);

	/** Get the sell-back value of a house (half of build cost). */
	static int32 GetHouseSellValue(const FTileData& Tile);
};
