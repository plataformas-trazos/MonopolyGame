#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "MonopolyTypes.generated.h"

// ============================================================================
// ENUMS
// ============================================================================

UENUM(BlueprintType)
enum class ETileType : uint8
{
	Property        UMETA(DisplayName = "Property"),
	Railroad        UMETA(DisplayName = "Railroad"),
	Utility         UMETA(DisplayName = "Utility"),
	CommunityChest  UMETA(DisplayName = "Community Chest"),
	Chance          UMETA(DisplayName = "Chance"),
	Go              UMETA(DisplayName = "Go"),
	IncomeTax       UMETA(DisplayName = "Income Tax"),
	LuxuryTax       UMETA(DisplayName = "Luxury Tax"),
	Jail            UMETA(DisplayName = "Jail"),
	FreeParking     UMETA(DisplayName = "Free Parking"),
	GoToJail        UMETA(DisplayName = "Go To Jail")
};

UENUM(BlueprintType)
enum class EPropertyGroup : uint8
{
	None       UMETA(DisplayName = "None"),
	Brown      UMETA(DisplayName = "Brown"),
	LightBlue  UMETA(DisplayName = "Light Blue"),
	Pink       UMETA(DisplayName = "Pink"),
	Orange     UMETA(DisplayName = "Orange"),
	Red        UMETA(DisplayName = "Red"),
	Yellow     UMETA(DisplayName = "Yellow"),
	Green      UMETA(DisplayName = "Green"),
	DarkBlue   UMETA(DisplayName = "Dark Blue"),
	Railroad   UMETA(DisplayName = "Railroad"),
	Utility    UMETA(DisplayName = "Utility")
};

UENUM(BlueprintType)
enum class EGamePhase : uint8
{
	Lobby    UMETA(DisplayName = "Lobby"),
	Playing  UMETA(DisplayName = "Playing"),
	GameOver UMETA(DisplayName = "Game Over")
};

UENUM(BlueprintType)
enum class ETurnPhase : uint8
{
	WaitingForRoll  UMETA(DisplayName = "Waiting For Roll"),
	Rolling         UMETA(DisplayName = "Rolling"),
	Moving          UMETA(DisplayName = "Moving"),
	TileAction      UMETA(DisplayName = "Tile Action"),
	Trading         UMETA(DisplayName = "Trading"),
	TurnComplete    UMETA(DisplayName = "Turn Complete")
};

UENUM(BlueprintType)
enum class ECardActionType : uint8
{
	Move                UMETA(DisplayName = "Move"),
	AddFunds            UMETA(DisplayName = "Add Funds"),
	RemoveFunds         UMETA(DisplayName = "Remove Funds"),
	GoToJail            UMETA(DisplayName = "Go To Jail"),
	GetOutOfJail        UMETA(DisplayName = "Get Out Of Jail Free"),
	PayPlayers          UMETA(DisplayName = "Pay All Players"),
	CollectFromPlayers  UMETA(DisplayName = "Collect From All Players"),
	MoveNearest         UMETA(DisplayName = "Move To Nearest"),
	PropertyCharges     UMETA(DisplayName = "Property Charges")
};

UENUM(BlueprintType)
enum class EMonopolyMode : uint8
{
	Classic          UMETA(DisplayName = "Classic"),
	Monopol          UMETA(DisplayName = "Monopol"),
	MonopolAndTrains UMETA(DisplayName = "Monopol & Trains"),
	RunDown          UMETA(DisplayName = "Run Down")
};

UENUM(BlueprintType)
enum class EJailEscapeMethod : uint8
{
	RollDoubles  UMETA(DisplayName = "Roll Doubles"),
	PayFine      UMETA(DisplayName = "Pay $50"),
	UseCard      UMETA(DisplayName = "Use Get Out Of Jail Free Card")
};

// ============================================================================
// STRUCTS
// ============================================================================

/** Data for a single tile/property on the board — used as DataTable row */
USTRUCT(BlueprintType)
struct FTileData : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile")
	int32 Position = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile")
	ETileType TileType = ETileType::Property;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile")
	EPropertyGroup Group = EPropertyGroup::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Property")
	int32 Price = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Property")
	int32 BaseRent = 0;

	/** Rent with [1 house, 2 houses, 3 houses, 4 houses, hotel] */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Property")
	TArray<int32> MultipliedRent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Property")
	int32 HouseCost = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Property")
	int32 HotelCost = 0;

	/** Tax amount for IncomeTax/LuxuryTax tiles */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Special")
	int32 TaxAmount = 0;

	/** Color used for rendering this tile's group */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
	FLinearColor GroupColor = FLinearColor::White;

	bool IsBuyable() const
	{
		return TileType == ETileType::Property
			|| TileType == ETileType::Railroad
			|| TileType == ETileType::Utility;
	}
};

/** A property owned by a player */
USTRUCT(BlueprintType)
struct FOwnedProperty
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 TilePosition = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EPropertyGroup Group = EPropertyGroup::None;

	/** 0 = no houses, 1-4 = houses, 5 = hotel */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 BuildingCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsMortgaged = false;

	bool HasHotel() const { return BuildingCount == 5; }
	bool CanBuild() const { return !bIsMortgaged && BuildingCount < 5; }
};

