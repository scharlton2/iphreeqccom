#include "ComFixture.h"

#include <fstream>
#include <sstream>
#include <iomanip>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
	HMODULE g_dll = nullptr;
	IClassFactory* g_factory = nullptr;
	std::wstring g_databasePath;
	std::wstring g_wateqPath;
	bool g_comInitialized = false;

	std::wstring MakeTempDir()
	{
		wchar_t tempPath[MAX_PATH] = {};
		GetTempPathW(MAX_PATH, tempPath);
		GUID guid = {};
		CoCreateGuid(&guid);
		wchar_t guidText[64] = {};
		StringFromGUID2(guid, guidText, 64);
		std::wstring dir = std::wstring(tempPath) + L"IPhreeqcCOM.Tests." + guidText;
		CreateDirectoryW(dir.c_str(), nullptr);
		return dir;
	}

	void RemoveDirectoryRecursive(const std::wstring& dir)
	{
		WIN32_FIND_DATAW data = {};
		std::wstring pattern = dir + L"\\*";
		HANDLE find = FindFirstFileW(pattern.c_str(), &data);
		if (find != INVALID_HANDLE_VALUE)
		{
			do
			{
				if (wcscmp(data.cFileName, L".") == 0 || wcscmp(data.cFileName, L"..") == 0)
				{
					continue;
				}
				std::wstring child = dir + L"\\" + data.cFileName;
				if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
				{
					RemoveDirectoryRecursive(child);
				}
				else
				{
					SetFileAttributesW(child.c_str(), FILE_ATTRIBUTE_NORMAL);
					DeleteFileW(child.c_str());
				}
			} while (FindNextFileW(find, &data));
			FindClose(find);
		}
		RemoveDirectoryW(dir.c_str());
	}
}

