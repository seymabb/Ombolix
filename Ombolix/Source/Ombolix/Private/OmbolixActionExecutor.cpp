#include "OmbolixActionExecutor.h"
#include "Ombolix.h"
#include "OmbolixLevelAuditor.h"
#include "Components/LightComponent.h"
#include "Editor.h"
#include "Engine/PointLight.h"
#include "Engine/Selection.h"
#include "Engine/SpotLight.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/Volume.h"
#include "GameFramework/WorldSettings.h"
#include "ScopedTransaction.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace
{
	FString SerializeJsonObject(const TSharedRef<FJsonObject>& Obj)
	{
		FString Output;
		TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Output);
		FJsonSerializer::Serialize(Obj, Writer);
		return Output;
	}

	bool HasNonNullField(const TSharedPtr<FJsonObject>& Obj, const FString& FieldName)
	{
		return Obj.IsValid() && Obj->HasField(FieldName) && !Obj->HasTypedField<EJson::Null>(FieldName);
	}

	bool TryParseVectorField(const TSharedPtr<FJsonObject>& Obj, const FString& FieldName, FVector& OutVec)
	{
		if (!Obj.IsValid() || !Obj->HasField(FieldName))
		{
			return false;
		}

		const TSharedPtr<FJsonObject>* VecObjPtr = nullptr;
		if (Obj->TryGetObjectField(FieldName, VecObjPtr) && VecObjPtr && VecObjPtr->IsValid())
		{
			double X = 0.0, Y = 0.0, Z = 0.0;
			if ((*VecObjPtr)->TryGetNumberField(TEXT("x"), X) &&
				(*VecObjPtr)->TryGetNumberField(TEXT("y"), Y) &&
				(*VecObjPtr)->TryGetNumberField(TEXT("z"), Z) &&
				FMath::IsFinite(X) && FMath::IsFinite(Y) && FMath::IsFinite(Z))
			{
				OutVec = FVector(X, Y, Z);
				return true;
			}
			return false;
		}

		const TArray<TSharedPtr<FJsonValue>>* ArrPtr = nullptr;
		if (Obj->TryGetArrayField(FieldName, ArrPtr) && ArrPtr && ArrPtr->Num() == 3)
		{
			double X = 0.0, Y = 0.0, Z = 0.0;
			if ((*ArrPtr)[0].IsValid() && (*ArrPtr)[0]->TryGetNumber(X) &&
				(*ArrPtr)[1].IsValid() && (*ArrPtr)[1]->TryGetNumber(Y) &&
				(*ArrPtr)[2].IsValid() && (*ArrPtr)[2]->TryGetNumber(Z) &&
				FMath::IsFinite(X) && FMath::IsFinite(Y) && FMath::IsFinite(Z))
			{
				OutVec = FVector(X, Y, Z);
				return true;
			}
		}

		return false;
	}

	bool TryParseColorField(const TSharedPtr<FJsonObject>& Obj, const FString& FieldName, FLinearColor& OutColor)
	{
		if (!HasNonNullField(Obj, FieldName))
		{
			return false;
		}

		const TSharedPtr<FJsonObject>* ColorObjPtr = nullptr;
		if (Obj->TryGetObjectField(FieldName, ColorObjPtr) && ColorObjPtr && ColorObjPtr->IsValid())
		{
			double R = 0.0, G = 0.0, B = 0.0;
			if ((*ColorObjPtr)->TryGetNumberField(TEXT("r"), R) &&
				(*ColorObjPtr)->TryGetNumberField(TEXT("g"), G) &&
				(*ColorObjPtr)->TryGetNumberField(TEXT("b"), B) &&
				FMath::IsFinite(R) && FMath::IsFinite(G) && FMath::IsFinite(B))
			{
				if (R < 0.0 || G < 0.0 || B < 0.0 || R > 255.0 || G > 255.0 || B > 255.0)
				{
					return false;
				}
				if (R > 1.0 || G > 1.0 || B > 1.0)
				{
					R /= 255.0;
					G /= 255.0;
					B /= 255.0;
				}
				OutColor = FLinearColor(static_cast<float>(R), static_cast<float>(G), static_cast<float>(B), 1.0f);
				return true;
			}
		}

		return false;
	}

	TSharedRef<FJsonObject> MakeVectorJson(const FVector& Vec)
	{
		TSharedRef<FJsonObject> Obj = MakeShared<FJsonObject>();
		Obj->SetNumberField(TEXT("x"), Vec.X);
		Obj->SetNumberField(TEXT("y"), Vec.Y);
		Obj->SetNumberField(TEXT("z"), Vec.Z);
		return Obj;
	}

	TArray<AActor*> CollectSelectedActors()
	{
		TArray<AActor*> SelectedActors;
		if (GEditor && GEditor->GetSelectedActors())
		{
			for (FSelectionIterator It(*GEditor->GetSelectedActors()); It; ++It)
			{
				if (AActor* Actor = Cast<AActor>(*It))
				{
					if (IsValid(Actor))
					{
						SelectedActors.Add(Actor);
					}
				}
			}
		}
		return SelectedActors;
	}
}

