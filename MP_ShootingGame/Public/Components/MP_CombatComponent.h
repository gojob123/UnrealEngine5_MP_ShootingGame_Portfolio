// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HUD/MP_MainHUD.h"
#include "EnumClasses/WeaponTypes.h"
#include "EnumClasses/CombatState.h"
#include "MP_CombatComponent.generated.h"

#define TRACE_LENGTH 80000.f

class APlayerCharacter;
class AMP_PlayerController;
class AMP_MainHUD;
class AMP_WeaponBase;
class AMP_Projectile;
class AMP_HitScanWeapon;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class MP_SHOOTINGGAME_API UMP_CombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMP_CombatComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	friend APlayerCharacter;

	void EquipWeapon(AMP_WeaponBase* WeaponToEquip);

	void HandleAmmoToZero();

	UFUNCTION(BlueprintCallable)
	void ShotgunShellReload();

	void JumpToShotgunEnd();
	
#pragma region Pickups

	void PickupAmmo(EWeaponType WeaponType, int32 AmmoAmount);

#pragma endregion

protected:
	virtual void BeginPlay() override;

	void AttachActorToRightHand(AActor* ActorToAttach);
	void AttachActorToLeftHand(AActor* ActorToAttach);

#pragma region Aim

	void SetAiming(bool bAiming);

	UFUNCTION(Server, Reliable)
	void ServerSetAiming(bool bAiming);

#pragma endregion

#pragma region Fire

	void Fire(bool bPressed);
	void FireProjectileWeapon();
	void FireHitScanWeapon();
	void FireShotgun();
	void LocalFire(const FVector_NetQuantize& HitTarget);
	void LocalShotgunFire(const TArray<FVector_NetQuantize>& HitTarget);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerFire(const FVector_NetQuantize& HitTarget, float FireDelay);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastFire(const FVector_NetQuantize& HitTarget);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerShotgunFire(const TArray<FVector_NetQuantize>& HitTarget, float FireDelay);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastShotgunFire(const TArray<FVector_NetQuantize>& HitTarget);

#pragma endregion

#pragma region Reload

	void Reload();

	UFUNCTION(Server, Reliable)
	void ServerReload();

	bool bLocallyReloading = false;

#pragma endregion

#pragma region Crosshair

	void LineTraceUnderCrosshair(FHitResult& HitResult);

	void SetCrosshairs(float DeltaTime);

#pragma endregion

private:
	UPROPERTY()
	APlayerCharacter* PlayerCharacter;

	UPROPERTY()
	AMP_PlayerController* PlayerController;

	UPROPERTY()
	AMP_MainHUD* MainHUD;

	UPROPERTY(ReplicatedUsing = OnRep_EquippedWeapon)
	AMP_WeaponBase* EquippedWeapon;

	UFUNCTION()
	void OnRep_EquippedWeapon();

	UPROPERTY(ReplicatedUsing = OnRep_Aiming)
	bool bIsAiming = false;

	bool bAimButtonPressed = false;

	UFUNCTION()
	void OnRep_Aiming();

	UPROPERTY(EditAnywhere)
	float BaseWalkSpeed;

	UPROPERTY(EditAnywhere)
	float AimWalkSpeed;

	void FireFunction();

	bool bFirePressed;

	FVector HitTargets;

	UPROPERTY()
	AMP_HitScanWeapon* HitScanWeapon;
	
#pragma region Ammo

	bool HasAmmo();

	UPROPERTY(ReplicatedUsing = OnRep_CarriedAmmo)
	int32 CarriedAmmo;

	UFUNCTION()
	void OnRep_CarriedAmmo();

	TMap<EWeaponType, int32> CarriedAmmoMap;

	UPROPERTY(EditAnywhere)
	int32 DefaultRifleAmmo = 150;

	UPROPERTY(EditAnywhere)
	int32 DefaultRocketAmmo = 10;

	UPROPERTY(EditAnywhere)
	int32 DefaultPistolAmmo = 30;

	UPROPERTY(EditAnywhere)
	int32 DefaultShotgunAmmo = 20;

	UPROPERTY(EditAnywhere)
	int32 DefaultSniperAmmo = 5;

	void InitCarriedAmmo();

#pragma endregion

#pragma region Crosshairs
	
	FCrosshairsHUD Crosshairs;

	float CrosshairsDefaultSpread;
	float CrosshairsMoveSpread;
	float CrosshairsJumpSpread;
	float CrosshairsAimSpread;
	float CrosshairsFireSpread;

#pragma endregion

#pragma region ZoomedFOV

	UPROPERTY(EditAnywhere, Category = "Zoom")
	float ZoomInterpDefaultSpeed = 25.f;

	float DefaultFOV;
	float CurrentFOV;

	void InterpFOV(float DeltaTime);

#pragma endregion

#pragma region Automatic

	FTimerHandle FireTimer;

	bool bCanFire = true;

	void StartFireTimer();
	void FireTimerFinished();

#pragma endregion

#pragma region Reload

	UPROPERTY(ReplicatedUsing = OnRep_CombatState)
	ECombatState CombatState = ECombatState::ECS_Default;

	UFUNCTION()
	void OnRep_CombatState();

	void HandleReload();

	UFUNCTION(BlueprintCallable)
	void FinishReload();

	int32 AmountToReload();

	void UpdateReloadAmmo();

	void UpdateShotgunReloadAmmo();

#pragma endregion

#pragma region Throw Grenade

	void ThrowGrenade();

	UFUNCTION(Server, Reliable)
	void ServerThrowGrenade();

	UFUNCTION(BlueprintCallable)
	void ThrowGrenadeFinished();

	void ShowAttachedGrenade(bool bShow);

	UFUNCTION(BlueprintCallable)
	void LaunchGrenade();

	UFUNCTION(Server, Reliable)
	void ServerLaunchGrenade(const FVector_NetQuantize& Target);

	UPROPERTY(EditAnywhere)
	TSubclassOf<AMP_Projectile> GrenadeClass;

	UPROPERTY(ReplicatedUsing = OnRep_Grenades)
	int32 Grenades = 4;

	UFUNCTION()
	void OnRep_Grenades();

	UPROPERTY(EditAnywhere)
	int32 MaxGrenades = 4;

	void UpdateHUDGrenades();

#pragma endregion

public:
	FORCEINLINE int32 GetGrenades() const { return Grenades; }

};
