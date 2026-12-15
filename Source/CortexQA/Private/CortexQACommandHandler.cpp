#include "CortexQACommandHandler.h"
#include "CortexQAModule.h"
#include "CortexCommandRouter.h"
#include "CortexTypes.h"
#include "CortexCoreModule.h"
#include "Operations/CortexQAActionOps.h"
#include "Operations/CortexQAAssertOps.h"
#include "Operations/CortexQAPerfOps.h"
#include "Operations/CortexQASetupOps.h"
#include "Operations/CortexQAWorldOps.h"
#include "Operations/CortexQADelegateOps.h"
#include "Operations/CortexQAWidgetOps.h"
#include "Operations/CortexQASoundOps.h"
#include "Operations/CortexQACallWatchOps.h"
#include "CortexQAUtils.h"
#include "Engine/World.h"
#include "Recording/CortexQARecorder.h"
#include "Recording/CortexQAReplaySequencer.h"
#include "Recording/CortexQASessionSerializer.h"

FCortexQACommandHandler::FCortexQACommandHandler()
    : Recorder(MakeShared<FCortexQARecorder>())
{
}

FCortexQACommandHandler::~FCortexQACommandHandler() = default;

FCortexCommandResult FCortexQACommandHandler::Execute(
    const FString& Command,
    const TSharedPtr<FJsonObject>& Params,
    FDeferredResponseCallback DeferredCallback)
{
    if (Command == TEXT("observe_state"))
    {
        return FCortexQAWorldOps::ObserveState(Params);
    }
    if (Command == TEXT("get_actor_state"))
    {
        return FCortexQAWorldOps::GetActorState(Params);
    }
    if (Command == TEXT("get_player_state"))
    {
        return FCortexQAWorldOps::GetPlayerState(Params);
    }
    if (Command == TEXT("look_at"))
    {
        return FCortexQAActionOps::LookAt(Params);
    }
    if (Command == TEXT("interact"))
    {
        return FCortexQAActionOps::Interact(Params, MoveTemp(DeferredCallback));
    }
    if (Command == TEXT("move_to"))
    {
        return FCortexQAActionOps::MoveTo(Params, MoveTemp(DeferredCallback));
    }
    if (Command == TEXT("wait_for"))
    {
        return FCortexQAActionOps::WaitFor(Params, MoveTemp(DeferredCallback));
    }
    if (Command == TEXT("teleport_player"))
    {
        return FCortexQASetupOps::TeleportPlayer(Params);
    }
    if (Command == TEXT("set_actor_property"))
    {
        return FCortexQASetupOps::SetActorProperty(Params);
    }
    if (Command == TEXT("set_random_seed"))
    {
        return FCortexQASetupOps::SetRandomSeed(Params);
    }
    if (Command == TEXT("assert_state"))
    {
        return FCortexQAAssertOps::AssertState(Params);
    }
    if (Command == TEXT("broadcast_delegate"))
    {
        return FCortexQADelegateOps::BroadcastDelegate(Params);
    }
    if (Command == TEXT("interact_widget"))
    {
        return FCortexQAWidgetOps::InteractWidget(Params);
    }
    if (Command == TEXT("start_sound_recording"))
    {
        return FCortexQASoundOps::StartSoundRecording(Params);
    }
    if (Command == TEXT("stop_sound_recording"))
    {
        return FCortexQASoundOps::StopSoundRecording(Params);
    }
    if (Command == TEXT("start_call_watch"))
    {
        return FCortexQACallWatchOps::StartCallWatch(Params);
    }
    if (Command == TEXT("stop_call_watch"))
    {
        return FCortexQACallWatchOps::StopCallWatch(Params);
    }
    if (Command == TEXT("sample_performance"))
    {
        return FCortexQAPerfOps::SamplePerformance(Params, MoveTemp(DeferredCallback));
    }
    if (Command == TEXT("assert_fps"))
    {
        return FCortexQAPerfOps::AssertFps(Params, MoveTemp(DeferredCallback));
    }
    if (Command == TEXT("assert_frametime"))
    {
        return FCortexQAPerfOps::AssertFrametime(Params, MoveTemp(DeferredCallback));
    }
    if (Command == TEXT("start_recording"))
    {
        return StartRecording(Params);
    }
    if (Command == TEXT("stop_recording"))
    {
        return StopRecordingCmd(Params);
    }
    if (Command == TEXT("replay_session"))
    {
        return ReplaySession(Params, MoveTemp(DeferredCallback));
    }
    if (Command == TEXT("cancel_replay"))
    {
        return CancelReplay(Params);
    }

    return FCortexCommandRouter::Error(
        CortexErrorCodes::UnknownCommand,
        FString::Printf(TEXT("Unknown qa command: %s"), *Command)
    );
}

