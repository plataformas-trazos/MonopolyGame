#include "BoardManager.h"

void UBoardManager::InitializeFromData()
{
	TileMap.Empty();

	// Helper lambda to create property tiles
	auto MakeProperty = [](int32 Pos, const FString& Name, EPropertyGroup Group,
		int32 Price, int32 Rent, TArray<int32> MRent, int32 HCost, FLinearColor Color) -> FTileData
	{
		FTileData T;
		T.DisplayName = Name;
		T.Position = Pos;
		T.TileType = ETileType::Property;
		T.Group = Group;
		T.Price = Price;
		T.BaseRent = Rent;
		T.MultipliedRent = MRent;
		T.HouseCost = HCost;
		T.HotelCost = HCost;
		T.GroupColor = Color;
		return T;
	};

	auto MakeSpecial = [](int32 Pos, const FString& Name, ETileType Type, int32 Tax = 0) -> FTileData
	{
		FTileData T;
		T.DisplayName = Name;
		T.Position = Pos;
		T.TileType = Type;
		T.TaxAmount = Tax;
		return T;
	};

	auto MakeRailroad = [](int32 Pos, const FString& Name) -> FTileData
	{
		FTileData T;
		T.DisplayName = Name;
		T.Position = Pos;
		T.TileType = ETileType::Railroad;
		T.Group = EPropertyGroup::Railroad;
		T.Price = 200;
		T.BaseRent = 25;
		T.GroupColor = FLinearColor(0.2f, 0.2f, 0.2f);
		return T;
	};

	auto MakeUtility = [](int32 Pos, const FString& Name) -> FTileData
	{
		FTileData T;
		T.DisplayName = Name;
		T.Position = Pos;
		T.TileType = ETileType::Utility;
		T.Group = EPropertyGroup::Utility;
		T.Price = 150;
		T.BaseRent = 0; // Calculated dynamically from dice
		T.GroupColor = FLinearColor(0.8f, 0.8f, 0.8f);
		return T;
	};

	// Colors for groups
	FLinearColor Brown(0.55f, 0.27f, 0.07f);
	FLinearColor LightBlue(0.68f, 0.85f, 0.9f);
	FLinearColor Pink(0.85f, 0.2f, 0.6f);
	FLinearColor Orange(1.f, 0.5f, 0.f);
	FLinearColor Red(0.9f, 0.1f, 0.1f);
	FLinearColor Yellow(1.f, 0.95f, 0.2f);
	FLinearColor Green(0.1f, 0.6f, 0.1f);
	FLinearColor DarkBlue(0.05f, 0.05f, 0.6f);

	// ===== ROW 1: Bottom (Go -> Jail) =====
	AddTile(MakeSpecial(0, TEXT("GO"), ETileType::Go));
	AddTile(MakeProperty(1, TEXT("Mediterranean Avenue"), EPropertyGroup::Brown, 60, 2, {10,30,90,160,250}, 50, Brown));
	AddTile(MakeSpecial(2, TEXT("Community Chest"), ETileType::CommunityChest));
	AddTile(MakeProperty(3, TEXT("Baltic Avenue"), EPropertyGroup::Brown, 60, 4, {20,60,180,320,450}, 50, Brown));
	AddTile(MakeSpecial(4, TEXT("Income Tax"), ETileType::IncomeTax, 200));
	AddTile(MakeRailroad(5, TEXT("Reading Railroad")));
	AddTile(MakeProperty(6, TEXT("Oriental Avenue"), EPropertyGroup::LightBlue, 100, 6, {30,90,270,400,550}, 50, LightBlue));
	AddTile(MakeSpecial(7, TEXT("Chance"), ETileType::Chance));
	AddTile(MakeProperty(8, TEXT("Vermont Avenue"), EPropertyGroup::LightBlue, 100, 6, {30,90,270,400,550}, 50, LightBlue));
	AddTile(MakeProperty(9, TEXT("Connecticut Avenue"), EPropertyGroup::LightBlue, 120, 8, {40,100,300,450,600}, 50, LightBlue));

	// ===== ROW 2: Left side (Jail -> Free Parking) =====
	AddTile(MakeSpecial(10, TEXT("Jail / Just Visiting"), ETileType::Jail));
	AddTile(MakeProperty(11, TEXT("St. Charles Place"), EPropertyGroup::Pink, 140, 10, {50,150,450,625,750}, 100, Pink));
	AddTile(MakeUtility(12, TEXT("Electric Company")));
	AddTile(MakeProperty(13, TEXT("States Avenue"), EPropertyGroup::Pink, 140, 10, {50,150,450,625,750}, 100, Pink));
	AddTile(MakeProperty(14, TEXT("Virginia Avenue"), EPropertyGroup::Pink, 160, 12, {60,180,500,700,900}, 100, Pink));
	AddTile(MakeRailroad(15, TEXT("Pennsylvania Railroad")));
	AddTile(MakeProperty(16, TEXT("St. James Place"), EPropertyGroup::Orange, 180, 14, {70,200,550,750,950}, 100, Orange));
	AddTile(MakeSpecial(17, TEXT("Community Chest"), ETileType::CommunityChest));
	AddTile(MakeProperty(18, TEXT("Tennessee Avenue"), EPropertyGroup::Orange, 180, 14, {70,200,550,750,950}, 100, Orange));
	AddTile(MakeProperty(19, TEXT("New York Avenue"), EPropertyGroup::Orange, 200, 16, {80,220,600,800,1000}, 100, Orange));

	// ===== ROW 3: Top (Free Parking -> Go To Jail) =====
	AddTile(MakeSpecial(20, TEXT("Free Parking"), ETileType::FreeParking));
	AddTile(MakeProperty(21, TEXT("Kentucky Avenue"), EPropertyGroup::Red, 220, 18, {90,250,700,875,1050}, 150, Red));
	AddTile(MakeSpecial(22, TEXT("Chance"), ETileType::Chance));
	AddTile(MakeProperty(23, TEXT("Indiana Avenue"), EPropertyGroup::Red, 220, 18, {90,250,700,875,1050}, 150, Red));
	AddTile(MakeProperty(24, TEXT("Illinois Avenue"), EPropertyGroup::Red, 240, 20, {100,300,750,925,1100}, 150, Red));
	AddTile(MakeRailroad(25, TEXT("B&O Railroad")));
	AddTile(MakeProperty(26, TEXT("Atlantic Avenue"), EPropertyGroup::Yellow, 260, 22, {110,330,800,975,1150}, 150, Yellow));
	AddTile(MakeProperty(27, TEXT("Ventnor Avenue"), EPropertyGroup::Yellow, 260, 22, {110,330,800,975,1150}, 150, Yellow));
	AddTile(MakeUtility(28, TEXT("Water Works")));
	AddTile(MakeProperty(29, TEXT("Marvin Gardens"), EPropertyGroup::Yellow, 280, 24, {120,360,850,1025,1200}, 150, Yellow));

	// ===== ROW 4: Right side (Go To Jail -> Boardwalk) =====
	AddTile(MakeSpecial(30, TEXT("Go To Jail"), ETileType::GoToJail));
	AddTile(MakeProperty(31, TEXT("Pacific Avenue"), EPropertyGroup::Green, 300, 26, {130,390,900,1100,1275}, 200, Green));
	AddTile(MakeProperty(32, TEXT("North Carolina Avenue"), EPropertyGroup::Green, 300, 26, {130,390,900,1100,1275}, 200, Green));
	AddTile(MakeSpecial(33, TEXT("Community Chest"), ETileType::CommunityChest));
	AddTile(MakeProperty(34, TEXT("Pennsylvania Avenue"), EPropertyGroup::Green, 320, 28, {150,450,1000,1200,1400}, 200, Green));
	AddTile(MakeRailroad(35, TEXT("Short Line Railroad")));
	AddTile(MakeSpecial(36, TEXT("Chance"), ETileType::Chance));
	AddTile(MakeProperty(37, TEXT("Park Place"), EPropertyGroup::DarkBlue, 350, 35, {175,500,1100,1300,1500}, 200, DarkBlue));
	AddTile(MakeSpecial(38, TEXT("Luxury Tax"), ETileType::LuxuryTax, 100));
	AddTile(MakeProperty(39, TEXT("Boardwalk"), EPropertyGroup::DarkBlue, 400, 50, {200,600,1400,1700,2000}, 200, DarkBlue));

	CacheGroupSizes();
}

