using UnrealBuildTool;
using System.IO;
public class TAWVehicleDynamics : ModuleRules {
 public TAWVehicleDynamics(ReadOnlyTargetRules Target) : base(Target) {
   CppStandard = CppStandardVersion.Cpp20;
   PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","InputCore","ProceduralMeshComponent"});
   PublicIncludePaths.Add(Path.GetFullPath(Path.Combine(ModuleDirectory,"../../../../../native/core")));
 }
}
