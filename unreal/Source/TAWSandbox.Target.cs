using UnrealBuildTool;
public class TAWSandboxTarget : TargetRules {
 public TAWSandboxTarget(TargetInfo Target) : base(Target) {
   Type=TargetType.Game;
   DefaultBuildSettings=BuildSettingsVersion.Latest;
   ExtraModuleNames.Add("TAWSandbox");
 }
}
