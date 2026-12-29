#include "OmbolixAssetAuditor.h"
#include "Ombolix.h"
#include "OmbolixRulesConfig.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionTextureSample.h"
#include "ScopedTransaction.h"
#include "StaticMeshResources.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace
{
	float BytesPerPixelForExplicitGpuFormat(EPixelFormat Format)
	{
		switch (Format)
		{
		case PF_DXT1:
		case PF_BC4:
			return 0.5f;
		case PF_DXT3:
		case PF_DXT5:
		case PF_BC5:
		case PF_BC6H:
		case PF_BC7:
		case PF_G8:
		case PF_A8:
			return 1.0f;
		case PF_G16:
		case PF_R16F:
		case PF_R5G6B5_UNORM:
			return 2.0f;
		case PF_R32_FLOAT:
			return 4.0f;
		case PF_FloatRGBA:
		case PF_A16B16G16R16:
			return 8.0f;
		case PF_A32B32G32R32F:
			return 16.0f;
		default:
			return 0.0f; // Fall back to CompressionSettings
		}
	}

	float BytesPerPixelForCompressionSettings(const UTexture2D* Tex)
	{
		if (!IsValid(Tex))
		{
			return 1.0f;
		}

		const bool bUsesAlpha = !Tex->CompressionNoAlpha && Tex->HasAlphaChannel();
		switch (Tex->CompressionSettings.GetValue())
		{
		case TC_Default:
		case TC_Masks:
			return bUsesAlpha ? 1.0f : 0.5f; // BC3/DXT5 with alpha, BC1/DXT1 opaque
		case TC_Alpha:
			return 0.5f; // BC4 single-channel
		case TC_Normalmap:
		case TC_BC7:
		case TC_HDR_Compressed:
			return 1.0f; // BC5 / BC7 / BC6H
		case TC_Grayscale:
			return Tex->SRGB ? 4.0f : 1.0f; // sRGB grayscale becomes uncompressed RGBA8 per UE TextureDefines
		case TC_Displacementmap:
		case TC_DistanceFieldFont:
			return 1.0f; // G8
		case TC_HalfFloat:
		case TC_LQ:
			return 2.0f; // R16F / 16-bit
		case TC_SingleFloat:
			return 4.0f; // R32F
		case TC_VectorDisplacementmap:
		case TC_EditorIcon:
			return 4.0f; // Uncompressed RGBA8
		case TC_HDR:
			return 8.0f; // RGBA16F
		case TC_HDR_F32:
			return 16.0f; // RGBA32F
		default:
			return 1.0f;
		}
	}

	float EstimateTextureMemoryMBFromBpp(int32 Width, int32 Height, float BytesPerPixel, bool bHasMips)
	{
		if (Width <= 0 || Height <= 0 || BytesPerPixel <= 0.0f)
		{
			return 0.0f;
		}
		const double BaseBytes = static_cast<double>(Width) * static_cast<double>(Height) * static_cast<double>(BytesPerPixel);
		const double TotalBytes = bHasMips ? (BaseBytes * 1.3333) : BaseBytes;
		return static_cast<float>(TotalBytes / (1024.0 * 1024.0));
	}

	void InspectSingleAsset(const FAssetData& AssetData, TArray<FOmbolixAuditFinding>& OutFindings)
	{
		const FTopLevelAssetPath ClassPath = AssetData.AssetClassPath;

		if (ClassPath == UTexture2D::StaticClass()->GetClassPathName())
		{
			UTexture2D* Tex = Cast<UTexture2D>(AssetData.GetAsset());
			FOmbolixAssetAuditor::AuditTextureObject(Tex, OutFindings, AssetData.GetObjectPathString(), AssetData.PackageName);
			return;
		}

		if (ClassPath == UStaticMesh::StaticClass()->GetClassPathName())
		{
			UStaticMesh* Mesh = Cast<UStaticMesh>(AssetData.GetAsset());
			if (!IsValid(Mesh))
			{
				return;
			}

			const bool bNaniteEnabled = Mesh->GetNaniteSettings().bEnabled;
			const FStaticMeshRenderData* RenderData = Mesh->GetRenderData();
			if (!RenderData || RenderData->LODResources.Num() == 0)
			{
				return;
			}

			const int32 NumLODs = RenderData->LODResources.Num();
			const int32 NumTriangles = RenderData->LODResources[0].GetNumTriangles();

			if (!bNaniteEnabled && NumLODs <= 1 && NumTriangles > 25000)
			{
				FOmbolixAuditFinding F;
				F.Severity = (NumTriangles > 50000) ? EOmbolixAuditSeverity::Critical : EOmbolixAuditSeverity::Warning;
				F.Category = TEXT("StaticMesh LOD");
				F.AssetPath = AssetData.GetObjectPathString();
				F.PackageName = AssetData.PackageName;
				F.Summary = FString::Printf(
					TEXT("%s: %d ucgen, yalnizca %d LOD ve Nanite kapali."),
					*AssetData.AssetName.ToString(), NumTriangles, NumLODs);
				F.RecommendedFix = TEXT("Nanite etkinlestir veya en az 3 otomatik LOD olustur.");
				OutFindings.Add(MoveTemp(F));
			}
			return;
		}

		if (ClassPath == UMaterial::StaticClass()->GetClassPathName())
		{
			UMaterial* Mat = Cast<UMaterial>(AssetData.GetAsset());
			FOmbolixAssetAuditor::AuditMaterialObject(Mat, OutFindings, AssetData.GetObjectPathString(), AssetData.PackageName);
		}
	}

	void SortFindings(TArray<FOmbolixAuditFinding>& Findings)
	{
		Findings.Sort([](const FOmbolixAuditFinding& A, const FOmbolixAuditFinding& B)
		{
			if (A.Severity != B.Severity)
			{
				return static_cast<uint8>(A.Severity) < static_cast<uint8>(B.Severity);
			}
			return A.EstimatedSavingsMB > B.EstimatedSavingsMB;
		});
	}

	TArray<FAssetData> CollectTargetAssets(int32 MaxAssetsToInspect)
	{
		TArray<FAssetData> Result;
		FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
		IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();

		if (AssetRegistry.IsLoadingAssets())
		{
			UE_LOG(LogOmbolix, Warning, TEXT("AssetAuditor: AssetRegistry is still loading assets."));
			return Result;
		}

		FARFilter Filter;
		Filter.PackagePaths.Add(FName("/Game"));
		Filter.bRecursivePaths = true;
		Filter.ClassPaths.Add(UTexture2D::StaticClass()->GetClassPathName());
		Filter.ClassPaths.Add(UStaticMesh::StaticClass()->GetClassPathName());
		Filter.ClassPaths.Add(UMaterial::StaticClass()->GetClassPathName());

		TArray<FAssetData> AllAssets;
		AssetRegistry.GetAssets(Filter, AllAssets);

		const int32 Limit = (MaxAssetsToInspect > 0) ? FMath::Min(AllAssets.Num(), MaxAssetsToInspect) : AllAssets.Num();
		Result.Reserve(Limit);
		for (int32 i = 0; i < Limit; ++i)
		{
			Result.Add(AllAssets[i]);
		}
		return Result;
	}

	struct FAssetAuditState
	{
		TArray<FAssetData> AssetsToScan;
		int32 CurrentIndex = 0;
		TArray<FOmbolixAuditFinding> Findings;
	};
}

