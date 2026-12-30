#include "ActionSubsystem.h"
#include "HitmanGo.h"
#include "TimerManager.h"

void UActionSubsystem::BeginAction(UObject* Owner) {
	if (!ensure(IsValid(Owner))) {
		return;
	}
	Actions.Add(Owner);
	GetWorld()->GetTimerManager().SetTimer(StuckTimer, this, &UActionSubsystem::LogStuckActions, 10.0f, false);
}

void UActionSubsystem::EndAction(UObject* Owner) {
	Actions.RemoveSingle(Owner);
	if (Actions.IsEmpty()) {
		GetWorld()->GetTimerManager().ClearTimer(StuckTimer);
		ScheduleCheck();
	}
}

bool UActionSubsystem::IsBusy() const {
	return !Actions.IsEmpty() || PendingIdle.IsBound();
}

void UActionSubsystem::WaitForIdle(FSimpleDelegate OnIdle) {
	PendingIdle = OnIdle;
	ScheduleCheck();
}

void UActionSubsystem::Reset() {
	Actions.Reset();
	PendingIdle.Unbind();
	GetWorld()->GetTimerManager().ClearTimer(StuckTimer);
}

void UActionSubsystem::ScheduleCheck() {
	// Différé d'une frame : le tour ne change jamais au milieu d'un traitement
	if (bCheckScheduled) {
		return;
	}
	bCheckScheduled = true;
	GetWorld()->GetTimerManager().SetTimerForNextTick(this, &UActionSubsystem::CheckIdle);
}

void UActionSubsystem::CheckIdle() {
	bCheckScheduled = false;
	Actions.RemoveAll([](const TWeakObjectPtr<UObject>& Owner) {
		return !Owner.IsValid();
	});

	if (!Actions.IsEmpty() || !PendingIdle.IsBound()) {
		return;
	}

	// Libéré avant l'appel : le tour suivant peut se remettre en attente
	const FSimpleDelegate OnIdle = PendingIdle;
	PendingIdle.Unbind();
	OnIdle.Execute();
}

void UActionSubsystem::LogStuckActions() {
	for (const TWeakObjectPtr<UObject>& Owner : Actions) {
		UE_LOG(LogHitmanGo, Warning, TEXT("Action toujours en cours : %s (fin jamais signalée ?)"), *GetNameSafe(Owner.Get()));
	}
}