FOmbolixActionResult FOmbolixActionExecutor::ExecuteActionJson(const FString& ActionJson)
{
	FOmbolixActionResult Result;

	if (!IsInGameThread())
	{
		Result.Message = TEXT("Aksiyon yalnizca GameThread uzerinde calistirilabilir.");
		UE_LOG(LogOmbolix, Error, TEXT("ExecuteActionJson rejected: not on GameThread."));
		return Result;
	}

	if (ActionJson.TrimStartAndEnd().IsEmpty())
	{
		Result.Message = TEXT("Bos aksiyon JSON verisi reddedildi.");
		UE_LOG(LogOmbolix, Warning, TEXT("ExecuteActionJson rejected: empty JSON."));
		return Result;
	}

	TSharedPtr<FJsonObject> RootObj;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ActionJson);
	if (!FJsonSerializer::Deserialize(Reader, RootObj) || !RootObj.IsValid())
	{
		Result.Message = TEXT("Gecersiz JSON formati.");
		UE_LOG(LogOmbolix, Warning, TEXT("ExecuteActionJson rejected: invalid JSON."));
		return Result;
	}

	FString ActionName;
	if (!RootObj->TryGetStringField(TEXT("action"), ActionName) || ActionName.TrimStartAndEnd().IsEmpty())
	{
		Result.Message = TEXT("Eksik veya gecersiz 'action' alani.");
		UE_LOG(LogOmbolix, Warning, TEXT("ExecuteActionJson rejected: missing 'action' field."));
		return Result;
	}

	ActionName.TrimStartAndEndInline();

	TSharedPtr<FJsonObject> ParamsObj = RootObj;
	const TSharedPtr<FJsonObject>* NestedParams = nullptr;
	if (RootObj->TryGetObjectField(TEXT("params"), NestedParams) && NestedParams && NestedParams->IsValid())
	{
		ParamsObj = *NestedParams;
	}

	if (ActionName.Equals(TEXT("get_scene_summary"), ESearchCase::IgnoreCase))
	{
		return GetSceneSummary();
	}

	if (ActionName.Equals(TEXT("spawn_actor"), ESearchCase::IgnoreCase))
	{
		FString ActorType;
		if (!ParamsObj->TryGetStringField(TEXT("type"), ActorType) || ActorType.TrimStartAndEnd().IsEmpty())
		{
			Result.Message = TEXT("spawn_actor icin 'type' alani zorunludur (PointLight, SpotLight, EmptyActor).");
			UE_LOG(LogOmbolix, Warning, TEXT("spawn_actor rejected: missing 'type'."));
			return Result;
		}

		FString Label;
		ParamsObj->TryGetStringField(TEXT("label"), Label);

		FVector Location = FVector::ZeroVector;
		if (HasNonNullField(ParamsObj, TEXT("location")))
		{
			if (!TryParseVectorField(ParamsObj, TEXT("location"), Location))
			{
				Result.Message = TEXT("spawn_actor icin 'location' gecersiz (x,y,z sayisal olmali).");
				UE_LOG(LogOmbolix, Warning, TEXT("spawn_actor rejected: invalid 'location'."));
				return Result;
			}
		}

		return SpawnActor(ActorType.TrimStartAndEnd(), Label.TrimStartAndEnd(), Location);
	}

	if (ActionName.Equals(TEXT("transform_selected_actors"), ESearchCase::IgnoreCase))
	{
		const bool bHasDeltaField = HasNonNullField(ParamsObj, TEXT("delta_location"));
		const bool bHasScaleField = HasNonNullField(ParamsObj, TEXT("scale"));

		if (!bHasDeltaField && !bHasScaleField)
		{
			Result.Message = TEXT("transform_selected_actors icin 'delta_location' veya 'scale' alanlarindan en az biri zorunludur.");
			UE_LOG(LogOmbolix, Warning, TEXT("transform_selected_actors rejected: neither delta_location nor scale provided."));
			return Result;
		}

		FVector DeltaLocation = FVector::ZeroVector;
		if (bHasDeltaField && !TryParseVectorField(ParamsObj, TEXT("delta_location"), DeltaLocation))
		{
			Result.Message = TEXT("transform_selected_actors icin 'delta_location' gecersiz.");
			UE_LOG(LogOmbolix, Warning, TEXT("transform_selected_actors rejected: invalid delta_location."));
			return Result;
		}

		FVector NewScale = FVector::OneVector;
		if (bHasScaleField)
		{
			if (!TryParseVectorField(ParamsObj, TEXT("scale"), NewScale) ||
				NewScale.X <= 0.0 || NewScale.Y <= 0.0 || NewScale.Z <= 0.0)
			{
				Result.Message = TEXT("transform_selected_actors icin 'scale' gecersiz (tum eksenler > 0 olmali).");
				UE_LOG(LogOmbolix, Warning, TEXT("transform_selected_actors rejected: invalid scale."));
				return Result;
			}
		}

		return TransformSelectedActors(DeltaLocation, bHasDeltaField, NewScale, bHasScaleField);
	}

	if (ActionName.Equals(TEXT("set_light_properties"), ESearchCase::IgnoreCase))
	{
		FString ActorLabel;
		if (HasNonNullField(ParamsObj, TEXT("actor_label")))
		{
			ParamsObj->TryGetStringField(TEXT("actor_label"), ActorLabel);
			ActorLabel.TrimStartAndEndInline();
		}

		const bool bHasIntensity = HasNonNullField(ParamsObj, TEXT("intensity"));
		const bool bHasColor = HasNonNullField(ParamsObj, TEXT("color"));
		const bool bHasTemperature = HasNonNullField(ParamsObj, TEXT("temperature"));

		if (!bHasIntensity && !bHasColor && !bHasTemperature)
		{
			Result.Message = TEXT("set_light_properties icin intensity, color veya temperature alanlarindan en az biri zorunludur.");
			UE_LOG(LogOmbolix, Warning, TEXT("set_light_properties rejected: no property provided."));
			return Result;
		}

		float Intensity = 0.0f;
		if (bHasIntensity)
		{
			double RawIntensity = -1.0;
			if (!ParamsObj->TryGetNumberField(TEXT("intensity"), RawIntensity) || !FMath::IsFinite(RawIntensity) || RawIntensity < 0.0)
			{
				Result.Message = TEXT("set_light_properties icin 'intensity' gecersiz (>= 0 sonlu sayi olmali).");
				UE_LOG(LogOmbolix, Warning, TEXT("set_light_properties rejected: invalid intensity."));
				return Result;
			}
			Intensity = static_cast<float>(RawIntensity);
		}

		FLinearColor Color = FLinearColor::White;
		if (bHasColor && !TryParseColorField(ParamsObj, TEXT("color"), Color))
		{
			Result.Message = TEXT("set_light_properties icin 'color' gecersiz ({r,g,b} 0..1 veya 0..255 olmali).");
			UE_LOG(LogOmbolix, Warning, TEXT("set_light_properties rejected: invalid color."));
			return Result;
		}

		float Temperature = 6500.0f;
		if (bHasTemperature)
		{
			double RawTemp = 0.0;
			if (!ParamsObj->TryGetNumberField(TEXT("temperature"), RawTemp) || !FMath::IsFinite(RawTemp) || RawTemp < 1700.0 || RawTemp > 12000.0)
			{
				Result.Message = TEXT("set_light_properties icin 'temperature' gecersiz (1700..12000 K araliginda olmali).");
				UE_LOG(LogOmbolix, Warning, TEXT("set_light_properties rejected: invalid temperature."));
				return Result;
			}
			Temperature = static_cast<float>(RawTemp);
		}

		return SetLightProperties(ActorLabel, bHasIntensity, Intensity, bHasColor, Color, bHasTemperature, Temperature);
	}

	if (ActionName.Equals(TEXT("rename_selected_actors"), ESearchCase::IgnoreCase))
	{
		FString Prefix;
		if (!HasNonNullField(ParamsObj, TEXT("prefix")) || !ParamsObj->TryGetStringField(TEXT("prefix"), Prefix) || Prefix.TrimStartAndEnd().IsEmpty())
		{
			Result.Message = TEXT("rename_selected_actors icin bos olmayan 'prefix' alani zorunludur.");
			UE_LOG(LogOmbolix, Warning, TEXT("rename_selected_actors rejected: empty prefix."));
			return Result;
		}

		int32 StartIndex = 1;
		if (HasNonNullField(ParamsObj, TEXT("start_index")))
		{
			double RawIdx = 0.0;
			if (!ParamsObj->TryGetNumberField(TEXT("start_index"), RawIdx) || !FMath::IsFinite(RawIdx) || RawIdx < 0.0)
			{
				Result.Message = TEXT("rename_selected_actors icin 'start_index' gecersiz (>= 0 tam sayi olmali).");
				UE_LOG(LogOmbolix, Warning, TEXT("rename_selected_actors rejected: invalid start_index."));
				return Result;
			}
			StartIndex = FMath::RoundToInt(RawIdx);
		}

		return RenameSelectedActors(Prefix.TrimStartAndEnd(), StartIndex);
	}

	if (ActionName.Equals(TEXT("duplicate_selected_actors"), ESearchCase::IgnoreCase))
	{
		if (!HasNonNullField(ParamsObj, TEXT("count")))
		{
			Result.Message = TEXT("duplicate_selected_actors icin 'count' alani zorunludur (1..20).");
			UE_LOG(LogOmbolix, Warning, TEXT("duplicate_selected_actors rejected: missing count."));
			return Result;
		}

		double RawCount = 0.0;
		if (!ParamsObj->TryGetNumberField(TEXT("count"), RawCount) || !FMath::IsFinite(RawCount))
		{
			Result.Message = TEXT("duplicate_selected_actors icin 'count' sayisal olmali.");
			UE_LOG(LogOmbolix, Warning, TEXT("duplicate_selected_actors rejected: non-numeric count."));
			return Result;
		}

		const int32 Count = FMath::RoundToInt(RawCount);
		if (Count < 1 || Count > MaxDuplicateCount)
		{
			Result.Message = FString::Printf(TEXT("duplicate_selected_actors guvenlik siniri ihlali: count 1..%d araliginda olmali (girilen: %d)."), MaxDuplicateCount, Count);
			UE_LOG(LogOmbolix, Warning, TEXT("duplicate_selected_actors rejected: count %d out of range [1..%d]."), Count, MaxDuplicateCount);
			return Result;
		}

		FVector Offset(200.0, 0.0, 0.0);
		if (HasNonNullField(ParamsObj, TEXT("offset")))
		{
			if (!TryParseVectorField(ParamsObj, TEXT("offset"), Offset))
			{
				Result.Message = TEXT("duplicate_selected_actors icin 'offset' gecersiz (x,y,z sayisal olmali).");
				UE_LOG(LogOmbolix, Warning, TEXT("duplicate_selected_actors rejected: invalid offset."));
				return Result;
			}
		}

		return DuplicateSelectedActors(Offset, Count);
	}

	if (ActionName.Equals(TEXT("organize_scene_outliner"), ESearchCase::IgnoreCase))
	{
		return OrganizeSceneOutliner();
	}

	if (ActionName.Equals(TEXT("fix_overlapping_lights"), ESearchCase::IgnoreCase))
	{
		int32 MaxOverlaps = 2;
		if (HasNonNullField(ParamsObj, TEXT("max_allowed_overlaps")))
		{
			double RawVal = 2.0;
			if (!ParamsObj->TryGetNumberField(TEXT("max_allowed_overlaps"), RawVal) || !FMath::IsFinite(RawVal) || RawVal < 0.0 || RawVal > 10.0)
			{
				Result.Message = TEXT("fix_overlapping_lights icin 'max_allowed_overlaps' 0..10 araliginda olmali.");
				return Result;
			}
			MaxOverlaps = FMath::RoundToInt(RawVal);
		}
		return FixOverlappingLights(MaxOverlaps);
	}

	Result.Message = FString::Printf(TEXT("Bilinmeyen veya desteklenmeyen aksiyon: '%s'."), *ActionName);
	UE_LOG(LogOmbolix, Warning, TEXT("ExecuteActionJson rejected: unknown action '%s'."), *ActionName);
	return Result;
}

