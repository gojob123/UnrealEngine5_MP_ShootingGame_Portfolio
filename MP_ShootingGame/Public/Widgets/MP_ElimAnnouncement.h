// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MP_ElimAnnouncement.generated.h"

class UHorizontalBox;
class UTextBlock;

/**
 * 
 */
UCLASS()
class MP_SHOOTINGGAME_API UMP_ElimAnnouncement : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetElimAnnouncementText(FString Attacker, FString Victim);

	UPROPERTY(meta = (BindWidget))
	UHorizontalBox* AnnouncementBox;
	
	UPROPERTY(meta = (BindWidget))
	UTextBlock* AnnouncementText;

};
