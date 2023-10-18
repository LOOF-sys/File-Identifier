#include <iostream>
#include <windows.h>

#define TARGET_NAME "target.idfile"
#define Return(value) system("pause"); return value
#define __stringifymacro(m) #m

__forceinline uint64_t WinCombineValues(uint64_t Value1, uint64_t Value2)
{
	return (Value1 | Value2);
}

__forceinline bool WinIsCombinedValueValid(uint64_t HostValue, uint64_t TestingAgainst)
{
	return (WinCombineValues(HostValue, TestingAgainst) == HostValue);
}

int main()
{
	OFSTRUCT BasicFileInfo = {};
	auto Target = (HANDLE)OpenFile(TARGET_NAME, &BasicFileInfo, OF_READ);
	if (Target == INVALID_HANDLE_VALUE || !Target)
	{
		std::cout << "Failed to get target" << std::endl;
		system("pause");
		return 0;
	}

	LARGE_INTEGER FullFileSize = {};
	if (!GetFileSizeEx(Target, &FullFileSize))
	{
		std::cout << "Couldn't get file size" << std::endl;
		system("pause");
		return 0;
	}

	uint64_t FileSize = FullFileSize.QuadPart;
	auto FileData = (PBYTE)VirtualAlloc(nullptr, FileSize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	if (!FileData)
	{
		std::cout << "No file data" << std::endl;
		system("pause");
		return 0;
	}
	if (FileSize < 0x1000)
	{
		std::cout << "Data file/not supported by windows" << std::endl;
		system("pause");
		return 0;
	}

	DWORD BytesRead = 0;
	if (!ReadFile(Target, FileData, FileSize, &BytesRead, NULL))
	{
		std::cout << "Retrieved file data" << std::endl;
		system("pause");
		return 0;
	}

	bool FileIsExecutable = false;
	bool RelocationsStripped = false;
	bool DebugSymbolsStipped = false;
	bool KernelDriver = false;
	bool RequireLauncher = false;
	bool Bit32 = false;
	bool DotNetFile = false;

	auto DosHeader = (PIMAGE_DOS_HEADER)FileData;
	if (DosHeader->e_magic != 0x5A4D)
	{
		std::cout << "Data file/not supported by windows" << std::endl;
		system("pause");
		return 0;
	}
	auto NtHeaders = (PIMAGE_NT_HEADERS)(FileData + DosHeader->e_lfanew);
	uint64_t Characteristics = NtHeaders->FileHeader.Characteristics;
	uint64_t Subsystem = NtHeaders->OptionalHeader.Subsystem;
	if (WinIsCombinedValueValid(Characteristics, IMAGE_FILE_RELOCS_STRIPPED)) { RelocationsStripped = true; std::cout << __stringifymacro(IMAGE_FILE_RELOCS_STRIPPED) << std::endl; }
	if (WinIsCombinedValueValid(Characteristics, IMAGE_FILE_EXECUTABLE_IMAGE)) { FileIsExecutable = true; std::cout << __stringifymacro(IMAGE_FILE_EXECUTABLE_IMAGE) << std::endl; }
	if (WinIsCombinedValueValid(Characteristics, IMAGE_FILE_LINE_NUMS_STRIPPED)) std::cout << __stringifymacro(IMAGE_FILE_LINE_NUMS_STRIPPED) << std::endl;
	if (WinIsCombinedValueValid(Characteristics, IMAGE_FILE_LOCAL_SYMS_STRIPPED)) std::cout << __stringifymacro(IMAGE_FILE_LOCAL_SYMS_STRIPPED) << std::endl;
	if (WinIsCombinedValueValid(Characteristics, IMAGE_FILE_LARGE_ADDRESS_AWARE)) std::cout << __stringifymacro(IMAGE_FILE_LARGE_ADDRESS_AWARE) << std::endl;
	if (WinIsCombinedValueValid(Characteristics, IMAGE_FILE_32BIT_MACHINE)) { Bit32 = true; std::cout << __stringifymacro(IMAGE_FILE_32BIT_MACHINE) << std::endl; }
	if (WinIsCombinedValueValid(Characteristics, IMAGE_FILE_DEBUG_STRIPPED)) { DebugSymbolsStipped = true; std::cout << __stringifymacro(IMAGE_FILE_DEBUG_STRIPPED) << std::endl; }
	if (WinIsCombinedValueValid(Characteristics, IMAGE_FILE_REMOVABLE_RUN_FROM_SWAP)) std::cout << __stringifymacro(IMAGE_FILE_REMOVABLE_RUN_FROM_SWAP) << std::endl;
	if (WinIsCombinedValueValid(Characteristics, IMAGE_FILE_NET_RUN_FROM_SWAP)) { DotNetFile = true;  std::cout << __stringifymacro(IMAGE_FILE_NET_RUN_FROM_SWAP) << std::endl; }
	if (WinIsCombinedValueValid(Characteristics, IMAGE_FILE_SYSTEM)) { KernelDriver = true; std::cout << __stringifymacro(IMAGE_FILE_SYSTEM) << std::endl; } // this flag is no longer required to be set for a kernel file
	if (WinIsCombinedValueValid(Characteristics, IMAGE_FILE_DLL)) { RequireLauncher = true; std::cout << __stringifymacro(IMAGE_FILE_DLL) << std::endl; }
	if (WinIsCombinedValueValid(Characteristics, IMAGE_FILE_UP_SYSTEM_ONLY)) std::cout << __stringifymacro(IMAGE_FILE_UP_SYSTEM_ONLY) << std::endl;
	if (!FileIsExecutable) { std::cout << "File cannot be analyzed because its not executable" << std::endl; Return(0); }
	if (Bit32) std::cout << "Architecture is x86 (32 Bit)" << std::endl;
	if (KernelDriver || Subsystem == IMAGE_SUBSYSTEM_NATIVE) { std::cout << "Extension is (.sys), Kernel Driver" << std::endl; Return(0); }
	if (DotNetFile) std::cout << ".NET Application (.exe)" << std::endl;
	if (Subsystem == IMAGE_SUBSYSTEM_WINDOWS_BOOT_APPLICATION) std::cout << "Invoked on Startup (.exe)" << std::endl;
	if (Subsystem == IMAGE_SUBSYSTEM_WINDOWS_GUI) std::cout << "Uses Console (.dll)/(.exe)" << std::endl;
	if (Subsystem == IMAGE_SUBSYSTEM_NATIVE_WINDOWS) { std::cout << "Extension is (.sys), Compatability Mode Kernel Driver" << std::endl; Return(0); }
	if (Subsystem == IMAGE_SUBSYSTEM_EFI_APPLICATION) { std::cout << "(Unknown extension, assumed (.sys)), UEFI Application" << std::endl; Return(0); }
	if (Subsystem == IMAGE_SUBSYSTEM_EFI_BOOT_SERVICE_DRIVER) { std::cout << "(Unknown extension, assumed (.sys)), UEFI Boot Service Driver" << std::endl; Return(0); }
	if (Subsystem == IMAGE_SUBSYSTEM_EFI_RUNTIME_DRIVER) { std::cout << "(Unknown extension, assumed (.sys)), UEFI Runtime Driver" << std::endl; Return(0); }
	if (Subsystem == IMAGE_SUBSYSTEM_EFI_ROM) { std::cout << "(Unknown extension, assumed (.sys)), UEFI ROM Driver" << std::endl; Return(0); }
	if (Subsystem == IMAGE_SUBSYSTEM_WINDOWS_CUI || Subsystem == IMAGE_SUBSYSTEM_OS2_CUI || Subsystem == IMAGE_SUBSYSTEM_POSIX_CUI) std::cout << "Most likely (.dll)" << std::endl;
	if (RelocationsStripped) std::cout << "Extension is (.exe), cant be a (.dll)" << std::endl;
	if (RequireLauncher) std::cout << "Extension is (.dll), Can't be (.exe)" << std::endl;

	system("pause");
}
