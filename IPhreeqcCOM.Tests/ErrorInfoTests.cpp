#include "ComFixture.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
	std::wstring CurrentErrorDescription()
	{
		IErrorInfo* info = nullptr;
		HRESULT hr = GetErrorInfo(0, &info);
		if (hr != S_OK || !info)
		{
			return L"";
		}
		BSTR description = nullptr;
		info->GetDescription(&description);
		info->Release();
		return TakeBstr(description);
	}
}

TEST_CLASS(ErrorInfoTests)
{
	ComSession session;

public:
	TEST_METHOD_INITIALIZE(Init)
	{
		session.Start();
	}

	TEST_METHOD_CLEANUP(Cleanup)
	{
		session.Stop();
	}

	TEST_METHOD(FailedLoadDatabaseSetsErrorInfo)
	{
		BSTR path = AllocBstr(session.TempFile(L"no-such.dat"));
		LONG retval = 0;
		HRESULT hr = session.Obj()->LoadDatabase(path, &retval);
		SysFreeString(path);
		AssertFailedHr(hr);
		Assert::IsFalse(CurrentErrorDescription().empty());
	}

	TEST_METHOD(FailedRunStringSetsErrorInfo)
	{
		session.LoadDatabase();
		BSTR input = AllocBstr(L"SOLUTION 1\n    pH xyz\nEND\n");
		LONG retval = 0;
		HRESULT hr = session.Obj()->RunString(input, &retval);
		SysFreeString(input);
		AssertFailedHr(hr);
		Assert::IsFalse(CurrentErrorDescription().empty());
	}

	TEST_METHOD(FailedLoadDatabaseStringSetsErrorInfo)
	{
		BSTR input = AllocBstr(L"NOT A DATABASE\n");
		LONG retval = 0;
		HRESULT hr = session.Obj()->LoadDatabaseString(input, &retval);
		SysFreeString(input);
		AssertFailedHr(hr);
		Assert::IsFalse(CurrentErrorDescription().empty());
	}

	TEST_METHOD(FailedRunFileSetsErrorInfo)
	{
		session.LoadDatabase();
		BSTR path = AllocBstr(session.TempFile(L"missing.phr"));
		LONG retval = 0;
		HRESULT hr = session.Obj()->RunFile(path, &retval);
		SysFreeString(path);
		AssertFailedHr(hr);
		Assert::IsFalse(CurrentErrorDescription().empty());
	}

	TEST_METHOD(FailedRunAccumulatedSetsErrorInfo)
	{
		BSTR line = AllocBstr(L"SOLUTION 1");
		AssertSucceededHr(session.Obj()->AccumulateLine(line));
		SysFreeString(line);
		LONG retval = 0;
		HRESULT hr = session.Obj()->RunAccumulated(&retval);
		AssertFailedHr(hr);
		Assert::IsFalse(CurrentErrorDescription().empty());
	}
};
