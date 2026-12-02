#pragma once

namespace HideRaces::UI
{
	// Adds the "Hide Races" section to SKSE Menu Framework (does nothing if the framework isn't installed).
	void Register();

	// Draws the page. Called by the framework every frame while the page is open.
	void __stdcall Render();
}