FOmbolixActionResult FOmbolixActionExecutor::GetSceneSummary()
{
	FOmbolixActionResult Result;

	if (!IsInGameThread())
	{
		Result.Message = TEXT("get_scene_summary yalnizca GameThread uzerinde calistirilabilir.");
		return Result;
	}

	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!World)
	{
		Result.Message = TEXT("Aktif editor dunyasi (Editor World) bulunamadi.");
		UE_LOG(LogOmbolix, Warning, TEXT("get_scene_summary failed: Editor world unavailable."));
		return Result;
	}

	int32 TotalActors = 0;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		if (IsValid(*It))
		{
			++TotalActors;
		}
	}

	TArray<TSharedPtr<FJsonValue>> SelectedArray;
	for (AActor* Actor : CollectSelectedActors())
	{
		TSharedRef<FJsonObject> ActorObj = MakeShared<FJsonObject>();
		ActorObj->SetStringField(TEXT("label"), Actor->GetActorLabel());
		ActorObj->SetStringField(TEXT("class"), Actor->GetClass() ? Actor->GetClass()->GetName() : TEXT("Actor"));
		ActorObj->SetObjectField(TEXT("location"), MakeVectorJson(Actor->GetActorLocation()));
		SelectedArray.Add(MakeShared<FJsonValueObject>(ActorObj));
	}

	const FString LevelName = World->GetMapName();
	TSharedRef<FJsonObject> OutObj = MakeShared<FJsonObject>();
	OutObj->SetStringField(TEXT("level_name"), LevelName);
	OutObj->SetNumberField(TEXT("total_actors"), TotalActors);
	OutObj->SetNumberField(TEXT("selected_count"), SelectedArray.Num());
	OutObj->SetArrayField(TEXT("selected_actors"), SelectedArray);

	Result.bSuccess = true;
	Result.DataJson = SerializeJsonObject(OutObj);
	Result.Message = FString::Printf(TEXT("Sahne Ozeti: Level='%s' | Toplam Aktor=%d | Secili=%d"),
		*LevelName, TotalActors, SelectedArray.Num());

	UE_LOG(LogOmbolix, Log, TEXT("%s"), *Result.Message);
	return Result;
}

