#pragma once
#include <filesystem>
#include <string>
#include <vector>

namespace ueopt {
enum class UnrealGeneration {Unknown, UE3, UE4, UE5, UE4OrUE5};
// An absence of Unreal signatures is not proof that a game uses another engine.
enum class UnrealDetectionVerdict {
  InvalidExecutable, Unconfirmed, Possible, Probable, StrongEvidence
};
struct EngineDetection {
  UnrealGeneration generation=UnrealGeneration::Unknown;
  int confidence=0; // Evidence strength, not a calibrated probability.
  std::vector<std::string> evidence;
  bool valid_pe=false;
  std::string pe_architecture;
  std::vector<std::string> pe_sections;
  std::vector<std::string> imported_dlls;
  std::string build_branch; // Explicit ++UE4/UE5+Release-* string, if present.
};
const char* UnrealGenerationName(UnrealGeneration generation);
UnrealDetectionVerdict AssessUnrealDetection(const EngineDetection& detection);
const char* UnrealDetectionVerdictName(UnrealDetectionVerdict verdict);
// Only a valid PE with actual Unreal evidence may open the settings page.
// UE4OrUE5 remains eligible: a packaged launcher may only reveal PAK files.
// An unknown, conflicting or invalid PE must never enable game configuration.
bool CanOpenUnrealSettings(const EngineDetection& detection);
// With inspect_install=false only information stored in the EXE is inspected.
EngineDetection DetectUnrealEngine(const std::filesystem::path& executable,
                                   bool inspect_install=true);
}
