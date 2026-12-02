#include "Common.h"
#include "Races.h"
#include "UI.h"

#include <spdlog/sinks/basic_file_sink.h>

namespace
{
	void SetupLog()
	{
		auto path = logger::log_directory();
		if (!path) {
			return;
		}
		*path /= "HideRaces.log";

		auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), true);
		auto log = std::make_shared<spdlog::logger>("global log", std::move(sink));
		log->set_level(spdlog::level::info);
		log->flush_on(spdlog::level::info);
		spdlog::set_default_logger(std::move(log));
	}

	void OnMessage(SKSE::MessagingInterface::Message* a_msg)
	{
		// kDataLoaded: every plugin and form is loaded, and every other SKSE plugin has initialised.
		if (a_msg->type == SKSE::MessagingInterface::kDataLoaded) {
			HideRaces::Load();
			HideRaces::UI::Register();
		}
	}
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
	SKSE::Init(a_skse);
	SetupLog();
	logger::info("HideRaces loaded");

	SKSE::GetMessagingInterface()->RegisterListener(OnMessage);
	return true;
}