FOmbolixActionResult FOmbolixActionExecutor::SpawnActor(const FString& ActorType, const FString& Label, const FVector& Location)
{
	FOmbolixActionResult Result;

	if (!IsInGameThread())
	{
		Result.Message = TEXT("spawn_actor yalnizca GameThread uzerinde calistirilabilir.");
		return Result;
	}

	UClass* SpawnClass = nullptr;
	if (ActorType.Equals(TEXT("PointLight"), ESearchCase::IgnoreCase))
	{
		SpawnClass = APointLight::StaticClass();
	}
	else if (ActorType.Equals(TEXT("SpotLight"), ESearchCase::IgnoreCase))
	{
		SpawnClass = ASpotLight::StaticClass();
	}
	else if (ActorType.Equals(TEXT("EmptyActor"), ESearchCase::IgnoreCase))
	{
		SpawnClass = AActor::StaticClass();
	}
	else
	{
		Result.Message = FString::Printf(TEXT("Desteklenmeyen aktor tipi: '%s' (izin verilenler: PointLight, SpotLight, EmptyActor)."), *ActorType);
		UE_LOG(LogOmbolix, Warning, TEXT("spawn_actor rejected: unsupported type '%s'."), *ActorType);
		return Result;
	}

	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!World)
	{
		Result.Message = TEXT("Aktif editor dunyasi bulunamadi.");
		UE_LOG(LogOmbolix, Warning, TEXT("spawn_actor failed: Editor world unavailable."));
		return Result;
	}

	const FScopedTransaction Transaction(NSLOCTEXT("Ombolix", "OmbolixSpawnActor", "Ombolix: Spawn Actor"));
	World->Modify();
	if (ULevel* CurrentLevel = World->GetCurrentLevel())
	{
		CurrentLevel->Modify();
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AActor* SpawnedActor = World->SpawnActor<AActor>(SpawnClass, Location, FRotator::ZeroRotator, SpawnParams);
	if (!IsValid(SpawnedActor))
	{
		Result.Message = FString::Printf(TEXT("Aktor olusturulamadi (tip: %s)."), *ActorType);
		UE_LOG(LogOmbolix, Warning, TEXT("spawn_actor failed to spawn '%s'."), *ActorType);
		return Result;
	}

	SpawnedActor->Modify();
	if (!Label.IsEmpty())
	{
		SpawnedActor->SetActorLabel(Label);
	}

	const FString FinalLabel = SpawnedActor->GetActorLabel();

	TSharedRef<FJsonObject> OutObj = MakeShared<FJsonObject>();
	OutObj->SetStringField(TEXT("type"), ActorType);
	OutObj->SetStringField(TEXT("label"), FinalLabel);
	OutObj->SetObjectField(TEXT("location"), MakeVectorJson(SpawnedActor->GetActorLocation()));

	Result.bSuccess = true;
	Result.DataJson = SerializeJsonObject(OutObj);
	Result.Message = FString::Printf(TEXT("Aktor eklendi: '%s' (%s) @ (%.1f, %.1f, %.1f) [Ctrl+Z ile geri alinabilir]"),
		*FinalLabel, *ActorType, Location.X, Location.Y, Location.Z);

	UE_LOG(LogOmbolix, Log, TEXT("%s"), *Result.Message);
	return Result;
}

