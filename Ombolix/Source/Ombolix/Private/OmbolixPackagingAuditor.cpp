#include "OmbolixPackagingAuditor.h"
#include "Ombolix.h"
#include "OmbolixRulesConfig.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Engine/StaticMesh.h"
#include "HAL/FileManager.h"
#include "Misc/PackageName.h"
#include "PhysicsEngine/BodySetup.h"
#include "ScopedTransaction.h"
#include "Sound/SoundWave.h"
#include "StaticMeshResources.h"
#include "UObject/ObjectRedirector.h"

void FOmbolixPackagingAuditor::AuditBodySetupCollision(
	UBodySetup* BodySetup,
	int32 TriangleCount,
	const FString& AssetName,
	const FString& AssetPath,
	FName PackageName,
	TArray<FOmbolixAuditFinding>& OutFindings)
{
	if (!IsValid(BodySetup))
	{
		return;
	}

	const FOmbolixAuditRules& Rules = FOmbolixRulesConfig::GetActiveRules();
	if (BodySetup->CollisionTraceFlag == ECollisionTraceFlag::CTF_UseComplexAsSimple &&
		TriangleCount > Rules.HighPolyComplexCollisionTris)
	{
		FOmbolixAuditFinding F;
		F.Severity = EOmbolixAuditSeverity::Critical;
		F.Category = TEXT("Physics");
		F.AssetPath = AssetPath;
		F.PackageName = PackageName;
		F.Summary = FString::Printf(
			TEXT("%s: Yuksek poligonlu (%d ucgen) StaticMesh uzerinde CTF_UseComplexAsSimple aktif (Chaos Physics darbogazi)."),
			*AssetName, TriangleCount);
		F.RecommendedFix = TEXT("CollisionTraceFlag degerini CTF_UseDefault yapin ve basit convex/box collision uretin.");
		OutFindings.Add(MoveTemp(F));
	}
}

TArray<FOmbolixAuditFinding> FOmbolixPackagingAuditor::ScanProjectPackaging(int32 MaxAssetsPerCategory)
{
	TArray<FOmbolixAuditFinding> Findings;
	if (!IsInGameThread())
	{
		UE_LOG(LogOmbolix, Error, TEXT("ScanProjectPackaging must run on the GameThread."));
		return Findings;
	}

	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();
	if (AssetRegistry.IsLoadingAssets())
	{
		UE_LOG(LogOmbolix, Warning, TEXT("PackagingAuditor: AssetRegistry is still loading assets."));
		return Findings;
	}

	const FOmbolixAuditRules& Rules = FOmbolixRulesConfig::GetActiveRules();

	// 1. Chaos Physics: UStaticMesh with CTF_UseComplexAsSimple and high triangle count
	{
		FARFilter MeshFilter;
		MeshFilter.PackagePaths.Add(FName("/Game"));
		MeshFilter.bRecursivePaths = true;
		MeshFilter.ClassPaths.Add(UStaticMesh::StaticClass()->GetClassPathName());

		TArray<FAssetData> Meshes;
		AssetRegistry.GetAssets(MeshFilter, Meshes);
		const int32 Limit = (MaxAssetsPerCategory > 0) ? FMath::Min(Meshes.Num(), MaxAssetsPerCategory) : Meshes.Num();
		for (int32 i = 0; i < Limit; ++i)
		{
			UStaticMesh* Mesh = Cast<UStaticMesh>(Meshes[i].GetAsset());
			if (!IsValid(Mesh))
			{
				continue;
			}
			const FStaticMeshRenderData* RenderData = Mesh->GetRenderData();
			if (!RenderData || RenderData->LODResources.Num() == 0)
			{
				continue;
			}
			const int32 Tris = RenderData->LODResources[0].GetNumTriangles();
			AuditBodySetupCollision(
				Mesh->GetBodySetup(),
				Tris,
				Meshes[i].AssetName.ToString(),
				Meshes[i].GetObjectPathString(),
				Meshes[i].PackageName,
				Findings);
		}
	}

	// 2. Packaging: Unfixed UObjectRedirector leftovers under /Game
	{
		FARFilter RedirFilter;
		RedirFilter.PackagePaths.Add(FName("/Game"));
		RedirFilter.bRecursivePaths = true;
		RedirFilter.ClassPaths.Add(UObjectRedirector::StaticClass()->GetClassPathName());

		TArray<FAssetData> Redirectors;
		AssetRegistry.GetAssets(RedirFilter, Redirectors);
		const int32 Limit = (MaxAssetsPerCategory > 0) ? FMath::Min(Redirectors.Num(), MaxAssetsPerCategory) : Redirectors.Num();
		for (int32 i = 0; i < Limit; ++i)
		{
			FOmbolixAuditFinding F;
			F.Severity = EOmbolixAuditSeverity::Warning;
			F.Category = TEXT("Packaging");
			F.AssetPath = Redirectors[i].GetObjectPathString();
			F.PackageName = Redirectors[i].PackageName;
			F.Summary = FString::Printf(
				TEXT("%s: Temizlenmemis UObjectRedirector kalintisi (paketleme/referans sisirme riski)."),
				*Redirectors[i].AssetName.ToString());
			F.RecommendedFix = TEXT("Content Browser'da 'Fix Up Redirectors in Folder' calistirin.");
			Findings.Add(MoveTemp(F));
		}
	}

	// 3. Audio: Large non-streaming USoundWave assets
	{
		FARFilter AudioFilter;
		AudioFilter.PackagePaths.Add(FName("/Game"));
		AudioFilter.bRecursivePaths = true;
		AudioFilter.ClassPaths.Add(USoundWave::StaticClass()->GetClassPathName());

		TArray<FAssetData> Sounds;
		AssetRegistry.GetAssets(AudioFilter, Sounds);
		const int32 Limit = (MaxAssetsPerCategory > 0) ? FMath::Min(Sounds.Num(), MaxAssetsPerCategory) : Sounds.Num();
		for (int32 i = 0; i < Limit; ++i)
		{
			USoundWave* Wave = Cast<USoundWave>(Sounds[i].GetAsset());
			AuditSoundWaveObject(Wave, Sounds[i].AssetName.ToString(), Sounds[i].GetObjectPathString(), Sounds[i].PackageName, Findings);
		}
	}

	UE_LOG(LogOmbolix, Log, TEXT("PackagingAuditor completed -> %d findings."), Findings.Num());
	return Findings;
}

