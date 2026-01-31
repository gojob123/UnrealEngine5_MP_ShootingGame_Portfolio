// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MP_PlayerController.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHighPingDelegate, bool, bPingTooHigh);

class UInputMappingContext;
class AMP_MainHUD;
class UMP_PlayerWidget;
class UUserWidget;
class UMP_ReturnToMainMenu;

/**
 * 
 */
UCLASS()
class MP_SHOOTINGGAME_API AMP_PlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void OnPossess(APawn* InPawn) override;

	virtual void OnRep_Pawn() override;

	void SetHUDHealth(float CurrentHealth, float MaxHealth);

	void SetHUDScore(float Score);

	void SetHUDDeath(int32 Death);

	void SetHUDAmmo(int32 AmmoCount);

	void SetHUDCarriedAmmo(int32 CarriedAmmoCount);

	void SetHUDMatchCountdown(float Countdown);

	void SetHUDAnnounceCountdown(float Countdown);

	void SetHUDGrenades(int32 Grenades);

	UFUNCTION(Client, Reliable)
	void ClientSetDisableInput(bool bLocked);

	void PlayHighPingAnimation();
	void StopHighPingAnimation();

	float SingleTripTime = 0.f;

	FHighPingDelegate HighPingDelegate;

	void BroadcastElim(APlayerState* Attacker, APlayerState* Victim);

	bool bHUDInitialized = false;
	
protected:
	virtual void BeginPlay() override;

	virtual void Tick(float DeltaTime) override;

	virtual void SetupInputComponent() override;

	virtual void ReceivedPlayer() override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(EditAnywhere, Category = "InputMappingContext")
	UInputMappingContext* DefaultMappingContext;

	void SetHUDTime();

	UFUNCTION(Client, Reliable)
	void ClientBroadcastElim(APlayerState* Attacker, APlayerState* Victim);

#pragma region Sync MatchTime between Client and Server

	// Client에서 Server로 요청, ClientRequestTime = Client가 Server에게 요청을 했을 때의 Client 시간
	UFUNCTION(Server, Reliable)
	void ServerRequestServerTime(float ClientRequestTime);

	// Server에서 Client로 전달, ServerTimeReceivedClientRequest = Client로부터 요청 받았을 때의 Server 시간
	UFUNCTION(Client, Reliable)
	void ClientReceiveServerTime(float ClientRequestTime, float ServerTimeReceivedClientRequest);

	// Client 시간과 Server 시간의 차이
	float ClientServerDelta = 0.f;

	UPROPERTY(EditAnywhere)
	float TimeSyncFrequency = 5.f;

	float TimeSyncRunningTime = 0.f;

	void CheckTimeSync(float DeltaTime);

#pragma endregion

#pragma region Announcement

	UFUNCTION(Server, Reliable)
	void ServerCheckMatchState();

	UFUNCTION(Client, Reliable)
	void ClientJoinMidGame(FName StateOfMatch, float TimeOfMatch, float TimeOfWarmup, float TimeOfPostMatch, float StartingTime);

#pragma endregion

private:
	UPROPERTY()
	AMP_MainHUD* MainHUD;

	UPROPERTY()
	UMP_PlayerWidget* PlayerWidget;

	float MatchTime = 0.f;
	float WarmupTime = 0.f;
	float PostMatchTime = 0.f;
	float LevelStartingTime = 0.f;

	uint32 LastTimeLeft = 0;

#pragma region MatchState

	UPROPERTY(ReplicatedUsing = OnRep_MatchState)
	FName MatchState;

	UFUNCTION()
	void OnRep_MatchState();

	void HandleMatchStateInProgress();

	void HandlePostMatch();

#pragma endregion

#pragma region Disable Input

	bool bLockedInput = false;

	void ApplyDisableInput();

#pragma endregion

#pragma region High Ping

	void CheckPing(float DeltaTime);

	float HighPingRunningTIme = 0.f;
	float PingAnimationRunningTime = 0.f;

	UPROPERTY(EditAnywhere)
	float HighPingDuration = 5.f;

	UPROPERTY(EditAnywhere)
	float CheckPingFrequency = 20.f;

	UPROPERTY(EditAnywhere)
	float HighPingThreshold = 50.f;

	UFUNCTION(Server, Reliable)
	void ServerReportPingStatus(bool bHighPing);

#pragma endregion
	
#pragma region Return to Main Menu

	void ShowReturnToMainMenu();

	UPROPERTY(EditAnywhere, Category = "HUD")
	TSubclassOf<UUserWidget> ReturnToMainMenuClass;

	UPROPERTY()
	UMP_ReturnToMainMenu* ReturnToMainMenu;

	bool bReturnToMainMenuOpen = false;

#pragma endregion

public:
	void PollInit();
	float GetServerTime();
	void OnMatchStateSet(FName State);

};
