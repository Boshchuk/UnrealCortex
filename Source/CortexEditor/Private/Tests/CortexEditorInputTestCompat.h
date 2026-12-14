#pragma once

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Misc/EngineVersionComparison.h"

// Ported from the EK 0.3.8 UE 5.4 carrier. UEnhancedInputLocalPlayerSubsystem::HasContinuousInputInjectionForAction
// is public from UE 5.6; older engines keep the map protected, so the registration assertion is skipped there and
// the value/lifecycle checks keep running. Never inspect the protected engine map.
template <typename SubsystemType, typename ActionType>
void CortexTestContinuousInputInjection(
	FAutomationTestBase& Test, const TCHAR* What, SubsystemType& Subsystem, const ActionType* Action, bool bExpected)
{
#if UE_VERSION_OLDER_THAN(5, 6, 0)
	Test.AddInfo(FString::Printf(TEXT("skipped: needs UE 5.6 public continuous injection query: %s"), What));
#else
	Test.TestEqual(What, Subsystem.HasContinuousInputInjectionForAction(Action), bExpected);
#endif
}
