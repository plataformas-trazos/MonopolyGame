#include "MonopolyGameMode.h"
#include "MonopolyGameState.h"
#include "MonopolyPlayerState.h"
#include "MonopolyPlayerController.h"
#include "Board/BoardManager.h"
#include "Logic/CardDeck.h"
#include "Kismet/GameplayStatics.h"

AMonopolyGameMode::AMonopolyGameMode()
{
	GameStateClass = AMonopolyGameState::StaticClass();
	PlayerStateClass = AMonopolyPlayerState::StaticClass();
	PlayerControllerClass = AMonopolyPlayerController::StaticClass();

	ModeConfig = FMonopolyModeConfig::Classic();
}

void AMonopolyGameMode::BeginPlay()
{
	Super::BeginPlay();
	InitializeBoard();
	InitializeCards();
}

void AMonopolyGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	AMonopolyPlayerState* PS = NewPlayer->GetPlayerState<AMonopolyPlayerState>();
	if (!PS) return;

	// Assign player index based on join order
	AMonopolyGameState* GS = GetGameState<AMonopolyGameState>();
	if (GS)
	{
		PS->PlayerIndex = GS->PlayerArray.Num() - 1;

		// Assign a color based on index
		static const FLinearColor Colors[] = {
			FLinearColor::Red, FLinearColor::Blue, FLinearColor::Green,
			FLinearColor(1.f, 0.5f, 0.f), // Orange
			FLinearColor(0.5f, 0.f, 0.5f), // Purple
			FLinearColor(1.f, 1.f, 0.f),   // Yellow
			FLinearColor(0.f, 1.f, 1.f),   // Cyan
			FLinearColor(1.f, 0.f, 1.f)    // Magenta
		};
		PS->PlayerColor = Colors[PS->PlayerIndex % 8];
	}
}

void AMonopolyGameMode::Logout(AController* Exiting)
{
	AMonopolyPlayerState* PS = Exiting->GetPlayerState<AMonopolyPlayerState>();
	if (PS && !PS->bIsEliminated)
	{
		EliminatePlayer(PS);
	}
	Super::Logout(Exiting);
}

// ============================================================================
// Initialization
// ============================================================================

void AMonopolyGameMode::InitializeBoard()
{
	BoardManager = NewObject<UBoardManager>(this);
	BoardManager->InitializeFromData();
}

void AMonopolyGameMode::InitializeCards()
{
	ChanceDeck = NewObject<UCardDeck>(this);
	ChanceDeck->InitializeChanceDeck();

	CommunityChestDeck = NewObject<UCardDeck>(this);
	CommunityChestDeck->InitializeCommunityChestDeck();
}

void AMonopolyGameMode::DealStartingCash()
{
	AMonopolyGameState* GS = GetGameState<AMonopolyGameState>();
	if (!GS) return;

	for (APlayerState* PS : GS->PlayerArray)
	{
		AMonopolyPlayerState* MPS = Cast<AMonopolyPlayerState>(PS);
		if (MPS)
		{
			MPS->AddBalance(ModeConfig.StartingCash);
			MPS->SetBoardPosition(MonopolyConstants::GO_POSITION);
		}
	}
}

// ============================================================================
// Game Flow
// ============================================================================

void AMonopolyGameMode::StartGame()
{
	AMonopolyGameState* GS = GetGameState<AMonopolyGameState>();
	if (!GS || GS->GamePhase != EGamePhase::Lobby) return;

	if (GS->PlayerArray.Num() < MonopolyConstants::MIN_PLAYERS) return;

	GS->ActiveModeConfig = ModeConfig;
	GS->SetGamePhase(EGamePhase::Playing);

	DealStartingCash();

	CurrentPlayerIndex = 0;
	ConsecutiveDoubles = 0;
	GS->SetCurrentTurnPlayer(CurrentPlayerIndex);
	SetTurnPhase(ETurnPhase::WaitingForRoll);

	// Notify the first player it's their turn
	AMonopolyPlayerState* FirstPlayer = GetCurrentTurnPlayer();
	if (FirstPlayer)
	{
		AMonopolyPlayerController* PC = Cast<AMonopolyPlayerController>(FirstPlayer->GetOwner());
		if (PC)
		{
			PC->Client_NotifyYourTurn();
		}
	}
}

