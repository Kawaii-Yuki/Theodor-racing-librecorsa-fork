using UnrealBuildTool;
public class TAWSandboxTarget : TargetRules {
 public TAWSandboxTarget(TargetInfo Target) : base(Target) {
   Type=TargetType.Game;
   IncludeOrderVersion=EngineIncludeOrderVersion.Unreal5_9;
   DefaultBuildSettings=BuildSettingsVersion.Latest;
   ExtraModuleNames.Add("TAWSandbox");
 }
}
