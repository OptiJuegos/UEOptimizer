#pragma once
#include <filesystem>
#include <string>
#include <vector>
namespace ueopt {
struct SavedGame {
  std::filesystem::path executable;
  std::filesystem::path manual_config_folder;
  std::filesystem::path icon_png;
  std::string name;
  bool optimized=false;
};
class GameLibrary {
public:
  bool Load(std::string* error=nullptr);
  bool AddOrUpdate(const std::filesystem::path& executable,bool optimized,
                   std::string* error=nullptr,
                   const std::filesystem::path& manual_config_folder={});
  const std::vector<SavedGame>& Games() const {return games_;}
private:
  std::vector<SavedGame> games_;
};
}
