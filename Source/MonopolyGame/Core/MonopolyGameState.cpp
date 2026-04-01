#include "MonopolyGameState.h"
#include "Net/UnrealNetwork.h"

AMonopolyGameState::AMonopolyGameState()
{
}

void AMonopolyGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMonopolyGameState, GamePhase);
	DOREPLIFETIME(AMonopolyGameState, TurnPhase);
	DOREPLIFETIME(AMonopolyGameState, CurrentTurnPlayerIndex);
	DOREPLIFETIME(AMonopolyGameState, ActiveModeConfig);
	DOREPLIFETIME(AMonopolyGameState, WinnerPlayerIndex);
	DOREPLIFETIME(AMonopolyGameState, LastDiceResult);
	DOREPLIFETIME(AMonopolyGameState, LastDrawnCard);
	DOREPLIFETIME(AMonopolyGameState, AvailableHouses);
	DOREPLIFETIME(AMonopolyGameState, AvailableHotels);
}

void AMonopolyGameState::SetGamePhase(EGamePhase NewPhase)
{
	GamePhase = NewPhase;
	OnGamePhaseChanged.Broadcast(NewPhase);
}

void AMonopolyGameState::SetTurnPhase(ETurnPhase NewPhase)
{
	TurnPhase = NewPhase;
	OnTurnPhaseChanged.Broadcast(NewPhase);
}

void AMonopolyGameState::SetCurrentTurnPlayer(int32 PlayerIndex)
{
	CurrentTurnPlayerIndex = PlayerIndex;
	OnTurnChanged.Broadcast(PlayerIndex);
}

void AMonopolyGameState::SetLastDiceResult(const FDiceResult& Result)
{
	LastDiceResult = Result;
	OnDiceRolled.Broadcast(Result);
}

void AMonopolyGameState::SetLastDrawnCard(const FCardData& Card)
{
	LastDrawnCard = Card;
	OnCardDrawn.Broadcast(Card);
}

// --- OnRep callbacks (fired on clients when replicated data arrives) ---

void AMonopolyGameState::OnRep_GamePhase()
{
	OnGamePhaseChanged.Broadcast(GamePhase);
}

void AMonopolyGameState::OnRep_TurnPhase()
{
	OnTurnPhaseChanged.Broadcast(TurnPhase);
}

void AMonopolyGameState::OnRep_CurrentTurnIndex()
{
	OnTurnChanged.Broadcast(CurrentTurnPlayerIndex);
}

void AMonopolyGameState::OnRep_LastDiceResult()
{
	OnDiceRolled.Broadcast(LastDiceResult);
}

void AMonopolyGameState::OnRep_LastDrawnCard()
{
	OnCardDrawn.Broadcast(LastDrawnCard);
}
