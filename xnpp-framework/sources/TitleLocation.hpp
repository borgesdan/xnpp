#pragma once
#include <filesystem>
#include <Xna/Macros/Platform.hpp>

#if PLATFORM_WINDOWS
#define NOMINMAX
#include <Windows.h>
#elif PLATFORM_LINUX
#include <unistd.h>
#include <limits.h>
#elif PLATFORM_MACOS
#include <mach-o/dyld.h>
#endif

namespace Xna {
	//Internal class
	struct TitleLocation final {
	private:
		static inline const std::filesystem::path& Path() {
			if (_titleLocation.empty())
			{
#if PLATFORM_WINDOWS
				wchar_t buffer[MAX_PATH]{};
				const auto length = GetModuleFileNameW(nullptr, buffer, MAX_PATH);

				if (length > 0)
					_titleLocation = std::filesystem::path(buffer, buffer + length);
#elif PLATFORM_MACOS
				char buffer[PATH_MAX];
				uint32_t size = sizeof(buffer);
				if (_NSGetExecutablePath(buffer, &size) == 0) {
					_titleLocation = std::filesystem::path(buffer);
				}
#elif PLATFORM_LINUX
				char buffer[PATH_MAX];
				ssize_t count = readlink("/proc/self/exe", buffer, PATH_MAX);
				if (count != -1) {
					_titleLocation = std::filesystem::path(buffer, buffer + count);
				}
#endif
			}

			return _titleLocation;
		}		

	private:
		static inline std::filesystem::path _titleLocation = "";
		friend struct TitleContainer;
		friend struct ContentManager;
		friend struct ContentReader;
	};
}