/** Result of rolling two dice */
USTRUCT(BlueprintType)
struct FDiceResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	int32 Die1 = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 Die2 = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 Total = 0;

	UPROPERTY(BlueprintReadOnly)
	bool bIsDoubles = false;

	FDiceResult() = default;

	FDiceResult(int32 InDie1, int32 InDie2)
		: Die1(InDie1), Die2(InDie2)
		, Total(InDie1 + InDie2)
		, bIsDoubles(InDie1 == InDie2)
	{}
};

/** Chance / Community Chest card definition */
USTRUCT(BlueprintType)
struct FCardData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsChance = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ECardActionType Action = ECardActionType::AddFunds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Amount = 0;

	/** For Move action: target tile position (-1 = use RelativeMove instead) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 TargetTilePosition = -1;

	/** For relative movement (e.g. -3 = go back 3 spaces) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 RelativeMove = 0;

	/** For MoveNearest: which group to find nearest of */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EPropertyGroup TargetGroup = EPropertyGroup::None;

	/** For PropertyCharges: cost per house */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 PerHouseCost = 0;

	/** For PropertyCharges: cost per hotel */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 PerHotelCost = 0;

	/** For MoveNearest utility: rent multiplier */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 RentMultiplier = 1;
};

/** Trade proposal between two players */
USTRUCT(BlueprintType)
struct FTradeOffer
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	int32 OfferingPlayerIndex = -1;

	UPROPERTY(BlueprintReadWrite)
	int32 ReceivingPlayerIndex = -1;

	UPROPERTY(BlueprintReadWrite)
	int32 OfferedMoney = 0;

	UPROPERTY(BlueprintReadWrite)
	TArray<int32> OfferedPropertyPositions;

	UPROPERTY(BlueprintReadWrite)
	int32 RequestedMoney = 0;

	UPROPERTY(BlueprintReadWrite)
	TArray<int32> RequestedPropertyPositions;

	bool IsValid() const
	{
		return OfferingPlayerIndex >= 0 && ReceivingPlayerIndex >= 0
			&& OfferingPlayerIndex != ReceivingPlayerIndex;
	}
};

/** Game mode configuration */
USTRUCT(BlueprintType)
struct FMonopolyModeConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EMonopolyMode Mode = EMonopolyMode::Classic;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 StartingCash = 1500;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bAllowTrading = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bAllowMortgage = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float TurnTimerSeconds = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MonopoliesNeededToWin = 3;

	static FMonopolyModeConfig Classic()
	{
		FMonopolyModeConfig C;
		C.Mode = EMonopolyMode::Classic;
		C.StartingCash = 1500;
		C.bAllowTrading = true;
		C.bAllowMortgage = true;
		return C;
	}

	static FMonopolyModeConfig RunDown()
	{
		FMonopolyModeConfig C;
		C.Mode = EMonopolyMode::RunDown;
		C.StartingCash = 1500;
		C.bAllowTrading = false;
		C.bAllowMortgage = false;
		C.TurnTimerSeconds = 30.f;
		return C;
	}
};

// ============================================================================
// DELEGATES
// ============================================================================

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGamePhaseChanged, EGamePhase, NewPhase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTurnChanged, int32, NewPlayerIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTurnPhaseChanged, ETurnPhase, NewPhase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDiceRolled, FDiceResult, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBalanceChanged, int32, PlayerIndex, int32, NewBalance);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPlayerMoved, int32, PlayerIndex, int32, NewPosition);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlayerEliminated, int32, PlayerIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCardDrawn, FCardData, Card);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTradeProposed, FTradeOffer, Offer);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGameWon, int32, WinnerIndex);

// ============================================================================
// CONSTANTS
// ============================================================================

namespace MonopolyConstants
{
	constexpr int32 BOARD_SIZE = 40;
	constexpr int32 GO_POSITION = 0;
	constexpr int32 JAIL_POSITION = 10;
	constexpr int32 GO_TO_JAIL_POSITION = 30;
	constexpr int32 GO_SALARY = 200;
	constexpr int32 JAIL_FINE = 50;
	constexpr int32 MAX_JAIL_TURNS = 3;
	constexpr int32 MAX_HOUSES_PER_PROPERTY = 4;
	constexpr int32 HOTEL_BUILDING_COUNT = 5;
	constexpr int32 MAX_DOUBLES_BEFORE_JAIL = 3;
	constexpr int32 TOTAL_HOUSES = 32;
	constexpr int32 TOTAL_HOTELS = 12;
	constexpr int32 MIN_PLAYERS = 2;
	constexpr int32 MAX_PLAYERS = 8;

	// Railroad rents by count owned
	constexpr int32 RAILROAD_RENT[] = { 0, 25, 50, 100, 200 };

	// Utility multipliers: 1 owned = x4, 2 owned = x10
	constexpr int32 UTILITY_MULTIPLIER_SINGLE = 4;
	constexpr int32 UTILITY_MULTIPLIER_BOTH = 10;
}