FOmbolixActionResult FOmbolixActionExecutor::TransformSelectedActors(
	const FVector& DeltaLocation,
	bool bApplyDeltaLocation,
	const FVector& NewScale,
	bool bApplyScale)
{
	FOmbolixActionResult Result;

	if (!IsInGameThread())
	{
		Result.Message = TEXT("transform_selected_actors yalnizca GameThread uzerinde calistirilabilir.");
		return Result;
	}

	if (!bApplyDeltaLocation && !bApplyScale)
	{
		Result.Message = TEXT("Uygulanacak donusum parametresi belirtilmedi.");
		return Result;
	}

	const TArray<AActor*> SelectedActors = CollectSelectedActors();
	if (SelectedActors.Num() == 0)
	{
		Result.Message = TEXT("Secili aktor bulunamadi; sahnede en az bir aktor secin.");
		UE_LOG(LogOmbolix, Warning, TEXT("transform_selected_actors skipped: no selected actors."));
		return Result;
	}

	const FScopedTransaction Transaction(NSLOCTEXT("Ombolix", "OmbolixTransformSelected", "Ombolix: Transform Selected Actors"));
	TArray<TSharedPtr<FJsonValue>> ModifiedLabels;

	for (AActor* Actor : SelectedActors)
	{
		Actor->Modify();
		if (bApplyDeltaLocation)
		{
			Actor->AddActorWorldOffset(DeltaLocation);
		}
		if (bApplyScale)
		{
			Actor->SetActorScale3D(NewScale);
		}
		Actor->PostEditMove(true);
		ModifiedLabels.Add(MakeShared<FJsonValueString>(Actor->GetActorLabel()));
	}

	TSharedRef<FJsonObject> OutObj = MakeShared<FJsonObject>();
	OutObj->SetNumberField(TEXT("modified_count"), SelectedActors.Num());
	OutObj->SetArrayField(TEXT("modified_actors"), ModifiedLabels);

	Result.bSuccess = true;
	Result.DataJson = SerializeJsonObject(OutObj);
	Result.Message = FString::Printf(TEXT("%d secili aktor guncellendi [Ctrl+Z ile geri alinabilir]."), SelectedActors.Num());

	UE_LOG(LogOmbolix, Log, TEXT("%s"), *Result.Message);
	return Result;
}