TArray<FOmbolixAuditFinding> FOmbolixAssetAuditor::ScanProjectAssets(int32 MaxAssetsToInspect)
{
	TArray<FOmbolixAuditFinding> Findings;
	if (!IsInGameThread())
	{
		UE_LOG(LogOmbolix, Error, TEXT("ScanProjectAssets must run on the GameThread."));
		return Findings;
	}

	const TArray<FAssetData> Assets = CollectTargetAssets(MaxAssetsToInspect);
	for (const FAssetData& Asset : Assets)
	{
		InspectSingleAsset(Asset, Findings);
	}

	SortFindings(Findings);
	UE_LOG(LogOmbolix, Log, TEXT("AssetAuditor scanned %d assets -> %d findings."), Assets.Num(), Findings.Num());
	return Findings;
}

TArray<FOmbolixAuditFinding> FOmbolixAssetAuditor::AuditMaterials(int32 MaxMaterialsToInspect)
{
	TArray<FOmbolixAuditFinding> Findings;
	if (!IsInGameThread())
	{
		UE_LOG(LogOmbolix, Error, TEXT("AuditMaterials must run on the GameThread."));
		return Findings;
	}

	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();
	if (AssetRegistry.IsLoadingAssets())
	{
		UE_LOG(LogOmbolix, Warning, TEXT("AuditMaterials: AssetRegistry is still loading assets."));
		return Findings;
	}

	FARFilter Filter;
	Filter.PackagePaths.Add(FName("/Game"));
	Filter.bRecursivePaths = true;
	Filter.ClassPaths.Add(UMaterial::StaticClass()->GetClassPathName());

	TArray<FAssetData> AllMaterials;
	AssetRegistry.GetAssets(Filter, AllMaterials);

	const int32 Limit = (MaxMaterialsToInspect > 0) ? FMath::Min(AllMaterials.Num(), MaxMaterialsToInspect) : AllMaterials.Num();
	for (int32 i = 0; i < Limit; ++i)
	{
		InspectSingleAsset(AllMaterials[i], Findings);
	}

	SortFindings(Findings);
	UE_LOG(LogOmbolix, Log, TEXT("AuditMaterials scanned %d materials -> %d findings."), Limit, Findings.Num());
	return Findings;
}

FTSTicker::FDelegateHandle FOmbolixAssetAuditor::ScanProjectAssetsAsync(
	FOnOmbolixAssetAuditComplete OnComplete,
	int32 MaxAssetsToInspect,
	int32 BatchSize,
	FOnOmbolixAuditProgress OnProgress)
{
	check(IsInGameThread());

	TSharedRef<FAssetAuditState> State = MakeShared<FAssetAuditState>();
	State->AssetsToScan = CollectTargetAssets(MaxAssetsToInspect);

	const int32 SafeBatch = FMath::Max(1, BatchSize);
	UE_LOG(LogOmbolix, Log, TEXT("Starting time-sliced AssetAuditor scan for %d assets (BatchSize=%d)."),
		State->AssetsToScan.Num(), SafeBatch);

	return FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateLambda([State, SafeBatch, OnComplete, OnProgress](float DeltaTime) -> bool
		{
			const int32 Total = State->AssetsToScan.Num();
			const int32 EndIdx = FMath::Min(State->CurrentIndex + SafeBatch, Total);

			for (; State->CurrentIndex < EndIdx; ++State->CurrentIndex)
			{
				InspectSingleAsset(State->AssetsToScan[State->CurrentIndex], State->Findings);
			}

			OnProgress.ExecuteIfBound(State->CurrentIndex, Total);

			if (State->CurrentIndex < Total)
			{
				return true;
			}

			SortFindings(State->Findings);
			UE_LOG(LogOmbolix, Log, TEXT("Completed time-sliced AssetAuditor scan: %d findings."), State->Findings.Num());
			OnComplete.ExecuteIfBound(State->Findings);
			return false;
		}),
		0.0f
	);
}

