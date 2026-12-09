#pragma once
#include <cstddef>
#include <string>
#include <vector>

namespace ueopt::ini {
struct IniDiagnostic {
  std::size_t line;
  std::string message;
};

// Inspect only. Diagnostics never normalize or rewrite the INI.
std::vector<IniDiagnostic> DiagnoseEngineIni(const std::string& bytes);
} // namespace ueopt::ini
