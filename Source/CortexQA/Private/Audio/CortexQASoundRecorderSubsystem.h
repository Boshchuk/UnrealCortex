#pragma once

#include "CoreMinimal.h"
#include "ActiveSoundUpdateInterface.h"
#include "Misc/EngineVersionComparison.h"
#include "Subsystems/AudioEngineSubsystem.h"
#include "CortexQASoundRecorderSubsystem.generated.h"

/**
 * Audio-device subsystem that reports every sound start to FCortexQASoundRecorder. The device announces starts
 * (including 2D one-shots, which create no audio component) from the audio thread, so nothing is sampled.
 */
UCLASS()
class UCortexQASoundRecorderSubsystem : public UAudioEngineSubsystem, public IActiveSoundUpdateInterface
{
	GENERATED_BODY()

public:
	//~ Begin IActiveSoundUpdateInterface
#if UE_VERSION_OLDER_THAN(5, 5, 0)
	// UE 5.4 announces sound starts through OnNotifyAddActiveSound (renamed NotifyActiveSoundCreated in 5.5).
	// NotifyActiveSoundCreated stays a plain method so callers (and the tests) are version-independent.
	virtual void OnNotifyAddActiveSound(FActiveSound& ActiveSound) override { NotifyActiveSoundCreated(ActiveSound); }
	void NotifyActiveSoundCreated(FActiveSound& ActiveSound);
#else
	virtual void NotifyActiveSoundCreated(FActiveSound& ActiveSound) override;
#endif
	//~ End IActiveSoundUpdateInterface
};
