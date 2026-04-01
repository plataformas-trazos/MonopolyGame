#include "JailSystem.h"
#include "Core/MonopolyPlayerState.h"

void FJailSystem::SendToJail(AMonopolyPlayerState* Player)
{
	if (!Player) return;
	Player->SendToJail();
}

bool FJailSystem::TryPayFine(AMonopolyPlayerState* Player)
{
	if (!Player || !Player->bIsInJail) return false;
	if (!CanPayFine(Player)) return false;

	Player->SubtractBalance(MonopolyConstants::JAIL_FINE);
	Player->ReleaseFromJail();
	return true;
}

bool FJailSystem::TryUseCard(AMonopolyPlayerState* Player)
{
	if (!Player || !Player->bIsInJail) return false;
	if (!HasGetOutCard(Player)) return false;

	Player->UseGetOutOfJailCard();
	Player->ReleaseFromJail();
	return true;
}

bool FJailSystem::ProcessJailRoll(AMonopolyPlayerState* Player, const FDiceResult& DiceResult)
{
	if (!Player || !Player->bIsInJail) return false;

	if (DiceResult.bIsDoubles)
	{
		Player->ReleaseFromJail();
		return true;
	}

	TickJailTurn(Player);
	return false;
}

void FJailSystem::TickJailTurn(AMonopolyPlayerState* Player)
{
	if (!Player || !Player->bIsInJail) return;
	Player->DecrementJailTurn();
}

bool FJailSystem::CanPayFine(const AMonopolyPlayerState* Player)
{
	return Player && Player->CanAfford(MonopolyConstants::JAIL_FINE);
}

bool FJailSystem::HasGetOutCard(const AMonopolyPlayerState* Player)
{
	return Player && Player->GetOutOfJailCards > 0;
}

TArray<EJailEscapeMethod> FJailSystem::GetAvailableEscapeMethods(const AMonopolyPlayerState* Player)
{
	TArray<EJailEscapeMethod> Methods;
	if (!Player || !Player->bIsInJail) return Methods;

	Methods.Add(EJailEscapeMethod::RollDoubles); // Always available

	if (CanPayFine(Player))
	{
		Methods.Add(EJailEscapeMethod::PayFine);
	}

	if (HasGetOutCard(Player))
	{
		Methods.Add(EJailEscapeMethod::UseCard);
	}

	return Methods;
}
