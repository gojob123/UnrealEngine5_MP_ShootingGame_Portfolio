// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MP_BulletShell.generated.h"

class UStaticlMeshComponent;
class USoundCue;

UCLASS()
class MP_SHOOTINGGAME_API AMP_BulletShell : public AActor
{
	GENERATED_BODY()
	
public:	
	AMP_BulletShell();

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	virtual void OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

private:
	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* BulletShellMesh;

	UPROPERTY(EditAnywhere)
	float EjectionImpulse;

	UPROPERTY(EditAnywhere)
	USoundCue* ShellSound;

public:

};