void FOmbolixAssetAuditor::CancelAudit(FTSTicker::FDelegateHandle& InOutHandle)
{
	if (InOutHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(InOutHandle);
		InOutHandle.Reset();
	}
}

FOmbolixTextureOptimizeResult FOmbolixAssetAuditor::OptimizeTextureMaxSize(const FString& AssetPath, int32 TargetMaxSize)
{
	FOmbolixTextureOptimizeResult Res;
	if (!IsInGameThread())
	{
		Res.Message = TEXT("OptimizeTextureMaxSize yalnizca GameThread uzerinde calistirilabilir.");
		return Res;
	}

	UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, *AssetPath);
	if (!IsValid(Tex))
	{
		Res.Message = FString::Printf(TEXT("Texture yuklenemedi: %s"), *AssetPath);
		UE_LOG(LogOmbolix, Warning, TEXT("OptimizeTextureMaxSize failed to load '%s'."), *AssetPath);
		return Res;
	}

	return OptimizeTextureMaxSize(Tex, TargetMaxSize);
}

FOmbolixTextureOptimizeResult FOmbolixAssetAuditor::OptimizeTextureMaxSize(UTexture2D* Tex, int32 TargetMaxSize)
{
	FOmbolixTextureOptimizeResult Res;
	if (!IsInGameThread())
	{
		Res.Message = TEXT("OptimizeTextureMaxSize yalnizca GameThread uzerinde calistirilabilir.");
		return Res;
	}

	if (!IsValid(Tex))
	{
		Res.Message = TEXT("Gecersiz UTexture2D nesnesi.");
		return Res;
	}

	const int32 ClampedTarget = FMath::Clamp(TargetMaxSize, 256, 4096);
	const int32 OrigX = FMath::Max(Tex->GetSizeX(), Tex->Source.GetSizeX());
	const int32 OrigY = FMath::Max(Tex->GetSizeY(), Tex->Source.GetSizeY());
	const int32 OrigMax = FMath::Max(OrigX, OrigY);
	const int32 OldEffMax = (Tex->MaxTextureSize > 0) ? FMath::Min(OrigMax, Tex->MaxTextureSize) : OrigMax;

	if (OldEffMax <= ClampedTarget)
	{
		Res.bSuccess = true;
		Res.OldEffectiveMaxSize = OldEffMax;
		Res.NewMaxTextureSize = OldEffMax;
		Res.Message = FString::Printf(TEXT("%s zaten %dpx veya daha kucuk."), *Tex->GetName(), ClampedTarget);
		return Res;
	}

	const float OldScale = (OrigMax > 0) ? (static_cast<float>(OldEffMax) / static_cast<float>(OrigMax)) : 1.0f;
	const float NewScale = (OrigMax > 0) ? (static_cast<float>(ClampedTarget) / static_cast<float>(OrigMax)) : 1.0f;
	const float OldMB = EstimateTextureMemoryMB(Tex, FMath::RoundToInt(OrigX * OldScale), FMath::RoundToInt(OrigY * OldScale));
	const float NewMB = EstimateTextureMemoryMB(Tex, FMath::RoundToInt(OrigX * NewScale), FMath::RoundToInt(OrigY * NewScale));

	const TextureGroup PreservedLODGroup = Tex->LODGroup;
	{
		const FScopedTransaction Transaction(NSLOCTEXT("Ombolix", "OptimizeTextureMaxSize", "Ombolix: Optimize Texture MaxSize"));
		Tex->Modify();
		Tex->MaxTextureSize = ClampedTarget;
		Tex->LODGroup = PreservedLODGroup;
		Tex->PostEditChange();
		Tex->MarkPackageDirty();
	}

	Res.bSuccess = true;
	Res.OldEffectiveMaxSize = OldEffMax;
	Res.NewMaxTextureSize = ClampedTarget;
	Res.EstimatedSavingsMB = FMath::Max(0.0f, OldMB - NewMB);
	Res.Message = FString::Printf(
		TEXT("%s optimize edildi: %dpx -> %dpx (Tahmini tasarruf: ~%.2f MB) [Ctrl+Z ile geri alinabilir]."),
		*Tex->GetName(), OldEffMax, ClampedTarget, Res.EstimatedSavingsMB);

	UE_LOG(LogOmbolix, Log, TEXT("%s"), *Res.Message);
	return Res;
}

