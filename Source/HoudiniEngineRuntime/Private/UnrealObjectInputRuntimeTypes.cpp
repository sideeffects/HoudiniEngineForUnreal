/*
* Copyright (c) <2021> Side Effects Software Inc.
* All rights reserved.
*
* Redistribution and use in source and binary forms, with or without
* modification, are permitted provided that the following conditions are met:
*
* 1. Redistributions of source code must retain the above copyright notice,
*    this list of conditions and the following disclaimer.
*
* 2. The name of Side Effects Software may not be used to endorse or
*    promote products derived from this software without specific prior
*    written permission.
*
* THIS SOFTWARE IS PROVIDED BY SIDE EFFECTS SOFTWARE "AS IS" AND ANY EXPRESS
* OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
* OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.  IN
* NO EVENT SHALL SIDE EFFECTS SOFTWARE BE LIABLE FOR ANY DIRECT, INDIRECT,
* INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
* LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA,
* OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
* LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
* NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
* EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

#include "UnrealObjectInputRuntimeTypes.h"

#include "HoudiniEngineRuntimePrivatePCH.h"

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LandscapeComponent.h"
#include "UObject/NameTypes.h"
#include "UObject/Package.h"
#include "Templates/Casts.h"
#include "Misc/Paths.h"
#include "Runtime/Launch/Resources/Version.h"

#include "HoudiniInputObject.h"
#include "HoudiniInputTypes.h"
#include "UnrealObjectInputManager.h"


// GetArrayHash from Core/Public/Templates/TypeHash.h is only available from UE5.3+ 
template <typename T>
uint32 _GetArrayHash(const T* Ptr, uint64 Size, uint32 PreviousHash = 0)
{
#if ENGINE_MAJOR_VERSION < 5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION < 3)
	uint32 Result = PreviousHash;
	while (Size)
	{
		Result = HashCombineFast(Result, GetTypeHash(*Ptr));
		++Ptr;
		--Size;
	}

	return Result;
#else
	return GetArrayHash(Ptr, Size, PreviousHash);
#endif
}

uint32 GetIdentifierPathHash(const FString& InPath)
{
	return GetTypeHash(MakeStringView(InPath));
}


bool
FUnrealObjectInputHAPINodeId::Set(const int32 InHAPINodeId, const int32 InUniqueHoudiniNodeId)
{
	HAPINodeId = InHAPINodeId;
	UniqueHoudiniNodeId = InUniqueHoudiniNodeId;
	if (!IsValid())
	{
		Reset();
		return false;
	}
	return true;
}
bool
FUnrealObjectInputHAPINodeId::Set(const int32 InHAPINodeId)
{
	Reset();

	if (InHAPINodeId < 0)
		return false;

	const FUnrealObjectInputManager& Manager = FUnrealObjectInputManager::Get();

	int32 TheUniqueHoudiniNodeId = -1;
	if (!Manager.GetUniqueHoudiniNodeId(InHAPINodeId, TheUniqueHoudiniNodeId))
		return false;

	HAPINodeId = InHAPINodeId;
	UniqueHoudiniNodeId = TheUniqueHoudiniNodeId;

	return true;
}

bool
FUnrealObjectInputHAPINodeId::IsSet() const
{
	return HAPINodeId >= 0 && UniqueHoudiniNodeId >= 0;
}

bool
FUnrealObjectInputHAPINodeId::IsValid() const
{
	const FUnrealObjectInputManager& Manager = FUnrealObjectInputManager::Get();
	return Manager.IsHAPINodeValid(*this);
}

FUnrealObjectInputOptions::FUnrealObjectInputOptions()
	: bImportAsReference(false)
	, bImportAsReferenceRotScaleEnabled(false)
	, bExportMainGeometry(true)
	, bExportLODs(false)
	, bExportSockets(false)
	, bExportColliders(false)
	, bMainMeshIsNaniteFallbackMesh(false)
	, bExportMaterialParameters(false)
	, bAddRotAndScaleAttributesOnCurves(false)
	, bUseLegacyInputCurves(false)
	, UnrealSplineResolution(0.0f)
	, LandscapeExportType(EHoudiniLandscapeExportType::Heightfield)
	, bLandscapeExportMaterials(false)
	, bLandscapeExportLighting(false)
	, bLandscapeExportNormalizedUVs(false)
	, bLandscapeExportTileUVs(false)
	, bExportLandscapeSplineControlPoints(false)
	, bExportLandscapeSplineLeftRightCurves(false)
	, bExportPerEditLayerData(false)
	, bExportLevelInstanceContent(true)
	, bExportSelectedComponentsOnly(false)
	, BoolOptions()
	, BoolOptionsHash(0)
	, SelectedComponents()
	, SelectedComponentsHash(0)
{
}


FUnrealObjectInputOptions
FUnrealObjectInputOptions::MakeOptionsForPackedLevelActor(const FHoudiniInputObjectSettings& InInputSettings)
{
	FUnrealObjectInputOptions Options = MakeOptionsForGenericActor(InInputSettings);
	Options.bExportLevelInstanceContent = InInputSettings.bExportLevelInstanceContent;
	return Options;
}


FUnrealObjectInputOptions
FUnrealObjectInputOptions::MakeOptionsForLevelInstanceActor(const FHoudiniInputObjectSettings& InInputSettings)
{
	FUnrealObjectInputOptions Options;
	Options.bImportAsReference = InInputSettings.bImportAsReference;
	Options.bImportAsReferenceRotScaleEnabled = Options.bImportAsReference && InInputSettings.bImportAsReferenceRotScaleEnabled;
	if (!Options.bImportAsReference)
	{
		Options.bExportMainGeometry = InInputSettings.bExportMainGeometry;
		Options.bExportLODs = InInputSettings.bExportLODs;
		Options.bExportSockets = InInputSettings.bExportSockets;
		Options.bExportColliders = InInputSettings.bExportColliders;
		Options.bMainMeshIsNaniteFallbackMesh = InInputSettings.bPreferNaniteFallbackMesh;
		Options.bExportMaterialParameters = InInputSettings.bExportMaterialParameters;
		Options.bUseLegacyInputCurves = InInputSettings.bUseLegacyInputCurves;
		Options.UnrealSplineResolution = InInputSettings.UnrealSplineResolution;
		Options.LandscapeExportType = InInputSettings.LandscapeExportType;
		if (Options.LandscapeExportType != EHoudiniLandscapeExportType::Heightfield)
		{
			Options.bLandscapeExportMaterials = InInputSettings.bLandscapeExportMaterials;
			Options.bLandscapeExportLighting = InInputSettings.bLandscapeExportLighting;
			Options.bLandscapeExportNormalizedUVs = InInputSettings.bLandscapeExportNormalizedUVs;
			Options.bLandscapeExportTileUVs = InInputSettings.bLandscapeExportTileUVs;
		}
		Options.bExportPerEditLayerData = InInputSettings.bExportHeightDataPerEditLayer;
		Options.bExportLandscapeSplineControlPoints = InInputSettings.bLandscapeSplinesExportControlPoints;
		Options.bExportLandscapeSplineLeftRightCurves = InInputSettings.bLandscapeSplinesExportLeftRightCurves;
	}
	Options.bExportLevelInstanceContent = InInputSettings.bExportLevelInstanceContent;

	return Options;
}


FUnrealObjectInputOptions
FUnrealObjectInputOptions::MakeOptionsForLandscapeActor(const FHoudiniInputObjectSettings& InInputSettings, const TSet<TObjectPtr<ULandscapeComponent>>* InSelectedComponents)
{
	FUnrealObjectInputOptions Options = MakeOptionsForLandscapeSplineActor(InInputSettings);
	if (!Options.bImportAsReference)
	{
		Options.LandscapeExportType = InInputSettings.LandscapeExportType;
		if (Options.LandscapeExportType != EHoudiniLandscapeExportType::Heightfield)
		{
			Options.bLandscapeExportMaterials = InInputSettings.bLandscapeExportMaterials;
			Options.bLandscapeExportLighting = InInputSettings.bLandscapeExportLighting;
			Options.bLandscapeExportNormalizedUVs = InInputSettings.bLandscapeExportNormalizedUVs;
			Options.bLandscapeExportTileUVs = InInputSettings.bLandscapeExportTileUVs;
		}
		Options.bExportPerEditLayerData = InInputSettings.bExportHeightDataPerEditLayer;
		Options.bExportSelectedComponentsOnly = InInputSettings.bLandscapeExportSelectionOnly;
		if (Options.bExportSelectedComponentsOnly && InSelectedComponents)
			Options.SetSelectedComponents(*InSelectedComponents);
	}

	return Options;
}


FUnrealObjectInputOptions
FUnrealObjectInputOptions::MakeOptionsForLandscapeData(const FHoudiniInputObjectSettings& InInputSettings, const TSet<TObjectPtr<ULandscapeComponent>>* InSelectedComponents)
{
	FUnrealObjectInputOptions Options;
	Options.bImportAsReference = InInputSettings.bImportAsReference;
	Options.bImportAsReferenceRotScaleEnabled = Options.bImportAsReference && InInputSettings.bImportAsReferenceRotScaleEnabled;
	if (!Options.bImportAsReference)
	{
		Options.LandscapeExportType = InInputSettings.LandscapeExportType;
		if (Options.LandscapeExportType != EHoudiniLandscapeExportType::Heightfield)
		{
			Options.bLandscapeExportMaterials = InInputSettings.bLandscapeExportMaterials;
			Options.bLandscapeExportLighting = InInputSettings.bLandscapeExportLighting;
			Options.bLandscapeExportNormalizedUVs = InInputSettings.bLandscapeExportNormalizedUVs;
			Options.bLandscapeExportTileUVs = InInputSettings.bLandscapeExportTileUVs;
		}
		Options.bExportPerEditLayerData = InInputSettings.bExportHeightDataPerEditLayer;
		Options.bExportSelectedComponentsOnly = InInputSettings.bLandscapeExportSelectionOnly;
		if (Options.bExportSelectedComponentsOnly && InSelectedComponents)
			Options.SetSelectedComponents(*InSelectedComponents);
	}

	return Options;
}


FUnrealObjectInputOptions
FUnrealObjectInputOptions::MakeOptionsForLandscapeSplineActor(const FHoudiniInputObjectSettings& InInputSettings)
{
	FUnrealObjectInputOptions Options = MakeOptionsForGenericActor(InInputSettings);
	if (!Options.bImportAsReference)
	{
		Options.bExportLandscapeSplineControlPoints = InInputSettings.bLandscapeSplinesExportControlPoints;
		Options.bExportLandscapeSplineLeftRightCurves = InInputSettings.bLandscapeSplinesExportLeftRightCurves;
	}

	return Options;
}

FUnrealObjectInputOptions
FUnrealObjectInputOptions::MakeOptionsForMesh(const FHoudiniInputObjectSettings& InInputSettings)
{
	FUnrealObjectInputOptions Options;
	Options.bExportColliders = InInputSettings.bExportColliders;
	Options.bExportLODs = InInputSettings.bExportLODs;
	Options.bExportMaterialParameters = InInputSettings.bExportMaterialParameters;
	Options.bExportMainGeometry = InInputSettings.bExportMainGeometry;
	Options.bExportSockets = InInputSettings.bExportSockets;
	Options.bMainMeshIsNaniteFallbackMesh = InInputSettings.bPreferNaniteFallbackMesh;
	return Options;
}


FUnrealObjectInputOptions
FUnrealObjectInputOptions::MakeOptionsForGenericActor(const FHoudiniInputObjectSettings& InInputSettings)
{
	FUnrealObjectInputOptions Options;
	Options.bImportAsReference = InInputSettings.bImportAsReference;
	Options.bImportAsReferenceRotScaleEnabled = Options.bImportAsReference && InInputSettings.bImportAsReferenceRotScaleEnabled;
	if (!Options.bImportAsReference)
	{
		Options.bExportMainGeometry = InInputSettings.bExportMainGeometry;
		Options.bExportLODs = InInputSettings.bExportLODs;
		Options.bExportSockets = InInputSettings.bExportSockets;
		Options.bExportColliders = InInputSettings.bExportColliders;
		Options.bMainMeshIsNaniteFallbackMesh = InInputSettings.bPreferNaniteFallbackMesh;
		Options.bExportMaterialParameters = InInputSettings.bExportMaterialParameters;
		Options.bUseLegacyInputCurves = InInputSettings.bUseLegacyInputCurves;
		Options.UnrealSplineResolution = InInputSettings.UnrealSplineResolution;
	}
	// Options.bExportLevelInstanceContent = InInputSettings.bExportLevelInstanceContent;

	return Options;
}


void
FUnrealObjectInputOptions::ComputeBoolOptionsHash()
{
	if (BoolOptions.Num() == 0)
	{
		BoolOptionsHash = 0;
		return;
	}

	TArray<TTuple<FName, bool>> BoolOptionsArray;
#if ENGINE_MAJOR_VERSION > 5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 1)
	BoolOptionsArray = BoolOptions.Array();
#else
	BoolOptionsArray.Reserve(BoolOptions.Num());
	for (const auto& BoolOption : BoolOptions)
	{
		BoolOptionsArray.Add(BoolOption);
	}
#endif
	BoolOptionsArray.StableSort([](const TTuple<FName, bool>& InLHS, const TTuple<FName, bool>& InRHS)
	{
		return InLHS.Key.ToString() < InRHS.Key.ToString();
	});
	BoolOptionsHash = _GetArrayHash(BoolOptionsArray.GetData(), BoolOptionsArray.Num());
}


void
FUnrealObjectInputOptions::ComputeSelectedComponentsHash()
{
	if (SelectedComponents.Num() == 0)
	{
		SelectedComponentsHash = 0;
		return;
	}

	TArray<TWeakObjectPtr<UActorComponent>> SelectedComponentsArray = SelectedComponents.Array();
	SelectedComponentsArray.StableSort([](const TWeakObjectPtr<UActorComponent>& InLHS, const TWeakObjectPtr<UActorComponent>& InRHS)
	{
		return InLHS.Get() < InRHS.Get();
	});
	SelectedComponentsHash = _GetArrayHash(SelectedComponentsArray.GetData(), SelectedComponentsArray.Num());
}


void
FUnrealObjectInputOptions::SetSelectedComponents(const TSet<TWeakObjectPtr<UActorComponent>>& InSelectedComponents)
{
	SelectedComponents = InSelectedComponents;
	ComputeSelectedComponentsHash();
}


void
FUnrealObjectInputOptions::SetSelectedComponents(TSet<TWeakObjectPtr<UActorComponent>>&& InSelectedComponents)
{
	SelectedComponents = InSelectedComponents;
	ComputeSelectedComponentsHash();
}


FString
FUnrealObjectInputOptions::GenerateNodeNameSuffix() const
{
	TArray<FString> NameParts;
	if (bExportColliders)
		NameParts.Add(TEXT("colliders"));
	if (bExportLODs)
		NameParts.Add(TEXT("lods"));
	if (bExportSockets)
		NameParts.Add(TEXT("sockets"));
	if (bMainMeshIsNaniteFallbackMesh)
		NameParts.Add(TEXT("nanite_fallback"));
	if (bImportAsReference)
		NameParts.Add(TEXT("reference"));
	if (bImportAsReferenceRotScaleEnabled)
		NameParts.Add(TEXT("reference_with_rot_scale"));
	if (bExportLandscapeSplineControlPoints)
		NameParts.Add(TEXT("control_points"));
	if (bExportLandscapeSplineLeftRightCurves)
		NameParts.Add(TEXT("left_right_curves"));
	if (UnrealSplineResolution != 0)
		NameParts.Add(FString::Printf(TEXT("spline_res_%.6f"), UnrealSplineResolution));
	if (bExportMaterialParameters)
		NameParts.Add(TEXT("material_params"));
	if (bAddRotAndScaleAttributesOnCurves)
		NameParts.Add(TEXT("curve_rot_scale"));
	if (bUseLegacyInputCurves)
		NameParts.Add(TEXT("legacy_curves"));
	if (bLandscapeExportMaterials)
		NameParts.Add(TEXT("landscape_materials"));
	if (bLandscapeExportLighting)
		NameParts.Add(TEXT("landscape_lighting"));
	if (bLandscapeExportNormalizedUVs)
		NameParts.Add(TEXT("landscape_normalized_uvs"));
	if (bLandscapeExportTileUVs)
		NameParts.Add(TEXT("landscape_tile_uvs"));
	if (bExportPerEditLayerData)
		NameParts.Add(TEXT("landscape_edit_layers"));
	if (!bExportLevelInstanceContent)
		NameParts.Add(TEXT("level_instance_ref"));
	if(!bExportMainGeometry)
		NameParts.Add(TEXT("no_main_geo"));
	if (BoolOptions.Num() > 0)
	{
		for (const auto& BoolOption : BoolOptions)
		{
			if (!BoolOption.Value)
				continue;
			NameParts.Add(BoolOption.Key.ToString());
		}
	}
	if (bExportSelectedComponentsOnly)
	{
		NameParts.Add(TEXT("selected_components"));
		NameParts.Add(FString::Printf(TEXT("%u"),  SelectedComponentsHash));
	}

	switch (LandscapeExportType)
	{
		case EHoudiniLandscapeExportType::Heightfield:
			break;
		case EHoudiniLandscapeExportType::Mesh:
			NameParts.Add(TEXT("landscape_mesh"));
			break;
		case EHoudiniLandscapeExportType::Points:
			NameParts.Add(TEXT("landscape_points"));
			break;
	}

	return FString::Join(NameParts, TEXT("_"));
}

uint32
FUnrealObjectInputOptions::GetTypeHash() const
{
	static constexpr uint32 NumByteOptions = 18;
	const uint8 ByteOptions[NumByteOptions] {
		bImportAsReferenceRotScaleEnabled,
		bExportLODs,
		bExportSockets,
		bExportColliders,
		bMainMeshIsNaniteFallbackMesh,
		bExportMaterialParameters,
		bAddRotAndScaleAttributesOnCurves,
		bUseLegacyInputCurves,
		static_cast<uint8>(LandscapeExportType),
		bLandscapeExportMaterials,
		bLandscapeExportLighting,
		bLandscapeExportNormalizedUVs,
		bLandscapeExportTileUVs,
		bExportLandscapeSplineControlPoints,
		bExportLandscapeSplineLeftRightCurves,
		bExportPerEditLayerData,
		bExportLevelInstanceContent,
		bExportSelectedComponentsOnly,
	};
	
	uint32 Hash = HashCombineFast(_GetArrayHash(ByteOptions, NumByteOptions), ::GetTypeHash(UnrealSplineResolution));
	if (BoolOptions.Num() > 0)
		Hash = HashCombineFast(Hash, BoolOptionsHash);
	if (!bExportSelectedComponentsOnly)
		return Hash;
	
	return HashCombineFast(Hash, SelectedComponentsHash);
}

bool
FUnrealObjectInputOptions::operator==(const FUnrealObjectInputOptions& InOther) const
{
	if (bImportAsReference != InOther.bImportAsReference ||
		bImportAsReferenceRotScaleEnabled != InOther.bImportAsReferenceRotScaleEnabled ||
		bExportLODs != InOther.bExportLODs ||
		bExportSockets != InOther.bExportSockets ||
		bExportColliders != InOther.bExportColliders ||
		bMainMeshIsNaniteFallbackMesh != InOther.bMainMeshIsNaniteFallbackMesh ||
		bExportMaterialParameters != InOther.bExportMaterialParameters ||
		bAddRotAndScaleAttributesOnCurves != InOther.bAddRotAndScaleAttributesOnCurves ||
		bUseLegacyInputCurves != InOther.bUseLegacyInputCurves ||
		!FMath::IsNearlyEqual(UnrealSplineResolution, InOther.UnrealSplineResolution) ||
		LandscapeExportType != InOther.LandscapeExportType ||
		bLandscapeExportMaterials != InOther.bLandscapeExportMaterials ||
		bLandscapeExportLighting != InOther.bLandscapeExportLighting ||
		bLandscapeExportNormalizedUVs != InOther.bLandscapeExportNormalizedUVs ||
		bLandscapeExportTileUVs != InOther.bLandscapeExportTileUVs ||
		bExportLandscapeSplineControlPoints != InOther.bExportLandscapeSplineControlPoints ||
		bExportLandscapeSplineLeftRightCurves != InOther.bExportLandscapeSplineLeftRightCurves ||
		bExportPerEditLayerData != InOther.bExportPerEditLayerData ||
		bExportLevelInstanceContent != InOther.bExportLevelInstanceContent ||
		BoolOptions.Num() != InOther.BoolOptions.Num() ||
		bExportSelectedComponentsOnly != InOther.bExportSelectedComponentsOnly)
			return false;

	// Compare bool options
	for (const auto& BoolOption : BoolOptions)
	{
		bool const* const OtherValue = InOther.BoolOptions.Find(BoolOption.Key);
		if (!OtherValue)
			return false;
		if (BoolOption.Value != *OtherValue)
			return false;
	}

	if (!bExportSelectedComponentsOnly)
		return true;

	return SelectedComponents.Num() == InOther.SelectedComponents.Num() && SelectedComponents.Includes(InOther.SelectedComponents);
}


FUnrealObjectInputIdentifier::FUnrealObjectInputIdentifier()
{
	NodeType = EUnrealObjectInputNodeType::Invalid;
}

FUnrealObjectInputIdentifier::FUnrealObjectInputIdentifier(const UObject* InObject, const FUnrealObjectInputOptions& InOptions, EUnrealObjectInputNodeType InNodeType)
{
	Path = MakeNormalizedPath(InObject);
	FString Options = InOptions.GenerateNodeNameSuffix();
	Path += TEXT("_") + Options;

	NodeType = InNodeType;
}

FUnrealObjectInputIdentifier::FUnrealObjectInputIdentifier(const UObject* InObject, EUnrealObjectInputNodeType InNodeType)
{
	Path = MakeNormalizedPath(InObject);	
	NodeType = InNodeType;
}

FUnrealObjectInputIdentifier::FUnrealObjectInputIdentifier(const UPackage* InPackage, EUnrealObjectInputNodeType InNodeType)
{
	Path = NormalizeObjectPath(InPackage->GetPathName());
	NodeType = InNodeType;
}

FUnrealObjectInputIdentifier::FUnrealObjectInputIdentifier(const FString& InPath, EUnrealObjectInputNodeType InNodeType)
{
	Path = InPath;
	NodeType = InNodeType;
}

FUnrealObjectInputIdentifier::FUnrealObjectInputIdentifier(
	const FUnrealObjectInputIdentifier& InParent,
	const FString& ChildName,
	EUnrealObjectInputNodeType InNodeType)
{
	const FString NormalizedChildName = NormalizeObjectPath(ChildName);
	if (InParent.GetPath().IsEmpty())
		Path = NormalizedChildName;
	else if (NormalizedChildName.IsEmpty())
		Path = InParent.GetPath();
	else
		Path = InParent.GetPath() / NormalizedChildName;

	NodeType = InNodeType;
}


FString 
FUnrealObjectInputIdentifier::GetPath() const
{
	return Path;
}

FString 
FUnrealObjectInputIdentifier::GetParentPath() const
{
	FString Directory = FPaths::GetPath(Path);
	return Directory;
}

FString
FUnrealObjectInputIdentifier::GetNodeName() const
{
	FString Name = FPaths::GetCleanFilename(Path);
	return Name;
}

FString
FUnrealObjectInputIdentifier::NormalizeObjectPath(const FString& InObjectPath)
{
	return InObjectPath.Replace(TEXT("."), TEXT("/")).Replace(TEXT(":"), TEXT("/"));
}

FString
FUnrealObjectInputIdentifier::MakeNormalizedPath(const UObject* InObject)
{
	if (!::IsValid(InObject))
		return FString();

	const UPackage* Package = InObject->GetPackage();
	FString NormalizedPath = ::IsValid(Package)
		? Package->GetPathName()
		: FString();

	TArray<const UObject*> Chain;
	Chain.Add(InObject);
	for (const UObject* Outer = InObject->GetOuter(); ::IsValid(Outer) && Outer != Package; Outer = Outer->GetOuter())
	{
		Chain.Add(Outer);
	}

	Algo::Reverse(Chain);
	for (const UObject* Outer : Chain)
	{
		FString OwnerName = Outer->GetName().Replace(TEXT("/"), TEXT("_")).Replace(TEXT("."), TEXT("_")).Replace(TEXT(":"), TEXT("_"));
		if (NormalizedPath.IsEmpty())
			NormalizedPath = OwnerName;
		else
			NormalizedPath /= OwnerName;
	}

	return NormalizedPath;
}

bool FUnrealObjectInputIdentifier::IsValid() const
{
	return NodeType != EUnrealObjectInputNodeType::Invalid;
}

void
FUnrealObjectInputIdentifier::Reset()
{
	Path.Empty();
	NodeType = EUnrealObjectInputNodeType::Invalid;
}

uint32
FUnrealObjectInputIdentifier::GetTypeHash() const
{
	if (NodeType == EUnrealObjectInputNodeType::Invalid)
	{
#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 2
		return 0;
#else
		return ::GetTypeHash(FString());
#endif
	}

	return HashCombineFast(GetIdentifierPathHash(Path), static_cast<uint32>(NodeType));
}

bool
FUnrealObjectInputIdentifier::operator==(const FUnrealObjectInputIdentifier& InOther) const
{
	if (NodeType != InOther.NodeType)
	{
		return false;
	}

	if (NodeType == EUnrealObjectInputNodeType::Invalid)
	{
		return true;
	}

	return Path == InOther.Path;
}

EUnrealObjectInputNodeType
FUnrealObjectInputIdentifier::GetNodeType() const
{
	return NodeType;
}

FString
FUnrealObjectInputIdentifier::ToString() const
{
	FString NodeTypeString;
	switch (NodeType)
	{
	case EUnrealObjectInputNodeType::Container:
		NodeTypeString = TEXT("Container");
		break;
	case EUnrealObjectInputNodeType::Leaf:
		NodeTypeString = TEXT("Leaf");
		break;
	case EUnrealObjectInputNodeType::LeafWithReferences:
		NodeTypeString = TEXT("LeafWithReferences");
		break;
	default:
		NodeTypeString = TEXT("Invalid");
		break;
	}

	return FString::Printf(TEXT("Path=%s, NodeType=%s"), *Path, *NodeTypeString);
}

bool
FUnrealObjectInputIdentifier::MakeParentIdentifier(FUnrealObjectInputIdentifier& OutParentIdentifier) const
{
	if (!IsValid())
		return false;

	const FString ParentPath = GetParentPath();
	if (ParentPath.IsEmpty())
	{
		OutParentIdentifier.Reset();
		return false;
	}

	// Parent entries are represented as container nodes in the input tree.
	OutParentIdentifier = FUnrealObjectInputIdentifier(ParentPath, EUnrealObjectInputNodeType::Container);
	return true;
}


FUnrealObjectInputHandle::FUnrealObjectInputHandle()
	: bIsInitialized(false)
	, Identifier()
{
}

FUnrealObjectInputHandle::FUnrealObjectInputHandle(const FUnrealObjectInputIdentifier& InIdentifier)
	: bIsInitialized(false)
	, Identifier()
{
	Initialize(InIdentifier);
}

FUnrealObjectInputHandle::FUnrealObjectInputHandle(FUnrealObjectInputHandle&& InHandle)
{
	bIsInitialized = InHandle.bIsInitialized;
	Identifier = InHandle.Identifier;
	SessionId = InHandle.SessionId;

	InHandle.bIsInitialized = false;
	InHandle.Identifier = FUnrealObjectInputIdentifier();
	InHandle.SessionId = 0;
}

FUnrealObjectInputHandle& FUnrealObjectInputHandle::operator=(FUnrealObjectInputHandle&& InOther)
{
	bIsInitialized = InOther.bIsInitialized;
	Identifier = InOther.Identifier;
	SessionId = InOther.SessionId;

	InOther.bIsInitialized = false;
	InOther.Identifier = FUnrealObjectInputIdentifier();
	InOther.SessionId = 0;
	return *this;
}

FUnrealObjectInputHandle::FUnrealObjectInputHandle(const FUnrealObjectInputHandle& InHandle)
{
	bIsInitialized = false;
	if (InHandle.bIsInitialized	&& InHandle.SessionId == FUnrealObjectInputManager::Get().GetSessionId())
		Initialize(InHandle.Identifier);
	else
	{
		bIsInitialized = InHandle.bIsInitialized;
		Identifier = InHandle.Identifier;
		SessionId = InHandle.SessionId;
	}
}

FUnrealObjectInputHandle::~FUnrealObjectInputHandle()
{
	DeInitialize();
}

bool
FUnrealObjectInputHandle::Initialize(const FUnrealObjectInputIdentifier& InIdentifier)
{
	if (bIsInitialized)
		return false;

	Identifier = InIdentifier;
	if (!Identifier.IsValid())
		return false;
	
	FUnrealObjectInputManager& Manager = FUnrealObjectInputManager::Get();
	const bool bSuccess = Manager.AddRef(Identifier);
	bIsInitialized = bSuccess;
	SessionId = bSuccess ? Manager.GetSessionId() : 0;
	return bSuccess;
}

void
FUnrealObjectInputHandle::DeInitialize()
{
	if (!bIsInitialized)
		return;

#if 0
	// I think is warning is not valid, since the Garbage Collector can determine that "this" needs to be destroyed while
	// the object is still valid.
	if (!Identifier.IsValid())
	{
		// Should not happen...
		HOUDINI_LOG_WARNING(TEXT("Found an initialized FUnrealObjectInputHandle with invalid identifier..."));
		bIsInitialized = false;
		return;
	}
#endif

	FUnrealObjectInputManager& Manager = FUnrealObjectInputManager::Get();
	if (SessionId == Manager.GetSessionId())
		Manager.RemoveRef(Identifier);

	Identifier = FUnrealObjectInputIdentifier();
	bIsInitialized = false;
	SessionId = 0;
}

uint32
FUnrealObjectInputHandle::GetTypeHash() const
{
	const uint32 Values[2] = {bIsInitialized, Identifier.GetTypeHash()};
	return FCrc::MemCrc32(Values, sizeof(Values));	
}

bool
FUnrealObjectInputHandle::operator==(const FUnrealObjectInputHandle& InOther) const
{
	return bIsInitialized == InOther.bIsInitialized && Identifier == InOther.Identifier
		&& SessionId == InOther.SessionId;
}

bool
FUnrealObjectInputHandle::IsValid() const
{
	if (!Identifier.IsValid() || !bIsInitialized)
		return false;
	
	FUnrealObjectInputManager& Manager = FUnrealObjectInputManager::Get();

	return Manager.Contains(*this);
}

void FUnrealObjectInputHandle::Reset()
{
	if (bIsInitialized)
		DeInitialize();
	else
		Identifier = FUnrealObjectInputIdentifier();
	SessionId = 0;
}

FUnrealObjectInputHandle&
FUnrealObjectInputHandle::operator=(const FUnrealObjectInputHandle& InOther)
{
	if (Identifier == InOther.Identifier && bIsInitialized == InOther.bIsInitialized
		&& SessionId == InOther.SessionId)
		return *this;

	if (bIsInitialized)
		DeInitialize();

	if (InOther.bIsInitialized
		&& InOther.SessionId == FUnrealObjectInputManager::Get().GetSessionId())
	{
		Initialize(InOther.Identifier);
	}
	else
	{
		// Preserve stale identity without acquiring a reference in the current session.
		bIsInitialized = InOther.bIsInitialized;
		Identifier = InOther.Identifier;
		SessionId = InOther.SessionId;
	}

	return *this;
}


FUnrealObjectInputBackLinkHandle::FUnrealObjectInputBackLinkHandle()
	: FUnrealObjectInputHandle()
	, SourceIdentifier()
{
}

FUnrealObjectInputBackLinkHandle::FUnrealObjectInputBackLinkHandle(const FUnrealObjectInputIdentifier& InSourceIdentifier, const FUnrealObjectInputIdentifier& InTargetIdentifier)
	: FUnrealObjectInputHandle()
	, SourceIdentifier()
{
	Initialize(InSourceIdentifier, InTargetIdentifier);
}

FUnrealObjectInputBackLinkHandle::FUnrealObjectInputBackLinkHandle(const FUnrealObjectInputBackLinkHandle& InHandle)
{
	bIsInitialized = false;
	if (InHandle.bIsInitialized
		&& InHandle.SessionId == FUnrealObjectInputManager::Get().GetSessionId())
	{
		Initialize(InHandle.GetSourceIdentifier(), InHandle.GetTargetIdentifier());
	}
	else
	{
		bIsInitialized = InHandle.bIsInitialized;
		SessionId = InHandle.SessionId;
		SourceIdentifier = InHandle.GetSourceIdentifier();
		Identifier = InHandle.GetTargetIdentifier();
	}
}

FUnrealObjectInputBackLinkHandle::~FUnrealObjectInputBackLinkHandle()
{
	DeInitialize();
}

bool
FUnrealObjectInputBackLinkHandle::Initialize(const FUnrealObjectInputIdentifier& InSourceIdentifier, const FUnrealObjectInputIdentifier& InTargetIdentifier)
{
	if (bIsInitialized)
		return false;

	Identifier = InTargetIdentifier;
	SourceIdentifier = InSourceIdentifier;
	if (!Identifier.IsValid() || !SourceIdentifier.IsValid())
		return false;
	
	FUnrealObjectInputManager& Manager = FUnrealObjectInputManager::Get();
	const bool bSuccess = Manager.AddRef(Identifier);
	bIsInitialized = bSuccess;
	SessionId = bSuccess ? Manager.GetSessionId() : 0;
	if (bSuccess)
	{
		Manager.AddBackLink(Identifier, SourceIdentifier);
	}

	return bSuccess;
}

void
FUnrealObjectInputBackLinkHandle::DeInitialize()
{
	if (!bIsInitialized)
		return;

	if (!Identifier.IsValid())
	{
		// Should not happen...
		HOUDINI_LOG_WARNING(TEXT("Found an initialized FUnrealObjectInputBackLinkHandle with invalid identifier..."));
		bIsInitialized = false;
		SessionId = 0;
		return;
	}

	FUnrealObjectInputManager& Manager = FUnrealObjectInputManager::Get();
	if (SessionId == Manager.GetSessionId())
	{
		Manager.RemoveBackLink(Identifier, SourceIdentifier);
		Manager.RemoveRef(Identifier);
	}

	SourceIdentifier = FUnrealObjectInputIdentifier();
	Identifier = FUnrealObjectInputIdentifier();
	bIsInitialized = false;
	SessionId = 0;
}

uint32
FUnrealObjectInputBackLinkHandle::GetTypeHash() const
{
	const uint32 Values[3] = {bIsInitialized, Identifier.GetTypeHash(), SourceIdentifier.GetTypeHash()};
	return FCrc::MemCrc32(Values, sizeof(Values));
}

bool
FUnrealObjectInputBackLinkHandle::operator==(const FUnrealObjectInputBackLinkHandle& InOther) const
{
	return bIsInitialized == InOther.bIsInitialized && Identifier == InOther.GetTargetIdentifier()
		&& SourceIdentifier == InOther.GetSourceIdentifier() && SessionId == InOther.SessionId;
}

void FUnrealObjectInputBackLinkHandle::Reset()
{
	if (bIsInitialized)
	{
		DeInitialize();
	}
	else
	{
		Identifier = FUnrealObjectInputIdentifier();
		SourceIdentifier = FUnrealObjectInputIdentifier();
	}
	SessionId = 0;
}

FUnrealObjectInputBackLinkHandle&
FUnrealObjectInputBackLinkHandle::operator=(const FUnrealObjectInputBackLinkHandle& InOther)
{
	if (InOther == *this)
		return *this;

	if (bIsInitialized)
		DeInitialize();

	if (InOther.bIsInitialized
		&& InOther.SessionId == FUnrealObjectInputManager::Get().GetSessionId())
	{
		Initialize(InOther.GetSourceIdentifier(), InOther.GetTargetIdentifier());
	}
	else
	{
		bIsInitialized = InOther.bIsInitialized;
		Identifier = InOther.GetTargetIdentifier();
		SourceIdentifier = InOther.GetSourceIdentifier();
		SessionId = InOther.SessionId;
	}

	return *this;
}


const FName FUnrealObjectInputNode::OutputChainName(TEXT("output"));


FUnrealObjectInputNode::FUnrealObjectInputNode(const FUnrealObjectInputIdentifier& InIdentifier)
	: Identifier(InIdentifier)
	, Parent()
	, bIsDirty(false)
	, ReferenceCount(0)
	, bCanBeDeleted(true)
{
	
}

FUnrealObjectInputNode::FUnrealObjectInputNode(const FUnrealObjectInputIdentifier& InIdentifier, const FUnrealObjectInputHandle& InParent, const int32 InNodeId)
	: Identifier(InIdentifier)
	, Parent(InParent)
	, bIsDirty(false)
	, ReferenceCount(0)
	, bCanBeDeleted(true)
{
	NodeId.Set(InNodeId);
}

FUnrealObjectInputNode::~FUnrealObjectInputNode()
{
	DestroyAllModifierChains();
	if (AreHAPINodesValid())
		DeleteHAPINodes();
}

bool FUnrealObjectInputNode::AreHAPINodesValid() const
{
	return NodeId.IsValid();
}

bool FUnrealObjectInputNode::DeleteHAPINodes()
{
	if (!CanBeDeleted())
		return true;

	if (!NodeId.IsValid())
		return false;

	const FUnrealObjectInputManager& Manager = FUnrealObjectInputManager::Get();
	return Manager.DeleteHAPINode(NodeId);
}

void
FUnrealObjectInputNode::GetHAPINodeIds(TArray<int32>& OutHAPINodeIds) const
{
	TArray<FUnrealObjectInputHAPINodeId> NodeIds;
	GetHAPINodeIds(NodeIds);
	OutHAPINodeIds.Empty(NodeIds.Num());
	for (const FUnrealObjectInputHAPINodeId& TheNodeId : NodeIds)
		OutHAPINodeIds.Add(TheNodeId.GetHAPINodeId());
}

void
FUnrealObjectInputNode::GetHAPINodeIds(TArray<FUnrealObjectInputHAPINodeId>& OutNodeIds) const
{
	if (!NodeId.IsValid())
		return;

	OutNodeIds.Add(NodeId);
}

bool
FUnrealObjectInputNode::AddModifierChain(const FName InChainName, const int32 InNodeIdToConnectTo)
{
	FUnrealObjectInputHAPINodeId NodeToConnectTo;
	if (!NodeToConnectTo.Set(InNodeIdToConnectTo))
		return false;
	return AddModifierChain(InChainName, NodeToConnectTo);
}

bool
FUnrealObjectInputNode::AddModifierChain(const FName InChainName, const FUnrealObjectInputHAPINodeId& InNodeIdToConnectTo)
{
	if (ModifierChains.Contains(InChainName))
		return false;
	FUnrealObjectInputModifierChain& Chain = ModifierChains.Add(InChainName);
	Chain.ConnectToNodeId = InNodeIdToConnectTo;
	return true;
}

bool
FUnrealObjectInputNode::SetModifierChainNodeToConnectTo(const FName InChainName, const int32 InNodeToConnectTo)
{
	FUnrealObjectInputHAPINodeId NodeToConnectTo;
	if (!NodeToConnectTo.Set(InNodeToConnectTo))
		return false;
	return SetModifierChainNodeToConnectTo(InChainName, NodeToConnectTo);
}

bool
FUnrealObjectInputNode::SetModifierChainNodeToConnectTo(const FName InChainName, const FUnrealObjectInputHAPINodeId& InNodeToConnectTo)
{
	FUnrealObjectInputModifierChain* Chain = ModifierChains.Find(InChainName);
	if (!Chain)
		return false;
	Chain->ConnectToNodeId = InNodeToConnectTo;
	return true;
}

int32
FUnrealObjectInputNode::GetInputHAPINodeIdOfModifierChain(const FName InChainName) const
{
	const FUnrealObjectInputHAPINodeId InputNodeId = GetInputNodeIdOfModifierChain(InChainName);
	if (!InputNodeId.IsValid())
		return -1;
	return InputNodeId.GetHAPINodeId();
}

FUnrealObjectInputHAPINodeId
FUnrealObjectInputNode::GetInputNodeIdOfModifierChain(const FName InChainName) const
{
	static const FUnrealObjectInputHAPINodeId InvalidNodeId;
	FUnrealObjectInputModifierChain const* const Chain = ModifierChains.Find(InChainName);
	if (!Chain)
		return InvalidNodeId;
	if (Chain->Modifiers.Num() <= 0)
		return InvalidNodeId;
	FUnrealObjectInputModifier const* const Modifier = Chain->Modifiers[0];
	if (!Modifier)
		return InvalidNodeId;
	return Modifier->GetInputNodeId();
}

int32
FUnrealObjectInputNode::GetOutputHAPINodeIdOfModifierChain(const FName InChainName) const
{
	const FUnrealObjectInputHAPINodeId OutputNodeId = GetOutputNodeIdOfModifierChain(InChainName);
	if (!OutputNodeId.IsValid())
		return -1;
	return OutputNodeId.GetHAPINodeId();
}

FUnrealObjectInputHAPINodeId
FUnrealObjectInputNode::GetOutputNodeIdOfModifierChain(const FName InChainName) const
{
	static const FUnrealObjectInputHAPINodeId InvalidNodeId;
	FUnrealObjectInputModifierChain const* const Chain = ModifierChains.Find(InChainName);
	if (!Chain)
		return InvalidNodeId;
	FUnrealObjectInputModifier const* const Modifier = Chain->Modifiers.Last();
	if (!Modifier)
		return InvalidNodeId;
	return Modifier->GetOutputNodeId();
}

bool
FUnrealObjectInputNode::RemoveModifierChain(const FName InChainName)
{
	FUnrealObjectInputModifierChain* Chain = ModifierChains.Find(InChainName);
	if (!Chain)
		return false;
	DestroyModifiers(InChainName);
	ModifierChains.Remove(InChainName);
	return true;
}

bool
FUnrealObjectInputNode::AddModifier(const FName InChainName, FUnrealObjectInputModifier* const InModifierToAdd)
{
	FUnrealObjectInputModifierChain* const Chain = ModifierChains.Find(InChainName);
	if (!Chain)
		return false;
	for (FUnrealObjectInputModifier const* const Modifier : Chain->Modifiers)
	{
		if (Modifier == InModifierToAdd)
			return false;
	}
	Chain->Modifiers.Emplace(InModifierToAdd);
	InModifierToAdd->OnAddedToOwner();
	return true;
}

FUnrealObjectInputModifier*
FUnrealObjectInputNode::FindFirstModifierOfType(const FName InChainName, const EUnrealObjectInputModifierType InModifierType) const
{
	FUnrealObjectInputModifierChain const* const Chain = ModifierChains.Find(InChainName);
	if (!Chain)
		return nullptr;
	FUnrealObjectInputModifier* const* const Result = Chain->Modifiers.FindByPredicate([InModifierType](FUnrealObjectInputModifier const* const InModifier)
	{
		if (!InModifier)
			return false;
		return InModifier->GetType() == InModifierType;
	});

	if (!Result)
		return nullptr;

	return *Result;
}

bool
FUnrealObjectInputNode::GetAllModifiersOfType(const FName InChainName, const EUnrealObjectInputModifierType InModifierType, TArray<FUnrealObjectInputModifier*>& OutModifiers) const
{
	FUnrealObjectInputModifierChain const* const Chain = ModifierChains.Find(InChainName);
	if (!Chain)
		return false;
	TArray<FUnrealObjectInputModifier*> FoundModifiers;
	for (FUnrealObjectInputModifier* const Modifier : Chain->Modifiers)
	{
		if (!Modifier)
			continue;
		if (Modifier->GetType() != InModifierType)
			continue;
		FoundModifiers.Emplace(Modifier);
	}

	if (FoundModifiers.Num() <= 0)
		return false;

	OutModifiers = MoveTemp(FoundModifiers);
	return true;
}

bool
FUnrealObjectInputNode::DestroyModifier(const FName InChainName, FUnrealObjectInputModifier* InModifier)
{
	if (!InModifier)
		return false;

	FUnrealObjectInputModifierChain* const Chain = ModifierChains.Find(InChainName);
	if (!Chain)
		return false;

	int32 ModifierIndex = INDEX_NONE;
	const int32 NumModifiers = Chain->Modifiers.Num();
	for (int32 Index = 0; Index < NumModifiers; ++Index)
	{
		FUnrealObjectInputModifier const* const Modifier = Chain->Modifiers[Index];
		if (!Modifier)
			continue;
		if (Modifier != InModifier)
			continue;

		ModifierIndex = Index;
		break;
	}

	if (ModifierIndex == INDEX_NONE)
		return false;

	Chain->Modifiers.RemoveAt(ModifierIndex);
	InModifier->OnRemovedFromOwner();
	delete InModifier;

	return true;
}

bool
FUnrealObjectInputNode::DestroyModifiers(const FName InChainName)
{
	FUnrealObjectInputModifierChain* const Chain = ModifierChains.Find(InChainName);
	if (!Chain)
		return false;

	while (Chain->Modifiers.Num() > 0)
	{
		static constexpr bool bAllowShrinking = false;
#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 5
		FUnrealObjectInputModifier* const Modifier = Chain->Modifiers.Pop(bAllowShrinking ? EAllowShrinking::Yes : EAllowShrinking::No);
#else
		FUnrealObjectInputModifier* const Modifier = Chain->Modifiers.Pop(bAllowShrinking);
#endif
		if (!Modifier)
			continue;
		Modifier->OnRemovedFromOwner();
		delete Modifier;
	}

	Chain->Modifiers.Empty();

	return true;
}

bool
FUnrealObjectInputNode::DestroyAllModifierChains()
{
	bool bSuccess = true;
	TArray<FName> ChainNames;
	ModifierChains.GetKeys(ChainNames);
	for (const FName& ChainName : ChainNames)
	{
		if (!DestroyModifiers(ChainName))
			bSuccess = false;
	}

	return bSuccess;
}

bool
FUnrealObjectInputNode::UpdateModifiers(const FName InChainName)
{
	FUnrealObjectInputModifierChain* const Chain = ModifierChains.Find(InChainName);
	if (!Chain)
		return false;
	
	bool bSuccess = true;
	FUnrealObjectInputHAPINodeId NodeToConnectTo = Chain->ConnectToNodeId;
	if (!NodeToConnectTo.IsValid())
		NodeToConnectTo = NodeId;
	for (FUnrealObjectInputModifier* const Modifier : Chain->Modifiers)
	{
		if (!Modifier)
			continue;
		if (!Modifier->Update(NodeToConnectTo))
		{
			bSuccess = false;
		}
		else
		{
			const FUnrealObjectInputHAPINodeId OutputNodeId = Modifier->GetOutputNodeId();
			if (OutputNodeId.IsSet())
				NodeToConnectTo = OutputNodeId;
		}
	}

	// If this is the output chain, set it its display node
	if (OutputChainName == InChainName)
	{
		const FUnrealObjectInputHAPINodeId OutputNodeId = GetOutputNodeIdOfModifierChain(OutputChainName);
		if (OutputNodeId.IsValid())
		{
			const FUnrealObjectInputManager& Manager = FUnrealObjectInputManager::Get();
			Manager.SetHAPINodeDisplay(OutputNodeId, true);
		}
	}
	
	return bSuccess;
}

bool
FUnrealObjectInputNode::UpdateAllModifierChains()
{
	bool bSuccess = true;
	TArray<FName> ChainNames;
	ModifierChains.GetKeys(ChainNames);
	for (const FName& ChainName : ChainNames)
	{
		if (!UpdateModifiers(ChainName))
			bSuccess = false;
	}

	

	return bSuccess;
}

bool
FUnrealObjectInputNode::AddRef() const
{
	if (!IsRefCounted())
		return false;
	
	FPlatformAtomics::InterlockedIncrement(&ReferenceCount);
	return true;
}

bool
FUnrealObjectInputNode::RemoveRef() const
{
	if (!IsRefCounted())
		return false;

#if DO_GUARD_SLOW
	if (ReferenceCount == 0)
	{
		check(ReferenceCount != 0 && TEXT("Trying to RemoveRef when ReferenceCount is 0."));
	}
#endif

	FPlatformAtomics::InterlockedDecrement(&ReferenceCount);
	return true;
}

FUnrealObjectInputContainerNode::FUnrealObjectInputContainerNode(const FUnrealObjectInputIdentifier& InIdentifier)
	: FUnrealObjectInputNode(InIdentifier)
{
	
}

FUnrealObjectInputContainerNode::FUnrealObjectInputContainerNode(const FUnrealObjectInputIdentifier& InIdentifier, const FUnrealObjectInputHandle& InParent, const int32 InNodeId)
	: FUnrealObjectInputNode(InIdentifier, InParent, InNodeId)
{
	
}


FUnrealObjectInputLeafNode::FUnrealObjectInputLeafNode(const FUnrealObjectInputIdentifier& InIdentifier)
	: FUnrealObjectInputNode(InIdentifier)
{
	
}

FUnrealObjectInputLeafNode::FUnrealObjectInputLeafNode(const FUnrealObjectInputIdentifier& InIdentifier, const FUnrealObjectInputHandle& InParent, const int32 InObjectNodeId, const int32 InNodeId)
	: FUnrealObjectInputNode(InIdentifier, InParent, InNodeId)
{
	ObjectNodeId.Set(InObjectNodeId);
}

FUnrealObjectInputLeafNode::~FUnrealObjectInputLeafNode()
{
	if (AreHAPINodesValid())
		DeleteHAPINodes();
}

bool
FUnrealObjectInputLeafNode::AreHAPINodesValid() const
{
	if (!ObjectNodeId.IsValid())
		return false;

	if (!FUnrealObjectInputNode::AreHAPINodesValid())
		return false;

	return true;
}

bool FUnrealObjectInputLeafNode::DeleteHAPINodes()
{
	// If the node cant be deleted, return true
	if (!CanBeDeleted())
		return true;

	if (!FUnrealObjectInputNode::DeleteHAPINodes())
		return false;
	
	if (!ObjectNodeId.IsValid())
		return false;

	const FUnrealObjectInputManager& Manager = FUnrealObjectInputManager::Get();
	return Manager.DeleteHAPINode(ObjectNodeId);
}

void
FUnrealObjectInputLeafNode::GetHAPINodeIds(TArray<FUnrealObjectInputHAPINodeId>& OutNodeIds) const
{
	FUnrealObjectInputNode::GetHAPINodeIds(OutNodeIds);

	if (!ObjectNodeId.IsValid())
		return;

	OutNodeIds.Add(ObjectNodeId);
}

FUnrealObjectInputReferenceNode::FUnrealObjectInputReferenceNode(const FUnrealObjectInputIdentifier& InIdentifier)
	: FUnrealObjectInputLeafNode(InIdentifier)
{
	
}

FUnrealObjectInputReferenceNode::FUnrealObjectInputReferenceNode(
		const FUnrealObjectInputIdentifier& InIdentifier,
		const FUnrealObjectInputHandle& InParent,
		const int32 InObjectNodeId,
		const int32 InNodeId,
		const int32 InReferencesConnectToNodeId)
	: FUnrealObjectInputLeafNode(InIdentifier, InParent, InObjectNodeId, InNodeId)
{
	SetReferencesConnectToNodeId(InReferencesConnectToNodeId);
}

FUnrealObjectInputReferenceNode::FUnrealObjectInputReferenceNode(
		const FUnrealObjectInputIdentifier& InIdentifier,
		const FUnrealObjectInputHandle& InParent,
		const int32 InObjectNodeId,
		const int32 InNodeId,
		const TSet<FUnrealObjectInputHandle>& InReferencedNodes,
		const int32 InReferencesConnectToNodeId)
	: FUnrealObjectInputReferenceNode(InIdentifier, InParent, InObjectNodeId, InNodeId, InReferencesConnectToNodeId)
{
	SetReferencedNodes(InReferencedNodes);
}

bool FUnrealObjectInputReferenceNode::AddReferencedNode(const FUnrealObjectInputHandle& InHandle)
{
	bool bAlreadySet = false;
	ReferencedNodes.Add(
		FUnrealObjectInputBackLinkHandle(GetIdentifier(), InHandle.GetIdentifier()),
		&bAlreadySet);

	return !bAlreadySet;
}

void FUnrealObjectInputReferenceNode::SetReferencedNodes(const TSet<FUnrealObjectInputHandle>& InReferencedNodes)
{
	ReferencedNodes.Empty(InReferencedNodes.Num());
	const FUnrealObjectInputIdentifier& MyIdentifier = GetIdentifier();
	for (const FUnrealObjectInputHandle& Handle : InReferencedNodes)
	{
		ReferencedNodes.Add(FUnrealObjectInputBackLinkHandle(MyIdentifier, Handle.GetIdentifier()));
	}
}

void FUnrealObjectInputReferenceNode::GetReferencedNodes(TSet<FUnrealObjectInputHandle>& OutReferencedNodes) const
{
	OutReferencedNodes.Empty(ReferencedNodes.Num());
	for (const FUnrealObjectInputBackLinkHandle& Handle : ReferencedNodes)
	{
		OutReferencedNodes.Add(Handle);
	}
}

bool FUnrealObjectInputReferenceNode::AreReferencedHAPINodesValid() const
{
	if (ReferencedNodes.IsEmpty())
		return true;

	FUnrealObjectInputManager& Manager = FUnrealObjectInputManager::Get();

	for (const FUnrealObjectInputHandle& Handle : ReferencedNodes)
	{
		if (!Manager.AreHAPINodesValid(Handle.GetIdentifier()))
			return false;
	}

	return true;
}


// Marks this and its referenced nodes as dirty. See IsDirty().
void FUnrealObjectInputReferenceNode::MarkAsDirty(const bool bInAlsoDirtyReferencedNodes)
{
	MarkAsDirty();
	
	if (!bInAlsoDirtyReferencedNodes || ReferencedNodes.IsEmpty())
		return;

	FUnrealObjectInputManager& Manager = FUnrealObjectInputManager::Get();

	for (const FUnrealObjectInputHandle& Handle : ReferencedNodes)
	{
		Manager.MarkAsDirty(Handle.GetIdentifier(), bInAlsoDirtyReferencedNodes);
	}
}


void
FUnrealObjectInputReferenceNode::SetReferencesConnectToNodeId(const int32 InReferencesConnectToNodeId)
{
	if (InReferencesConnectToNodeId < 0)
	{
		ReferencesConnectToNodeId.Reset();
	}
	else
	{
		FUnrealObjectInputHAPINodeId ConnectToNodeId;
		ConnectToNodeId.Set(InReferencesConnectToNodeId);
		ReferencesConnectToNodeId = ConnectToNodeId;
	}
}


bool
FUnrealObjectInputModifier::DestroyHAPINodes()
{
	const FUnrealObjectInputManager& Manager = FUnrealObjectInputManager::Get();

	bool bSuccess = true;
	for (FUnrealObjectInputHAPINodeId NodeId : HAPINodeIds)
	{
		if (!NodeId.IsValid())
			continue;
		// TODO: can we ensure that node input and output nodes are linked after deleting node?
		if (!Manager.DeleteHAPINode(NodeId))
			bSuccess = false;
	}
	HAPINodeIds.Empty();

	return bSuccess;
}

FUnrealObjectInputUpdateScope::FUnrealObjectInputUpdateScope()
{
	FUnrealObjectInputManager& Manager = FUnrealObjectInputManager::Get();
	OnCreatedHandle = Manager.GetOnNodeAddedDelegate().AddRaw(this, &FUnrealObjectInputUpdateScope::OnNodeCreatedOrUpdated);
	OnUpdatedHandle = Manager.GetOnNodeUpdatedDelegate().AddRaw(this, &FUnrealObjectInputUpdateScope::OnNodeCreatedOrUpdated);
	OnDestroyedHandle = Manager.GetOnNodeDeletedDelegate().AddRaw(this, &FUnrealObjectInputUpdateScope::OnNodeDestroyed);
}

FUnrealObjectInputUpdateScope::~FUnrealObjectInputUpdateScope()
{
	FUnrealObjectInputManager& Manager = FUnrealObjectInputManager::Get();
	if (OnDestroyedHandle.IsValid())
		Manager.GetOnNodeDeletedDelegate().Remove(OnDestroyedHandle);
	if (OnUpdatedHandle.IsValid())
		Manager.GetOnNodeUpdatedDelegate().Remove(OnUpdatedHandle);
	if (OnCreatedHandle.IsValid())
		Manager.GetOnNodeAddedDelegate().Remove(OnCreatedHandle);
}

void FUnrealObjectInputUpdateScope::OnNodeCreatedOrUpdated(const FUnrealObjectInputIdentifier& InIdentifier)
{
	NodesDestroyed.Remove(InIdentifier);
	NodesCreatedOrUpdated.Add(InIdentifier);
}

void FUnrealObjectInputUpdateScope::OnNodeDestroyed(const FUnrealObjectInputIdentifier& InIdentifier)
{
	NodesCreatedOrUpdated.Remove(InIdentifier);
	NodesDestroyed.Add(InIdentifier);
}