TArray<FCortexCommandInfo> FCortexQACommandHandler::GetSupportedCommands() const
{
    return {
        FCortexCommandInfo{ TEXT("observe_state"), TEXT("Full world state snapshot for AI decision-making") }
            .Optional(TEXT("radius"), TEXT("number"), TEXT("Observation radius"))
            .Optional(TEXT("max_actors"), TEXT("number"), TEXT("Maximum actors to include"))
            .Optional(TEXT("include_los"), TEXT("boolean"), TEXT("Include line-of-sight metadata"))
            .Optional(TEXT("interaction_range"), TEXT("number"), TEXT("Interaction reach distance")),
        FCortexCommandInfo{ TEXT("get_actor_state"), TEXT("Get detailed state for a specific actor in PIE") }
            .Required(TEXT("actor"), TEXT("string"), TEXT("Actor identifier")),
        FCortexCommandInfo{ TEXT("get_player_state"), TEXT("Get detailed player pawn/controller state in PIE") },
        FCortexCommandInfo{ TEXT("look_at"), TEXT("Rotate player control to face a target actor or world location") }
            .Required(TEXT("target"), TEXT("object"), TEXT("Target actor or world-space location")),
        FCortexCommandInfo{ TEXT("interact"), TEXT("Inject interaction key input for gameplay interaction") }
            .Required(TEXT("target"), TEXT("object"), TEXT("Target actor or world-space location"))
            .Optional(TEXT("key"), TEXT("string"), TEXT("Interaction key"))
            .Optional(TEXT("duration"), TEXT("number"), TEXT("Interaction hold duration")),
        FCortexCommandInfo{ TEXT("move_to"), TEXT("Move player to a target actor/location using deferred response") }
            .Required(TEXT("target"), TEXT("object"), TEXT("Target actor or world-space location"))
            .Optional(TEXT("timeout"), TEXT("number"), TEXT("Movement timeout in seconds"))
            .Optional(TEXT("acceptance_radius"), TEXT("number"), TEXT("Arrival distance threshold")),
        FCortexCommandInfo{ TEXT("wait_for"), TEXT("Wait for flat-condition evaluation using deferred response") }
            .Required(TEXT("type"), TEXT("string"), TEXT("Condition type"))
            .Optional(TEXT("timeout"), TEXT("number"), TEXT("Wait timeout in seconds"))
            .Optional(TEXT("actor"), TEXT("string"), TEXT("Actor for actor-scoped conditions"))
            .Optional(TEXT("property"), TEXT("string"), TEXT("Property path to inspect"))
            .Optional(TEXT("value"), TEXT("object"), TEXT("Expected value")),
        FCortexCommandInfo{ TEXT("teleport_player"), TEXT("Teleport player pawn to location/rotation in PIE") }
            .Required(TEXT("location"), TEXT("array"), TEXT("World-space teleport destination"))
            .Optional(TEXT("rotation"), TEXT("array"), TEXT("Optional player rotation")),
        FCortexCommandInfo{ TEXT("set_actor_property"), TEXT("Set actor property in PIE world using property path") }
            .Required(TEXT("actor"), TEXT("string"), TEXT("Actor identifier"))
            .Required(TEXT("property"), TEXT("string"), TEXT("Property path"))
            .Required(TEXT("value"), TEXT("object"), TEXT("Property value")),
        FCortexCommandInfo{ TEXT("set_random_seed"), TEXT("Set deterministic random seed in PIE world") }
            .Required(TEXT("seed"), TEXT("number"), TEXT("Random seed value")),
        FCortexCommandInfo{ TEXT("assert_state"), TEXT("Assert gameplay state using flat condition parameters") }
            .Required(TEXT("type"), TEXT("string"), TEXT("Assertion type"))
            .Optional(TEXT("actor"), TEXT("string"), TEXT("Actor for actor-scoped assertions"))
            .Optional(TEXT("property"), TEXT("string"), TEXT("Property path"))
            .Optional(TEXT("value"), TEXT("object"), TEXT("Observed value"))
            .Optional(TEXT("expected"), TEXT("object"), TEXT("Expected value"))
            .Optional(TEXT("message"), TEXT("string"), TEXT("Assertion failure context")),
        FCortexCommandInfo{ TEXT("sample_performance"), TEXT("Sample per-frame FPS/frametime over a window; returns min/avg/max fps and avg/p95/max frametime") }
            .Optional(TEXT("duration"), TEXT("number"), TEXT("Sampling window in seconds (default 3, clamped 0.5..60)")),
        FCortexCommandInfo{ TEXT("assert_fps"), TEXT("Sample a window and assert average FPS >= min_fps") }
            .Required(TEXT("min_fps"), TEXT("number"), TEXT("Minimum acceptable average FPS"))
            .Optional(TEXT("duration"), TEXT("number"), TEXT("Sampling window in seconds (default 3)"))
            .Optional(TEXT("message"), TEXT("string"), TEXT("Assertion failure context")),
        FCortexCommandInfo{ TEXT("assert_frametime"), TEXT("Sample a window and assert p95 frametime <= max_ms") }
            .Required(TEXT("max_ms"), TEXT("number"), TEXT("Maximum acceptable p95 frametime in ms"))
            .Optional(TEXT("duration"), TEXT("number"), TEXT("Sampling window in seconds (default 3)"))
            .Optional(TEXT("message"), TEXT("string"), TEXT("Assertion failure context")),
        FCortexCommandInfo{ TEXT("start_recording"), TEXT("Start recording QA session in PIE") }
            .Optional(TEXT("name"), TEXT("string"), TEXT("Session name")),
        FCortexCommandInfo{ TEXT("stop_recording"), TEXT("Stop recording and save session to disk") },
        FCortexCommandInfo{ TEXT("replay_session"), TEXT("Replay a recorded or AI-generated QA session") }
            .Required(TEXT("path"), TEXT("string"), TEXT("Session file path"))
            .Optional(TEXT("on_failure"), TEXT("string"), TEXT("Failure policy: continue or stop")),
        FCortexCommandInfo{ TEXT("cancel_replay"), TEXT("Cancel an in-progress replay") },
        FCortexCommandInfo{ TEXT("broadcast_delegate"), TEXT("Broadcast a multicast delegate (inline or sparse) on a PIE actor or one of its components, to exercise the bound handlers. Every signature parameter must be supplied in args; out/return parameters are refused. The response reports bound_count, the number of listeners before the broadcast") }
            .Required(TEXT("actor"), TEXT("string"), TEXT("Actor identifier (label, name or path)"))
            .Optional(TEXT("component"), TEXT("string"), TEXT("Component name on the actor that owns the delegate; omit to use the actor itself"))
            .Required(TEXT("delegate"), TEXT("string"), TEXT("Multicast delegate property name"))
            .Optional(TEXT("args"), TEXT("object"), TEXT("Signature parameters by name; object parameters take an object path, e.g. {\"Target\": \"/Game/Map.Map:PersistentLevel.Actor\", \"Code\": 7}")),
        FCortexCommandInfo{ TEXT("interact_widget"), TEXT("Send pointer press, release, click, hover, or scroll to a world-space UWidgetComponent in PIE using its own hit testing, targeted by widget-space x/y or child widget_name; reports which widget received the event") }
            .Required(TEXT("actor"), TEXT("string"), TEXT("PIE actor identifier"))
            .Required(TEXT("action"), TEXT("string"), TEXT("click, press, release, hover, or scroll"))
            .Optional(TEXT("component"), TEXT("string"), TEXT("WidgetComponent name on the actor; optional when the actor has a single WidgetComponent"))
            .Optional(TEXT("widget_name"), TEXT("string"), TEXT("Child UWidget name inside the component's UserWidget; mutually exclusive with x/y"))
            .Optional(TEXT("x"), TEXT("number"), TEXT("Widget-space X coordinate"))
            .Optional(TEXT("y"), TEXT("number"), TEXT("Widget-space Y coordinate"))
            .Optional(TEXT("button"), TEXT("string"), TEXT("left (default), right, or middle; for click/press/release"))
            .Optional(TEXT("scroll_delta"), TEXT("number"), TEXT("Finite non-zero scroll wheel delta; required for scroll"))
            .StrictParams(),
        FCortexCommandInfo{ TEXT("start_sound_recording"), TEXT("Start recording sound starts reported by the audio device, including 2D one-shot sounds that create no audio component. Not sampled: every start is announced, so short sounds are not missed. Does not require PIE. Only one recording is active at a time; end it with stop_sound_recording") }
            .Optional(TEXT("duration"), TEXT("number"), TEXT("Window in seconds (> 0, <= 600) after which starts are no longer recorded; omit to record until stopped"))
            .Optional(TEXT("max_events"), TEXT("number"), TEXT("Integer 1-10000, default 1000; starts beyond it are counted in dropped_count"))
            .StrictParams(),
        FCortexCommandInfo{ TEXT("stop_sound_recording"), TEXT("Stop the active sound recording and return its starts in order: sound (asset path), time_seconds since start_sound_recording, play_order, world (name, empty when the sound has no world), world_id, owner, audio_component. Also count, dropped_count, window_ended (a duration window had elapsed) and elapsed_seconds") }
            .StrictParams(),
        FCortexCommandInfo{ TEXT("start_call_watch"), TEXT("Start recording calls of chosen UFUNCTIONs on live objects (call watch), for parity checks of calls that leave no readable state. Recorded: calls that reach UFunction::Invoke, i.e. ProcessEvent (native code calling a UFUNCTION or a Blueprint event) and script-VM calls to native functions. Not recorded: a Blueprint function called from Blueprint script, direct C++-to-C++ calls, calls off the game thread; the response lists these limitations. Output and non-const reference parameters, interface functions and custom-thunk functions are refused. Does not require PIE. Only one watch is active at a time; end it with stop_call_watch, which restores the functions") }
            .Optional(TEXT("class"), TEXT("string"), TEXT("Class path whose instances (and subclass instances, including subclass overrides) are watched; exactly one of class or object"))
            .Optional(TEXT("object"), TEXT("string"), TEXT("Object path of the single object to watch; exactly one of class or object"))
            .Required(TEXT("functions"), TEXT("array"), TEXT("Names of UFUNCTIONs to watch"))
            .Optional(TEXT("duration"), TEXT("number"), TEXT("Window in seconds (> 0, <= 600) after which calls are no longer recorded; omit to record until stopped"))
            .Optional(TEXT("max_events"), TEXT("number"), TEXT("Integer 1-10000, default 1000; calls beyond it are counted in dropped_count"))
            .StrictParams(),
        FCortexCommandInfo{ TEXT("stop_call_watch"), TEXT("Stop the active call watch, restore the watched functions and return the calls in order: order, function, target (object path), target_class, time_seconds since start_call_watch, frame (relative to the start frame), world_time_seconds (null without a world), caller (object and function when a script caller is known, else null) and args (parameter values serialized like the readbacks). Also count, dropped_count, window_ended, elapsed_seconds and start_frame") }
            .StrictParams(),
    };
}

