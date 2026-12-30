#pragma once

#include "core/utils/LoggerDeclarations.h"
#include "core/DemoKernel.h"

namespace Phoenix {

	template <class... _Types>
	void Logger::info(LogLevel level, const std::string_view msg, const _Types&... args)
	{
		if (!DEMO->m_debug || kLogLevel < level)
			return;

		// Output to file
		const auto s = formatMsg("Info", vformat(msg, std::make_format_args(args...)));
		rememberRecent("info", s);
		writeToFile(s);

		// Output to Visual Studio
#if defined(_DEBUG) && defined(WIN32)
		if (level <= LogLevel::high)
			OutputDebugStringA(s.c_str());
#endif
	}

	template <class... _Types>
	void Logger::error(const std::string_view msg, const _Types&... args)
	{
		if (!DEMO->m_debug)
			return;

		const auto s = formatMsg("Error", vformat(msg, std::make_format_args(args...)));
		rememberRecent("error", s);

		// Output to file
		writeToFile(s);

		// Output to screen log
		DEMO->ImGuiAddLogMessage(s);

		// Output to Visual Studio
#if defined(_DEBUG) && defined(WIN32)
		OutputDebugStringA(s.c_str());
#endif
	}

}
