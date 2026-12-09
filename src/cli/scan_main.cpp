#include "game/GameScanner.h"
#include "engine/EngineDetectionRules.h"
#include <iostream>
#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
#else
int main(int argc, char** argv) {
#endif
  std::string rules_error;
  if(!ueopt::LoadEngineDetectionRulesFromExecutable(&rules_error)) {
    std::cerr<<"Engine detection rules: "<<rules_error<<"\n";
    return 3;
  }
  if(argc<2||argc>3){std::cerr<<"Uso: UEOptimizerScan <juego.exe> [carpeta-ini|--exe-only]\n";return 2;}
  const bool exe_only=argc==3 && std::filesystem::path(argv[2])==
    std::filesystem::path(L"--exe-only");
  if(exe_only) {
    const auto result=ueopt::DetectUnrealEngine(std::filesystem::path(argv[1]),false);
    std::cout<<"Analisis EXE: "<<(result.valid_pe?"PE valido":"PE no reconocido")<<"\n";
    std::cout<<"Arquitectura: "<<(result.pe_architecture.empty()?"Desconocida":result.pe_architecture)<<"\n";
    std::cout<<"Motor: "<<ueopt::UnrealGenerationName(result.generation)<<"\n";
    std::cout<<"Diagnostico: "<<ueopt::UnrealDetectionVerdictName(
      ueopt::AssessUnrealDetection(result))<<"\n";
    if(!result.build_branch.empty()) std::cout<<"Build: "<<result.build_branch<<"\n";
    std::cout<<"Fuerza de evidencia: "<<result.confidence<<"/100\n";
    std::cout<<"Secciones: ";
    for(const auto& section:result.pe_sections) std::cout<<section<<" ";
    std::cout<<"\n";
    std::cout<<"DLL importadas: ";
    for(const auto& dll:result.imported_dlls) std::cout<<dll<<" ";
    std::cout<<"\n";
    for(const auto& indicator:result.evidence)
      std::cout<<"  Evidencia: "<<indicator<<"\n";
    return result.generation==ueopt::UnrealGeneration::Unknown?1:0;
  }
  auto result=ueopt::Scan(std::filesystem::path(argv[1]),
                          argc==3?std::filesystem::path(argv[2]):std::filesystem::path{});
  std::cout<<"Estado: "<<result.confidence<<"\n";
  std::cout<<"Motor: "<<ueopt::UnrealGenerationName(result.engine.generation)<<"\n";
  std::cout<<"Diagnostico: "<<ueopt::UnrealDetectionVerdictName(
    ueopt::AssessUnrealDetection(result.engine))<<"\n";
  std::cout<<"Arquitectura EXE: "<<(result.engine.pe_architecture.empty()?"Desconocida":result.engine.pe_architecture)<<"\n";
  if(!result.engine.build_branch.empty())
    std::cout<<"Build: "<<result.engine.build_branch<<"\n";
  std::cout<<"Fuerza de evidencia: "<<result.engine.confidence<<"/100\n";
  for(const auto& indicator:result.engine.evidence)
    std::cout<<"  Evidencia: "<<indicator<<"\n";
  for(const auto& file:result.configs) {
    std::cout<<ueopt::Utf8(file.path)<<" ("<<file.source<<")\n";
    for(const auto& setting:file.settings)
      std::cout<<"  "<<setting.key<<"="<<setting.value<<"\n";
  }
  return result.confidence=="unknown"?1:0;
}