void AMonopolyGameMode::AdvanceTurn()
{
	AMonopolyGameState* GS = GetGameState<AMonopolyGameState>();
	if (!GS) return;

	// If doubles were rolled and not in jail, same player goes again
	if (LastDiceResult.bIsDoubles && ConsecutiveDoubles < MonopolyConstants::MAX_DOUBLES_BEFORE_JAIL)
	{
		SetTurnPhase(ETurnPhase::WaitingForRoll);

		AMonopolyPlayerState* CurrentPlayer = GetCurrentTurnPlayer();
		if (CurrentPlayer)
		{
			AMonopolyPlayerController* PC = Cast<AMonopolyPlayerController>(CurrentPlayer->GetOwner());
			if (PC) PC->Client_NotifyYourTurn();
		}
		return;
	}

	// Move to next alive player
	ConsecutiveDoubles = 0;
	int32 NumPlayers = GS->PlayerArray.Num();
	int32 StartIndex = CurrentPlayerIndex;

	do
	{
		CurrentPlayerIndex = (CurrentPlayerIndex + 1) % NumPlayers;
		AMonopolyPlayerState* NextPlayer = Cast<AMonopolyPlayerState>(GS->PlayerArray[CurrentPlayerIndex]);
		if (NextPlayer && !NextPlayer->bIsEliminated)
		{
			break;
		}
	} while (CurrentPlayerIndex != StartIndex);

	GS->SetCurrentTurnPlayer(CurrentPlayerIndex);
	SetTurnPhase(ETurnPhase::WaitingForRoll);

	AMonopolyPlayerState* NextPlayer = GetCurrentTurnPlayer();
	if (NextPlayer)
	{
		NextPlayer->TurnsPlayed++;

		AMonopolyPlayerController* PC = Cast<AMonopolyPlayerController>(NextPlayer->GetOwner());
		if (PC)
		{
			if (NextPlayer->bIsInJail)
			{
				PC->Client_NotifyJailOptions(NextPlayer->GetOutOfJailCards > 0, NextPlayer->JailTurnsRemaining);
			}
			else
			{
				PC->Client_NotifyYourTurn();
			}
		}
	}
}

void AMonopolyGameMode::EndGame(int32 WinnerIndex)
{
	AMonopolyGameState* GS = GetGameState<AMonopolyGameState>();
	if (!GS) return;

	GS->WinnerPlayerIndex = WinnerIndex;
	GS->SetGamePhase(EGamePhase::GameOver);
	GS->OnGameWon.Broadcast(WinnerIndex);

	// Notify all players
	for (APlayerState* PS : GS->PlayerArray)
	{
		AMonopolyPlayerState* MPS = Cast<AMonopolyPlayerState>(PS);
		if (MPS)
		{
			AMonopolyPlayerController* PC = Cast<AMonopolyPlayerController>(MPS->GetOwner());
			if (PC) PC->Client_NotifyGameOver(WinnerIndex);
		}
	}
}

void AMonopolyGameMode::FinishTurn()
{
	CheckWinCondition();

	AMonopolyGameState* GS = GetGameState<AMonopolyGameState>();
	if (GS && GS->GamePhase == EGamePhase::Playing)
	{
		AdvanceTurn();
	}
}

void AMonopolyGameMode::SetTurnPhase(ETurnPhase NewPhase)
{
	CurrentTurnPhase = NewPhase;
	AMonopolyGameState* GS = GetGameState<AMonopolyGameState>();
	if (GS)
	{
		GS->SetTurnPhase(NewPhase);
	}
}

// ============================================================================
// Dice & Movement
// ============================================================================