FOmbolixBatchOptimizeResult FOmbolixAssetAuditor::BatchOptimizeTextures(const TArray<FString>& AssetPaths, int32 TargetMaxSize)
{
	FOmbolixBatchOptimizeResult Res;
	if (!IsInGameThread())
	{
		Res.Message = TEXT("BatchOptimizeTextures yalnizca GameThread uzerinde calistirilabilir.");
		return Res;
	}

	if (AssetPaths.Num() == 0)
	{
		Res.Message = TEXT("Optimize edilecek texture listesi bos.");
		return Res;
	}

	const int32 ClampedTarget = FMath::Clamp(TargetMaxSize, 256, 4096);
	TArray<UTexture2D*> ValidTextures;
	ValidTextures.Reserve(AssetPaths.Num());

	for (const FString& Path : AssetPaths)
	{
		if (UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, *Path))
		{
			const int32 OrigMax = FMath::Max(FMath::Max(Tex->GetSizeX(), Tex->Source.GetSizeX()), FMath::Max(Tex->GetSizeY(), Tex->Source.GetSizeY()));
			const int32 OldEff = (Tex->MaxTextureSize > 0) ? FMath::Min(OrigMax, Tex->MaxTextureSize) : OrigMax;
			if (OldEff > ClampedTarget)
			{
				ValidTextures.Add(Tex);
			}
		}
	}

	if (ValidTextures.Num() == 0)
	{
		Res.bSuccess = true;
		Res.Message = FString::Printf(TEXT("Hedef %dpx uzerinde optimize edilecek doku bulunamadi."), ClampedTarget);
		return Res;
	}

	const FScopedTransaction Transaction(NSLOCTEXT("Ombolix", "BatchOptimizeTextures", "Ombolix: Batch Optimize Textures"));
	for (UTexture2D* Tex : ValidTextures)
	{
		const int32 OrigX = FMath::Max(Tex->GetSizeX(), Tex->Source.GetSizeX());
		const int32 OrigY = FMath::Max(Tex->GetSizeY(), Tex->Source.GetSizeY());
		const int32 OrigMax = FMath::Max(OrigX, OrigY);
		const int32 OldEffMax = (Tex->MaxTextureSize > 0) ? FMath::Min(OrigMax, Tex->MaxTextureSize) : OrigMax;
		const float OldScale = (OrigMax > 0) ? (static_cast<float>(OldEffMax) / static_cast<float>(OrigMax)) : 1.0f;
		const float NewScale = (OrigMax > 0) ? (static_cast<float>(ClampedTarget) / static_cast<float>(OrigMax)) : 1.0f;
		const float OldMB = EstimateTextureMemoryMB(Tex, FMath::RoundToInt(OrigX * OldScale), FMath::RoundToInt(OrigY * OldScale));
		const float NewMB = EstimateTextureMemoryMB(Tex, FMath::RoundToInt(OrigX * NewScale), FMath::RoundToInt(OrigY * NewScale));

		const TextureGroup PreservedLODGroup = Tex->LODGroup;
		Tex->Modify();
		Tex->MaxTextureSize = ClampedTarget;
		Tex->LODGroup = PreservedLODGroup;
		Tex->PostEditChange();
		Tex->MarkPackageDirty();

		++Res.OptimizedCount;
		Res.TotalEstimatedSavingsMB += FMath::Max(0.0f, OldMB - NewMB);
	}

	Res.bSuccess = true;
	Res.Message = FString::Printf(
		TEXT("%d doku tek islemde %dpx sinirina optimize edildi (Toplam tahmini tasarruf: ~%.2f MB) [Tek Ctrl+Z ile geri alinabilir]."),
		Res.OptimizedCount, ClampedTarget, Res.TotalEstimatedSavingsMB);
	UE_LOG(LogOmbolix, Log, TEXT("%s"), *Res.Message);
	return Res;
}

void FOmbolixAssetAuditor::AuditTextureObject(UTexture2D* Tex, TArray<FOmbolixAuditFinding>& OutFindings, const FString& ObjectPathOverride, FName PackageNameOverride)
{
	if (!IsValid(Tex))
	{
		return;
	}

	int32 OrigX = Tex->GetSizeX();
	int32 OrigY = Tex->GetSizeY();
	if (OrigX <= 0 || OrigY <= 0)
	{
		OrigX = Tex->Source.GetSizeX();
		OrigY = Tex->Source.GetSizeY();
	}
	if (OrigX <= 0 || OrigY <= 0)
	{
		return;
	}

	int32 EffX = OrigX;
	int32 EffY = OrigY;
	if (Tex->MaxTextureSize > 0)
	{
		const int32 MaxDim = FMath::Max(OrigX, OrigY);
		if (MaxDim > Tex->MaxTextureSize)
		{
			const float Scale = static_cast<float>(Tex->MaxTextureSize) / static_cast<float>(MaxDim);
			EffX = FMath::Max(1, FMath::RoundToInt(OrigX * Scale));
			EffY = FMath::Max(1, FMath::RoundToInt(OrigY * Scale));
		}
	}

	const int32 EffMaxDim = FMath::Max(EffX, EffY);
	const bool bHasMips = (Tex->MipGenSettings != TMGS_NoMipmaps);
	const float CurrentMB = EstimateTextureMemoryMB(Tex, EffX, EffY);
	const FString ObjPath = ObjectPathOverride.IsEmpty() ? Tex->GetPathName() : ObjectPathOverride;
	const FName PkgName = PackageNameOverride.IsNone() ? Tex->GetOutermost()->GetFName() : PackageNameOverride;
	const FString AssetName = Tex->GetName();

	const FOmbolixAuditRules& Rules = FOmbolixRulesConfig::GetActiveRules();
	const int32 MaxTexDim = FMath::Max(256, Rules.MaxTextureDimension);

	if (EffMaxDim >= MaxTexDim)
	{
		const int32 TargetMax = (EffMaxDim >= MaxTexDim * 2) ? MaxTexDim : FMath::Max(256, MaxTexDim / 2);
		const float Ratio = static_cast<float>(TargetMax) / static_cast<float>(EffMaxDim);
		const int32 NewX = FMath::Max(1, FMath::RoundToInt(EffX * Ratio));
		const int32 NewY = FMath::Max(1, FMath::RoundToInt(EffY * Ratio));
		const float NewMB = EstimateTextureMemoryMB(Tex, NewX, NewY);
		const float SavingsMB = FMath::Max(0.0f, CurrentMB - NewMB);

		FOmbolixAuditFinding F;
		F.Severity = (EffMaxDim >= MaxTexDim * 2) ? EOmbolixAuditSeverity::Critical : EOmbolixAuditSeverity::Warning;
		F.Category = TEXT("Texture VRAM");
		F.AssetPath = ObjPath;
		F.PackageName = PkgName;
		F.EstimatedSavingsMB = SavingsMB;
		F.bCanAutoOptimizeTexture = true;
		F.TargetMaxTextureSize = TargetMax;
		F.Summary = FString::Printf(
			TEXT("%s (%dx%d, ~%.2f MB) -> MaxTextureSize %d onerilir (~%.2f MB tasarruf)"),
			*AssetName, EffX, EffY, CurrentMB, TargetMax, SavingsMB);
		F.RecommendedFix = FString::Printf(TEXT("MaxTextureSize degerini %d yap (LODGroup korunur)."), TargetMax);
		OutFindings.Add(MoveTemp(F));
	}

	if (!bHasMips && Tex->LODGroup != TEXTUREGROUP_UI && EffMaxDim >= 512)
	{
		FOmbolixAuditFinding F;
		F.Severity = EOmbolixAuditSeverity::Warning;
		F.Category = TEXT("Texture Mipmaps");
		F.AssetPath = ObjPath;
		F.PackageName = PkgName;
		F.Summary = FString::Printf(
			TEXT("%s (%dx%d): Dunya dokusunda TMGS_NoMipmaps aktif (streaming/aliasing riski)."),
			*AssetName, EffX, EffY);
		F.RecommendedFix = TEXT("MipGenSettings degerini TMGS_FromTextureGroup olarak degistir.");
		OutFindings.Add(MoveTemp(F));
	}
}

