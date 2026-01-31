// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EnumClasses/WeaponTypes.h"
#include "MP_WeaponBase.generated.h"

UENUM()
enum class EWeaponState : uint32
{
	EWS_Spawn UMETA(DisplayName = "Spawn"),
	EWS_Equipped UMETA(DisplayName = "Equipped"),
	EWS_Dropped UMETA(DisplayName = "Dropped"),

	EWS_MAX UMETA(DisplayName = "MAX")
};

UENUM()
enum class EFireType : uint8
{
	EFT_Projectile UMETA(DisplayName = "Projectile Weapon"),
	EFT_HitScan UMETA(DisplayName = "HitScan Weapon"),
	EFT_Shotgun UMETA(DisplayName = "Shotgun Weapon"),

	EFT_MAX UMETA(DisplayName = "MAX")
};

class USphereComponent;
class UWidgetComponent;
class UAnimationAsset;
class AMP_BulletShell;
class UTexture2D;
class APlayerCharacter;
class AMP_PlayerController;
class USoundCue;

UCLASS()
class MP_SHOOTINGGAME_API AMP_WeaponBase : public AActor
{
	GENERATED_BODY()
	
public:	
	AMP_WeaponBase();

	virtual void Tick(float DeltaTime) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual void OnRep_Owner() override;

	void ShowPickupWidget(bool bShowWidget);

	void SetWeaponState(EWeaponState State);

	virtual void Fire(const FVector& HitTarget);

	void Dropped();

	void UpdateAmmoHUD();

	void AddReloadAmmo(int32 AmmoAmount);

	UFUNCTION(Client, Reliable)
	void ClientAddReloadAmmo(int32 AmmoAmount);

	UPROPERTY(EditAnywhere, Category = "Fire")
	float FireDelay = 0.1;

	UPROPERTY(EditAnywhere, Category = "Fire")
	bool bAutomatic = true;

	UPROPERTY(EditAnywhere)
	USoundCue* EquipSound;

	UPROPERTY(EditAnywhere)
	EFireType FireType;

	UPROPERTY(Replicated, EditAnywhere)
	bool bUseServerSideRewind = false;

	UFUNCTION()
	void OnPingTooHigh(bool bPingTooHigh);

#pragma region Crosshairs

	UPROPERTY(EditAnywhere, Category = "Crosshairs")
	UTexture2D* CrosshairsCenter;

	UPROPERTY(EditAnywhere, Category = "Crosshairs")
	UTexture2D* CrosshairsTop;

	UPROPERTY(EditAnywhere, Category = "Crosshairs")
	UTexture2D* CrosshairsBottom;

	UPROPERTY(EditAnywhere, Category = "Crosshairs")
	UTexture2D* CrosshairsRight;

	UPROPERTY(EditAnywhere, Category = "Crosshairs")
	UTexture2D* CrosshairsLeft;

#pragma endregion

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	UPROPERTY()
	APlayerCharacter* PlayerCharacter;

	UPROPERTY()
	AMP_PlayerController* PlayerController;

	UPROPERTY(EditAnywhere)
	float Damage = 20.f;

	UPROPERTY(EditAnywhere)
	float HeadShotDamage = 40.f;

private:
	UPROPERTY(VisibleAnywhere, Category = "Weapon")
	USkeletalMeshComponent* WeaponMesh;
	
	UPROPERTY(VisibleAnywhere, Category = "Weapon")
	USphereComponent* AreaSphere;

	UPROPERTY(ReplicatedUsing = OnRep_WeaponState, VisibleAnywhere, Category = "Weapon")
	EWeaponState WeaponState;

	UFUNCTION()
	void OnRep_WeaponState();

	UPROPERTY(VisibleAnywhere, Category = "Weapon")
	UWidgetComponent* PickupWidget;

	UPROPERTY(EditAnywhere, Category = "Weapon")
	UAnimationAsset* FireAnimation;

	UPROPERTY(EditAnywhere, Category = "Weapon")
	TSubclassOf<AMP_BulletShell> BulletShellClass;

#pragma region ZoomFOV

	UPROPERTY(EditAnywhere, Category = "Zoom")
	float ZoomedFOV = 45.f;

	UPROPERTY(EditAnywhere, Category = "Zoom")
	float ZoomInterpSpeed = 25.f;

#pragma endregion

#pragma region Ammo

	UPROPERTY(EditAnywhere)
	int32 CurrentAmmo;

	UPROPERTY(EditAnywhere)
	int32 MaxAmmo;

	void ConsumeAmmo();

	UFUNCTION(Client, Reliable)
	void ClientConsumeAmmo(int32 ServerAmmo);

	int32 Sequence = 0;

#pragma endregion

#pragma region Custom Depth

	void EnableCustomDepth(bool bEnable);

#pragma endregion

	UPROPERTY(EditAnywhere)
	EWeaponType WeaponType;

public:	
	FORCEINLINE USphereComponent* GetAreaSphere() { return AreaSphere; }
	FORCEINLINE USkeletalMeshComponent* GetWeaponMesh() { return WeaponMesh; }
	FORCEINLINE float GetZoomedFOV() const { return ZoomedFOV; }
	FORCEINLINE float GetZoomInterpSpeed() const { return ZoomInterpSpeed; }
	FORCEINLINE bool IsAmmoEmpty() const { return CurrentAmmo <= 0; }
	FORCEINLINE bool IsAmmoFull() const { return CurrentAmmo == MaxAmmo; }
	FORCEINLINE EWeaponType GetWeaponType() const { return WeaponType; }
	FORCEINLINE int32 GetCurrentAmmo() const { return CurrentAmmo; }
	FORCEINLINE int32 GetMaxAmmo() const { return MaxAmmo; }
	FORCEINLINE float GetDamage() const { return Damage; }
	FORCEINLINE float GetHeadShotDamage() const { return HeadShotDamage; }

};