FDiceResult AMonopolyGameMode::RollDice()
{
	int32 Die1 = FMath::RandRange(1, 6);
	int32 Die2 = FMath::RandRange(1, 6);
	LastDiceResult = FDiceResult(Die1, Die2);

	AMonopolyGameState* GS = GetGameState<AMonopolyGameState>();
	if (GS) GS->SetLastDiceResult(LastDiceResult);

	if (LastDiceResult.bIsDoubles)
	{
		ConsecutiveDoubles++;
	}
	else
	{
		ConsecutiveDoubles = 0;
	}

	return LastDiceResult;
}

void AMonopolyGameMode::MovePlayer(AMonopolyPlayerState* Player, int32 NewPosition, bool bCollectGoSalary)
{
	if (!Player) return;

	int32 OldPosition = Player->BoardPosition;

	// Check if passing Go (wrapping around the board)
	if (bCollectGoSalary && NewPosition < OldPosition && NewPosition != MonopolyConstants::JAIL_POSITION)
	{
		Player->AddBalance(MonopolyConstants::GO_SALARY);
		Player->TimesPassedGo++;
	}

	// Also check landing exactly on Go
	if (bCollectGoSalary && NewPosition == MonopolyConstants::GO_POSITION && OldPosition != MonopolyConstants::GO_POSITION)
	{
		Player->AddBalance(MonopolyConstants::GO_SALARY);
		Player->TimesPassedGo++;
	}

	Player->SetBoardPosition(NewPosition);
}

// ============================================================================
// Tile Landing
// ============================================================================

void AMonopolyGameMode::ProcessTileLanding(AMonopolyPlayerState* Player, int32 TilePosition, const FDiceResult& DiceResult)
{
	if (!Player || !BoardManager) return;

	const FTileData* Tile = BoardManager->GetTileData(TilePosition);
	if (!Tile) return;

	switch (Tile->TileType)
	{
	case ETileType::Property:
	case ETileType::Railroad:
	case ETileType::Utility:
	{
		AMonopolyPlayerState* Owner = GetTileOwner(TilePosition);
		if (!Owner)
		{
			// Unowned — offer to buy
			if (Player->CanAfford(Tile->Price))
			{
				SetTurnPhase(ETurnPhase::TileAction);
				AMonopolyPlayerController* PC = Cast<AMonopolyPlayerController>(Player->GetOwner());
				if (PC) PC->Client_ShowPropertyPurchaseOffer(TilePosition, Tile->Price);
			}
			else
			{
				SetTurnPhase(ETurnPhase::TurnComplete);
			}
		}
		else if (Owner != Player && !Owner->FindOwnedProperty(TilePosition)->bIsMortgaged)
		{
			// Owned by someone else — pay rent
			int32 Rent = CalculateRent(TilePosition, Owner, DiceResult);
			TransferMoney(Player, Owner, Rent);

			AMonopolyPlayerController* PC = Cast<AMonopolyPlayerController>(Player->GetOwner());
			if (PC) PC->Client_NotifyPayment(Rent, FString::Printf(TEXT("Rent to %s"), *Owner->GetPlayerName()));

			SetTurnPhase(ETurnPhase::TurnComplete);
		}
		else
		{
			// Own property — nothing happens (building is done separately)
			SetTurnPhase(ETurnPhase::TurnComplete);
		}
		break;
	}

	case ETileType::Chance:
	{
		FCardData Card = ChanceDeck->DrawCard();
		ProcessCardEffect(Player, Card, DiceResult);
		break;
	}

	case ETileType::CommunityChest:
	{
		FCardData Card = CommunityChestDeck->DrawCard();
		ProcessCardEffect(Player, Card, DiceResult);
		break;
	}

	case ETileType::IncomeTax:
		Player->SubtractBalance(Tile->TaxAmount);
		{
			AMonopolyPlayerController* PC = Cast<AMonopolyPlayerController>(Player->GetOwner());
			if (PC) PC->Client_NotifyPayment(Tile->TaxAmount, TEXT("Income Tax"));
		}
		SetTurnPhase(ETurnPhase::TurnComplete);
		break;

	case ETileType::LuxuryTax:
		Player->SubtractBalance(Tile->TaxAmount);
		{
			AMonopolyPlayerController* PC = Cast<AMonopolyPlayerController>(Player->GetOwner());
			if (PC) PC->Client_NotifyPayment(Tile->TaxAmount, TEXT("Luxury Tax"));
		}
		SetTurnPhase(ETurnPhase::TurnComplete);
		break;

	case ETileType::GoToJail:
		Player->SendToJail();
		ConsecutiveDoubles = 0;
		SetTurnPhase(ETurnPhase::TurnComplete);
		break;

	case ETileType::Go:
	case ETileType::Jail: // Just visiting
	case ETileType::FreeParking:
	default:
		SetTurnPhase(ETurnPhase::TurnComplete);
		break;
	}
}