void UBoardManager::AddTile(const FTileData& Tile)
{
	TileMap.Add(Tile.Position, Tile);
}

void UBoardManager::CacheGroupSizes()
{
	GroupSizes.Empty();
	for (const auto& Pair : TileMap)
	{
		if (Pair.Value.IsBuyable() && Pair.Value.Group != EPropertyGroup::None)
		{
			int32& Size = GroupSizes.FindOrAdd(Pair.Value.Group, 0);
			Size++;
		}
	}
}

const FTileData* UBoardManager::GetTileData(int32 Position) const
{
	return TileMap.Find(Position);
}

TArray<const FTileData*> UBoardManager::GetTilesInGroup(EPropertyGroup Group) const
{
	TArray<const FTileData*> Result;
	for (const auto& Pair : TileMap)
	{
		if (Pair.Value.Group == Group)
		{
			Result.Add(&Pair.Value);
		}
	}
	return Result;
}

int32 UBoardManager::GetGroupSize(EPropertyGroup Group) const
{
	const int32* Size = GroupSizes.Find(Group);
	return Size ? *Size : 0;
}

TArray<const FTileData*> UBoardManager::GetBuyableTiles() const
{
	TArray<const FTileData*> Result;
	for (const auto& Pair : TileMap)
	{
		if (Pair.Value.IsBuyable())
		{
			Result.Add(&Pair.Value);
		}
	}
	return Result;
}
