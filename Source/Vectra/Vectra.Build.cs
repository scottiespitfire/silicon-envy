using UnrealBuildTool;
using System;
using System.IO;
using System.Security.Cryptography;

public class Vectra : ModuleRules
{
    public Vectra(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        // Optional header-only NVTX v3. No SDK required for collaborators,
        // packaged games, or shipping. Do not stage development headers.
        string NvtxPath = Path.GetFullPath(Path.Combine(ModuleDirectory,
            "../../Saved/Studio/nsight-systems/target-windows-x64/nvtx/include"));
        bool WithNvtx = Target.Platform == UnrealTargetPlatform.Win64 &&
            Target.Type == TargetType.Editor && File.Exists(Path.Combine(NvtxPath, "nvtx3/nvToolsExt.h"));
        if (WithNvtx) PrivateIncludePaths.Add(NvtxPath);
        PrivateDefinitions.Add("VECTRA_NVTX=" + (WithNvtx ? "1" : "0"));
        PrivateDependencyModuleNames.AddRange(new[] { "EnhancedInput", "Slate", "SlateCore", "UMG", "ProceduralMeshComponent", "AudioMixer", "AudioExtensions", "Sockets", "ApplicationCore", "ImageCore" });
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore" });
        PrivateDependencyModuleNames.AddRange(new[] { "StateTreeModule", "SmartObjectsModule", "GameplayTags", "PropertyBindingUtils" });
        if (Target.bBuildEditor)
            PrivateDependencyModuleNames.Add("StateTreeEditorModule");

        if (Target.Configuration != UnrealTargetConfiguration.Shipping)
            AddEngineThirdPartyPrivateStaticDependencies(Target, "OpenSSL");

        // Only game receipts carry the verified, compiled contact bank.
        // The editor has a separate private audition path and a fallback.
        if (Target.Platform == UnrealTargetPlatform.Win64 && Target.Type == TargetType.Game &&
            !Target.bGenerateProjectFiles)
        {
            const string RelativeBank = "Binaries/Win64/WorkshopAudio/Hardware.pcm";
            const string Digest = "587AE21F8B8468CFBBBD644A3CA038E6D26469DCA37E513B50E5B39D8A5E4AA0";
            string Bank = Path.GetFullPath(Path.Combine(ModuleDirectory, "../..", RelativeBank));
            FileInfo Info = new FileInfo(Bank);
            if (!Info.Exists || Info.Length != 822600 || (Info.Attributes & FileAttributes.ReparsePoint) != 0 ||
                Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(Bank))) != Digest)
            {
                throw new BuildException("Win64 Vectra needs the approved MGW bank. On the licensed workstation run " +
                    "python -I -B Tools/StageHardware.py prepare from VectraReal before building. See Design/HardwareStaging.md.");
            }
            ExternalDependencies.Add(Bank);
            RuntimeDependencies.Add("$(ProjectDir)/" + RelativeBank, StagedFileType.UFS);
            // The Windows bootstrap reads the PNG before mounting game paks.
            // WinPlatform.Automation only adds Splash.bmp automatically.
            RuntimeDependencies.Add("$(ProjectDir)/Content/Splash/Splash.png", StagedFileType.NonUFS);
            // Keep previews, authoring SVGs and alternate logo exports out of the game.
            foreach (string Resource in new[] {
                "Fonts/OFL.txt", "Fonts/SourceCodePro-Medium.ttf", "Fonts/SourceCodePro-SemiBold.ttf",
                "Fonts/SourceCodePro-Bold.ttf", "Logo03/SE-03-Icon.png", "Logo03/SE-03-Horizontal.png"
            })
                RuntimeDependencies.Add("$(ProjectDir)/Content/Identity/" + Resource, StagedFileType.UFS);
        }
    }
}