void FOmbolixAssetAuditor::AuditMaterialObject(UMaterial* Mat, TArray<FOmbolixAuditFinding>& OutFindings, const FString& ObjectPathOverride, FName PackageNameOverride)
{
	if (!IsValid(Mat))
	{
		return;
	}

	const auto Expressions = Mat->GetExpressions();
	const int32 ExprCount = Expressions.Num();
	int32 TextureSampleCount = 0;
	for (const UMaterialExpression* Expr : Expressions)
	{
		if (Cast<UMaterialExpressionTextureSample>(Expr) != nullptr)
		{
			++TextureSampleCount;
		}
	}

	const FString ObjPath = ObjectPathOverride.IsEmpty() ? Mat->GetPathName() : ObjectPathOverride;
	const FName PkgName = PackageNameOverride.IsNone() ? Mat->GetOutermost()->GetFName() : PackageNameOverride;
	const FString AssetName = Mat->GetName();

	const FOmbolixAuditRules& Rules = FOmbolixRulesConfig::GetActiveRules();
	if (ExprCount > Rules.MaxMaterialInstructions || TextureSampleCount >= Rules.MaxMaterialTextureSamples)
	{
		FOmbolixAuditFinding F;
		F.Severity = (ExprCount > Rules.MaxMaterialInstructions * 2 || TextureSampleCount >= Rules.MaxMaterialTextureSamples + 4) ? EOmbolixAuditSeverity::Critical : EOmbolixAuditSeverity::Warning;
		F.Category = TEXT("Material");
		F.AssetPath = ObjPath;
		F.PackageName = PkgName;
		F.Summary = FString::Printf(
			TEXT("%s: Yuksek shader karmasikligi (%d ifade, %d TextureSample)."),
			*AssetName, ExprCount, TextureSampleCount);
		F.RecommendedFix = TEXT("Doku kanallarini paketle (ORM), shared sampler kullan ve gereksiz ifadeleri sadelestir.");
		OutFindings.Add(MoveTemp(F));
	}

	if (Mat->GetBlendMode() == BLEND_Translucent && Mat->IsTwoSided())
	{
		FOmbolixAuditFinding F;
		F.Severity = EOmbolixAuditSeverity::Warning;
		F.Category = TEXT("Material");
		F.AssetPath = ObjPath;
		F.PackageName = PkgName;
		F.Summary = FString::Printf(
			TEXT("%s: BLEND_Translucent + TwoSided aktif (yuksek overdraw maliyeti)."),
			*AssetName);
		F.RecommendedFix = TEXT("Mumkunse Masked blend mode kullan veya TwoSided secenegini kapat.");
		OutFindings.Add(MoveTemp(F));
	}
}