void FOmbolixPackagingAuditor::AuditRedirectorObject(
	UObjectRedirector* Redirector,
	const FString& AssetName,
	const FString& AssetPath,
	FName PackageName,
	TArray<FOmbolixAuditFinding>& OutFindings)
{
	if (!IsValid(Redirector))
	{
		return;
	}

	FOmbolixAuditFinding F;
	F.Severity = EOmbolixAuditSeverity::Warning;
	F.Category = TEXT("Packaging");
	F.AssetPath = AssetPath.IsEmpty() ? Redirector->GetPathName() : AssetPath;
	F.PackageName = PackageName.IsNone() ? Redirector->GetOutermost()->GetFName() : PackageName;
	F.Summary = FString::Printf(
		TEXT("%s: Temizlenmemis UObjectRedirector kalintisi (paketleme/referans sisirme riski)."),
		*(AssetName.IsEmpty() ? Redirector->GetName() : AssetName));
	F.RecommendedFix = TEXT("Content Browser'da 'Fix Up Redirectors in Folder' calistirin.");
	OutFindings.Add(MoveTemp(F));
}

void FOmbolixPackagingAuditor::AuditSoundWaveObject(
	USoundWave* Wave,
	const FString& AssetName,
	const FString& AssetPath,
	FName PackageName,
	TArray<FOmbolixAuditFinding>& OutFindings)
{
	if (!IsValid(Wave) || Wave->IsStreaming())
	{
		return;
	}

	const FOmbolixAuditRules& Rules = FOmbolixRulesConfig::GetActiveRules();
	// Avoid calling GetResourceSizeBytes() on USoundWave (it can trigger synchronous BINKA DDC cook on uncooked waves).
	double SizeMB = static_cast<double>(FMath::Max(0, Wave->RawPCMDataSize)) / (1024.0 * 1024.0);
	if (SizeMB <= 0.01 && !PackageName.IsNone())
	{
		FString Filename;
		if (FPackageName::TryConvertLongPackageNameToFilename(PackageName.ToString(), Filename, FPackageName::GetAssetPackageExtension()))
		{
			const int64 DiskBytes = IFileManager::Get().FileSize(*Filename);
			if (DiskBytes > 0)
			{
				SizeMB = static_cast<double>(DiskBytes) / (1024.0 * 1024.0);
			}
		}
	}

	if (SizeMB >= static_cast<double>(Rules.MaxNonStreamingAudioMB) || Wave->Duration >= 30.0f)
	{
		FOmbolixAuditFinding F;
		F.Severity = EOmbolixAuditSeverity::Warning;
		F.Category = TEXT("Audio");
		F.AssetPath = AssetPath.IsEmpty() ? Wave->GetPathName() : AssetPath;
		F.PackageName = PackageName.IsNone() ? Wave->GetOutermost()->GetFName() : PackageName;
		F.Summary = FString::Printf(
			TEXT("%s: Streaming kapali buyuk ses dosyasi (~%.2f MB, %.1fs) — yuksek RAM tuketimi."),
			*(AssetName.IsEmpty() ? Wave->GetName() : AssetName), SizeMB, Wave->Duration);
		F.RecommendedFix = TEXT("SoundWave LoadingBehavior ayarini Streaming / PrimeOnLoad olarak degistirin.");
		OutFindings.Add(MoveTemp(F));
	}
}

