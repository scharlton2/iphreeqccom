#include "ComFixture.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

TEST_CLASS(DatabaseAndRunTests)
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

	TEST_METHOD(LoadDatabaseSucceeds)
	{
		session.LoadDatabase();
		BSTR errors = nullptr;
		AssertSucceededHr(session.Obj()->GetErrorString(&errors));
		Assert::AreEqual(L"", TakeBstr(errors).c_str());
	}

	TEST_METHOD(LoadDatabaseMissingFileFails)
	{
		BSTR path = AllocBstr(session.TempFile(L"missing-database.dat"));
		LONG retval = 0;
		HRESULT hr = session.Obj()->LoadDatabase(path, &retval);
		SysFreeString(path);
		AssertFailedHr(hr);
		Assert::AreNotEqual(0L, retval);

		BSTR errors = nullptr;
		AssertSucceededHr(session.Obj()->GetErrorString(&errors));
		Assert::IsFalse(TakeBstr(errors).empty());
	}

	TEST_METHOD(LoadDatabaseStringSucceeds)
	{
		std::wstring contents = ReadFileWide(ComRuntime::DatabasePath());
		BSTR input = AllocBstr(contents);
		LONG retval = -1;
		AssertSucceededHr(session.Obj()->LoadDatabaseString(input, &retval));
		SysFreeString(input);
		Assert::AreEqual(0L, retval);
	}

	TEST_METHOD(LoadDatabaseStringInvalidFails)
	{
		BSTR input = AllocBstr(L"THIS IS NOT A DATABASE\n");
		LONG retval = 0;
		HRESULT hr = session.Obj()->LoadDatabaseString(input, &retval);
		SysFreeString(input);
		AssertFailedHr(hr);
		Assert::AreNotEqual(0L, retval);
	}

	TEST_METHOD(LoadDatabaseAndStringNullRetvalReturnEPointer)
	{
		BSTR path = AllocBstr(ComRuntime::DatabasePath());
		AssertHr(E_POINTER, session.Obj()->LoadDatabase(path, nullptr));
		AssertHr(E_POINTER, session.Obj()->LoadDatabaseString(path, nullptr));
		SysFreeString(path);
	}

	TEST_METHOD(RunStringSucceedsAfterDatabaseLoad)
	{
		session.LoadDatabase();
		Assert::AreEqual(0L, session.RunSimpleSolution());
	}

	TEST_METHOD(RunFileSucceedsAfterDatabaseLoad)
	{
		session.LoadDatabase();
		std::wstring inputPath = session.TempFile(L"simple.phr");
		WriteAnsiFile(inputPath, "SOLUTION 1\n    pH 7\n    temp 25\nEND\n");
		BSTR path = AllocBstr(inputPath);
		LONG retval = -1;
		AssertSucceededHr(session.Obj()->RunFile(path, &retval));
		SysFreeString(path);
		Assert::AreEqual(0L, retval);
	}

	TEST_METHOD(RunAccumulatedSucceedsAfterDatabaseLoad)
	{
		session.LoadDatabase();
		BSTR line1 = AllocBstr(L"SOLUTION 1");
		BSTR line2 = AllocBstr(L"    pH 7");
		BSTR line3 = AllocBstr(L"END");
		AssertSucceededHr(session.Obj()->AccumulateLine(line1));
		AssertSucceededHr(session.Obj()->AccumulateLine(line2));
		AssertSucceededHr(session.Obj()->AccumulateLine(line3));
		SysFreeString(line1);
		SysFreeString(line2);
		SysFreeString(line3);

		LONG retval = -1;
		AssertSucceededHr(session.Obj()->RunAccumulated(&retval));
		Assert::AreEqual(0L, retval);
	}

	TEST_METHOD(RunWithoutDatabaseFails)
	{
		BSTR input = AllocBstr(kSimpleSolution);
		LONG retval = 0;
		HRESULT hr = session.Obj()->RunString(input, &retval);
		SysFreeString(input);
		AssertFailedHr(hr);
		Assert::AreNotEqual(0L, retval);

		BSTR errors = nullptr;
		AssertSucceededHr(session.Obj()->GetErrorString(&errors));
		Assert::IsFalse(TakeBstr(errors).empty());
	}

	TEST_METHOD(RunInvalidInputFails)
	{
		session.LoadDatabase();
		BSTR input = AllocBstr(L"SOLUTION 1\n    pH xyz\nEND\n");
		LONG retval = 0;
		HRESULT hr = session.Obj()->RunString(input, &retval);
		SysFreeString(input);
		AssertFailedHr(hr);
		Assert::AreNotEqual(0L, retval);
	}

	TEST_METHOD(RunMethodsNullRetvalReturnEPointer)
	{
		BSTR path = AllocBstr(L"missing.phr");
		BSTR input = AllocBstr(kSimpleSolution);
		AssertHr(E_POINTER, session.Obj()->RunFile(path, nullptr));
		AssertHr(E_POINTER, session.Obj()->RunString(input, nullptr));
		AssertHr(E_POINTER, session.Obj()->RunAccumulated(nullptr));
		SysFreeString(path);
		SysFreeString(input);
	}

	TEST_METHOD(OutputFileOnWritesNamedFile)
	{
		session.LoadDatabase();
		std::wstring outPath = session.TempFile(L"named.out");
		BSTR name = AllocBstr(outPath);
		AssertSucceededHr(session.Obj()->put_OutputFileName(name));
		SysFreeString(name);
		AssertSucceededHr(session.Obj()->put_OutputFileOn(VARIANT_TRUE));
		Assert::AreEqual(0L, session.RunSimpleSolution());
		Assert::IsTrue(GetFileAttributesW(outPath.c_str()) != INVALID_FILE_ATTRIBUTES);
	}

	TEST_METHOD(GetErrorStringNullPointerReturnsEPointer)
	{
		AssertHr(E_POINTER, session.Obj()->GetErrorString(nullptr));
	}
};
