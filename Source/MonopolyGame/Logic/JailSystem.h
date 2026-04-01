#pragma once

#include "CoreMinimal.h"
#include "Core/MonopolyTypes.h"

class AMonopolyPlayerState;

/**
 * Static utility functions for jail logic.
 */
class MONOPOLYGAME_API FJailSystem
{
public:
	/** Send a player to jail. */
	static void SendToJail(AMonopolyPlayerState* Player);

	/** Attempt to escape jail by paying the fine. Returns true if successful. */
	static bool TryPayFine(AMonopolyPlayerState* Player);

	/** Attempt to escape jail using a Get Out of Jail Free card. */
	static bool TryUseCard(AMonopolyPlayerState* Player);

	/** Process a dice roll while in jail. Returns true if doubles were rolled (escaped). */
	static bool ProcessJailRoll(AMonopolyPlayerState* Player, const FDiceResult& DiceResult);

	/** Decrement jail turns and force-release if out of turns. */
	static void TickJailTurn(AMonopolyPlayerState* Player);

	/** Check if a player can afford the jail fine. */
	static bool CanPayFine(const AMonopolyPlayerState* Player);

	/** Check if a player has a Get Out of Jail Free card. */
	static bool HasGetOutCard(const AMonopolyPlayerState* Player);

	/** Get available escape methods for a player. */
	static TArray<EJailEscapeMethod> GetAvailableEscapeMethods(const AMonopolyPlayerState* Player);
};
