
#include "pch.h"
#include "SuiteSpot.h"
#include "MapList.h"
#include <fstream>
#include <string>
#include <algorithm>

// ===== SuiteSpot persistence helpers =====
std::filesystem::path SuiteSpot::GetDataRoot() const {
    const char* appdata = std::getenv("APPDATA");
    if (!appdata) return std::filesystem::path();
    return std::filesystem::path(appdata) / "bakkesmod" / "bakkesmod" / "data";
}
std::filesystem::path SuiteSpot::GetSuiteTrainingDir() const { return GetDataRoot() / "SuiteTraining"; }
std::filesystem::path SuiteSpot::GetSuiteWorkshopsDir() const { return GetDataRoot() / "SuiteWorkshops"; }
std::filesystem::path SuiteSpot::GetTrainingFilePath() const { return GetSuiteTrainingDir() / "SuiteSpotTrainingMaps.txt"; }
std::filesystem::path SuiteSpot::GetWorkshopFilePath() const { return GetSuiteWorkshopsDir() / "(mirror-only/no-manifest)"; }

void SuiteSpot::EnsureDataDirectories() const const {
    std::error_code ec;
    auto root = GetDataRoot();
    if (!root.empty()) std::filesystem::create_directories(root, ec);
    ec.clear(); std::filesystem::create_directories(GetSuiteTrainingDir(), ec);
    ec.clear(); std::filesystem::create_directories(GetSuiteWorkshopsDir(), ec);
}

void SuiteSpot::LoadTrainingMaps() {
    EnsureDataDirectories();
    EnsureReadmeFiles();
    RLTraining.clear();
    auto f = GetTrainingFilePath();
    std::error_code ec;
    if (!std::filesystem::exists(f, ec)) return;
    std::ifstream in(f.string());
    if (!in.is_open()) return;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        auto pos = line.find(',');
        if (pos == std::string::npos) continue;
        std::string code = line.substr(0, pos);
        std::string name = line.substr(pos+1);
        if (!code.empty() && !name.empty()) RLTraining.push_back({ code, name });
    }
}

void SuiteSpot::SaveTrainingMaps() const {
    auto f = GetTrainingFilePath();
    EnsureDataDirectories();
    EnsureReadmeFiles();
    std::ofstream out(f.string(), std::ios::trunc);
    if (!out.is_open()) return;
    for (const auto& e : RLTraining) out << e.code << "," << e.name << "\n";
}







// Mirror src directory recursively into dst
void SuiteSpot::MirrorDirectory(const std::filesystem::path& src, const std::filesystem::path& dst) const {
    std::error_code ec;
    if (!std::filesystem::exists(src, ec) || !std::filesystem::is_directory(src, ec)) return;
    std::filesystem::create_directories(dst, ec);
    for (auto const& entry : std::filesystem::recursive_directory_iterator(src, ec)) {
        if (ec) { ec.clear(); continue; }
        auto rel = std::filesystem::relative(entry.path(), src, ec);
        if (ec) { ec.clear(); continue; }
        auto target = dst / rel;
        if (entry.is_directory()) {
            std::filesystem::create_directories(target, ec);
        } else if (entry.is_regular_file()) {
            // copy if missing or different timestamp/size
            bool copyNeeded = true;
            if (std::filesystem::exists(target, ec)) {
                auto src_time = std::filesystem::last_write_time(entry.path(), ec);
                auto dst_time = std::filesystem::last_write_time(target, ec);
                auto src_size = std::filesystem::file_size(entry.path(), ec);
                auto dst_size = std::filesystem::file_size(target, ec);
                copyNeeded = (src_time != dst_time) || (src_size != dst_size);
            }
            if (copyNeeded) {
                std::filesystem::create_directories(target.parent_path(), ec);
                std::filesystem::copy_file(entry.path(), target, std::filesystem::copy_options::overwrite_existing, ec);
            }
        }
    }
}