FOmbolixActionResult FOmbolixActionExecutor::SetLightProperties(
	const FString& ActorLabel,
	bool bHasIntensity,
	float Intensity,
	bool bHasColor,
	const FLinearColor& Color,
	bool bHasTemperature,
	float Temperature)
{
	FOmbolixActionResult Result;

	if (!IsInGameThread())
	{
		Result.Message = TEXT("set_light_properties yalnizca GameThread uzerinde calistirilabilir.");
		return Result;
	}

	if (!bHasIntensity && !bHasColor && !bHasTemperature)
	{
		Result.Message = TEXT("Guncellenecek isik ozelligi belirtilmedi.");
		return Result;
	}

	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!World)
	{
		Result.Message = TEXT("Aktif editor dunyasi bulunamadi.");
		return Result;
	}

	TArray<AActor*> TargetActors;
	if (!ActorLabel.IsEmpty())
	{
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			AActor* Candidate = *It;
			if (IsValid(Candidate) && Candidate->GetActorLabel().Equals(ActorLabel, ESearchCase::IgnoreCase))
			{
				TargetActors.Add(Candidate);
			}
		}
	}
	else
	{
		TargetActors = CollectSelectedActors();
	}

	TArray<ULightComponent*> TargetLights;
	for (AActor* Actor : TargetActors)
	{
		if (ULightComponent* LightComp = Actor->FindComponentByClass<ULightComponent>())
		{
			TargetLights.Add(LightComp);
		}
	}

	if (TargetLights.Num() == 0)
	{
		Result.Message = ActorLabel.IsEmpty()
			? TEXT("Secili aktorler arasinda ULightComponent iceren isik bulunamadi.")
			: FString::Printf(TEXT("'%s' etiketli bir isik aktoru bulunamadi."), *ActorLabel);
		UE_LOG(LogOmbolix, Warning, TEXT("set_light_properties skipped: no matching light component."));
		return Result;
	}

	const FScopedTransaction Transaction(NSLOCTEXT("Ombolix", "OmbolixSetLightProps", "Ombolix: Set Light Properties"));
	TArray<TSharedPtr<FJsonValue>> UpdatedLabels;

	for (ULightComponent* LightComp : TargetLights)
	{
		if (AActor* Owner = LightComp->GetOwner())
		{
			Owner->Modify();
			UpdatedLabels.Add(MakeShared<FJsonValueString>(Owner->GetActorLabel()));
		}
		LightComp->Modify();
		if (bHasIntensity)
		{
			LightComp->SetIntensity(Intensity);
		}
		if (bHasColor)
		{
			LightComp->SetLightColor(Color);
		}
		if (bHasTemperature)
		{
			LightComp->SetUseTemperature(true);
			LightComp->SetTemperature(Temperature);
		}
		LightComp->MarkRenderStateDirty();
	}

	TSharedRef<FJsonObject> OutObj = MakeShared<FJsonObject>();
	OutObj->SetNumberField(TEXT("updated_lights"), TargetLights.Num());
	OutObj->SetArrayField(TEXT("lights"), UpdatedLabels);

	Result.bSuccess = true;
	Result.DataJson = SerializeJsonObject(OutObj);
	Result.Message = FString::Printf(TEXT("%d isik aktoru guncellendi [Ctrl+Z ile geri alinabilir]."), TargetLights.Num());

	UE_LOG(LogOmbolix, Log, TEXT("%s"), *Result.Message);
	return Result;
}