// ============================================================================
// Property Actions
// ============================================================================

bool AMonopolyGameMode::TryBuyProperty(AMonopolyPlayerState* Player, int32 TilePosition)
{
	if (!Player || !BoardManager) return false;

	const FTileData* Tile = BoardManager->GetTileData(TilePosition);
	if (!Tile || !Tile->IsBuyable()) return false;

	// Must be unowned
	if (GetTileOwner(TilePosition)) return false;

	// Must afford it
	if (!Player->CanAfford(Tile->Price)) return false;

	Player->SubtractBalance(Tile->Price);

	FOwnedProperty NewProp;
	NewProp.TilePosition = TilePosition;
	NewProp.Group = Tile->Group;
	NewProp.BuildingCount = 0;
	NewProp.bIsMortgaged = false;
	Player->AddProperty(NewProp);

	return true;
}

bool AMonopolyGameMode::TryBuildOnProperty(AMonopolyPlayerState* Player, int32 TilePosition)
{
	if (!Player || !BoardManager) return false;

	const FTileData* Tile = BoardManager->GetTileData(TilePosition);
	if (!Tile || Tile->TileType != ETileType::Property) return false;

	FOwnedProperty* OwnedProp = Player->FindOwnedProperty(TilePosition);
	if (!OwnedProp || OwnedProp->bIsMortgaged) return false;

	// Must have monopoly
	int32 GroupSize = BoardManager->GetGroupSize(Tile->Group);
	if (!Player->HasMonopoly(Tile->Group, GroupSize)) return false;

	// Check building limit
	if (OwnedProp->BuildingCount >= MonopolyConstants::HOTEL_BUILDING_COUNT) return false;

	AMonopolyGameState* GS = GetGameState<AMonopolyGameState>();
	if (!GS) return false;

	// Check supply
	if (OwnedProp->BuildingCount < MonopolyConstants::MAX_HOUSES_PER_PROPERTY)
	{
		// Building a house
		if (GS->AvailableHouses <= 0) return false;
		if (!Player->CanAfford(Tile->HouseCost)) return false;

		Player->SubtractBalance(Tile->HouseCost);
		OwnedProp->BuildingCount++;
		GS->AvailableHouses--;
	}
	else
	{
		// Upgrading to hotel (4 houses -> 1 hotel)
		if (GS->AvailableHotels <= 0) return false;
		if (!Player->CanAfford(Tile->HotelCost)) return false;

		Player->SubtractBalance(Tile->HotelCost);
		OwnedProp->BuildingCount = MonopolyConstants::HOTEL_BUILDING_COUNT;
		GS->AvailableHotels--;
		GS->AvailableHouses += MonopolyConstants::MAX_HOUSES_PER_PROPERTY; // Return 4 houses
	}

	return true;
}