void SuiteSpot::EnsureReadmeFiles() const {
    // SuiteTraining README
    auto tr = GetSuiteTrainingDir() / "README.txt";
    if (!std::filesystem::exists(tr)) {
        std::ofstream o(tr.string(), std::ios::trunc);
        o << "SuiteTraining\\SuiteSpotTrainingMaps.txt\n"
             "CSV format:\n"
             "    <training_code>,<display_name>\n"
             "One entry per line. This file is read on game start and updated when you add a map in SuiteSpot.\n";
    }
    // SuiteWorkshops README
    auto wr = GetSuiteWorkshopsDir() / "README.txt";
    if (!std::filesystem::exists(wr)) {
        std::ofstream o(wr.string(), std::ios::trunc);
        o << "SuiteWorkshops is a mirrored copy of your Rocket League 'mods' folder.\n"
             "Origin (Epic): C:\\Program Files\\Epic Games\\rocketleague\\TAGame\\CookedPCConsole\\mods\n"
             "On game start, SuiteSpot mirrors that folder here for persistence and indexing.\n"
             "Do not edit map files here unless you know what you're doing.\n";
    }
}


void SuiteSpot::DiscoverWorkshopInDir(const std::filesystem::path& dir) {
    std::error_code ec;
    if (!std::filesystem::exists(dir, ec) || !std::filesystem::is_directory(dir, ec)) return;
    for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
        if (ec) { ec.clear(); continue; }
        if (entry.is_directory()) {
            bool found = false;
            for (const auto& f : std::filesystem::directory_iterator(entry.path(), ec)) {
                if (ec) { ec.clear(); continue; }
                if (f.is_regular_file() && f.path().extension() == ".upk") {
                    RLWorkshop.push_back({ f.path().string(), entry.path().filename().string() });
                    found = true;
                    break;
                }
            }
        } else if (entry.is_regular_file() && entry.path().extension() == ".upk") {
            RLWorkshop.push_back({ entry.path().string(), entry.path().stem().string() });
        }
    }
}


void SuiteSpot::SaveWorkshopMaps() const {
    // No-op: SuiteWorkshops uses mirrored mods; no manifest file.
}


using namespace std;
using namespace std::filesystem;

void SuiteSpot::LoadWorkshopMaps()
{
    RLWorkshop.clear();

    // Common install roots (Epic + Steam). Adjust if yours differ.
    const std::vector<path> roots = {
        path{R"(C:\Program Files\Epic Games\rocketleague\TAGame\CookedPCConsole\mods)"},
        path{R"(C:\Program Files (x86)\Steam\steamapps\common\rocketleague\TAGame\CookedPCConsole\mods)"}
    };

    std::error_code ec;
    for (const auto& root : roots)
    {
        if (!exists(root, ec) || ec) continue;

        for (const auto& dir : directory_iterator(root, ec))
        {
            if (ec) { ec.clear(); continue; }
            if (!dir.is_directory()) continue;

            const auto mapFile = dir.path() / "map.upk";
            if (exists(mapFile, ec) && !ec)
            {
                WorkshopEntry w;
                w.filePath = mapFile.string();                 // full path to map
                w.name     = dir.path().filename().string();   // folder name as display name
                RLWorkshop.push_back(std::move(w));
            }
        }
    }

    // Nice to have: sort alphabetically
    std::sort(RLWorkshop.begin(), RLWorkshop.end(),
              [](const WorkshopEntry& a, const WorkshopEntry& b){ return a.name < b.name; });
}


using namespace std;
using namespace std::chrono_literals;

BAKKESMOD_PLUGIN(SuiteSpot, "SuiteSpot", plugin_version, PLUGINTYPE_FREEPLAY)

shared_ptr<CVarManagerWrapper> _globalCvarManager;

void SuiteSpot::SaveSettings() {
    std::ofstream file("suitespot_settings.cfg");
    if (!file.is_open()) return;
    file << (autoQueue ? 1 : 0) << "\n";
    file << mapType << "\n";
    file << delayQueueSec << "\n";
    file << delayFreeplaySec << "\n";
    file << delayTrainingSec << "\n";
    file << delayWorkshopSec << "\n";
    file << currentIndex << "\n";
    file << currentTrainingIndex << "\n";
    file << currentWorkshopIndex << "\n";
    file.close();
}

