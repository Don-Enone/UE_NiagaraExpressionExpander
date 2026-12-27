using UnrealBuildTool;

public class NiagaraExpressionExpander : ModuleRules
{
	public NiagaraExpressionExpander(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PrivateDependencyModuleNames.AddRange(new[]
		{
			"Core", "CoreUObject", "Engine", "Projects", "Slate", "SlateCore", "UnrealEd"
		});
	}
}