bool AMonopolyGameMode::TryMortgageProperty(AMonopolyPlayerState* Player, int32 TilePosition)
{
	if (!Player || !BoardManager || !ModeConfig.bAllowMortgage) return false;

	FOwnedProperty* OwnedProp = Player->FindOwnedProperty(TilePosition);
	if (!OwnedProp || OwnedProp->bIsMortgaged) return false;

	// Can't mortgage if buildings exist on any property in the group
	if (OwnedProp->BuildingCount > 0) return false;

	const FTileData* Tile = BoardManager->GetTileData(TilePosition);
	if (!Tile) return false;

	OwnedProp->bIsMortgaged = true;
	Player->AddBalance(Tile->Price / 2); // Mortgage value = half of price

	return true;
}

bool AMonopolyGameMode::TryUnmortgageProperty(AMonopolyPlayerState* Player, int32 TilePosition)
{
	if (!Player || !BoardManager) return false;

	FOwnedProperty* OwnedProp = Player->FindOwnedProperty(TilePosition);
	if (!OwnedProp || !OwnedProp->bIsMortgaged) return false;

	const FTileData* Tile = BoardManager->GetTileData(TilePosition);
	if (!Tile) return false;

	int32 UnmortgageCost = FMath::CeilToInt(Tile->Price * 0.55f); // 50% + 10% interest
	if (!Player->CanAfford(UnmortgageCost)) return false;

	Player->SubtractBalance(UnmortgageCost);
	OwnedProp->bIsMortgaged = false;

	return true;
}

// ============================================================================
// Jail
// ============================================================================

bool AMonopolyGameMode::TryEscapeJail(AMonopolyPlayerState* Player, EJailEscapeMethod Method)
{
	if (!Player || !Player->bIsInJail) return false;

	switch (Method)
	{
	case EJailEscapeMethod::PayFine:
		if (!Player->CanAfford(MonopolyConstants::JAIL_FINE)) return false;
		Player->SubtractBalance(MonopolyConstants::JAIL_FINE);
		Player->ReleaseFromJail();
		return true;

	case EJailEscapeMethod::UseCard:
		if (Player->GetOutOfJailCards <= 0) return false;
		Player->UseGetOutOfJailCard();
		Player->ReleaseFromJail();
		return true;

	case EJailEscapeMethod::RollDoubles:
		// This is handled in the dice roll logic
		return false;

	default:
		return false;
	}
}

// ============================================================================
// Trading
// ============================================================================

bool AMonopolyGameMode::ExecuteTrade(const FTradeOffer& Offer)
{
	if (!Offer.IsValid() || !ModeConfig.bAllowTrading) return false;

	AMonopolyGameState* GS = GetGameState<AMonopolyGameState>();
	if (!GS) return false;

	AMonopolyPlayerState* Offerer = Cast<AMonopolyPlayerState>(GS->PlayerArray[Offer.OfferingPlayerIndex]);
	AMonopolyPlayerState* Receiver = Cast<AMonopolyPlayerState>(GS->PlayerArray[Offer.ReceivingPlayerIndex]);
	if (!Offerer || !Receiver) return false;

	// Validate both can afford their money offers
	if (!Offerer->CanAfford(Offer.OfferedMoney)) return false;
	if (!Receiver->CanAfford(Offer.RequestedMoney)) return false;

	// Validate property ownership
	for (int32 Pos : Offer.OfferedPropertyPositions)
	{
		if (!Offerer->OwnsProperty(Pos)) return false;
	}
	for (int32 Pos : Offer.RequestedPropertyPositions)
	{
		if (!Receiver->OwnsProperty(Pos)) return false;
	}

	// Execute: transfer money
	Offerer->SubtractBalance(Offer.OfferedMoney);
	Receiver->AddBalance(Offer.OfferedMoney);
	Receiver->SubtractBalance(Offer.RequestedMoney);
	Offerer->AddBalance(Offer.RequestedMoney);

	// Execute: transfer properties
	for (int32 Pos : Offer.OfferedPropertyPositions)
	{
		FOwnedProperty* Prop = Offerer->FindOwnedProperty(Pos);
		if (Prop)
		{
			FOwnedProperty Copy = *Prop;
			Offerer->RemoveProperty(Pos);
			Receiver->AddProperty(Copy);
		}
	}
	for (int32 Pos : Offer.RequestedPropertyPositions)
	{
		FOwnedProperty* Prop = Receiver->FindOwnedProperty(Pos);
		if (Prop)
		{
			FOwnedProperty Copy = *Prop;
			Receiver->RemoveProperty(Pos);
			Offerer->AddProperty(Copy);
		}
	}

	return true;
}

