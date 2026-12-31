#pragma once

#include <windows.h>
#include <ole2.h>
#include <string>
#include <vector>

#include "CppUnitTest.h"
#include "IPhreeqcCOM.h"

class ComRuntime
{
public:
	static void Initialize();
	static void Cleanup();
	static IPhreeqcCOM* CreateInstance();
	static const std::wstring& DatabasePath();
	static const std::wstring& WateqPath();
};

class ComSession
{
public:
	ComSession();
	~ComSession();

	void Start();
	void Stop();

	IPhreeqcCOM* Obj() const { return obj_; }
	const std::wstring& TempDir() const { return tempDir_; }
	std::wstring TempFile(const wchar_t* name) const;

	void LoadDatabase();
	LONG RunSimpleSolution();
	LONG RunSelectedOutput();
	LONG RunMultiSelectedOutput();

private:
	IPhreeqcCOM* obj_;
	std::wstring originalDir_;
	std::wstring tempDir_;
};

std::wstring TakeBstr(BSTR value);
std::wstring GetBstrProperty(HRESULT hr, BSTR value);
BSTR AllocBstr(const std::wstring& value);
BSTR AllocBstr(const wchar_t* value);
std::wstring ReadFileWide(const std::wstring& path);
void WriteAnsiFile(const std::wstring& path, const std::string& text);
void AssertHr(HRESULT expected, HRESULT actual, const wchar_t* message = nullptr);
void AssertSucceededHr(HRESULT hr, const wchar_t* message = nullptr);
void AssertFailedHr(HRESULT hr, const wchar_t* message = nullptr);
VARIANT_BOOL GetBoolProperty(HRESULT hr, VARIANT_BOOL value);
LONG GetLongProperty(HRESULT hr, LONG value);
void AssertContains(const std::wstring& haystack, const wchar_t* needle);
std::wstring HresultMessage(HRESULT hr);

static const wchar_t kSimpleSolution[] =
	L"SOLUTION 1\n"
	L"    pH      7.0\n"
	L"    temp    25.0\n"
	L"END\n";

static const wchar_t kSelectedOutputInput[] =
	L"SOLUTION 1\n"
	L"    pH      7.0\n"
	L"    temp    25.0\n"
	L"    Na      1.0\n"
	L"    Cl      1.0\n"
	L"SELECTED_OUTPUT\n"
	L"    -reset false\n"
	L"    -pH\n"
	L"    -totals Na Cl\n"
	L"USER_PUNCH\n"
	L"    -headings tag\n"
	L"    10 PUNCH 42\n"
	L"END\n";

static const wchar_t kMultiSelectedOutputInput[] =
	L"SELECTED_OUTPUT 1\n"
	L"    -reset false\n"
	L"    -pH\n"
	L"END\n"
	L"SELECTED_OUTPUT 2\n"
	L"    -reset false\n"
	L"    -totals Na\n"
	L"END\n"
	L"SOLUTION 1\n"
	L"    pH      7.0\n"
	L"    Na      1.0\n"
	L"    Cl      1.0\n"
	L"END\n";

static const wchar_t kDumpInput[] =
	L"SOLUTION 1 Pure water\n"
	L"EQUILIBRIUM_PHASES 1\n"
	L"    Calcite 0 10\n"
	L"SAVE solution 1\n"
	L"SAVE equilibrium_phases 1\n"
	L"DUMP\n"
	L"    -solution 1\n"
	L"    -equilibrium_phases 1\n"
	L"END\n";

static const wchar_t kLogInput[] =
	L"SOLUTION 1 Pure water\n"
	L"EQUILIBRIUM_PHASES 1\n"
	L"    Calcite 0 10\n"
	L"KNOBS\n"
	L"    -logfile TRUE\n"
	L"END\n";
