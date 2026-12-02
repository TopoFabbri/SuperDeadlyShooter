// Copyright Epic Games, Inc. All Rights Reserved.

#include "Tools/SDSBuildAnimBlueprintCommandlet.h"

#if WITH_EDITOR
#include "AnimGraphNode_BlendSpacePlayer.h"
#include "AnimGraphNode_LayeredBoneBlend.h"
#include "AnimGraphNode_Root.h"
#include "AnimGraphNode_SaveCachedPose.h"
#include "AnimGraphNode_Slot.h"
#include "AnimGraphNode_UseCachedPose.h"
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimSequence.h"
#include "Animation/BlendSpace1D.h"
#include "Animation/Skeleton.h"
#include "AnimationGraph.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Character/SDSCharacterAnimInstance.h"
#include "EdGraph/EdGraphPin.h"
#include "Factories/AnimBlueprintFactory.h"
#include "K2Node_VariableGet.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"
#endif

USDSBuildAnimBlueprintCommandlet::USDSBuildAnimBlueprintCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
	ShowErrorCount = true;
}

#if WITH_EDITOR
namespace SDSAnimBlueprintBuilder
{
	static bool SaveAssetPackage(UObject* Asset)
	{
		if (!Asset)
		{
			return false;
		}
		UPackage* Package = Asset->GetOutermost();
		Package->MarkPackageDirty();
		const FString Filename = FPackageName::LongPackageNameToFilename(
			Package->GetName(), FPackageName::GetAssetPackageExtension());

		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
		return UPackage::SavePackage(Package, Asset, *Filename, SaveArgs);
	}

	static UEdGraphPin* FindPinByDirectionAndName(UEdGraphNode* Node, EEdGraphPinDirection Dir, const FName& PinName)
	{
		if (!Node)
		{
			return nullptr;
		}
		for (UEdGraphPin* Pin : Node->Pins)
		{
			if (Pin && Pin->Direction == Dir && Pin->PinName == PinName)
			{
				return Pin;
			}
		}
		return nullptr;
	}
}
#endif

int32 USDSBuildAnimBlueprintCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
	const TCHAR* SkeletonPath = TEXT("/Game/Art/Characters/SK_Hero_Bob_Skeleton.SK_Hero_Bob_Skeleton");
	USkeleton* Skeleton = LoadObject<USkeleton>(nullptr, SkeletonPath);
	if (!Skeleton)
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to load Skeleton: %s"), SkeletonPath);
		return 1;
	}

	UAnimSequence* IdleSeq = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Art/Characters/Animations/A_Idle.A_Idle"));
	UAnimSequence* WalkSeq = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Art/Characters/Animations/A_Walk.A_Walk"));
	UAnimSequence* RunSeq = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Art/Characters/Animations/A_Run.A_Run"));
	if (!IdleSeq || !WalkSeq || !RunSeq)
	{
		UE_LOG(LogTemp, Error, TEXT("Missing locomotion AnimSequences (A_Idle/A_Walk/A_Run) in /Game/Art/Characters/Animations/"));
		return 1;
	}

	// 1. Create or update BS_SDS_Locomotion (1D BlendSpace)
	const FString BSPackageName = TEXT("/Game/Art/Characters/Animations/BS_SDS_Locomotion");
	UPackage* BSPackage = CreatePackage(*BSPackageName);
	UBlendSpace1D* LocomotionBS = FindObject<UBlendSpace1D>(BSPackage, TEXT("BS_SDS_Locomotion"));
	if (!LocomotionBS)
	{
		LocomotionBS = NewObject<UBlendSpace1D>(BSPackage, TEXT("BS_SDS_Locomotion"), RF_Public | RF_Standalone);
		FAssetRegistryModule::AssetCreated(LocomotionBS);
	}

	LocomotionBS->Modify();
	LocomotionBS->SetSkeleton(Skeleton);
	FBlendParameter& SpeedParam = const_cast<FBlendParameter&>(LocomotionBS->GetBlendParameter(0));
	SpeedParam.DisplayName = TEXT("Speed");
	SpeedParam.Min = 0.0f;
	SpeedParam.Max = 600.0f;
	SpeedParam.GridNum = 4;

	// Clear existing samples if re-running
	while (LocomotionBS->GetNumberOfBlendSamples() > 0)
	{
		LocomotionBS->DeleteSample(0);
	}
	LocomotionBS->AddSample(IdleSeq, FVector(0.0f, 0.0f, 0.0f));
	LocomotionBS->AddSample(WalkSeq, FVector(250.0f, 0.0f, 0.0f));
	LocomotionBS->AddSample(RunSeq, FVector(550.0f, 0.0f, 0.0f));
	LocomotionBS->ValidateSampleData();
	LocomotionBS->ResampleData();

	if (!SDSAnimBlueprintBuilder::SaveAssetPackage(LocomotionBS))
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to save BS_SDS_Locomotion"));
		return 1;
	}

	// 2. Create or update ABP_SDS_Character
	const FString ABPPackageName = TEXT("/Game/Art/Characters/Animations/ABP_SDS_Character");
	UPackage* ABPPackage = CreatePackage(*ABPPackageName);
	UAnimBlueprint* AnimBP = LoadObject<UAnimBlueprint>(ABPPackage, TEXT("ABP_SDS_Character"));
	if (!AnimBP)
	{
		UAnimBlueprintFactory* Factory = NewObject<UAnimBlueprintFactory>();
		Factory->BlueprintType = BPTYPE_Normal;
		Factory->ParentClass = USDSCharacterAnimInstance::StaticClass();
		Factory->TargetSkeleton = Skeleton;
		AnimBP = Cast<UAnimBlueprint>(Factory->FactoryCreateNew(
			UAnimBlueprint::StaticClass(), ABPPackage, TEXT("ABP_SDS_Character"),
			RF_Public | RF_Standalone, nullptr, GWarn));
		if (AnimBP)
		{
			FAssetRegistryModule::AssetCreated(AnimBP);
		}
	}

	if (!AnimBP)
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to create ABP_SDS_Character"));
		return 1;
	}

	AnimBP->Modify();
	AnimBP->ParentClass = USDSCharacterAnimInstance::StaticClass();
	AnimBP->TargetSkeleton = Skeleton;

	UAnimationGraph* AnimGraph = nullptr;
	for (UEdGraph* Graph : AnimBP->FunctionGraphs)
	{
		if (UAnimationGraph* Casted = Cast<UAnimationGraph>(Graph))
		{
			AnimGraph = Casted;
			break;
		}
	}

	if (!AnimGraph)
	{
		UE_LOG(LogTemp, Error, TEXT("AnimGraph not found in ABP_SDS_Character"));
		return 1;
	}

	UAnimGraphNode_Root* RootNode = nullptr;
	TArray<UEdGraphNode*> NodesToRemove;
	for (UEdGraphNode* Node : AnimGraph->Nodes)
	{
		if (UAnimGraphNode_Root* CandidateRoot = Cast<UAnimGraphNode_Root>(Node))
		{
			RootNode = CandidateRoot;
		}
		else if (Node)
		{
			NodesToRemove.Add(Node);
		}
	}
	for (UEdGraphNode* OldNode : NodesToRemove)
	{
		AnimGraph->RemoveNode(OldNode);
	}

	if (!RootNode)
	{
		UE_LOG(LogTemp, Error, TEXT("AnimGraph RootNode not found"));
		return 1;
	}

	// Create BlendSpacePlayer
	FGraphNodeCreator<UAnimGraphNode_BlendSpacePlayer> BSCreator(*AnimGraph);
	UAnimGraphNode_BlendSpacePlayer* BSNode = BSCreator.CreateNode();
	BSNode->Node.SetBlendSpace(LocomotionBS);
	BSNode->NodePosX = -900;
	BSNode->NodePosY = 0;
	BSCreator.Finalize();

	// Create Speed VariableGet
	FGraphNodeCreator<UK2Node_VariableGet> SpeedCreator(*AnimGraph);
	UK2Node_VariableGet* SpeedNode = SpeedCreator.CreateNode();
	SpeedNode->VariableReference.SetSelfMember(GET_MEMBER_NAME_CHECKED(USDSCharacterAnimInstance, Speed));
	SpeedNode->NodePosX = -1150;
	SpeedNode->NodePosY = 60;
	SpeedCreator.Finalize();

	// Wire Speed -> BlendSpacePlayer.X
	UEdGraphPin* SpeedOutPin = SpeedNode->GetValuePin();
	UEdGraphPin* BSXPin = SDSAnimBlueprintBuilder::FindPinByDirectionAndName(BSNode, EGPD_Input, TEXT("X"));
	if (!SpeedOutPin || !BSXPin)
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to find SpeedOutPin or BSXPin"));
		return 1;
	}
	SpeedOutPin->MakeLinkTo(BSXPin);

	// SaveCachedPose("LocomotionPose")
	FGraphNodeCreator<UAnimGraphNode_SaveCachedPose> SaveCreator(*AnimGraph);
	UAnimGraphNode_SaveCachedPose* SaveNode = SaveCreator.CreateNode();
	SaveNode->CacheName = TEXT("LocomotionPose");
	SaveNode->NodePosX = -600;
	SaveNode->NodePosY = 0;
	SaveCreator.Finalize();

	UEdGraphPin* BSPoseOut = SDSAnimBlueprintBuilder::FindPinByDirectionAndName(BSNode, EGPD_Output, TEXT("Pose"));
	UEdGraphPin* SavePoseIn = SDSAnimBlueprintBuilder::FindPinByDirectionAndName(SaveNode, EGPD_Input, TEXT("Pose"));
	if (!BSPoseOut || !SavePoseIn)
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to wire BlendSpacePlayer -> SaveCachedPose"));
		return 1;
	}
	BSPoseOut->MakeLinkTo(SavePoseIn);

	// UseCachedPose (Base)
	FGraphNodeCreator<UAnimGraphNode_UseCachedPose> UseBaseCreator(*AnimGraph);
	UAnimGraphNode_UseCachedPose* UseBaseNode = UseBaseCreator.CreateNode();
	UseBaseNode->SaveCachedPoseNode = SaveNode;
	UseBaseNode->NodePosX = -450;
	UseBaseNode->NodePosY = -120;
	UseBaseCreator.Finalize();
	UseBaseNode->ReconstructNode();

	// UseCachedPose (UpperBody)
	FGraphNodeCreator<UAnimGraphNode_UseCachedPose> UseUpperCreator(*AnimGraph);
	UAnimGraphNode_UseCachedPose* UseUpperNode = UseUpperCreator.CreateNode();
	UseUpperNode->SaveCachedPoseNode = SaveNode;
	UseUpperNode->NodePosX = -650;
	UseUpperNode->NodePosY = 180;
	UseUpperCreator.Finalize();
	UseUpperNode->ReconstructNode();

	// Slot 'UpperBody'
	FGraphNodeCreator<UAnimGraphNode_Slot> UpperSlotCreator(*AnimGraph);
	UAnimGraphNode_Slot* UpperSlotNode = UpperSlotCreator.CreateNode();
	UpperSlotNode->Node.SlotName = TEXT("UpperBody");
	UpperSlotNode->NodePosX = -400;
	UpperSlotNode->NodePosY = 180;
	UpperSlotCreator.Finalize();

	UEdGraphPin* UseUpperOut = SDSAnimBlueprintBuilder::FindPinByDirectionAndName(UseUpperNode, EGPD_Output, TEXT("Pose"));
	UEdGraphPin* UpperSlotIn = SDSAnimBlueprintBuilder::FindPinByDirectionAndName(UpperSlotNode, EGPD_Input, TEXT("Source"));
	if (!UseUpperOut || !UpperSlotIn)
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to wire UseCachedPose -> UpperBody Slot"));
		return 1;
	}
	UseUpperOut->MakeLinkTo(UpperSlotIn);

	// LayeredBoneBlend (spine_01)
	FGraphNodeCreator<UAnimGraphNode_LayeredBoneBlend> LayeredCreator(*AnimGraph);
	UAnimGraphNode_LayeredBoneBlend* LayeredNode = LayeredCreator.CreateNode();
	LayeredNode->Node.LayerSetup.SetNum(1);
	FBranchFilter SpineFilter;
	SpineFilter.BoneName = TEXT("spine_01");
	SpineFilter.BlendDepth = 0;
	LayeredNode->Node.LayerSetup[0].BranchFilters.Add(SpineFilter);
	LayeredNode->NodePosX = -150;
	LayeredNode->NodePosY = 0;
	LayeredCreator.Finalize();

	UEdGraphPin* UseBaseOut = SDSAnimBlueprintBuilder::FindPinByDirectionAndName(UseBaseNode, EGPD_Output, TEXT("Pose"));
	UEdGraphPin* LayeredBaseIn = SDSAnimBlueprintBuilder::FindPinByDirectionAndName(LayeredNode, EGPD_Input, TEXT("BasePose"));
	UEdGraphPin* UpperSlotOut = SDSAnimBlueprintBuilder::FindPinByDirectionAndName(UpperSlotNode, EGPD_Output, TEXT("Pose"));
	UEdGraphPin* LayeredBlend0In = SDSAnimBlueprintBuilder::FindPinByDirectionAndName(LayeredNode, EGPD_Input, TEXT("BlendPoses_0"));
	if (!UseBaseOut || !LayeredBaseIn || !UpperSlotOut || !LayeredBlend0In)
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to wire LayeredBoneBlend pins"));
		return 1;
	}
	UseBaseOut->MakeLinkTo(LayeredBaseIn);
	UpperSlotOut->MakeLinkTo(LayeredBlend0In);

	// Slot 'DefaultSlot' (for full-body HitReact / Death)
	FGraphNodeCreator<UAnimGraphNode_Slot> DefaultSlotCreator(*AnimGraph);
	UAnimGraphNode_Slot* DefaultSlotNode = DefaultSlotCreator.CreateNode();
	DefaultSlotNode->Node.SlotName = TEXT("DefaultSlot");
	DefaultSlotNode->NodePosX = 150;
	DefaultSlotNode->NodePosY = 0;
	DefaultSlotCreator.Finalize();

	UEdGraphPin* LayeredOut = SDSAnimBlueprintBuilder::FindPinByDirectionAndName(LayeredNode, EGPD_Output, TEXT("Pose"));
	UEdGraphPin* DefaultSlotIn = SDSAnimBlueprintBuilder::FindPinByDirectionAndName(DefaultSlotNode, EGPD_Input, TEXT("Source"));
	UEdGraphPin* DefaultSlotOut = SDSAnimBlueprintBuilder::FindPinByDirectionAndName(DefaultSlotNode, EGPD_Output, TEXT("Pose"));
	UEdGraphPin* RootResultIn = SDSAnimBlueprintBuilder::FindPinByDirectionAndName(RootNode, EGPD_Input, TEXT("Result"));
	if (!LayeredOut || !DefaultSlotIn || !DefaultSlotOut || !RootResultIn)
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to wire DefaultSlot -> Root"));
		return 1;
	}
	LayeredOut->MakeLinkTo(DefaultSlotIn);
	DefaultSlotOut->MakeLinkTo(RootResultIn);

	RootNode->NodePosX = 420;
	RootNode->NodePosY = 0;

	FKismetEditorUtilities::CompileBlueprint(AnimBP);
	if (AnimBP->Status == BS_Error)
	{
		UE_LOG(LogTemp, Error, TEXT("ABP_SDS_Character failed to compile (BS_Error)"));
		return 1;
	}

	if (!SDSAnimBlueprintBuilder::SaveAssetPackage(AnimBP))
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to save ABP_SDS_Character"));
		return 1;
	}

	UE_LOG(LogTemp, Display, TEXT("BUILD_ABP_OK: Created/compiled BS_SDS_Locomotion + ABP_SDS_Character"));
	return 0;
#else
	return 0;
#endif
}
