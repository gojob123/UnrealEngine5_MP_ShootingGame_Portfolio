#pragma once

UENUM()
enum class ECombatState : uint8
{
	ECS_Default UMETA(DisplayName = "Default"),
	ECS_Reloading UMETA(DisplayName = "Reloading"),
	ECS_ThrowingGrenade UMETA(DisplayName = "ThrowingGrenade"),

	ECS_MAX UMETA(DisplayName = "MAX")
};