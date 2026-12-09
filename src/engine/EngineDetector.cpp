#include "engine/EngineDetector.h"
#include "engine/EngineDetectionInternal.h"

namespace ueopt {
const char* UnrealGenerationName(UnrealGeneration generation) {
  const auto* rules=ActiveEngineDetectionRules();
  if(!rules) return "Unknown";
  switch(generation) {
    case UnrealGeneration::UE3:return rules->Get("generation.ue3").c_str();
    case UnrealGeneration::UE4:return rules->Get("generation.ue4").c_str();
    case UnrealGeneration::UE5:return rules->Get("generation.ue5").c_str();
    case UnrealGeneration::UE4OrUE5:return rules->Get("generation.modern").c_str();
    default:return rules->Get("generation.unknown").c_str();
  }
}
UnrealDetectionVerdict AssessUnrealDetection(const EngineDetection& detection) {
  // A title-specific INI may indicate UE3 even when an EXE is unreadable.
  // The diagnosis must still distinguish the independent PE validation.
  if(!detection.valid_pe) return UnrealDetectionVerdict::InvalidExecutable;
  if(detection.generation==UnrealGeneration::Unknown)
    return UnrealDetectionVerdict::Unconfirmed;
  if(detection.generation==UnrealGeneration::UE4OrUE5)
    return UnrealDetectionVerdict::Possible;
  if(detection.confidence>=90) return UnrealDetectionVerdict::StrongEvidence;
  if(detection.confidence>=60) return UnrealDetectionVerdict::Probable;
  return UnrealDetectionVerdict::Possible;
}
const char* UnrealDetectionVerdictName(UnrealDetectionVerdict verdict) {
  const auto* rules=ActiveEngineDetectionRules();
  if(!rules) return "Unknown";
  switch(verdict) {
    case UnrealDetectionVerdict::InvalidExecutable:
      return rules->Get("verdict.invalid").c_str();
    case UnrealDetectionVerdict::Unconfirmed:
      return rules->Get("verdict.unconfirmed").c_str();
    case UnrealDetectionVerdict::Possible:
      return rules->Get("verdict.possible").c_str();
    case UnrealDetectionVerdict::Probable:
      return rules->Get("verdict.probable").c_str();
    case UnrealDetectionVerdict::StrongEvidence:
      return rules->Get("verdict.strong").c_str();
  }
  return rules->Get("verdict.unknown").c_str();
}
bool CanOpenUnrealSettings(const EngineDetection& detection) {
  switch(AssessUnrealDetection(detection)) {
    case UnrealDetectionVerdict::Possible:
    case UnrealDetectionVerdict::Probable:
    case UnrealDetectionVerdict::StrongEvidence:
      return true;
    case UnrealDetectionVerdict::InvalidExecutable:
    case UnrealDetectionVerdict::Unconfirmed:
      return false;
  }
  return false;
}
EngineDetection DetectUnrealEngine(const std::filesystem::path& executable,bool inspect_install) {
  EngineDetection result;
  const auto* rules=ActiveEngineDetectionRules();
  if(!rules) return result;
  std::error_code ec;
  if(Lower(executable.extension().string())!=".exe" ||
     !std::filesystem::is_regular_file(executable,ec)) return result;
  Scores scores;
  InspectExe(executable,scores,result,*rules);
  // Never infer an Unreal engine solely from neighbouring PAK/UPK files
  // when the alleged executable has an invalid or unreadable PE structure.
  if(!result.valid_pe) return result;
  if(inspect_install) InspectInstall(executable,scores,*rules);
  // Contradictory strong generations may arise from plugins or third-party
  // strings inside PE resources: never make a definitive classification.
  const int modern_best=std::max(scores.ue4,scores.ue5);
  if(scores.ue3>=90 && modern_best>=90) {
    result.evidence={rules->Get("evidence.conflict.ue3")};
    result.build_branch.clear();
    return result;
  }
  if(scores.ue4>=90 && scores.ue5>=90) {
    result.evidence={rules->Get("evidence.conflict.modern")};
    result.build_branch.clear();
    return result;
  }
  result.evidence=scores.evidence;
  if(scores.ue3>=60 && scores.ue3>=modern_best+20 &&
     (scores.ue3>=90 || scores.modern<60)) {
    result.generation=UnrealGeneration::UE3;
    result.confidence=scores.ue3;
  } else if(scores.ue4>=60 && scores.ue4>=scores.ue5+20 &&
            scores.ue4>=scores.ue3+20) {
    result.generation=UnrealGeneration::UE4;
    result.confidence=scores.ue4;
  } else if(scores.ue5>=60 && scores.ue5>=scores.ue4+20 &&
            scores.ue5>=scores.ue3+20) {
    result.generation=UnrealGeneration::UE5;
    result.confidence=scores.ue5;
  } else if(scores.packaged_content && scores.modern>=40 && scores.ue3<60) {
    result.generation=UnrealGeneration::UE4OrUE5;
    result.confidence=std::min(75,scores.modern);
  }
  return result;
}
}