FOmbolixActionResult FOmbolixActionExecutor::RenameSelectedActors(const FString& Prefix, int32 StartIndex)
{
	FOmbolixActionResult Result;

	if (!IsInGameThread())
	{
		Result.Message = TEXT("rename_selected_actors yalnizca GameThread uzerinde calistirilabilir.");
		return Result;
	}

	const FString CleanPrefix = Prefix.TrimStartAndEnd();
	if (CleanPrefix.IsEmpty())
	{
		Result.Message = TEXT("Prefix bos olamaz.");
		return Result;
	}

	const TArray<AActor*> SelectedActors = CollectSelectedActors();
	if (SelectedActors.Num() == 0)
	{
		Result.Message = TEXT("Yeniden adlandirmak icin sahnede en az bir aktor secin.");
		UE_LOG(LogOmbolix, Warning, TEXT("rename_selected_actors skipped: no selected actors."));
		return Result;
	}

	const FScopedTransaction Transaction(NSLOCTEXT("Ombolix", "OmbolixRenameSelected", "Ombolix: Rename Selected Actors"));
	TArray<TSharedPtr<FJsonValue>> NewLabels;

	for (int32 i = 0; i < SelectedActors.Num(); ++i)
	{
		AActor* Actor = SelectedActors[i];
		Actor->Modify();
		const FString NewLabel = FString::Printf(TEXT("%s_%02d"), *CleanPrefix, StartIndex + i);
		Actor->SetActorLabel(NewLabel);
		NewLabels.Add(MakeShared<FJsonValueString>(NewLabel));
	}

	TSharedRef<FJsonObject> OutObj = MakeShared<FJsonObject>();
	OutObj->SetNumberField(TEXT("renamed_count"), SelectedActors.Num());
	OutObj->SetArrayField(TEXT("new_labels"), NewLabels);

	Result.bSuccess = true;
	Result.DataJson = SerializeJsonObject(OutObj);
	Result.Message = FString::Printf(TEXT("%d secili aktor '%s' on ekiyle yeniden adlandirildi [Ctrl+Z ile geri alinabilir]."),
		SelectedActors.Num(), *CleanPrefix);

	UE_LOG(LogOmbolix, Log, TEXT("%s"), *Result.Message);
	return Result;
}

FOmbolixActionResult FOmbolixActionExecutor::DuplicateSelectedActors(const FVector& Offset, int32 Count)
{
	FOmbolixActionResult Result;

	if (!IsInGameThread())
	{
		Result.Message = TEXT("duplicate_selected_actors yalnizca GameThread uzerinde calistirilabilir.");
		return Result;
	}

	if (Count < 1 || Count > MaxDuplicateCount)
	{
		Result.Message = FString::Printf(TEXT("Guvenlik siniri: count 1..%d araliginda olmali."), MaxDuplicateCount);
		return Result;
	}

	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!World)
	{
		Result.Message = TEXT("Aktif editor dunyasi bulunamadi.");
		return Result;
	}

	const TArray<AActor*> SelectedActors = CollectSelectedActors();
	if (SelectedActors.Num() == 0)
	{
		Result.Message = TEXT("Cogaltmak icin sahnede en az bir aktor secin.");
		UE_LOG(LogOmbolix, Warning, TEXT("duplicate_selected_actors skipped: no selected actors."));
		return Result;
	}

	const FScopedTransaction Transaction(NSLOCTEXT("Ombolix", "OmbolixDuplicateSelected", "Ombolix: Duplicate Selected Actors"));
	World->Modify();
	if (ULevel* CurrentLevel = World->GetCurrentLevel())
	{
		CurrentLevel->Modify();
	}

	TArray<TSharedPtr<FJsonValue>> CreatedLabels;
	int32 TotalCreated = 0;

	for (AActor* SourceActor : SelectedActors)
	{
		const FVector BaseLoc = SourceActor->GetActorLocation();
		const FRotator BaseRot = SourceActor->GetActorRotation();
		const FVector BaseScale = SourceActor->GetActorScale3D();
		const FString BaseLabel = SourceActor->GetActorLabel();

		for (int32 CopyIdx = 1; CopyIdx <= Count; ++CopyIdx)
		{
			FActorSpawnParameters SpawnParams;
			SpawnParams.Template = SourceActor;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

			const FVector TargetLoc = BaseLoc + (Offset * static_cast<double>(CopyIdx));
			AActor* CopyActor = World->SpawnActor<AActor>(SourceActor->GetClass(), TargetLoc, BaseRot, SpawnParams);
			if (IsValid(CopyActor))
			{
				CopyActor->Modify();
				CopyActor->SetActorScale3D(BaseScale);
				const FString CopyLabel = FString::Printf(TEXT("%s_Copy%02d"), *BaseLabel, CopyIdx);
				CopyActor->SetActorLabel(CopyLabel);
				CreatedLabels.Add(MakeShared<FJsonValueString>(CopyLabel));
				++TotalCreated;
			}
		}
	}

	TSharedRef<FJsonObject> OutObj = MakeShared<FJsonObject>();
	OutObj->SetNumberField(TEXT("created_count"), TotalCreated);
	OutObj->SetArrayField(TEXT("created_actors"), CreatedLabels);

	Result.bSuccess = true;
	Result.DataJson = SerializeJsonObject(OutObj);
	Result.Message = FString::Printf(TEXT("%d yeni aktor kopyasi olusturuldu [Ctrl+Z ile geri alinabilir]."), TotalCreated);

	UE_LOG(LogOmbolix, Log, TEXT("%s"), *Result.Message);
	return Result;
}

