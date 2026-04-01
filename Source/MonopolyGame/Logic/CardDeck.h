#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "Core/MonopolyTypes.h"
#include "CardDeck.generated.h"

/**
 * Manages a deck of cards (Chance or Community Chest).
 * Shuffles on init and re-shuffles when exhausted.
 */
UCLASS()
class MONOPOLYGAME_API UCardDeck : public UObject
{
	GENERATED_BODY()

public:
	/** Fill deck with standard Chance cards. */
	void InitializeChanceDeck();

	/** Fill deck with standard Community Chest cards. */
	void InitializeCommunityChestDeck();

	/** Draw the top card. Re-shuffles when empty. */
	FCardData DrawCard();

	/** Shuffle the deck. */
	void Shuffle();

	/** Get remaining card count. */
	int32 GetRemainingCount() const { return DrawPile.Num(); }

private:
	TArray<FCardData> AllCards;
	TArray<FCardData> DrawPile;

	void RebuildDrawPile();

	/** Helper to create a card. */
	static FCardData MakeCard(bool bChance, const FString& Title, const FString& Desc,
		ECardActionType Action, int32 Amount = 0, int32 TargetPos = -1,
		int32 RelMove = 0, EPropertyGroup TargetGroup = EPropertyGroup::None,
		int32 PerHouse = 0, int32 PerHotel = 0, int32 RentMult = 1);
};
