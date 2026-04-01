#include "RentCalculator.h"

int32 FRentCalculator::CalculatePropertyRent(const FTileData& Tile, const FOwnedProperty& OwnedProp, bool bHasMonopoly)
{
	if (OwnedProp.bIsMortgaged) return 0;

	if (OwnedProp.BuildingCount == 0)
	{
		// No buildings: base rent, doubled if monopoly
		return bHasMonopoly ? Tile.BaseRent * 2 : Tile.BaseRent;
	}
	else if (OwnedProp.BuildingCount >= 1 && OwnedProp.BuildingCount <= 4)
	{
		// Houses
		int32 Index = OwnedProp.BuildingCount - 1;
		return Tile.MultipliedRent.IsValidIndex(Index) ? Tile.MultipliedRent[Index] : Tile.BaseRent;
	}
	else if (OwnedProp.BuildingCount == MonopolyConstants::HOTEL_BUILDING_COUNT)
	{
		// Hotel
		return Tile.MultipliedRent.IsValidIndex(4) ? Tile.MultipliedRent[4] : Tile.BaseRent;
	}

	return Tile.BaseRent;
}

int32 FRentCalculator::CalculateRailroadRent(int32 OwnedRailroadCount)
{
	OwnedRailroadCount = FMath::Clamp(OwnedRailroadCount, 0, 4);
	return MonopolyConstants::RAILROAD_RENT[OwnedRailroadCount];
}

int32 FRentCalculator::CalculateUtilityRent(int32 DiceTotal, int32 OwnedUtilityCount)
{
	int32 Multiplier = (OwnedUtilityCount >= 2)
		? MonopolyConstants::UTILITY_MULTIPLIER_BOTH
		: MonopolyConstants::UTILITY_MULTIPLIER_SINGLE;
	return DiceTotal * Multiplier;
}

int32 FRentCalculator::GetMortgageValue(const FTileData& Tile)
{
	return Tile.Price / 2;
}

int32 FRentCalculator::GetUnmortgageCost(const FTileData& Tile)
{
	return FMath::CeilToInt(Tile.Price * 0.55f); // 50% + 10% interest
}

int32 FRentCalculator::GetBuildCost(const FTileData& Tile, int32 CurrentBuildingCount)
{
	if (CurrentBuildingCount < MonopolyConstants::MAX_HOUSES_PER_PROPERTY)
	{
		return Tile.HouseCost;
	}
	else if (CurrentBuildingCount == MonopolyConstants::MAX_HOUSES_PER_PROPERTY)
	{
		return Tile.HotelCost;
	}
	return 0; // Already has hotel
}

int32 FRentCalculator::GetHouseSellValue(const FTileData& Tile)
{
	return Tile.HouseCost / 2;
}
