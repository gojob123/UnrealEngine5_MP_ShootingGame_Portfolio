// Fill out your copyright notice in the Description page of Project Settings.


#include "Widgets/MP_ElimAnnouncement.h"
#include "Components/TextBlock.h"

void UMP_ElimAnnouncement::SetElimAnnouncementText(FString Attacker, FString Victim)
{
	FString ElimAnnouncementText = FString::Printf(TEXT("%s elimmed %s!"), *Attacker, *Victim);
	if (AnnouncementText)
	{
		AnnouncementText->SetText(FText::FromString(ElimAnnouncementText));
	}
}