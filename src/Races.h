#pragma once
#include "Common.h"

namespace HideRaces
{
	struct RaceEntry
	{
		RE::TESRace* race{ nullptr };
		std::string  key;      // "Plugin.esp|0x00001234" (origin plugin + local form ID), stable across load orders
		std::string  name;     // display name
		std::string  plugin;   // origin plugin file name
		std::string  localId;  // "0x00001234"
		bool         hidden{ false };
	};

	inline std::string ToLower(std::string s)
	{
		std::ranges::transform(s, s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
		return s;
	}

	// All races that were playable when the game finished loading (i.e. the ones RaceMenu would list).
	std::vector<RaceEntry>& Entries();

	// Scans races, reads HideRaces.ini and applies the hidden state. Call once on kDataLoaded.
	void Load();

	// Makes the race's Playable flag match entry.hidden.
	void Apply(RaceEntry& a_entry);

	// Writes HideRaces.ini.
	void SaveConfig();

	// True if this is the race of the player character right now.
	bool IsPlayerRace(const RaceEntry& a_entry);
}
