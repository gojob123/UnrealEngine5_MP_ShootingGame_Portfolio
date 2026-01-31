// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MP_MainHUD.generated.h"

class UTexture2D;
class UMP_PlayerWidget;
class UMP_AnnounceWidget;
class UMP_ElimAnnouncement;

USTRUCT(BlueprintType)
struct FCrosshairsHUD
{
	GENERATED_BODY()

public:
	UPROPERTY()
	UTexture2D* CrosshairsCenter;
	UPROPERTY()
	UTexture2D* CrosshairsTop;
	UPROPERTY()
	UTexture2D* CrosshairsBottom;
	UPROPERTY()
	UTexture2D* CrosshairsRight;
	UPROPERTY()
	UTexture2D* CrosshairsLeft;
	float CrosshairsSpread;
	FLinearColor CrosshairsColor;
};

/**
 * 
 */
UCLASS()
class MP_SHOOTINGGAME_API AMP_MainHUD : public AHUD
{
	GENERATED_BODY()
	
public:
	virtual void DrawHUD() override;

#pragma region PlayerWidget

	UPROPERTY(EditDefaultsOnly, Category = "Widgets")
	TSubclassOf<UMP_PlayerWidget> PlayerWidgetClass;

	UPROPERTY()
	UMP_PlayerWidget* PlayerWidget;
	void AddPlayerWidget();

#pragma endregion

#pragma region AnnounceWidget

	UPROPERTY(EditDefaultsOnly, Category = "Widgets")
	TSubclassOf<UMP_AnnounceWidget> AnnounceWidgetClass;

	UPROPERTY()
	UMP_AnnounceWidget* AnnounceWidget;

	void AddAnnounceWidget();

#pragma endregion

#pragma region ElimAnnounceWidget

	UPROPERTY(EditDefaultsOnly, Category = "Widgets")
	TSubclassOf<UMP_ElimAnnouncement> ElimAnnouncementClass;

	void AddElimAnnouncement(FString Attacker, FString Victim);

	UPROPERTY(EditAnywhere)
	float ElimAnnouncementTime = 3.f;

	UFUNCTION()
	void ElimAnnouncementTimerFinished(UMP_ElimAnnouncement* ElimMsg);

	UPROPERTY()
	TArray<UMP_ElimAnnouncement*> ElimMessages;

#pragma endregion

protected:
	virtual void BeginPlay() override;

private:
	FCrosshairsHUD CrosshairsHUD;

	void DrawCrosshairs(UTexture2D* Texture, FVector2D ViewportCenter, FVector2D Spread, FLinearColor Color);

	UPROPERTY(EditAnywhere)
	float CrosshairsMaxSpread = 16.f;

	UPROPERTY()
	APlayerController* PlayerController;

public:
	FORCEINLINE void SetCrosshairsHUD(const FCrosshairsHUD& Crosshairs) { CrosshairsHUD = Crosshairs; }

};
