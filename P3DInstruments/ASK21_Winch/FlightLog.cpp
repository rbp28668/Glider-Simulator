#include "pch.h"
#include <cstdarg>
#include <share.h>
#include "FlightLog.h"

// Full path of this DLL, or empty if it can't be found.
static std::wstring GetDllPath()
{
	HMODULE hModule = NULL;
	if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
		reinterpret_cast<LPCWSTR>(&GetDllPath), &hModule))
	{
		return std::wstring();
	}

	wchar_t path[MAX_PATH];
	const DWORD length = GetModuleFileNameW(hModule, path, MAX_PATH);
	return (length == 0 || length >= MAX_PATH) ? std::wstring() : std::wstring(path, length);
}

FlightLog& FlightLog::instance()
{
	static FlightLog log;
	return log;
}

void FlightLog::start()
{
	const std::wstring dll = GetDllPath();
	{
		std::lock_guard<std::mutex> lock(m_guard);
		if (m_file || dll.empty()) return;

		const std::wstring base = dll.substr(0, dll.find_last_of(L'.'));
		MoveFileExW((base + L".log").c_str(), (base + L".old.log").c_str(), MOVEFILE_REPLACE_EXISTING);
		m_file = _wfsopen((base + L".log").c_str(), L"w", _SH_DENYWR); // so it can be read while P3D is running
	}
#ifdef _DEBUG
	const char* configuration = "Debug";
#else
	const char* configuration = "Release";
#endif
	write("ASK21_Winch %s, built " __DATE__ " " __TIME__, configuration);
}

void FlightLog::stop()
{
	write("P3D is closing");
	std::lock_guard<std::mutex> lock(m_guard);
	if (m_file)
	{
		fclose(m_file);
		m_file = nullptr;
	}
}

void FlightLog::write(const char* format, ...)
{
	std::lock_guard<std::mutex> lock(m_guard);
	if (!m_file) return;

	SYSTEMTIME now;
	GetLocalTime(&now);
	fprintf(m_file, "%02u:%02u:%02u.%03u ", now.wHour, now.wMinute, now.wSecond, now.wMilliseconds);

	va_list args;
	va_start(args, format);
	vfprintf(m_file, format, args);
	va_end(args);

	fputc('\n', m_file);
	fflush(m_file); // P3D might not get the chance to close it
}
