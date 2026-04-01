#include "CardDeck.h"

FCardData UCardDeck::MakeCard(bool bChance, const FString& Title, const FString& Desc,
	ECardActionType Action, int32 Amount, int32 TargetPos,
	int32 RelMove, EPropertyGroup TargetGroup,
	int32 PerHouse, int32 PerHotel, int32 RentMult)
{
	FCardData Card;
	Card.bIsChance = bChance;
	Card.Title = Title;
	Card.Description = Desc;
	Card.Action = Action;
	Card.Amount = Amount;
	Card.TargetTilePosition = TargetPos;
	Card.RelativeMove = RelMove;
	Card.TargetGroup = TargetGroup;
	Card.PerHouseCost = PerHouse;
	Card.PerHotelCost = PerHotel;
	Card.RentMultiplier = RentMult;
	return Card;
}

void UCardDeck::InitializeChanceDeck()
{
	AllCards.Empty();

	// 15 Chance cards (ported from itaylayzer/Monopoly)
	AllCards.Add(MakeCard(true, TEXT("Advance to Boardwalk"), TEXT("Advance to Boardwalk."),
		ECardActionType::Move, 0, 39));

	AllCards.Add(MakeCard(true, TEXT("Advance to Go"), TEXT("Advance to Go. Collect $200."),
		ECardActionType::Move, 0, 0));

	AllCards.Add(MakeCard(true, TEXT("Advance to Illinois Avenue"), TEXT("Advance to Illinois Avenue. If you pass Go, collect $200."),
		ECardActionType::Move, 0, 24));

	AllCards.Add(MakeCard(true, TEXT("Advance to St. Charles Place"), TEXT("Advance to St. Charles Place. If you pass Go, collect $200."),
		ECardActionType::Move, 0, 11));

	AllCards.Add(MakeCard(true, TEXT("Advance to Nearest Railroad"), TEXT("Advance to the nearest Railroad. Pay owner twice the rental."),
		ECardActionType::MoveNearest, 0, -1, 0, EPropertyGroup::Railroad, 0, 0, 2));

	AllCards.Add(MakeCard(true, TEXT("Advance to Nearest Railroad"), TEXT("Advance to the nearest Railroad. Pay owner twice the rental."),
		ECardActionType::MoveNearest, 0, -1, 0, EPropertyGroup::Railroad, 0, 0, 2));

	AllCards.Add(MakeCard(true, TEXT("Advance to Nearest Utility"), TEXT("Advance to the nearest Utility. Pay owner 10x dice roll."),
		ECardActionType::MoveNearest, 0, -1, 0, EPropertyGroup::Utility, 0, 0, 10));

	AllCards.Add(MakeCard(true, TEXT("Bank Pays You $50"), TEXT("Bank pays you dividend of $50."),
		ECardActionType::AddFunds, 50));

	AllCards.Add(MakeCard(true, TEXT("Get Out of Jail Free"), TEXT("Get Out of Jail Free. This card may be kept until needed."),
		ECardActionType::GetOutOfJail));

	AllCards.Add(MakeCard(true, TEXT("Go Back 3 Spaces"), TEXT("Go back 3 spaces."),
		ECardActionType::Move, 0, -1, -3));

	AllCards.Add(MakeCard(true, TEXT("Go to Jail"), TEXT("Go directly to Jail. Do not pass Go. Do not collect $200."),
		ECardActionType::GoToJail));

	AllCards.Add(MakeCard(true, TEXT("Property Repairs"), TEXT("Make general repairs on all your property: $25 per house, $100 per hotel."),
		ECardActionType::PropertyCharges, 0, -1, 0, EPropertyGroup::None, 25, 100));

	AllCards.Add(MakeCard(true, TEXT("Speeding Fine"), TEXT("Speeding fine $15."),
		ECardActionType::RemoveFunds, 15));

	AllCards.Add(MakeCard(true, TEXT("Advance to Reading Railroad"), TEXT("Take a trip to Reading Railroad. If you pass Go, collect $200."),
		ECardActionType::Move, 0, 5));

	AllCards.Add(MakeCard(true, TEXT("Pay Each Player $50"), TEXT("You have been elected Chairman of the Board. Pay each player $50."),
		ECardActionType::PayPlayers, 50));

	RebuildDrawPile();
}