int32 FOmbolixPackagingAuditor::FixComplexCollisionToDefault(const TArray<UBodySetup*>& BodySetups)
{
	if (!IsInGameThread())
	{
		UE_LOG(LogOmbolix, Warning, TEXT("FixComplexCollisionToDefault rejected: not on GameThread."));
		return 0;
	}

	TArray<UBodySetup*> Targets;
	for (UBodySetup* Setup : BodySetups)
	{
		if (IsValid(Setup) && Setup->CollisionTraceFlag == ECollisionTraceFlag::CTF_UseComplexAsSimple)
		{
			Targets.Add(Setup);
		}
	}

	if (Targets.Num() == 0)
	{
		return 0;
	}

	const FScopedTransaction Transaction(NSLOCTEXT("Ombolix", "FixComplexCollision", "Ombolix: Fix Complex Collision to Default"));
	for (UBodySetup* Setup : Targets)
	{
		Setup->Modify();
		Setup->CollisionTraceFlag = ECollisionTraceFlag::CTF_UseDefault;
		Setup->MarkPackageDirty();
	}

	UE_LOG(LogOmbolix, Log, TEXT("Converted %d UBodySetup(s) from CTF_UseComplexAsSimple -> CTF_UseDefault [Ctrl+Z undoable]."), Targets.Num());
	return Targets.Num();
}

int32 FOmbolixPackagingAuditor::FixComplexCollisionToDefaultForMeshes(const TArray<UStaticMesh*>& Meshes)
{
	TArray<UBodySetup*> Setups;
	Setups.Reserve(Meshes.Num());
	for (UStaticMesh* Mesh : Meshes)
	{
		if (IsValid(Mesh) && IsValid(Mesh->GetBodySetup()))
		{
			Setups.Add(Mesh->GetBodySetup());
		}
	}
	return FixComplexCollisionToDefault(Setups);
}

FOmbolixDryRunSummary FOmbolixPackagingAuditor::PreviewProjectComplexCollisions()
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

	const FOmbolixAuditRules& Rules = FOmbolixRulesConfig::GetActiveRules();
	FARFilter MeshFilter;
	MeshFilter.PackagePaths.Add(FName("/Game"));
	MeshFilter.bRecursivePaths = true;
	MeshFilter.ClassPaths.Add(UStaticMesh::StaticClass()->GetClassPathName());

	TArray<FAssetData> Meshes;
	AssetRegistry.GetAssets(MeshFilter, Meshes);
	for (const FAssetData& Asset : Meshes)
	{
		UStaticMesh* Mesh = Cast<UStaticMesh>(Asset.GetAsset());
		if (!IsValid(Mesh) || !IsValid(Mesh->GetBodySetup()))
		{
			continue;
		}
		const FStaticMeshRenderData* RenderData = Mesh->GetRenderData();
		const int32 Tris = (RenderData && RenderData->LODResources.Num() > 0) ? RenderData->LODResources[0].GetNumTriangles() : 0;
		if (Mesh->GetBodySetup()->CollisionTraceFlag == ECollisionTraceFlag::CTF_UseComplexAsSimple &&
			Tris > Rules.HighPolyComplexCollisionTris)
		{
			++Summary.TargetCount;
			if (Summary.SampleAssetNames.Num() < 8)
			{
				Summary.SampleAssetNames.Add(FString::Printf(TEXT("%s (%d tris)"), *Mesh->GetName(), Tris));
			}
		}
	}
	return Summary;
}

int32 FOmbolixPackagingAuditor::FixAllProjectComplexCollisions()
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

	const FOmbolixAuditRules& Rules = FOmbolixRulesConfig::GetActiveRules();
	FARFilter MeshFilter;
	MeshFilter.PackagePaths.Add(FName("/Game"));
	MeshFilter.bRecursivePaths = true;
	MeshFilter.ClassPaths.Add(UStaticMesh::StaticClass()->GetClassPathName());

	TArray<FAssetData> Meshes;
	AssetRegistry.GetAssets(MeshFilter, Meshes);

	TArray<UStaticMesh*> Targets;
	for (const FAssetData& Asset : Meshes)
	{
		UStaticMesh* Mesh = Cast<UStaticMesh>(Asset.GetAsset());
		if (!IsValid(Mesh) || !IsValid(Mesh->GetBodySetup()))
		{
			continue;
		}
		const FStaticMeshRenderData* RenderData = Mesh->GetRenderData();
		const int32 Tris = (RenderData && RenderData->LODResources.Num() > 0) ? RenderData->LODResources[0].GetNumTriangles() : 0;
		if (Mesh->GetBodySetup()->CollisionTraceFlag == ECollisionTraceFlag::CTF_UseComplexAsSimple &&
			Tris > Rules.HighPolyComplexCollisionTris)
		{
			Targets.Add(Mesh);
		}
	}

	return FixComplexCollisionToDefaultForMeshes(Targets);
}