FOmbolixBatchOptimizeResult FOmbolixAssetAuditor::BatchOptimizeTextureObjects(const TArray<UTexture2D*>& Textures, int32 TargetMaxSize)
{
	FOmbolixBatchOptimizeResult Res;
	if (!IsInGameThread())
	{
		Res.Message = TEXT("BatchOptimizeTextureObjects yalnizca GameThread uzerinde calistirilabilir.");
		return Res;
	}

	const int32 ClampedTarget = FMath::Clamp(TargetMaxSize, 256, 4096);
	TArray<UTexture2D*> ValidTextures;
	for (UTexture2D* Tex : Textures)
	{
		if (IsValid(Tex))
		{
			const int32 OrigMax = FMath::Max(FMath::Max(Tex->GetSizeX(), Tex->GetSizeY()), FMath::Max(Tex->Source.GetSizeX(), Tex->Source.GetSizeY()));
			const int32 OldEffMax = (Tex->MaxTextureSize > 0) ? FMath::Min(OrigMax, Tex->MaxTextureSize) : OrigMax;
			if (OrigMax > 0 && OldEffMax > ClampedTarget)
			{
				ValidTextures.Add(Tex);
			}
		}
	}

	if (ValidTextures.Num() == 0)
	{
		Res.bSuccess = true;
		Res.Message = FString::Printf(TEXT("Hedef %dpx uzerinde optimize edilecek doku bulunamadi."), ClampedTarget);
		return Res;
	}

	const FScopedTransaction Transaction(NSLOCTEXT("Ombolix", "BatchOptimizeTextures", "Ombolix: Batch Optimize Textures"));
	for (UTexture2D* Tex : ValidTextures)
	{
		const int32 OrigX = FMath::Max(Tex->GetSizeX(), Tex->Source.GetSizeX());
		const int32 OrigY = FMath::Max(Tex->GetSizeY(), Tex->Source.GetSizeY());
		const int32 OrigMax = FMath::Max(OrigX, OrigY);
		const int32 OldEffMax = (Tex->MaxTextureSize > 0) ? FMath::Min(OrigMax, Tex->MaxTextureSize) : OrigMax;
		const float OldScale = (OrigMax > 0) ? (static_cast<float>(OldEffMax) / static_cast<float>(OrigMax)) : 1.0f;
		const float NewScale = (OrigMax > 0) ? (static_cast<float>(ClampedTarget) / static_cast<float>(OrigMax)) : 1.0f;
		const float OldMB = EstimateTextureMemoryMB(Tex, FMath::RoundToInt(OrigX * OldScale), FMath::RoundToInt(OrigY * OldScale));
		const float NewMB = EstimateTextureMemoryMB(Tex, FMath::RoundToInt(OrigX * NewScale), FMath::RoundToInt(OrigY * NewScale));

		const TextureGroup PreservedLODGroup = Tex->LODGroup;
		Tex->Modify();
		Tex->MaxTextureSize = ClampedTarget;
		Tex->LODGroup = PreservedLODGroup;
		Tex->PostEditChange();
		Tex->MarkPackageDirty();

		++Res.OptimizedCount;
		Res.TotalEstimatedSavingsMB += FMath::Max(0.0f, OldMB - NewMB);
	}

	Res.bSuccess = true;
	Res.Message = FString::Printf(
		TEXT("%d doku tek islemde %dpx sinirina optimize edildi (Toplam tahmini tasarruf: ~%.2f MB) [Tek Ctrl+Z ile geri alinabilir]."),
		Res.OptimizedCount, ClampedTarget, Res.TotalEstimatedSavingsMB);
	UE_LOG(LogOmbolix, Log, TEXT("%s"), *Res.Message);
	return Res;
}

int32 FOmbolixAssetAuditor::BatchFixTextureMipmaps(const TArray<UTexture2D*>& Textures)
{
	if (!IsInGameThread())
	{
		UE_LOG(LogOmbolix, Warning, TEXT("BatchFixTextureMipmaps rejected: not on GameThread."));
		return 0;
	}

	TArray<UTexture2D*> Targets;
	for (UTexture2D* Tex : Textures)
	{
		if (IsValid(Tex) && Tex->LODGroup != TEXTUREGROUP_UI && Tex->MipGenSettings == TMGS_NoMipmaps)
		{
			Targets.Add(Tex);
		}
	}

	if (Targets.Num() == 0)
	{
		return 0;
	}

	const FScopedTransaction Transaction(NSLOCTEXT("Ombolix", "BatchFixMipmaps", "Ombolix: Batch Fix Texture Mipmaps"));
	for (UTexture2D* Tex : Targets)
	{
		Tex->Modify();
		Tex->MipGenSettings = TMGS_FromTextureGroup;
		Tex->PostEditChange();
		Tex->MarkPackageDirty();
	}

	UE_LOG(LogOmbolix, Log, TEXT("Fixed TMGS_NoMipmaps -> TMGS_FromTextureGroup on %d texture(s) [Ctrl+Z undoable]."), Targets.Num());
	return Targets.Num();
}

int32 FOmbolixAssetAuditor::BatchFixTextureMipmapsByPaths(const TArray<FString>& AssetPaths)
{
	if (!IsInGameThread())
	{
		return 0;
	}

	TArray<UTexture2D*> Loaded;
	Loaded.Reserve(AssetPaths.Num());
	for (const FString& Path : AssetPaths)
	{
		if (UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, *Path))
		{
			Loaded.Add(Tex);
		}
	}
	return BatchFixTextureMipmaps(Loaded);
}

FOmbolixDryRunSummary FOmbolixAssetAuditor::PreviewProjectNoMipmaps()
{
	FOmbolixDryRunSummary Summary;
	if (!IsInGameThread())
	{
		return Summary;
	}

	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();
	if (AssetRegistry.IsLoadingAssets())
	{
		return Summary;
	}

	FARFilter Filter;
	Filter.PackagePaths.Add(FName("/Game"));
	Filter.bRecursivePaths = true;
	Filter.ClassPaths.Add(UTexture2D::StaticClass()->GetClassPathName());

	TArray<FAssetData> Assets;
	AssetRegistry.GetAssets(Filter, Assets);

	for (const FAssetData& Asset : Assets)
	{
		if (UTexture2D* Tex = Cast<UTexture2D>(Asset.GetAsset()))
		{
			if (Tex->LODGroup != TEXTUREGROUP_UI && Tex->MipGenSettings == TMGS_NoMipmaps)
			{
				++Summary.TargetCount;
				if (Summary.SampleAssetNames.Num() < 8)
				{
					Summary.SampleAssetNames.Add(Tex->GetName());
				}
			}
		}
	}
	return Summary;
}

