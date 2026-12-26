#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "OmbolixAuditCommandlet.generated.h"

/**
 * Headless CI/CD studio audit commandlet:
 *   UnrealEditor-Cmd.exe "<Project>.uproject" -run=OmbolixAudit -OutputDir="<Dir>" [-FailOnCritical]
 * Runs AssetAuditor (VRAM/Mesh/Material) + BlueprintAnalyzer + ReferenceGraph + Health Score,
 * writes ombolix_ci_report.json, .md, and .html reports, and returns 1 if -FailOnCritical && CriticalCount > 0.
 */
UCLASS()
class UOmbolixAuditCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UOmbolixAuditCommandlet();

	virtual int32 Main(const FString& Params) override;
};
