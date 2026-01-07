#pragma once

#include "CoreMinimal.h"
#include "Enemy/Enemy.h"
#include "AttributeComponent.h"

#include "EnemySupervised.generated.h"
UCLASS()
class MYPROJECT_API AEnemySupervised : public AEnemy
{
	GENERATED_BODY()

public:
	AEnemySupervised();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual bool CanAttack() override;

private:
	int32 PredictedState = 2;
	float Confidence = 0.f;
	float AttackDisengageDist = 250.f;
	float Timer = 0.f;
	float Interval = 0.15f;
	float AttackCooldown = 3.f;
	float LastAttackTime = -10.f;
	UFUNCTION(BlueprintCallable, Category = "AI|Attack")
	void OnAttackAnimFinished();
	// Policy values loaded from JSON
	float AttackDist = 150.f;
	float AttackVel = 60.f;
	float AttackHP = 30.f;
	float AttackConf = 0.9f;

	float ChaseDist = 450.f;
	float ChaseConf = 0.75f;

	float PatrolConf = 0.65f;

	void LoadPolicyFromJson();
	void RunPolicy();
};
