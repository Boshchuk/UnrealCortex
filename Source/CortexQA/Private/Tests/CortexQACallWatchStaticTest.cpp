#include "Misc/AutomationTest.h"
#include "Calls/CortexQACallWatcher.h"
#include "CortexTypes.h"
#include "Kismet/KismetMathLibrary.h"
#include "UObject/Stack.h"
#include "UObject/UnrealType.h"

/*
 * Regression for the EX_CallMath crash (EK A380 editor, 12-15): a Blueprint call to a static native function reaches its
 * native entry point without Stack.CurrentNativeFunction, and the shared recording thunk asserted on it. The test enters
 * the watched entry point the same way, with a frame whose CurrentNativeFunction is null, and expects the call to be
 * recorded and forwarded to the original function.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FCortexQACallWatchStaticNativeTest,
    "Cortex.QA.CallWatch.StaticNativeWithoutCurrentNativeFunction",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FCortexQACallWatchStaticNativeTest::RunTest(const FString& Parameters)
{
    UClass* Library = UKismetMathLibrary::StaticClass();
    UFunction* Function = Library->FindFunctionByName(TEXT("Add_IntInt"));
    if (!TestNotNull(TEXT("UKismetMathLibrary::Add_IntInt exists"), Function))
    {
        return false;
    }
    TestTrue(TEXT("Add_IntInt is static native (the EX_CallMath kind)"), Function->HasAllFunctionFlags(FUNC_Static | FUNC_Native));

    FCortexQACallWatcher& Watcher = FCortexQACallWatcher::Get();
    FCortexQACallRecording Discard;
    Watcher.Stop(Discard);

    const FNativeFuncPtr Before = Function->GetNativeFunc();
    FCortexQACallWatchRequest Request;
    Request.Object = Library->GetDefaultObject();
    Request.FunctionNames = { Function->GetFName() };
    Request.MaxEvents = 10;
    TArray<FCortexQAWatchedFunction> Watched;
    FString ErrorCode;
    FString Error;
    if (!TestTrue(FString::Printf(TEXT("start_call_watch accepts a static native function (%s)"), *Error), Watcher.Start(Request, Watched, ErrorCode, Error)))
    {
        return false;
    }
    TestTrue(TEXT("the entry point is patched"), Function->GetNativeFunc() != Before);

    // Enter the patched entry point with a callee frame whose CurrentNativeFunction is null.
    uint8* Params = static_cast<uint8*>(FMemory::Malloc(FMath::Max<int32>(Function->ParmsSize, 1), FMath::Max<int32>(Function->GetMinAlignment(), 1)));
    Function->InitializeStruct(Params);
    FIntProperty* A = CastField<FIntProperty>(Function->FindPropertyByName(TEXT("A")));
    FIntProperty* B = CastField<FIntProperty>(Function->FindPropertyByName(TEXT("B")));
    FIntProperty* Ret = CastField<FIntProperty>(Function->GetReturnProperty());
    bool bRan = false;
    if (TestNotNull(TEXT("A"), A) && TestNotNull(TEXT("B"), B) && TestNotNull(TEXT("ReturnValue"), Ret))
    {
        A->SetPropertyValue_InContainer(Params, 2);
        B->SetPropertyValue_InContainer(Params, 3);
        FFrame Frame(Library->GetDefaultObject(), Function, Params, nullptr, Function->ChildProperties);
        Frame.CurrentNativeFunction = nullptr;
        Function->GetNativeFunc()(Library->GetDefaultObject(), Frame, Params + Function->ReturnValueOffset);
        TestEqual(TEXT("the call is forwarded to the original function (2 + 3)"), Ret->GetPropertyValue_InContainer(Params), 5);
        bRan = true;
    }
    Function->DestroyStruct(Params);
    FMemory::Free(Params);

    FCortexQACallRecording Recording;
    TestTrue(TEXT("stop_call_watch returns the recording"), Watcher.Stop(Recording));
    TestTrue(TEXT("stop restores the original entry point"), Function->GetNativeFunc() == Before);
    if (bRan && TestEqual(TEXT("one call recorded"), Recording.Calls.Num(), 1))
    {
        const FCortexQARecordedCall& Call = Recording.Calls[0];
        TestTrue(TEXT("recorded function is Add_IntInt"), Call.Function == Function->GetFName());
        double ArgA = 0.0;
        TestTrue(TEXT("arg A recorded"), Call.Args.IsValid() && Call.Args->TryGetNumberField(TEXT("A"), ArgA));
        TestEqual(TEXT("arg A value"), ArgA, 2.0);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FCortexQACallWatchStaticSlotLimitTest,
    "Cortex.QA.CallWatch.RefusesTooManyStaticNativeFunctions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter
)

bool FCortexQACallWatchStaticSlotLimitTest::RunTest(const FString& Parameters)
{
    UClass* Library = UKismetMathLibrary::StaticClass();
    FCortexQACallWatchRequest Request;
    Request.Object = Library->GetDefaultObject();
    Request.MaxEvents = 10;
    for (TFieldIterator<UFunction> It(Library, EFieldIteratorFlags::ExcludeSuper); It; ++It)
    {
        bool bPlainInputs = true;
        for (TFieldIterator<FProperty> P(*It); P; ++P)
        {
            if (P->HasAnyPropertyFlags(CPF_OutParm) && !P->HasAnyPropertyFlags(CPF_ReturnParm | CPF_ConstParm))
            {
                bPlainInputs = false;
            }
        }
        if (bPlainInputs && It->HasAllFunctionFlags(FUNC_Static | FUNC_Native) && !It->HasMetaData(TEXT("CustomThunk")))
        {
            Request.FunctionNames.AddUnique(It->GetFName());
        }
        if (Request.FunctionNames.Num() > FCortexQACallWatcher::MaxStaticNativeHooks)
        {
            break;
        }
    }
    if (!TestTrue(TEXT("enough static native functions to exceed the slot pool"), Request.FunctionNames.Num() > FCortexQACallWatcher::MaxStaticNativeHooks))
    {
        return false;
    }

    FCortexQACallWatcher& Watcher = FCortexQACallWatcher::Get();
    FCortexQACallRecording Discard;
    Watcher.Stop(Discard);
    UFunction* First = Library->FindFunctionByName(Request.FunctionNames[0]);
    const FNativeFuncPtr Before = First->GetNativeFunc();

    TArray<FCortexQAWatchedFunction> Watched;
    FString ErrorCode;
    FString Error;
    TestFalse(TEXT("start_call_watch refuses more static native functions than slots"), Watcher.Start(Request, Watched, ErrorCode, Error));
    TestEqual(TEXT("refusal code"), ErrorCode, CortexErrorCodes::UnsupportedOperation);
    TestTrue(TEXT("refusal names EX_CallMath"), Error.Contains(TEXT("EX_CallMath")));
    TestTrue(TEXT("a refusal patches nothing"), First->GetNativeFunc() == Before);
    TestEqual(TEXT("nothing reported as watched"), Watched.Num(), 0);
    return true;
}
