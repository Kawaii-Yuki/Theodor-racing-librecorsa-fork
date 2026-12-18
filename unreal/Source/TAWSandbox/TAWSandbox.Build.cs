using UnrealBuildTool;
public class TAWSandbox : ModuleRules {
 public TAWSandbox(ReadOnlyTargetRules Target) : base(Target) {
   PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","TAWVehicleDynamics"});
 }
}