void SuiteSpot::LoadSettings() {
    std::ifstream file("suitespot_settings.cfg");
    if (!file.is_open()) return;
    int aq=0, mt=0, dq=0, df=0, dt=0, dw=0, ci=0, cti=0, cwi=0;
    file >> aq >> mt >> dq >> df >> dt >> dw >> ci >> cti >> cwi;
    autoQueue = aq!=0;
    mapType = mt;
    delayQueueSec = dq;
    delayFreeplaySec = df;
    delayTrainingSec = dt;
    delayWorkshopSec = dw;
    currentIndex = ci;
    currentTrainingIndex = cti;
    currentWorkshopIndex = cwi;
}

void SuiteSpot::LoadHooks() {
    // Re-queue/transition at match end or when main menu appears after a match
    gameWrapper->HookEvent("Function TAGame.GameEvent_Soccar_TA.EventMatchEnded", bind(&SuiteSpot::GameEndedEvent, this, placeholders::_1));
    gameWrapper->HookEvent("Function TAGame.AchievementManager_TA.HandleMatchEnded", bind(&SuiteSpot::GameEndedEvent, this, placeholders::_1));
}

void SuiteSpot::GameEndedEvent(std::string name) {
    if (!enabled) return;

    auto safeExecute = [&](int delaySec, const std::string& cmd) {
        if (delaySec <= 0) {
            cvarManager->executeCommand(cmd);
        } else {
            gameWrapper->SetTimeout([this, cmd](GameWrapper* gw) { cvarManager->executeCommand(cmd); }, static_cast<float>(delaySec));
        }
    };

    // Dispatch based on mapType
    if (mapType == 0) { // Freeplay
        if (currentIndex < 0 || currentIndex >= (int)RLMaps.size()) {
            LOG("SuiteSpot: Freeplay index out of range; skipping load.");
        } else {
            safeExecute(delayFreeplaySec, "load_freeplay " + RLMaps[currentIndex].code);
            LOG("SuiteSpot: Loading freeplay map: " + RLMaps[currentIndex].name);
        }
    } else if (mapType == 1) { // Training
        if (RLTraining.empty()) {
            LOG("SuiteSpot: No training maps configured.");
        } else {
            currentTrainingIndex = std::clamp(currentTrainingIndex, 0, (int)RLTraining.size()-1);
            safeExecute(delayTrainingSec, "load_training " + RLTraining[currentTrainingIndex].code);
            LOG("SuiteSpot: Loading training map: " + RLTraining[currentTrainingIndex].name);
        }
    } else if (mapType == 2) { // Workshop
        if (RLWorkshop.empty()) {
            LOG("SuiteSpot: No workshop maps configured.");
        } else {
            currentWorkshopIndex = std::clamp(currentWorkshopIndex, 0, (int)RLWorkshop.size()-1);
            safeExecute(delayWorkshopSec, "load_workshop \"" + RLWorkshop[currentWorkshopIndex].filePath + "\"");
            LOG("SuiteSpot: Loading workshop map: " + RLWorkshop[currentWorkshopIndex].name);
        }
    }

    if (autoQueue) {
        safeExecute(delayQueueSec, "queue");
        LOG("SuiteSpot: Auto-Queuing triggered.");
    }
}

void SuiteSpot::onLoad() {
    _globalCvarManager = cvarManager;
    LOG("SuiteSpot loaded");
    LoadSettings();
    EnsureDataDirectories();
    EnsureReadmeFiles();
    LoadTrainingMaps();
    LoadWorkshopMaps();
    LoadHooks();

    // Expose one enable cvar to integrate with BakkesMod settings
    cvarManager->registerCvar("suitespot_enabled", "0", "Enable SuiteSpot", true, true, 0, true, 1)
        .addOnValueChanged([this](string oldValue, CVarWrapper cvar) {
            enabled = cvar.getBoolValue();
        });
    // Store training maps string for persistence compatibility
    cvarManager->registerCvar("ss_training_maps", "", "Stored training maps", true, false, 0, false, 0);
}

void SuiteSpot::onUnload() {
    SaveSettings();
    LOG("SuiteSpot unloaded");
}