// ============================================================================
// Card Effects
// ============================================================================

void AMonopolyGameMode::ProcessCardEffect(AMonopolyPlayerState* Player, const FCardData& Card, const FDiceResult& DiceResult)
{
	if (!Player) return;

	AMonopolyGameState* GS = GetGameState<AMonopolyGameState>();
	if (GS) GS->SetLastDrawnCard(Card);

	AMonopolyPlayerController* PC = Cast<AMonopolyPlayerController>(Player->GetOwner());
	if (PC) PC->Client_ShowCardEffect(Card);

	switch (Card.Action)
	{
	case ECardActionType::Move:
		if (Card.TargetTilePosition >= 0)
		{
			MovePlayer(Player, Card.TargetTilePosition);
			ProcessTileLanding(Player, Card.TargetTilePosition, DiceResult);
		}
		else if (Card.RelativeMove != 0)
		{
			int32 NewPos = (Player->BoardPosition + Card.RelativeMove + MonopolyConstants::BOARD_SIZE) % MonopolyConstants::BOARD_SIZE;
			MovePlayer(Player, NewPos, Card.RelativeMove > 0);
			ProcessTileLanding(Player, NewPos, DiceResult);
		}
		return; // ProcessTileLanding handles turn phase

	case ECardActionType::AddFunds:
		Player->AddBalance(Card.Amount);
		break;

	case ECardActionType::RemoveFunds:
		Player->SubtractBalance(Card.Amount);
		break;

	case ECardActionType::GoToJail:
		Player->SendToJail();
		ConsecutiveDoubles = 0;
		break;

	case ECardActionType::GetOutOfJail:
		Player->AddGetOutOfJailCard();
		break;

	case ECardActionType::PayPlayers:
		if (GS)
		{
			for (APlayerState* PS : GS->PlayerArray)
			{
				AMonopolyPlayerState* Other = Cast<AMonopolyPlayerState>(PS);
				if (Other && Other != Player && !Other->bIsEliminated)
				{
					TransferMoney(Player, Other, Card.Amount);
				}
			}
		}
		break;

	case ECardActionType::CollectFromPlayers:
		if (GS)
		{
			for (APlayerState* PS : GS->PlayerArray)
			{
				AMonopolyPlayerState* Other = Cast<AMonopolyPlayerState>(PS);
				if (Other && Other != Player && !Other->bIsEliminated)
				{
					TransferMoney(Other, Player, Card.Amount);
				}
			}
		}
		break;

	case ECardActionType::MoveNearest:
	{
		int32 NearestPos = FindNearestTileOfGroup(Player->BoardPosition, Card.TargetGroup);
		if (NearestPos >= 0)
		{
			MovePlayer(Player, NearestPos);
			// Rent multiplier may apply for nearest utility/railroad
			ProcessTileLanding(Player, NearestPos, DiceResult);
			return;
		}
		break;
	}

	case ECardActionType::PropertyCharges:
	{
		int32 TotalCost = (Player->CountTotalBuildings() * Card.PerHouseCost)
			+ (Player->CountTotalHotels() * Card.PerHotelCost);
		Player->SubtractBalance(TotalCost);
		break;
	}
	}

	SetTurnPhase(ETurnPhase::TurnComplete);
}

// ============================================================================
// Rent Calculation
// ============================================================================

