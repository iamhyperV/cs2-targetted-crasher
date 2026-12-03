#include "GameProcess.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>

namespace {

bool FindCs2Process(DWORD& pid)
{
	HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	PROCESSENTRY32W entry;
	bool found = false;

	if (snapshot == INVALID_HANDLE_VALUE)
		return false;

	entry.dwSize = sizeof(entry);
	if (Process32FirstW(snapshot, &entry)) {
		do {
			if (_wcsicmp(entry.szExeFile, L"cs2.exe") == 0) {
				pid = entry.th32ProcessID;
				found = true;
				break;
			}
		} while (Process32NextW(snapshot, &entry));
	}
	CloseHandle(snapshot);
	return found;
}

std::uint64_t FindClientBase(DWORD pid)
{
	HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, pid);
	MODULEENTRY32W entry;
	std::uint64_t base = 0;

	if (snapshot == INVALID_HANDLE_VALUE)
		return base;

	entry.dwSize = sizeof(entry);
	if (Module32FirstW(snapshot, &entry)) {
		do {
			if (_wcsicmp(entry.szModule, L"client.dll") == 0) {
				base = (std::uint64_t)(UINT_PTR)entry.modBaseAddr;
				break;
			}
		} while (Module32NextW(snapshot, &entry));
	}
	CloseHandle(snapshot);
	return base;
}

}

bool GameProcess::Attach()
{
	if (handle_ != nullptr) {
		DWORD code = 0;
		GetExitCodeProcess(handle_, &code);
		if (code == STILL_ACTIVE)
			return clientBase_ != 0;
		CloseHandle(handle_);
		handle_ = nullptr;
		clientBase_ = 0;
	}

	DWORD pid = 0;
	if (!FindCs2Process(pid))
		return false;

	clientBase_ = FindClientBase(pid);
	if (clientBase_ == 0)
		return false;

	handle_ = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION,
						  FALSE, pid);
	return handle_ != nullptr;
}

bool GameProcess::Read(std::uint64_t address, void* buffer, size_t size) const
{
	SIZE_T bytesRead = 0;
	return handle_ != nullptr
		&& ReadProcessMemory(handle_, (LPCVOID)(UINT_PTR)address, buffer,
							 size, &bytesRead)
		&& bytesRead == size;
}

std::uint32_t GameProcess::ReadU32(std::uint64_t address) const
{
	std::uint32_t value = 0;
	Read(address, &value, sizeof(value));
	return value;
}

std::uint64_t GameProcess::ReadU64(std::uint64_t address) const
{
	std::uint64_t value = 0;
	Read(address, &value, sizeof(value));
	return value;
}

bool GameProcess::ReadText(std::uint64_t address, char* out, size_t size) const
{
	if (size == 0 || !Read(address, out, size))
		return false;
	out[size - 1] = '\0';
	return true;
}