void ComRuntime::Initialize()
{
	HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
	Assert::IsTrue(SUCCEEDED(hr) || hr == RPC_E_CHANGED_MODE, L"CoInitializeEx failed");
	g_comInitialized = SUCCEEDED(hr);

	g_dll = LoadLibraryExW(IPHREEQCCOM_DLL_PATH, nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
	Assert::IsNotNull(g_dll, L"Failed to load IPhreeqcCOM.dll");

	using DllGetClassObjectFn = HRESULT (STDAPICALLTYPE*)(REFCLSID, REFIID, LPVOID*);
	auto getClassObject = reinterpret_cast<DllGetClassObjectFn>(GetProcAddress(g_dll, "DllGetClassObject"));
	Assert::IsNotNull(reinterpret_cast<void*>(getClassObject), L"DllGetClassObject was not exported");

	hr = getClassObject(CLSID_Object, IID_IClassFactory, reinterpret_cast<void**>(&g_factory));
	AssertSucceededHr(hr, L"DllGetClassObject failed");

	g_databasePath = std::wstring(IPHREEQCCOM_DATABASE_DIR) + L"/phreeqc.dat";
	g_wateqPath = std::wstring(IPHREEQCCOM_DATABASE_DIR) + L"/wateq4f.dat";
	Assert::IsTrue(GetFileAttributesW(g_databasePath.c_str()) != INVALID_FILE_ATTRIBUTES, L"phreeqc.dat was not found");
}

void ComRuntime::Cleanup()
{
	if (g_factory)
	{
		g_factory->Release();
		g_factory = nullptr;
	}
	if (g_dll)
	{
		FreeLibrary(g_dll);
		g_dll = nullptr;
	}
	if (g_comInitialized)
	{
		CoUninitialize();
		g_comInitialized = false;
	}
}

IPhreeqcCOM* ComRuntime::CreateInstance()
{
	IPhreeqcCOM* obj = nullptr;
	HRESULT hr = g_factory->CreateInstance(nullptr, IID_IPhreeqcCOM, reinterpret_cast<void**>(&obj));
	AssertSucceededHr(hr, L"CreateInstance failed");
	Assert::IsNotNull(obj);
	return obj;
}

const std::wstring& ComRuntime::DatabasePath()
{
	return g_databasePath;
}

const std::wstring& ComRuntime::WateqPath()
{
	return g_wateqPath;
}

ComSession::ComSession()
	: obj_(nullptr)
{
}

ComSession::~ComSession()
{
	Stop();
}

void ComSession::Start()
{
	Stop();
	wchar_t cwd[MAX_PATH] = {};
	GetCurrentDirectoryW(MAX_PATH, cwd);
	originalDir_ = cwd;
	tempDir_ = MakeTempDir();
	Assert::IsTrue(SetCurrentDirectoryW(tempDir_.c_str()) != 0, L"Failed to enter temp directory");
	obj_ = ComRuntime::CreateInstance();
}

void ComSession::Stop()
{
	if (obj_)
	{
		obj_->Release();
		obj_ = nullptr;
	}
	if (!originalDir_.empty())
	{
		SetCurrentDirectoryW(originalDir_.c_str());
	}
	if (!tempDir_.empty())
	{
		RemoveDirectoryRecursive(tempDir_);
		tempDir_.clear();
	}
}

std::wstring ComSession::TempFile(const wchar_t* name) const
{
	return tempDir_ + L"\\" + name;
}

void ComSession::LoadDatabase()
{
	BSTR path = AllocBstr(ComRuntime::DatabasePath());
	LONG retval = -1;
	HRESULT hr = obj_->LoadDatabase(path, &retval);
	SysFreeString(path);
	AssertSucceededHr(hr, L"LoadDatabase failed");
	Assert::AreEqual(0L, retval, L"LoadDatabase returned a non-zero error count");
}

LONG ComSession::RunSimpleSolution()
{
	BSTR input = AllocBstr(kSimpleSolution);
	LONG retval = -1;
	HRESULT hr = obj_->RunString(input, &retval);
	SysFreeString(input);
	AssertSucceededHr(hr, L"RunString failed");
	return retval;
}

LONG ComSession::RunSelectedOutput()
{
	BSTR input = AllocBstr(kSelectedOutputInput);
	LONG retval = -1;
	HRESULT hr = obj_->RunString(input, &retval);
	SysFreeString(input);
	AssertSucceededHr(hr, L"RunString selected-output input failed");
	return retval;
}

LONG ComSession::RunMultiSelectedOutput()
{
	BSTR input = AllocBstr(kMultiSelectedOutputInput);
	LONG retval = -1;
	HRESULT hr = obj_->RunString(input, &retval);
	SysFreeString(input);
	AssertSucceededHr(hr, L"RunString multi selected-output input failed");
	return retval;
}

std::wstring TakeBstr(BSTR value)
{
	std::wstring text = value ? value : L"";
	SysFreeString(value);
	return text;
}

std::wstring GetBstrProperty(HRESULT hr, BSTR value)
{
	AssertSucceededHr(hr);
	return TakeBstr(value);
}

BSTR AllocBstr(const std::wstring& value)
{
	return SysAllocString(value.c_str());
}

BSTR AllocBstr(const wchar_t* value)
{
	return SysAllocString(value);
}

std::wstring ReadFileWide(const std::wstring& path)
{
	std::ifstream in(path, std::ios::binary);
	Assert::IsTrue(in.good(), L"Failed to open file");
	std::ostringstream ss;
	ss << in.rdbuf();
	std::string bytes = ss.str();
	return std::wstring(bytes.begin(), bytes.end());
}

void WriteAnsiFile(const std::wstring& path, const std::string& text)
{
	std::ofstream out(path, std::ios::binary);
	Assert::IsTrue(out.good(), L"Failed to write file");
	out.write(text.data(), static_cast<std::streamsize>(text.size()));
}

void AssertHr(HRESULT expected, HRESULT actual, const wchar_t* message)
{
	if (expected != actual)
	{
		std::wstring text = message ? message : L"HRESULT mismatch";
		text += L" expected ";
		text += HresultMessage(expected);
		text += L" actual ";
		text += HresultMessage(actual);
		Assert::Fail(text.c_str());
	}
}

void AssertSucceededHr(HRESULT hr, const wchar_t* message)
{
	if (FAILED(hr))
	{
		std::wstring text = message ? message : L"HRESULT failed";
		text += L" ";
		text += HresultMessage(hr);
		Assert::Fail(text.c_str());
	}
}

void AssertFailedHr(HRESULT hr, const wchar_t* message)
{
	if (SUCCEEDED(hr))
	{
		std::wstring text = message ? message : L"HRESULT succeeded unexpectedly";
		text += L" ";
		text += HresultMessage(hr);
		Assert::Fail(text.c_str());
	}
}

VARIANT_BOOL GetBoolProperty(HRESULT hr, VARIANT_BOOL value)
{
	AssertSucceededHr(hr);
	return value;
}

LONG GetLongProperty(HRESULT hr, LONG value)
{
	AssertSucceededHr(hr);
	return value;
}

void AssertContains(const std::wstring& haystack, const wchar_t* needle)
{
	if (haystack.find(needle) == std::wstring::npos)
	{
		std::wstring message = L"Expected to find '";
		message += needle;
		message += L"' in: ";
		message += haystack;
		Assert::Fail(message.c_str());
	}
}

std::wstring HresultMessage(HRESULT hr)
{
	std::wostringstream ss;
	ss << L"0x" << std::hex << std::uppercase << static_cast<unsigned long>(hr);
	return ss.str();
}

TEST_MODULE_INITIALIZE(IPhreeqcComModuleInit)
{
	ComRuntime::Initialize();
}

TEST_MODULE_CLEANUP(IPhreeqcComModuleCleanup)
{
	ComRuntime::Cleanup();
}
