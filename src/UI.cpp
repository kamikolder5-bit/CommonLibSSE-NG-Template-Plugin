#include "UI.h"

#include "Common.h"
#include "Races.h"

// Download SKSEMenuFramework.h from the Files tab of the SKSE Menu Framework Nexus page and put it next to this file.
#include "SKSEMenuFramework.h"

// The ImGui calls live in a namespace exposed by that header.
// If your copy of the header uses plain ImGui:: instead of ImGuiMCP::, change this one line.
namespace ui = ImGuiMCP;

namespace
{
	char g_filter[128]{};

	bool Matches(const HideRaces::RaceEntry& a_entry)
	{
		if (g_filter[0] == '\0') {
			return true;
		}
		const auto filter = HideRaces::ToLower(g_filter);
		return HideRaces::ToLower(a_entry.name).contains(filter) ||
		       HideRaces::ToLower(a_entry.plugin).contains(filter);
	}
}

void __stdcall HideRaces::UI::Render()
{
	auto& entries = HideRaces::Entries();

	ui::Text("Tick a race to hide it from the race selection list.");
	ui::Text("Changes are saved automatically and apply the next time the race menu opens.");
	ui::Separator();

	ui::InputText("Filter (race name or plugin)", g_filter, sizeof(g_filter));

	// Bulk-hide needs a filter, so a stray click can't hide every race in the list.
	const bool haveFilter = g_filter[0] != '\0';

	if (ui::Button("Hide all shown") && haveFilter) {
		for (auto& entry : entries) {
			if (Matches(entry) && !entry.hidden && !HideRaces::IsPlayerRace(entry)) {
				entry.hidden = true;
				HideRaces::Apply(entry);
			}
		}
		HideRaces::SaveConfig();
	}
	ui::SameLine();
	if (ui::Button("Show all shown")) {
		for (auto& entry : entries) {
			if (Matches(entry) && entry.hidden) {
				entry.hidden = false;
				HideRaces::Apply(entry);
			}
		}
		HideRaces::SaveConfig();
	}

	ui::Text("Tip: type your UBE plugin's file name in the filter, then press 'Hide all shown' (needs a filter).");

	std::string lastPlugin;
	for (auto& entry : entries) {
		if (!Matches(entry)) {
			continue;
		}

		if (entry.plugin != lastPlugin) {
			ui::Separator();
			ui::Text("%s", entry.plugin.c_str());
			lastPlugin = entry.plugin;
		}

		// Never allow hiding the race the player currently is.
		if (!entry.hidden && HideRaces::IsPlayerRace(entry)) {
			ui::Text("    %s [%s]  (your current race)", entry.name.c_str(), entry.localId.c_str());
			continue;
		}

		const auto label = std::format("{} [{}]##{}", entry.name, entry.localId, entry.key);
		bool       hidden = entry.hidden;
		if (ui::Checkbox(label.c_str(), &hidden)) {
			entry.hidden = hidden;
			HideRaces::Apply(entry);
			HideRaces::SaveConfig();
		}
	}
}

void HideRaces::UI::Register()
{
	if (!SKSEMenuFramework::IsInstalled()) {
		logger::info("SKSE Menu Framework not installed, in-game menu page skipped (HideRaces.ini still applies)");
		return;
	}

	SKSEMenuFramework::SetSection("Hide Races");
	SKSEMenuFramework::AddSectionItem("Races", HideRaces::UI::Render);
}
