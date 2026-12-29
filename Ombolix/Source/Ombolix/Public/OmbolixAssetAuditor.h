#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"

enum class EOmbolixAuditSeverity : uint8
{
	Critical,
	Warning,
	Info
};

struct FOmbolixAuditFinding
{
	EOmbolixAuditSeverity Severity = EOmbolixAuditSeverity::Info;
	FString Category;
	FString AssetPath;
	FName PackageName;
	FString Summary;
	float EstimatedSavingsMB = 0.0f;
	FString RecommendedFix;
	bool bCanAutoOptimizeTexture = false;
	int32 TargetMaxTextureSize = 0;
};

struct FOmbolixTextureOptimizeResult
{
	bool bSuccess = false;
	FString Message;
	int32 OldEffectiveMaxSize = 0;
	int32 NewMaxTextureSize = 0;
	float EstimatedSavingsMB = 0.0f;
};

struct FOmbolixBatchOptimizeResult
{
	bool bSuccess = false;
	int32 OptimizedCount = 0;
	float TotalEstimatedSavingsMB = 0.0f;
	FString Message;
};

struct FOmbolixDryRunSummary
{
	int32 TargetCount = 0;
	float EstimatedVramSavingsMB = 0.0f;
	TArray<FString> SampleAssetNames;
};

DECLARE_DELEGATE_OneParam(FOnOmbolixAssetAuditComplete, const TArray<FOmbolixAuditFinding>& /*Findings*/);
DECLARE_DELEGATE_TwoParams(FOnOmbolixAuditProgress, int32 /*Processed*/, int32 /*Total*/);

class UTexture2D;
class UMaterial;

class FOmbolixAssetAuditor
{
public:
	/** Controlled synchronous audit on GameThread (Textures, StaticMeshes, and Materials). */
	static TArray<FOmbolixAuditFinding> ScanProjectAssets(int32 MaxAssetsToInspect = 300);

	/** Controlled synchronous UMaterial shader/expression cost audit under /Game. */
	static TArray<FOmbolixAuditFinding> AuditMaterials(int32 MaxMaterialsToInspect = 200);

	/** Time-sliced async audit on GameThread via FTSTicker (MaxAssetsToInspect = 0 scans all /Game assets). */
	static FTSTicker::FDelegateHandle ScanProjectAssetsAsync(
		FOnOmbolixAssetAuditComplete OnComplete,
		int32 MaxAssetsToInspect = 300,
		int32 BatchSize = 16,
		FOnOmbolixAuditProgress OnProgress = FOnOmbolixAuditProgress()
	);

	static void CancelAudit(FTSTicker::FDelegateHandle& InOutHandle);

	/** Safe Undoable (FScopedTransaction) MaxTextureSize clamp preserving LODGroup. */
	static FOmbolixTextureOptimizeResult OptimizeTextureMaxSize(const FString& AssetPath, int32 TargetMaxSize);

	/** Direct UTexture2D overload sharing the exact same FScopedTransaction optimization path. */
	static FOmbolixTextureOptimizeResult OptimizeTextureMaxSize(UTexture2D* Tex, int32 TargetMaxSize);

	/** Direct UTexture2D inspection (shared by /Game scan and transient stress tests). */
	static void AuditTextureObject(UTexture2D* Tex, TArray<FOmbolixAuditFinding>& OutFindings, const FString& ObjectPathOverride = FString(), FName PackageNameOverride = NAME_None);

	/** Direct UMaterial inspection (shared by /Game scan and transient stress tests). */
	static void AuditMaterialObject(UMaterial* Mat, TArray<FOmbolixAuditFinding>& OutFindings, const FString& ObjectPathOverride = FString(), FName PackageNameOverride = NAME_None);

	/** Optimizes multiple textures inside a SINGLE FScopedTransaction (one Ctrl+Z undoes all). */
	static FOmbolixBatchOptimizeResult BatchOptimizeTextures(const TArray<FString>& AssetPaths, int32 TargetMaxSize);

	/** Direct UTexture2D* overload sharing the exact same single-FScopedTransaction batch path. */
	static FOmbolixBatchOptimizeResult BatchOptimizeTextureObjects(const TArray<UTexture2D*>& Textures, int32 TargetMaxSize);

	/** Fixes TMGS_NoMipmaps -> TMGS_FromTextureGroup on non-UI world textures in a SINGLE FScopedTransaction. */
	static int32 BatchFixTextureMipmaps(const TArray<UTexture2D*>& Textures);

	/** Asset-path wrapper for BatchFixTextureMipmaps. */
	static int32 BatchFixTextureMipmapsByPaths(const TArray<FString>& AssetPaths);

	/** Zero-cap read-only dry-run preview of all /Game world textures with TMGS_NoMipmaps. */
	static FOmbolixDryRunSummary PreviewProjectNoMipmaps();

	/** Zero-cap read-only dry-run preview of all /Game textures exceeding TargetMaxSize. */
	static FOmbolixDryRunSummary PreviewProjectOversizedTextures(int32 TargetMaxSize);

	/** Zero-cap single-FScopedTransaction fix for all /Game non-UI TMGS_NoMipmaps textures. */
	static int32 FixAllProjectNoMipmaps();

	/** Zero-cap single-FScopedTransaction batch optimize for all /Game textures exceeding TargetMaxSize. */
	static FOmbolixBatchOptimizeResult BatchOptimizeAllProjectTextures(int32 TargetMaxSize);

	/** Enables Nanite on a StaticMesh inside an FScopedTransaction + Modify() + Build(). */
	static FOmbolixTextureOptimizeResult EnableNaniteForStaticMesh(const FString& AssetPath);

	/** Formats findings into compact JSON summary suitable for Gemini [UE_CONTEXT]. */
	static FString FormatAuditSummaryJson(const TArray<FOmbolixAuditFinding>& Findings);

	/** Returns real GPU-compressed Bytes-Per-Pixel based on PixelFormat and CompressionSettings. */
	static float GetTextureBytesPerPixel(const UTexture2D* Tex);

	/** Estimates real GPU VRAM in MB for a UTexture2D (accounting for compression BPP and mip chain). */
	static float EstimateTextureMemoryMB(const UTexture2D* Tex, int32 OverrideWidth = 0, int32 OverrideHeight = 0);

	static FString SeverityToString(EOmbolixAuditSeverity Severity);
};