FOmbolixDryRunSummary FOmbolixAssetAuditor::PreviewProjectOversizedTextures(int32 TargetMaxSize)
{
	FOmbolixDryRunSummary Summary;
	if (!IsInGameThread())
	{
		return Summary;
	}

	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();
	if (AssetRegistry.IsLoadingAssets())
	{
		return Summary;
	}

	const int32 ClampedTarget = FMath::Clamp(TargetMaxSize, 256, 4096);
	FARFilter Filter;
	Filter.PackagePaths.Add(FName("/Game"));
	Filter.bRecursivePaths = true;
	Filter.ClassPaths.Add(UTexture2D::StaticClass()->GetClassPathName());

	TArray<FAssetData> Assets;
	AssetRegistry.GetAssets(Filter, Assets);

	for (const FAssetData& Asset : Assets)
	{
		if (UTexture2D* Tex = Cast<UTexture2D>(Asset.GetAsset()))
		{
			const int32 OrigX = FMath::Max(Tex->GetSizeX(), Tex->Source.GetSizeX());
			const int32 OrigY = FMath::Max(Tex->GetSizeY(), Tex->Source.GetSizeY());
			const int32 OrigMax = FMath::Max(OrigX, OrigY);
			const int32 OldEffMax = (Tex->MaxTextureSize > 0) ? FMath::Min(OrigMax, Tex->MaxTextureSize) : OrigMax;
			if (OrigMax > 0 && OldEffMax > ClampedTarget)
			{
				const float OldScale = static_cast<float>(OldEffMax) / static_cast<float>(OrigMax);
				const float NewScale = static_cast<float>(ClampedTarget) / static_cast<float>(OrigMax);
				const float OldMB = EstimateTextureMemoryMB(Tex, FMath::RoundToInt(OrigX * OldScale), FMath::RoundToInt(OrigY * OldScale));
				const float NewMB = EstimateTextureMemoryMB(Tex, FMath::RoundToInt(OrigX * NewScale), FMath::RoundToInt(OrigY * NewScale));
				Summary.EstimatedVramSavingsMB += FMath::Max(0.0f, OldMB - NewMB);
				++Summary.TargetCount;
				if (Summary.SampleAssetNames.Num() < 8)
				{
					Summary.SampleAssetNames.Add(FString::Printf(TEXT("%s (%dpx -> %dpx)"), *Tex->GetName(), OldEffMax, ClampedTarget));
				}
			}
		}
	}
	return Summary;
}

int32 FOmbolixAssetAuditor::FixAllProjectNoMipmaps()
{
	if (!IsInGameThread())
	{
		return 0;
	}

	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();
	if (AssetRegistry.IsLoadingAssets())
	{
		return 0;
	}

	FARFilter Filter;
	Filter.PackagePaths.Add(FName("/Game"));
	Filter.bRecursivePaths = true;
	Filter.ClassPaths.Add(UTexture2D::StaticClass()->GetClassPathName());

	TArray<FAssetData> Assets;
	AssetRegistry.GetAssets(Filter, Assets);

	TArray<UTexture2D*> Targets;
	for (const FAssetData& Asset : Assets)
	{
		if (UTexture2D* Tex = Cast<UTexture2D>(Asset.GetAsset()))
		{
			if (Tex->LODGroup != TEXTUREGROUP_UI && Tex->MipGenSettings == TMGS_NoMipmaps)
			{
				Targets.Add(Tex);
			}
		}
	}

	return BatchFixTextureMipmaps(Targets);
}

FOmbolixBatchOptimizeResult FOmbolixAssetAuditor::BatchOptimizeAllProjectTextures(int32 TargetMaxSize)
{
	FOmbolixBatchOptimizeResult Res;
	if (!IsInGameThread())
	{
		Res.Message = TEXT("BatchOptimizeAllProjectTextures yalnizca GameThread uzerinde calistirilabilir.");
		return Res;
	}

	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();
	if (AssetRegistry.IsLoadingAssets())
	{
		Res.Message = TEXT("AssetRegistry hala yukleniyor, birkac saniye sonra tekrar deneyin.");
		return Res;
	}

	const int32 ClampedTarget = FMath::Clamp(TargetMaxSize, 256, 4096);
	FARFilter Filter;
	Filter.PackagePaths.Add(FName("/Game"));
	Filter.bRecursivePaths = true;
	Filter.ClassPaths.Add(UTexture2D::StaticClass()->GetClassPathName());

	TArray<FAssetData> Assets;
	AssetRegistry.GetAssets(Filter, Assets);

	TArray<UTexture2D*> Targets;
	for (const FAssetData& Asset : Assets)
	{
		if (UTexture2D* Tex = Cast<UTexture2D>(Asset.GetAsset()))
		{
			const int32 OrigMax = FMath::Max(FMath::Max(Tex->GetSizeX(), Tex->GetSizeY()), FMath::Max(Tex->Source.GetSizeX(), Tex->Source.GetSizeY()));
			const int32 OldEffMax = (Tex->MaxTextureSize > 0) ? FMath::Min(OrigMax, Tex->MaxTextureSize) : OrigMax;
			if (OrigMax > 0 && OldEffMax > ClampedTarget)
			{
				Targets.Add(Tex);
			}
		}
	}

	return BatchOptimizeTextureObjects(Targets, ClampedTarget);
}