FCortexCommandResult FCortexQACommandHandler::StartRecording(const TSharedPtr<FJsonObject>& Params)
{
    UWorld* PIEWorld = FCortexQAUtils::GetPIEWorld();
    if (PIEWorld == nullptr)
    {
        return FCortexQAUtils::PIENotActiveError();
    }

    if (SessionState != ECortexQASessionState::Idle)
    {
        return FCortexCommandRouter::Error(
            CortexErrorCodes::SessionBusy,
            TEXT("Recording or replay already in progress"));
    }

    FString Name = TEXT("Recording");
    if (Params.IsValid())
    {
        Params->TryGetStringField(TEXT("name"), Name);
    }

    if (!Recorder->StartRecording(PIEWorld, Name))
    {
        return FCortexCommandRouter::Error(
            CortexErrorCodes::InvalidOperation,
            TEXT("Failed to start recording"));
    }

    SessionState = ECortexQASessionState::Recording;

    TSharedPtr<FJsonObject> Data = MakeShared<FJsonObject>();
    Data->SetStringField(TEXT("status"), TEXT("recording"));
    Data->SetStringField(TEXT("name"), Name);
    return FCortexCommandRouter::Success(Data);
}

FCortexCommandResult FCortexQACommandHandler::StopRecordingCmd(const TSharedPtr<FJsonObject>& Params)
{
    if (SessionState != ECortexQASessionState::Recording)
    {
        return FCortexCommandRouter::Error(
            CortexErrorCodes::InvalidOperation,
            TEXT("Not currently recording"));
    }

    // Capture metadata before StopRecording() clears/resets recorder state
    const int32 StepCount = Recorder->GetRecordedSteps().Num();
    const double DurationSeconds = StepCount > 0
        ? Recorder->GetRecordedSteps().Last().TimestampMs / 1000.0
        : 0.0;

    const FString Path = Recorder->StopRecording();
    SessionState = ECortexQASessionState::Idle;

    if (Path.IsEmpty())
    {
        return FCortexCommandRouter::Error(
            CortexErrorCodes::SerializationError,
            TEXT("Failed to save recording"));
    }

    TSharedPtr<FJsonObject> Data = MakeShared<FJsonObject>();
    Data->SetStringField(TEXT("path"), Path);
    Data->SetNumberField(TEXT("step_count"), StepCount);
    Data->SetNumberField(TEXT("duration"), DurationSeconds);
    return FCortexCommandRouter::Success(Data);
}