void UCardDeck::InitializeCommunityChestDeck()
{
	AllCards.Empty();

	// 16 Community Chest cards
	AllCards.Add(MakeCard(false, TEXT("Advance to Go"), TEXT("Advance to Go. Collect $200."),
		ECardActionType::Move, 0, 0));

	AllCards.Add(MakeCard(false, TEXT("Bank Error"), TEXT("Bank error in your favor. Collect $200."),
		ECardActionType::AddFunds, 200));

	AllCards.Add(MakeCard(false, TEXT("Doctor's Fees"), TEXT("Doctor's fees. Pay $50."),
		ECardActionType::RemoveFunds, 50));

	AllCards.Add(MakeCard(false, TEXT("Sale of Stock"), TEXT("From sale of stock you get $50."),
		ECardActionType::AddFunds, 50));

	AllCards.Add(MakeCard(false, TEXT("Get Out of Jail Free"), TEXT("Get Out of Jail Free. This card may be kept until needed."),
		ECardActionType::GetOutOfJail));

	AllCards.Add(MakeCard(false, TEXT("Go to Jail"), TEXT("Go to Jail. Go directly to Jail. Do not pass Go. Do not collect $200."),
		ECardActionType::GoToJail));

	AllCards.Add(MakeCard(false, TEXT("Holiday Fund"), TEXT("Holiday fund matures. Receive $100."),
		ECardActionType::AddFunds, 100));

	AllCards.Add(MakeCard(false, TEXT("Income Tax Refund"), TEXT("Income tax refund. Collect $20."),
		ECardActionType::AddFunds, 20));

	AllCards.Add(MakeCard(false, TEXT("It Is Your Birthday"), TEXT("It is your birthday. Collect $10 from every player."),
		ECardActionType::CollectFromPlayers, 10));

	AllCards.Add(MakeCard(false, TEXT("Life Insurance"), TEXT("Life insurance matures. Collect $100."),
		ECardActionType::AddFunds, 100));

	AllCards.Add(MakeCard(false, TEXT("Hospital Fees"), TEXT("Pay hospital fees of $100."),
		ECardActionType::RemoveFunds, 100));

	AllCards.Add(MakeCard(false, TEXT("School Fees"), TEXT("Pay school fees of $50."),
		ECardActionType::RemoveFunds, 50));

	AllCards.Add(MakeCard(false, TEXT("Consultancy Fee"), TEXT("Receive $25 consultancy fee."),
		ECardActionType::AddFunds, 25));

	AllCards.Add(MakeCard(false, TEXT("Street Repairs"), TEXT("You are assessed for street repairs: $40 per house, $115 per hotel."),
		ECardActionType::PropertyCharges, 0, -1, 0, EPropertyGroup::None, 40, 115));

	AllCards.Add(MakeCard(false, TEXT("Beauty Contest"), TEXT("You have won second prize in a beauty contest. Collect $10."),
		ECardActionType::AddFunds, 10));

	AllCards.Add(MakeCard(false, TEXT("Inheritance"), TEXT("You inherit $100."),
		ECardActionType::AddFunds, 100));

	RebuildDrawPile();
}

FCardData UCardDeck::DrawCard()
{
	if (DrawPile.Num() == 0)
	{
		RebuildDrawPile();
	}

	FCardData Card = DrawPile.Last();
	DrawPile.Pop();
	return Card;
}

void UCardDeck::Shuffle()
{
	int32 N = DrawPile.Num();
	for (int32 i = N - 1; i > 0; i--)
	{
		int32 j = FMath::RandRange(0, i);
		DrawPile.Swap(i, j);
	}
}

void UCardDeck::RebuildDrawPile()
{
	DrawPile = AllCards;
	Shuffle();
}