int32 AMonopolyGameMode::CalculateRent(int32 TilePosition, const AMonopolyPlayerState* Owner, const FDiceResult& DiceResult) const
{
	if (!Owner || !BoardManager) return 0;

	const FTileData* Tile = BoardManager->GetTileData(TilePosition);
	if (!Tile) return 0;

	const FOwnedProperty* OwnedProp = nullptr;
	for (const FOwnedProperty& P : Owner->OwnedProperties)
	{
		if (P.TilePosition == TilePosition)
		{
			OwnedProp = &P;
			break;
		}
	}
	if (!OwnedProp || OwnedProp->bIsMortgaged) return 0;

	switch (Tile->TileType)
	{
	case ETileType::Utility:
	{
		int32 UtilityCount = Owner->CountPropertiesInGroup(EPropertyGroup::Utility);
		int32 Multiplier = (UtilityCount >= 2) ? MonopolyConstants::UTILITY_MULTIPLIER_BOTH : MonopolyConstants::UTILITY_MULTIPLIER_SINGLE;
		return DiceResult.Total * Multiplier;
	}

	case ETileType::Railroad:
	{
		int32 RailroadCount = 0;
		for (const FOwnedProperty& P : Owner->OwnedProperties)
		{
			if (P.Group == EPropertyGroup::Railroad && !P.bIsMortgaged)
			{
				RailroadCount++;
			}
		}
		RailroadCount = FMath::Clamp(RailroadCount, 0, 4);
		return MonopolyConstants::RAILROAD_RENT[RailroadCount];
	}

	case ETileType::Property:
	{
		if (OwnedProp->BuildingCount == 0)
		{
			// Check for monopoly — double rent with no buildings
			int32 GroupSize = BoardManager->GetGroupSize(Tile->Group);
			bool bHasMonopoly = Owner->HasMonopoly(Tile->Group, GroupSize);
			return bHasMonopoly ? Tile->BaseRent * 2 : Tile->BaseRent;
		}
		else if (OwnedProp->BuildingCount >= 1 && OwnedProp->BuildingCount <= 4)
		{
			return Tile->MultipliedRent[OwnedProp->BuildingCount - 1];
		}
		else if (OwnedProp->HasHotel())
		{
			return Tile->MultipliedRent.IsValidIndex(4) ? Tile->MultipliedRent[4] : Tile->BaseRent;
		}
		return Tile->BaseRent;
	}

	default:
		return 0;
	}
}

// ============================================================================
// Helpers
// ============================================================================

void AMonopolyGameMode::TransferMoney(AMonopolyPlayerState* From, AMonopolyPlayerState* To, int32 Amount)
{
	if (Amount <= 0) return;

	if (From)
	{
		From->SubtractBalance(Amount);
		if (From->Balance < 0)
		{
			EliminatePlayer(From);
		}
	}

	if (To)
	{
		To->AddBalance(Amount);
		To->TotalRentCollected += Amount;
	}
}

AMonopolyPlayerState* AMonopolyGameMode::GetCurrentTurnPlayer() const
{
	AMonopolyGameState* GS = GetGameState<AMonopolyGameState>();
	if (!GS || !GS->PlayerArray.IsValidIndex(CurrentPlayerIndex)) return nullptr;
	return Cast<AMonopolyPlayerState>(GS->PlayerArray[CurrentPlayerIndex]);
}

bool AMonopolyGameMode::IsPlayerTurn(const AMonopolyPlayerState* Player) const
{
	if (!Player) return false;
	return Player->PlayerIndex == CurrentPlayerIndex;
}

int32 AMonopolyGameMode::GetAlivePlayerCount() const
{
	AMonopolyGameState* GS = GetGameState<AMonopolyGameState>();
	if (!GS) return 0;

	int32 Count = 0;
	for (APlayerState* PS : GS->PlayerArray)
	{
		AMonopolyPlayerState* MPS = Cast<AMonopolyPlayerState>(PS);
		if (MPS && !MPS->bIsEliminated) Count++;
	}
	return Count;
}

