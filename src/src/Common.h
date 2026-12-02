#pragma once

// Pulls in CommonLibSSE-NG, SKSE and the standard headers used across the plugin.
// If your template already has a PCH.h that does this, it is harmless to keep both.
#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <format>
#include <fstream>
#include <map>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace logger = SKSE::log;
