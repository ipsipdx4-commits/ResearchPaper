#include "Enemy/EnemySupervised.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

AEnemySupervised::AEnemySupervised()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AEnemySupervised::BeginPlay()
{
	Super::BeginPlay();
	LoadPolicyFromJson();
}

void AEnemySupervised::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	Timer += DeltaTime;
	if (Timer >= Interval)
	{
		Timer = 0.f;
		RunPolicy();
	}
}

bool AEnemySupervised::CanAttack()
{
	return Super::CanAttack() && PredictedState == 4 && Confidence > 0.6f;
}

void AEnemySupervised::LoadPolicyFromJson()
{
	const FString Path = FPaths::ProjectContentDir() / TEXT("ML/enemy_policy.json");
	FString JsonString;

	if (!FFileHelper::LoadFileToString(JsonString, *Path))
	{
		UE_LOG(LogTemp, Warning, TEXT("Failed to load enemy_policy.json"));
		return;
	}

	TSharedPtr<FJsonObject> Root;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonString);

	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
		return;

	const TSharedPtr<FJsonObject> Attack = Root->GetObjectField("attack");
	const TSharedPtr<FJsonObject> Chase = Root->GetObjectField("chase");
	const TSharedPtr<FJsonObject> Patrol = Root->GetObjectField("patrol");

	AttackDist = Attack->GetNumberField("distance");
	AttackVel = Attack->GetNumberField("velocity");
	AttackHP = Attack->GetNumberField("health");
	AttackConf = Attack->GetNumberField("confidence");

	ChaseDist = Chase->GetNumberField("distance");
	ChaseConf = Chase->GetNumberField("confidence");

	PatrolConf = Patrol->GetNumberField("confidence");
}
void AEnemySupervised::OnAttackAnimFinished()
{
	// only react if we were in attack state
	if (PredictedState == 4)
	{
		// move back to chase (or whatever your FSM expects)
		PredictedState = 3;
		Confidence = 0.7f;

		// set a small cooldown so the AI doesn't immediately re-enter attack
		LastAttackTime = GetWorld() ? GetWorld()->GetTimeSeconds() : LastAttackTime;
	}
}
void AEnemySupervised::RunPolicy()
{
	AActor* Target = CombatTarget;
	if (!Target)
	{
		PredictedState = 2;
		Confidence = 0.5f;
		return;
	}

	const float Distance =
		FVector::Dist(GetActorLocation(), Target->GetActorLocation());

	float Health = 100.f;
	if (Attributes)
	{
		const float HP = Attributes->GetHealthPercent();
		if (FMath::IsFinite(HP))
		{
			Health = HP * 100.f;
		}
	}

	// ---------- ATTACK EXIT (disengage) ----------
	if (PredictedState == 4)
	{
		if (Distance > AttackDisengageDist || Health < AttackHP)
		{
			PredictedState = 3;   // back to Chase
			Confidence = 0.7f;
		}
		return;
	}

	// ---------- ATTACK ENTER (PASTE HERE) ----------
	if (Distance < AttackDist && Health > AttackHP &&
		GetWorld()->GetTimeSeconds() - LastAttackTime > AttackCooldown)
	{
		PredictedState = 4;
		Confidence = 0.9f;
		LastAttackTime = GetWorld()->GetTimeSeconds();
	}
	else if (Distance < ChaseDist)
	{
		PredictedState = 3;
		Confidence = 0.75f;
	}
	else
	{
		PredictedState = 2;
		Confidence = 0.65f;
	}
}

