using UnrealBuildTool;
public class TAWSandboxEditorTarget : TargetRules {
 public TAWSandboxEditorTarget(TargetInfo Target) : base(Target) {
   Type=TargetType.Editor;
   IncludeOrderVersion=EngineIncludeOrderVersion.Unreal5_9;
   DefaultBuildSettings=BuildSettingsVersion.Latest;
   ExtraModuleNames.Add("TAWSandbox");
 }
}
