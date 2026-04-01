#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "Core/MonopolyTypes.h"
#include "BoardManager.generated.h"

/**
 * Manages board data: tile lookup, group sizes, board layout.
 * Created and owned by GameMode.
 */
UCLASS()
class MONOPOLYGAME_API UBoardManager : public UObject
{
	GENERATED_BODY()

public:
	/** Initialize from hardcoded data (all 40 tiles). */
	void InitializeFromData();

	/** Get tile data by board position (0-39). */
	const FTileData* GetTileData(int32 Position) const;

	/** Get all tiles in a property group. */
	TArray<const FTileData*> GetTilesInGroup(EPropertyGroup Group) const;

	/** Get number of properties in a group (for monopoly checks). */
	int32 GetGroupSize(EPropertyGroup Group) const;

	/** Get all buyable tiles. */
	TArray<const FTileData*> GetBuyableTiles() const;

	/** Get board size. */
	int32 GetBoardSize() const { return MonopolyConstants::BOARD_SIZE; }

private:
	/** Map from position (0-39) to tile data. */
	TMap<int32, FTileData> TileMap;

	/** Cached group sizes. */
	TMap<EPropertyGroup, int32> GroupSizes;

	/** Helper to add a tile. */
	void AddTile(const FTileData& Tile);

	/** Build group size cache. */
	void CacheGroupSizes();
};
