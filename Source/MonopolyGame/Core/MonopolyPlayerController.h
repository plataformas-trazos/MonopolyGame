#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MonopolyTypes.h"
#include "MonopolyPlayerController.generated.h"

class AMonopolyPlayerState;

/**
 * Player controller — handles input and sends RPCs to server.
 * Each connected player (and bot) has one.
 */
UCLASS()
class MONOPOLYGAME_API AMonopolyPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AMonopolyPlayerController();

	// --- Server RPCs (Client -> Server requests) ---

	UFUNCTION(Server, Reliable, Category = "Monopoly|Actions")
	void Server_RequestRollDice();

	UFUNCTION(Server, Reliable, Category = "Monopoly|Actions")
	void Server_RequestBuyProperty();

	UFUNCTION(Server, Reliable, Category = "Monopoly|Actions")
	void Server_RequestDeclineProperty();

	UFUNCTION(Server, Reliable, Category = "Monopoly|Actions")
	void Server_RequestBuildOnProperty(int32 TilePosition);

	UFUNCTION(Server, Reliable, Category = "Monopoly|Actions")
	void Server_RequestMortgage(int32 TilePosition);

	UFUNCTION(Server, Reliable, Category = "Monopoly|Actions")
	void Server_RequestUnmortgage(int32 TilePosition);

	UFUNCTION(Server, Reliable, Category = "Monopoly|Actions")
	void Server_RequestEndTurn();

	UFUNCTION(Server, Reliable, Category = "Monopoly|Actions")
	void Server_RequestJailEscape(EJailEscapeMethod Method);

	UFUNCTION(Server, Reliable, Category = "Monopoly|Actions")
	void Server_RequestTrade(const FTradeOffer& Offer);

	UFUNCTION(Server, Reliable, Category = "Monopoly|Actions")
	void Server_RespondToTrade(bool bAccepted);

	UFUNCTION(Server, Reliable, Category = "Monopoly|Lobby")
	void Server_SetReady(bool bReady);

	UFUNCTION(Server, Reliable, Category = "Monopoly|Lobby")
	void Server_RequestStartGame();

	// --- Client RPCs (Server -> this client notifications) ---

	UFUNCTION(Client, Reliable, Category = "Monopoly|Notifications")
	void Client_NotifyYourTurn();

	UFUNCTION(Client, Reliable, Category = "Monopoly|Notifications")
	void Client_ShowPropertyPurchaseOffer(int32 TilePosition, int32 Price);

	UFUNCTION(Client, Reliable, Category = "Monopoly|Notifications")
	void Client_ShowCardEffect(const FCardData& Card);

	UFUNCTION(Client, Reliable, Category = "Monopoly|Notifications")
	void Client_NotifyPayment(int32 Amount, const FString& Reason);

	UFUNCTION(Client, Reliable, Category = "Monopoly|Notifications")
	void Client_ShowTradeOffer(const FTradeOffer& Offer);

	UFUNCTION(Client, Reliable, Category = "Monopoly|Notifications")
	void Client_NotifyJailOptions(bool bHasCard, int32 JailTurnsLeft);

	UFUNCTION(Client, Reliable, Category = "Monopoly|Notifications")
	void Client_NotifyGameOver(int32 WinnerIndex);

	UFUNCTION(Client, Reliable, Category = "Monopoly|Notifications")
	void Client_ShowMessage(const FString& Message);

	// --- Helpers ---

	UFUNCTION(BlueprintPure, Category = "Monopoly")
	AMonopolyPlayerState* GetMonopolyPlayerState() const;

protected:
	virtual void BeginPlay() override;
};