FOmbolixActionResult FOmbolixActionExecutor::OrganizeSceneOutliner()
{
	FOmbolixActionResult Result;
	if (!IsInGameThread())
	{
		Result.Message = TEXT("organize_scene_outliner yalnizca GameThread uzerinde calistirilabilir.");
		return Result;
	}

	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!World)
	{
		Result.Message = TEXT("Aktif editor dunyasi bulunamadi.");
		UE_LOG(LogOmbolix, Warning, TEXT("organize_scene_outliner failed: Editor world unavailable."));
		return Result;
	}

	TArray<TPair<AActor*, FName>> Moves;
	int32 LightingCount = 0;
	int32 MeshesCount = 0;
	int32 GameplayCount = 0;
	int32 VolumesCount = 0;

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (!IsValid(Actor) || Actor->IsA<AWorldSettings>() || !Actor->GetFolderPath().IsNone())
		{
			continue;
		}

		FName TargetFolder = NAME_None;
		if (Actor->FindComponentByClass<ULightComponent>() != nullptr)
		{
			TargetFolder = FName(TEXT("Ombolix/Lighting"));
			++LightingCount;
		}
		else if (Actor->IsA<AStaticMeshActor>())
		{
			TargetFolder = FName(TEXT("Ombolix/Meshes"));
			++MeshesCount;
		}
		else if (Actor->IsA<AVolume>())
		{
			TargetFolder = FName(TEXT("Ombolix/Volumes"));
			++VolumesCount;
		}
		else if (Actor->IsA<APawn>() || Actor->IsA<APlayerStart>())
		{
			TargetFolder = FName(TEXT("Ombolix/Gameplay"));
			++GameplayCount;
		}

		if (!TargetFolder.IsNone())
		{
			Moves.Emplace(Actor, TargetFolder);
		}
	}

	if (Moves.Num() == 0)
	{
		Result.bSuccess = true;
		Result.DataJson = TEXT("{\"organized_count\":0}");
		Result.Message = TEXT("Duzenlenecek klasorsuz aktor bulunamadi (Outliner zaten duzenli).");
		return Result;
	}

	{
		const FScopedTransaction Transaction(NSLOCTEXT("Ombolix", "OrganizeSceneOutliner", "Ombolix: Organize Scene Outliner"));
		for (const TPair<AActor*, FName>& Move : Moves)
		{
			Move.Key->Modify();
			Move.Key->SetFolderPath(Move.Value);
		}
	}

	TSharedRef<FJsonObject> OutObj = MakeShared<FJsonObject>();
	OutObj->SetNumberField(TEXT("organized_count"), Moves.Num());
	OutObj->SetNumberField(TEXT("lighting"), LightingCount);
	OutObj->SetNumberField(TEXT("meshes"), MeshesCount);
	OutObj->SetNumberField(TEXT("gameplay"), GameplayCount);
	OutObj->SetNumberField(TEXT("volumes"), VolumesCount);

	Result.bSuccess = true;
	Result.DataJson = SerializeJsonObject(OutObj);
	Result.Message = FString::Printf(
		TEXT("%d aktor Outliner klasorlerine duzenlendi (Lighting=%d, Meshes=%d, Gameplay=%d, Volumes=%d) [Ctrl+Z ile geri alinabilir]."),
		Moves.Num(), LightingCount, MeshesCount, GameplayCount, VolumesCount);

	UE_LOG(LogOmbolix, Log, TEXT("%s"), *Result.Message);
	return Result;
}

FOmbolixActionResult FOmbolixActionExecutor::FixOverlappingLights(int32 MaxAllowedOverlaps)
{
	FOmbolixActionResult Result;
	if (!IsInGameThread())
	{
		Result.Message = TEXT("fix_overlapping_lights yalnizca GameThread uzerinde calistirilabilir.");
		return Result;
	}

	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!World)
	{
		Result.Message = TEXT("Aktif editor dunyasi bulunamadi.");
		return Result;
	}

	const int32 OptimizedCount = FOmbolixLevelAuditor::OptimizeOverlappingMovableLights(World, MaxAllowedOverlaps);
	TSharedRef<FJsonObject> OutObj = MakeShared<FJsonObject>();
	OutObj->SetNumberField(TEXT("optimized_lights"), OptimizedCount);
	OutObj->SetNumberField(TEXT("max_allowed_overlaps"), MaxAllowedOverlaps);

	Result.bSuccess = true;
	Result.DataJson = SerializeJsonObject(OutObj);
	Result.Message = (OptimizedCount > 0)
		? FString::Printf(TEXT("%d cakisan Movable isigin CastShadows bayragi kapatildi [Ctrl+Z ile geri alinabilir]."), OptimizedCount)
		: TEXT("Cakisan golgeli Movable isik kumelenmesi bulunamadi.");

	UE_LOG(LogOmbolix, Log, TEXT("%s"), *Result.Message);
	return Result;
}
