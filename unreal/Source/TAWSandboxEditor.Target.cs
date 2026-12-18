using UnrealBuildTool;
public class TAWSandboxEditorTarget : TargetRules {
 public TAWSandboxEditorTarget(TargetInfo Target) : base(Target) {
   Type=TargetType.Editor;
   DefaultBuildSettings=BuildSettingsVersion.Latest;
   ExtraModuleNames.Add("TAWSandbox");
 }
}