FOmbolixTextureOptimizeResult FOmbolixAssetAuditor::EnableNaniteForStaticMesh(const FString& AssetPath)
{
	FOmbolixTextureOptimizeResult Res;
	if (!IsInGameThread())
	{
		Res.Message = TEXT("EnableNaniteForStaticMesh yalnizca GameThread uzerinde calistirilabilir.");
		return Res;
	}

	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *AssetPath);
	if (!IsValid(Mesh))
	{
		Res.Message = FString::Printf(TEXT("StaticMesh yuklenemedi: %s"), *AssetPath);
		UE_LOG(LogOmbolix, Warning, TEXT("EnableNaniteForStaticMesh failed to load '%s'."), *AssetPath);
		return Res;
	}

	if (Mesh->GetNaniteSettings().bEnabled)
	{
		Res.bSuccess = true;
		Res.Message = FString::Printf(TEXT("%s uzerinde Nanite zaten aktif."), *Mesh->GetName());
		return Res;
	}

	{
		const FScopedTransaction Transaction(NSLOCTEXT("Ombolix", "EnableNaniteStaticMesh", "Ombolix: Enable Nanite"));
		Mesh->Modify();
		FMeshNaniteSettings NewSettings = Mesh->GetNaniteSettings();
		NewSettings.bEnabled = true;
		Mesh->SetNaniteSettings(NewSettings);
		Mesh->Build(false);
		Mesh->PostEditChange();
		Mesh->MarkPackageDirty();
	}

	Res.bSuccess = true;
	Res.Message = FString::Printf(TEXT("%s icin Nanite etkinlestirildi ve yeniden derlendi [Ctrl+Z ile geri alinabilir]."), *Mesh->GetName());
	UE_LOG(LogOmbolix, Log, TEXT("%s"), *Res.Message);
	return Res;
}

float FOmbolixAssetAuditor::GetTextureBytesPerPixel(const UTexture2D* Tex)
{
	if (!IsValid(Tex))
	{
		return 0.0f;
	}

	const float ExplicitGpuBpp = BytesPerPixelForExplicitGpuFormat(Tex->GetPixelFormat());
	if (ExplicitGpuBpp > 0.0f)
	{
		return ExplicitGpuBpp;
	}

	return BytesPerPixelForCompressionSettings(Tex);
}

float FOmbolixAssetAuditor::EstimateTextureMemoryMB(const UTexture2D* Tex, int32 OverrideWidth, int32 OverrideHeight)
{
	if (!IsValid(Tex))
	{
		return 0.0f;
	}

	int32 Width = (OverrideWidth > 0) ? OverrideWidth : FMath::Max(Tex->GetSizeX(), Tex->Source.GetSizeX());
	int32 Height = (OverrideHeight > 0) ? OverrideHeight : FMath::Max(Tex->GetSizeY(), Tex->Source.GetSizeY());
	if (OverrideWidth <= 0 && OverrideHeight <= 0 && Tex->MaxTextureSize > 0)
	{
		const int32 MaxDim = FMath::Max(Width, Height);
		if (MaxDim > Tex->MaxTextureSize)
		{
			const float Scale = static_cast<float>(Tex->MaxTextureSize) / static_cast<float>(MaxDim);
			Width = FMath::Max(1, FMath::RoundToInt(Width * Scale));
			Height = FMath::Max(1, FMath::RoundToInt(Height * Scale));
		}
	}

	const bool bHasMips = (Tex->MipGenSettings != TMGS_NoMipmaps);
	return EstimateTextureMemoryMBFromBpp(Width, Height, GetTextureBytesPerPixel(Tex), bHasMips);
}

FString FOmbolixAssetAuditor::SeverityToString(EOmbolixAuditSeverity Severity)
{
	switch (Severity)
	{
	case EOmbolixAuditSeverity::Critical: return TEXT("KRITIK");
	case EOmbolixAuditSeverity::Warning:  return TEXT("UYARI");
	case EOmbolixAuditSeverity::Info:
	default:                              return TEXT("BILGI");
	}
}

FString FOmbolixAssetAuditor::FormatAuditSummaryJson(const TArray<FOmbolixAuditFinding>& Findings)
{
	int32 CriticalCount = 0;
	int32 WarningCount = 0;
	float TotalSavingsMB = 0.0f;
	TArray<TSharedPtr<FJsonValue>> TopItems;

	for (int32 i = 0; i < Findings.Num(); ++i)
	{
		const FOmbolixAuditFinding& F = Findings[i];
		if (F.Severity == EOmbolixAuditSeverity::Critical) { ++CriticalCount; }
		else if (F.Severity == EOmbolixAuditSeverity::Warning) { ++WarningCount; }
		TotalSavingsMB += F.EstimatedSavingsMB;

		if (i < 15)
		{
			TSharedRef<FJsonObject> Item = MakeShared<FJsonObject>();
			Item->SetStringField(TEXT("severity"), SeverityToString(F.Severity));
			Item->SetStringField(TEXT("category"), F.Category);
			Item->SetStringField(TEXT("asset_path"), F.AssetPath);
			Item->SetStringField(TEXT("summary"), F.Summary);
			Item->SetNumberField(TEXT("estimated_savings_mb"), F.EstimatedSavingsMB);
			Item->SetStringField(TEXT("recommended_fix"), F.RecommendedFix);
			TopItems.Add(MakeShared<FJsonValueObject>(Item));
		}
	}

	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetNumberField(TEXT("total_findings"), Findings.Num());
	Root->SetNumberField(TEXT("critical_count"), CriticalCount);
	Root->SetNumberField(TEXT("warning_count"), WarningCount);
	Root->SetNumberField(TEXT("estimated_total_vram_savings_mb"), TotalSavingsMB);
	Root->SetArrayField(TEXT("top_findings"), TopItems);

	FString Output;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Output);
	FJsonSerializer::Serialize(Root, Writer);
	return Output;
}
