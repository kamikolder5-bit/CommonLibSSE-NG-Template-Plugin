#include "Races.h"

namespace
{
	constexpr auto kIniDir = "Data/SKSE/Plugins";
	constexpr auto kIniPath = "Data/SKSE/Plugins/HideRaces.ini";

	std::vector<HideRaces::RaceEntry>  g_entries;
	std::map<std::string, std::string> g_orphans;  // ini lines whose race isn't installed right now; kept so they aren't lost

	std::string Trim(std::string a_str)
	{
		const auto notSpace = [](unsigned char c) { return !std::isspace(c); };
		a_str.erase(a_str.begin(), std::ranges::find_if(a_str, notSpace));
		a_str.erase(std::ranges::find_if(a_str.rbegin(), a_str.rend(), notSpace).base(), a_str.end());
		return a_str;
	}

	// lower-cased key -> original line
	std::map<std::string, std::string> ReadIni()
	{
		std::map<std::string, std::string> result;
		std::ifstream                      file(kIniPath);
		std::string                        line;
		while (std::getline(file, line)) {
			if (const auto pos = line.find(';'); pos != std::string::npos) {
				line.erase(pos);
			}
			line = Trim(line);
			if (line.empty() || line.front() == '[') {
				continue;
			}
			result[HideRaces::ToLower(line)] = line;
		}
		return result;
	}
}

namespace HideRaces
{
	std::vector<RaceEntry>& Entries()
	{
		return g_entries;
	}

	void Load()
	{
		g_entries.clear();
		g_orphans.clear();

		auto ini = ReadIni();

		auto* dataHandler = RE::TESDataHandler::GetSingleton();
		if (!dataHandler) {
			logger::error("TESDataHandler not available");
			return;
		}

		for (auto* race : dataHandler->GetFormArray<RE::TESRace>()) {
			if (!race) {
				continue;
			}
			// Only list races that RaceMenu would show. Already-unplayable races are left alone.
			if (!race->data.flags.any(RE::RACE_DATA::Flag::kPlayable)) {
				continue;
			}

			RaceEntry entry;
			entry.race = race;

			const auto* file = race->GetFile(0);  // file that originally defined the record
			entry.plugin = file ? std::string(file->GetFilename()) : "Unknown";

			const std::uint32_t id = race->GetFormID();
			const std::uint32_t local = (id >> 24) == 0xFE ? (id & 0xFFF) : (id & 0xFFFFFF);
			entry.localId = std::format("0x{:08X}", local);
			entry.key = entry.plugin + "|" + entry.localId;

			const char* name = race->GetName();
			const char* edid = race->GetFormEditorID();
			if (name && *name) {
				entry.name = name;
			} else if (edid && *edid) {
				entry.name = edid;
			} else {
				entry.name = "(unnamed)";
			}

			if (const auto it = ini.find(ToLower(entry.key)); it != ini.end()) {
				entry.hidden = true;
				ini.erase(it);
			}

			g_entries.push_back(std::move(entry));
		}

		g_orphans = std::move(ini);

		std::ranges::sort(g_entries, [](const RaceEntry& a, const RaceEntry& b) {
			if (const auto c = ToLower(a.plugin).compare(ToLower(b.plugin)); c != 0) {
				return c < 0;
			}
			return ToLower(a.name) < ToLower(b.name);
		});

		std::size_t hiddenCount = 0;
		for (auto& entry : g_entries) {
			if (entry.hidden) {
				Apply(entry);
				++hiddenCount;
			}
		}

		logger::info("Found {} playable races, {} hidden by config", g_entries.size(), hiddenCount);
	}

	void Apply(RaceEntry& a_entry)
	{
		if (!a_entry.race) {
			return;
		}
		if (a_entry.hidden) {
			a_entry.race->data.flags.reset(RE::RACE_DATA::Flag::kPlayable);
		} else {
			a_entry.race->data.flags.set(RE::RACE_DATA::Flag::kPlayable);
		}
	}

	void SaveConfig()
	{
		std::error_code ec;
		std::filesystem::create_directories(kIniDir, ec);

		std::ofstream file(kIniPath, std::ios::trunc);
		if (!file) {
			logger::error("Could not write {}", kIniPath);
			return;
		}

		file << "; HideRaces - races hidden from the race selection list.\n"
			 << "; One race per line: PluginName|LocalFormID. Easiest to edit in-game through SKSE Menu Framework.\n"
			 << "[Hidden]\n";

		for (const auto& entry : g_entries) {
			if (entry.hidden) {
				file << entry.key << " ; " << entry.name << "\n";
			}
		}
		for (const auto& [lower, raw] : g_orphans) {
			file << raw << "\n";
		}
	}

	bool IsPlayerRace(const RaceEntry& a_entry)
	{
		const auto* player = RE::PlayerCharacter::GetSingleton();
		return player && a_entry.race && player->GetRace() == a_entry.race;
	}
}
