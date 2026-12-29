#pragma once

#include "CoreMinimal.h"
#include "OmbolixAssetAuditor.h"

class UBodySetup;
class UObjectRedirector;
class USoundWave;
class UStaticMesh;

class FOmbolixPackagingAuditor
{
public:
	/**
	 * Audits /Game for shipping/runtime bottlenecks:
	 * 1) Chaos Physics: UStaticMesh with CTF_UseComplexAsSimple and triangles > Rules.HighPolyComplexCollisionTris (Critical).
	 * 2) Packaging: Unfixed UObjectRedirector leftovers under /Game (Warning).
	 * 3) Audio: Large non-streaming USoundWave assets exceeding Rules.MaxNonStreamingAudioMB (Warning).
	 */
	static TArray<FOmbolixAuditFinding> ScanProjectPackaging(int32 MaxAssetsPerCategory = 250);

	/** Direct UBodySetup inspection (shared by /Game scan and transient stress tests). */
	static void AuditBodySetupCollision(
		UBodySetup* BodySetup,
		int32 TriangleCount,
		const FString& AssetName,
		const FString& AssetPath,
		FName PackageName,
		TArray<FOmbolixAuditFinding>& OutFindings
	);

	/** Direct UObjectRedirector inspection (shared by /Game scan and transient stress tests). */
	static void AuditRedirectorObject(
		UObjectRedirector* Redirector,
		const FString& AssetName,
		const FString& AssetPath,
		FName PackageName,
		TArray<FOmbolixAuditFinding>& OutFindings
	);

	/** Direct USoundWave streaming/RAM inspection (shared by /Game scan and transient stress tests). */
	static void AuditSoundWaveObject(
		USoundWave* Wave,
		const FString& AssetName,
		const FString& AssetPath,
		FName PackageName,
		TArray<FOmbolixAuditFinding>& OutFindings
	);

	/** Converts CTF_UseComplexAsSimple -> CTF_UseDefault on UBodySetup list inside a SINGLE FScopedTransaction (Ctrl+Z undoable). */
	static int32 FixComplexCollisionToDefault(const TArray<UBodySetup*>& BodySetups);

	/** StaticMesh wrapper for FixComplexCollisionToDefault. */
	static int32 FixComplexCollisionToDefaultForMeshes(const TArray<UStaticMesh*>& Meshes);

	/** Zero-cap read-only dry-run preview of all /Game high-poly CTF_UseComplexAsSimple StaticMeshes. */
	static FOmbolixDryRunSummary PreviewProjectComplexCollisions();

	/** Zero-cap single-FScopedTransaction fix for all /Game high-poly CTF_UseComplexAsSimple StaticMeshes. */
	static int32 FixAllProjectComplexCollisions();
};
