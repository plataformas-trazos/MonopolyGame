#include "TradeManager.h"
#include "Core/MonopolyPlayerState.h"

bool UTradeManager::ValidateOffer(const FTradeOffer& Offer,
	const AMonopolyPlayerState* Offerer,
	const AMonopolyPlayerState* Receiver)
{
	if (!Offer.IsValid() || !Offerer || !Receiver) return false;

	// Check money
	if (Offerer->Balance < Offer.OfferedMoney) return false;
	if (Receiver->Balance < Offer.RequestedMoney) return false;

	// Check property ownership
	for (int32 Pos : Offer.OfferedPropertyPositions)
	{
		if (!Offerer->OwnsProperty(Pos)) return false;
		if (!CanTradeProperty(Offerer, Pos)) return false;
	}

	for (int32 Pos : Offer.RequestedPropertyPositions)
	{
		if (!Receiver->OwnsProperty(Pos)) return false;
		if (!CanTradeProperty(Receiver, Pos)) return false;
	}

	// Must offer or request something
	bool bHasContent = Offer.OfferedMoney > 0
		|| Offer.RequestedMoney > 0
		|| Offer.OfferedPropertyPositions.Num() > 0
		|| Offer.RequestedPropertyPositions.Num() > 0;

	return bHasContent;
}

bool UTradeManager::ExecuteTrade(const FTradeOffer& Offer,
	AMonopolyPlayerState* Offerer,
	AMonopolyPlayerState* Receiver)
{
	if (!ValidateOffer(Offer, Offerer, Receiver)) return false;

	// Transfer money
	if (Offer.OfferedMoney > 0)
	{
		Offerer->SubtractBalance(Offer.OfferedMoney);
		Receiver->AddBalance(Offer.OfferedMoney);
	}
	if (Offer.RequestedMoney > 0)
	{
		Receiver->SubtractBalance(Offer.RequestedMoney);
		Offerer->AddBalance(Offer.RequestedMoney);
	}

	// Transfer properties: Offerer -> Receiver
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

	// Transfer properties: Receiver -> Offerer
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

bool UTradeManager::CanTradeProperty(const AMonopolyPlayerState* Owner, int32 TilePosition)
{
	if (!Owner) return false;

	// Can't trade properties that have buildings
	for (const FOwnedProperty& Prop : Owner->OwnedProperties)
	{
		if (Prop.TilePosition == TilePosition)
		{
			return Prop.BuildingCount == 0;
		}
	}
	return false;
}
