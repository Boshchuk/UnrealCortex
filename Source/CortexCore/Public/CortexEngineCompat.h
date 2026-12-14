#pragma once

#include "CortexTypes.h"
#include "Delegates/Delegate.h"
#include "Dom/JsonObject.h"
#include "Internationalization/StringTable.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "Misc/EngineVersionComparison.h"
#include "Templates/Function.h"
#include "Templates/SharedPointer.h"
#include "UObject/Package.h"
#include "UObject/UObjectHash.h"
#include "UObject/WeakObjectPtr.h"
#include "UObject/Class.h"
#include <type_traits>
#include <utility>

class UGameInstance;
class ULevelEditorPlaySettings;
class UWorld;

/** Mirrors the engine's scoped phase so consumers never include the engine header. */
enum class ECortexScopedPIEPhase : uint8
{
	Pending,
	Worldless,
	Live,
	Quiescent,
	Ending,
	Ended,
	Cancelled
};

/** Engine-issued request/context identity plus weak live-object views; never roots retired objects. */
struct FCortexScopedPIESnapshot
{
	uint64 RequestSerial = 0;
	uint64 ContextIncarnation = 0;
	uint64 TopologyRevision = 0;
	FName ContextHandle = NAME_None;
	ECortexScopedPIEPhase Phase = ECortexScopedPIEPhase::Pending;
	TWeakObjectPtr<UWorld> World;
	TWeakObjectPtr<UGameInstance> GameInstance;
	TWeakObjectPtr<ULevelEditorPlaySettings> Settings;
	bool bHasForeignPlayWork = false;
	bool bScopedEndQueued = false;
};

namespace CortexEngineCompat
{
	/**
	 * Subscribe to ownership-scoped PIE lifecycle transitions. Only an engine that provides the
	 * scoped PIE capability emits them; a stock engine returns an invalid handle.
	 */
	CORTEXCORE_API FDelegateHandle ObserveScopedPIELifecycle(
		TFunction<void(const FCortexScopedPIESnapshot&)>&& Callback);

	CORTEXCORE_API void RemoveScopedPIELifecycleObserver(FDelegateHandle Handle);

#if UE_VERSION_OLDER_THAN(5, 8, 0)
	inline FString JsonKeyToString(const FString& Key)
	{
		return Key;
	}
#else
	inline FString JsonKeyToString(const FJsonObject::FStringType& Key)
	{
		return FString(Key.ToView());
	}
#endif

	inline void SetStringTableSourceString(
		FStringTable& StringTable,
		const FTextKey& Key,
		const FString& SourceString)
	{
#if UE_VERSION_OLDER_THAN(5, 8, 0)
		StringTable.SetSourceString(Key, SourceString);
#else
		StringTable.SetSourceString(Key, SourceString, FString());
		if (UStringTable* OwnerAsset = StringTable.GetOwnerAsset())
		{
			const FName TableId = OwnerAsset->GetStringTableId();
			if (!FStringTableRegistry::Get().FindStringTable(TableId).IsValid())
			{
				FStringTableRegistry::Get().RegisterStringTable(TableId, StringTable.AsShared());
			}
		}
#endif
	}

	inline void ForEachObjectWithPackage(
		const UPackage* Outer,
		TFunctionRef<bool(UObject*)> Operation,
		bool bIncludeNestedObjects = true)
	{
#if UE_VERSION_OLDER_THAN(5, 8, 0)
		::ForEachObjectWithPackage(Outer, Operation, bIncludeNestedObjects);
#else
		::ForEachObjectWithPackage(Outer, Operation, bIncludeNestedObjects ? EGetObjectsFlags::IncludeNestedObjects : EGetObjectsFlags::None);
#endif
	}

	/** Invoke every binding of a multicast script delegate. UE 5.8 renamed ProcessMulticastDelegate to ProcessDelegate. */
	inline void ProcessMulticastScriptDelegate(const FMulticastScriptDelegate& Delegate, void* Parameters)
	{
#if UE_VERSION_OLDER_THAN(5, 8, 0)
		Delegate.ProcessMulticastDelegate<UObject>(Parameters);
#else
		Delegate.ProcessDelegate<UObject>(Parameters);
#endif
	}

	/**
	 * UEnum::IsValidEnumValueOrBitfield is absent on UE 5.4 (5.4 has only IsValidEnumValue). The member is
	 * detected instead of version-gated because the release that added it (5.5..5.8) is not pinned; the
	 * fallback mirrors the 5.8 engine body (UObject/Enum.cpp).
	 */
	template<typename EnumType, typename = void>
	struct THasIsValidEnumValueOrBitfield : std::false_type {};
	template<typename EnumType>
	struct THasIsValidEnumValueOrBitfield<EnumType,
		std::void_t<decltype(std::declval<const EnumType&>().IsValidEnumValueOrBitfield(int64(0)))>> : std::true_type {};

	template<typename EnumType>
	inline bool IsValidEnumValueOrBitfield(const EnumType* Enum, int64 Value)
	{
		if constexpr (THasIsValidEnumValueOrBitfield<EnumType>::value)
		{
			return Enum->IsValidEnumValueOrBitfield(Value);
		}
		else
		{
			if (!Enum->HasAnyEnumFlags(EEnumFlags::Flags))
			{
				return Enum->IsValidEnumValue(Value);
			}
			// Strip every power-of-two enumerator; the last entry is the generated MAX and is skipped.
			const int32 NumValues = Enum->NumEnums() - 1;
			for (int32 Index = 0; Index < NumValues && Value != 0; ++Index)
			{
				const int64 EnumeratorValue = Enum->GetValueByIndex(Index);
				if (FMath::IsPowerOfTwo(EnumeratorValue))
				{
					Value &= ~EnumeratorValue;
				}
			}
			return Value == 0;
		}
	}
}