bool AMonopolyGameMode::PlayerHasMonopoly(const AMonopolyPlayerState* Player, EPropertyGroup Group) const
{
	if (!Player || !BoardManager) return false;
	int32 GroupSize = BoardManager->GetGroupSize(Group);
	return Player->HasMonopoly(Group, GroupSize);
}

AMonopolyPlayerState* AMonopolyGameMode::GetTileOwner(int32 TilePosition) const
{
	AMonopolyGameState* GS = GetGameState<AMonopolyGameState>();
	if (!GS) return nullptr;

	for (APlayerState* PS : GS->PlayerArray)
	{
		AMonopolyPlayerState* MPS = Cast<AMonopolyPlayerState>(PS);
		if (MPS && MPS->OwnsProperty(TilePosition))
		{
			return MPS;
		}
	}
	return nullptr;
}

int32 AMonopolyGameMode::FindNearestTileOfGroup(int32 FromPosition, EPropertyGroup Group) const
{
	if (!BoardManager) return -1;

	// Search forward from current position
	for (int32 i = 1; i < MonopolyConstants::BOARD_SIZE; i++)
	{
		int32 CheckPos = (FromPosition + i) % MonopolyConstants::BOARD_SIZE;
		const FTileData* Tile = BoardManager->GetTileData(CheckPos);
		if (Tile && Tile->Group == Group)
		{
			return CheckPos;
		}
	}
	return -1;
}

void AMonopolyGameMode::CheckWinCondition()
{
	AMonopolyGameState* GS = GetGameState<AMonopolyGameState>();
	if (!GS) return;

	switch (ModeConfig.Mode)
	{
	case EMonopolyMode::Classic:
	case EMonopolyMode::RunDown:
	{
		// Last player standing wins
		int32 AliveCount = 0;
		int32 LastAliveIndex = -1;
		for (APlayerState* PS : GS->PlayerArray)
		{
			AMonopolyPlayerState* MPS = Cast<AMonopolyPlayerState>(PS);
			if (MPS && !MPS->bIsEliminated)
			{
				AliveCount++;
				LastAliveIndex = MPS->PlayerIndex;
			}
		}
		if (AliveCount <= 1 && LastAliveIndex >= 0)
		{
			EndGame(LastAliveIndex);
		}
		break;
	}

	case EMonopolyMode::Monopol:
	case EMonopolyMode::MonopolAndTrains:
	{
		for (APlayerState* PS : GS->PlayerArray)
		{
			AMonopolyPlayerState* MPS = Cast<AMonopolyPlayerState>(PS);
			if (!MPS || MPS->bIsEliminated) continue;

			int32 MonopolyCount = 0;
			// Check each color group
			static const EPropertyGroup ColorGroups[] = {
				EPropertyGroup::Brown, EPropertyGroup::LightBlue, EPropertyGroup::Pink,
				EPropertyGroup::Orange, EPropertyGroup::Red, EPropertyGroup::Yellow,
				EPropertyGroup::Green, EPropertyGroup::DarkBlue
			};
			for (EPropertyGroup G : ColorGroups)
			{
				if (PlayerHasMonopoly(MPS, G)) MonopolyCount++;
			}

			if (ModeConfig.Mode == EMonopolyMode::MonopolAndTrains && PlayerHasMonopoly(MPS, EPropertyGroup::Railroad))
			{
				MonopolyCount++;
			}

			if (MonopolyCount >= ModeConfig.MonopoliesNeededToWin)
			{
				EndGame(MPS->PlayerIndex);
				return;
			}
		}
		break;
	}
	}
}

void AMonopolyGameMode::EliminatePlayer(AMonopolyPlayerState* Player)
{
	if (!Player || Player->bIsEliminated) return;

	Player->Eliminate();

	AMonopolyGameState* GS = GetGameState<AMonopolyGameState>();
	if (GS)
	{
		GS->OnPlayerEliminated.Broadcast(Player->PlayerIndex);
	}
}
