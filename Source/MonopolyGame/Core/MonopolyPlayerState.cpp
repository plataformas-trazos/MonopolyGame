#include "MonopolyPlayerState.h"
#include "Net/UnrealNetwork.h"

AMonopolyPlayerState::AMonopolyPlayerState()
{
}

void AMonopolyPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMonopolyPlayerState, PlayerIndex);
	DOREPLIFETIME(AMonopolyPlayerState, PlayerColor);
	DOREPLIFETIME(AMonopolyPlayerState, bIsBot);
	DOREPLIFETIME(AMonopolyPlayerState, bIsEliminated);
	DOREPLIFETIME(AMonopolyPlayerState, bIsReady);
	DOREPLIFETIME(AMonopolyPlayerState, BoardPosition);
	DOREPLIFETIME(AMonopolyPlayerState, Balance);
	DOREPLIFETIME(AMonopolyPlayerState, OwnedProperties);
	DOREPLIFETIME(AMonopolyPlayerState, bIsInJail);
	DOREPLIFETIME(AMonopolyPlayerState, JailTurnsRemaining);
	DOREPLIFETIME(AMonopolyPlayerState, GetOutOfJailCards);
	DOREPLIFETIME(AMonopolyPlayerState, TotalRentCollected);
	DOREPLIFETIME(AMonopolyPlayerState, TimesPassedGo);
	DOREPLIFETIME(AMonopolyPlayerState, TurnsPlayed);
}

// ============================================================================
// Queries
// ============================================================================

int32 AMonopolyPlayerState::GetNetWorth() const
{
	int32 Worth = Balance;
	for (const FOwnedProperty& Prop : OwnedProperties)
	{
		// Rough estimate: tile position -> price lookup would need BoardManager
		// For now, count buildings as value indicator
		Worth += Prop.BuildingCount * 100;
	}
	return Worth;
}

bool AMonopolyPlayerState::OwnsProperty(int32 TilePosition) const
{
	for (const FOwnedProperty& Prop : OwnedProperties)
	{
		if (Prop.TilePosition == TilePosition) return true;
	}
	return false;
}

FOwnedProperty* AMonopolyPlayerState::FindOwnedProperty(int32 TilePosition)
{
	for (FOwnedProperty& Prop : OwnedProperties)
	{
		if (Prop.TilePosition == TilePosition) return &Prop;
	}
	return nullptr;
}

int32 AMonopolyPlayerState::CountPropertiesInGroup(EPropertyGroup Group) const
{
	int32 Count = 0;
	for (const FOwnedProperty& Prop : OwnedProperties)
	{
		if (Prop.Group == Group && !Prop.bIsMortgaged) Count++;
	}
	return Count;
}

bool AMonopolyPlayerState::HasMonopoly(EPropertyGroup Group, int32 GroupSize) const
{
	return CountPropertiesInGroup(Group) >= GroupSize;
}

int32 AMonopolyPlayerState::CountTotalBuildings() const
{
	int32 Count = 0;
	for (const FOwnedProperty& Prop : OwnedProperties)
	{
		if (Prop.BuildingCount >= 1 && Prop.BuildingCount <= 4)
		{
			Count += Prop.BuildingCount;
		}
	}
	return Count;
}

int32 AMonopolyPlayerState::CountTotalHotels() const
{
	int32 Count = 0;
	for (const FOwnedProperty& Prop : OwnedProperties)
	{
		if (Prop.HasHotel()) Count++;
	}
	return Count;
}

// ============================================================================
// Modifiers (Server only)
// ============================================================================

void AMonopolyPlayerState::AddBalance(int32 Amount)
{
	Balance += Amount;
	OnBalanceChanged.Broadcast(PlayerIndex, Balance);
}

void AMonopolyPlayerState::SubtractBalance(int32 Amount)
{
	Balance -= Amount;
	OnBalanceChanged.Broadcast(PlayerIndex, Balance);
}

void AMonopolyPlayerState::SetBoardPosition(int32 NewPosition)
{
	BoardPosition = NewPosition;
	OnPlayerMoved.Broadcast(PlayerIndex, NewPosition);
}

void AMonopolyPlayerState::AddProperty(const FOwnedProperty& Property)
{
	OwnedProperties.Add(Property);
}

void AMonopolyPlayerState::RemoveProperty(int32 TilePosition)
{
	OwnedProperties.RemoveAll([TilePosition](const FOwnedProperty& P)
	{
		return P.TilePosition == TilePosition;
	});
}

void AMonopolyPlayerState::SendToJail()
{
	bIsInJail = true;
	JailTurnsRemaining = MonopolyConstants::MAX_JAIL_TURNS;
	BoardPosition = MonopolyConstants::JAIL_POSITION;
}

void AMonopolyPlayerState::ReleaseFromJail()
{
	bIsInJail = false;
	JailTurnsRemaining = 0;
}

void AMonopolyPlayerState::DecrementJailTurn()
{
	if (JailTurnsRemaining > 0)
	{
		JailTurnsRemaining--;
		if (JailTurnsRemaining <= 0)
		{
			// Auto-release and pay fine
			SubtractBalance(MonopolyConstants::JAIL_FINE);
			ReleaseFromJail();
		}
	}
}

void AMonopolyPlayerState::AddGetOutOfJailCard()
{
	GetOutOfJailCards++;
}

void AMonopolyPlayerState::UseGetOutOfJailCard()
{
	if (GetOutOfJailCards > 0) GetOutOfJailCards--;
}

void AMonopolyPlayerState::Eliminate()
{
	bIsEliminated = true;
	OwnedProperties.Empty();
	Balance = 0;
}

// ============================================================================
// OnRep Callbacks
// ============================================================================

void AMonopolyPlayerState::OnRep_BoardPosition()
{
	OnPlayerMoved.Broadcast(PlayerIndex, BoardPosition);
}

void AMonopolyPlayerState::OnRep_Balance()
{
	OnBalanceChanged.Broadcast(PlayerIndex, Balance);
}

void AMonopolyPlayerState::OnRep_OwnedProperties()
{
	// UI can bind to this for property panel updates
}