FCortexCommandResult FCortexQACommandHandler::ReplaySession(
    const TSharedPtr<FJsonObject>& Params,
    FDeferredResponseCallback DeferredCallback)
{
    UWorld* PIEWorld = FCortexQAUtils::GetPIEWorld();
    if (PIEWorld == nullptr)
    {
        return FCortexQAUtils::PIENotActiveError();
    }

    if (SessionState != ECortexQASessionState::Idle)
    {
        return FCortexCommandRouter::Error(
            CortexErrorCodes::SessionBusy,
            TEXT("Recording or replay already in progress"));
    }

    if (!Params.IsValid() || !Params->HasField(TEXT("path")))
    {
        return FCortexCommandRouter::Error(
            CortexErrorCodes::InvalidField,
            TEXT("Missing required param: path"));
    }

    const FString SessionPath = Params->GetStringField(TEXT("path"));

    // Load session
    FCortexQASessionInfo Session;
    if (!FCortexQASessionSerializer::LoadSession(SessionPath, Session))
    {
        return FCortexCommandRouter::Error(
            CortexErrorCodes::SessionNotFound,
            FString::Printf(TEXT("Session file not found: %s"), *SessionPath));
    }

    // Map validation
    FString CurrentMap = PIEWorld->GetMapName();
    CurrentMap.RemoveFromStart(TEXT("UEDPIE_0_"));
    if (!Session.MapPath.IsEmpty() && !CurrentMap.Contains(Session.MapPath) && !Session.MapPath.Contains(CurrentMap))
    {
        return FCortexCommandRouter::Error(
            CortexErrorCodes::MapMismatch,
            FString::Printf(TEXT("Session recorded on %s, current map is %s"), *Session.MapPath, *CurrentMap));
    }

    // Parse on_failure policy
    EQAReplayOnFailure OnFailure = EQAReplayOnFailure::Continue;
    FString OnFailureStr;
    if (Params->TryGetStringField(TEXT("on_failure"), OnFailureStr) && OnFailureStr == TEXT("stop"))
    {
        OnFailure = EQAReplayOnFailure::Stop;
    }

    // Parse replay mode
    EQAReplayMode ReplayMode = EQAReplayMode::Smooth;
    FString ReplayModeStr;
    if (Params->TryGetStringField(TEXT("replay_mode"), ReplayModeStr) && ReplayModeStr == TEXT("teleport"))
    {
        ReplayMode = EQAReplayMode::Teleport;
    }

    UE_LOG(LogCortexQA, Log, TEXT("Replay: session '%s' loaded — %d steps, map='%s'"),
        *SessionPath, Session.Steps.Num(), *Session.MapPath);

    // Create sequencer and start replay
    SessionState = ECortexQASessionState::Replaying;

    FCortexCoreModule& Core = FModuleManager::GetModuleChecked<FCortexCoreModule>(TEXT("CortexCore"));
    ActiveSequencer = MakeShared<FCortexQAReplaySequencer>();
    TWeakPtr<FCortexQACommandHandler> WeakSelf = SharedThis(this);
    ActiveSequencer->Start(
        Session.Steps,
        Core.GetCommandRouter(),
        [WeakSelf, SessionPath, DeferredCb = MoveTemp(DeferredCallback)](FCortexCommandResult FinalResult)
        {
            TSharedPtr<FCortexQACommandHandler> Self = WeakSelf.Pin();
            if (!Self.IsValid())
            {
                return;
            }
            Self->SessionState = ECortexQASessionState::Idle;
            Self->ActiveSequencer.Reset();

            if (DeferredCb)
            {
                DeferredCb(MoveTemp(FinalResult));
            }
        },
        OnFailure,
        ReplayMode);

    FCortexCommandResult Deferred;
    Deferred.bIsDeferred = true;
    return Deferred;
}

FCortexCommandResult FCortexQACommandHandler::CancelReplay(const TSharedPtr<FJsonObject>& Params)
{
    if (SessionState != ECortexQASessionState::Replaying || !ActiveSequencer.IsValid())
    {
        return FCortexCommandRouter::Error(
            CortexErrorCodes::InvalidOperation,
            TEXT("No replay in progress to cancel"));
    }

    ActiveSequencer->Cancel();

    TSharedPtr<FJsonObject> Data = MakeShared<FJsonObject>();
    Data->SetStringField(TEXT("status"), TEXT("cancelling"));
    return FCortexCommandRouter::Success(Data);
}
