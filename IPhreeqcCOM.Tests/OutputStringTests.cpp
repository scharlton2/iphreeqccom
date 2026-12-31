#include "ComFixture.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

TEST_CLASS(OutputStringTests)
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

	TEST_METHOD(GetOutputStringAfterRun)
	{
		session.LoadDatabase();
		AssertSucceededHr(session.Obj()->put_OutputStringOn(VARIANT_TRUE));
		Assert::AreEqual(0L, session.RunSimpleSolution());

		BSTR output = nullptr;
		AssertSucceededHr(session.Obj()->GetOutputString(&output));
		std::wstring text = TakeBstr(output);
		Assert::IsFalse(text.empty());
		AssertContains(text, L"SOLUTION");
	}

	TEST_METHOD(GetOutputStringWhenDisabledReturnsStatusMessage)
	{
		BSTR output = nullptr;
		AssertSucceededHr(session.Obj()->GetOutputString(&output));
		AssertContains(TakeBstr(output), L"OutputStringOn not set");
	}

	TEST_METHOD(GetLogStringAfterRun)
	{
		session.LoadDatabase();
		AssertSucceededHr(session.Obj()->put_LogStringOn(VARIANT_TRUE));
		BSTR input = AllocBstr(kLogInput);
		LONG retval = -1;
		AssertSucceededHr(session.Obj()->RunString(input, &retval));
		SysFreeString(input);
		Assert::AreEqual(0L, retval);

		BSTR log = nullptr;
		AssertSucceededHr(session.Obj()->GetLogString(&log));
		Assert::IsFalse(TakeBstr(log).empty());
	}

	TEST_METHOD(GetDumpStringAfterDump)
	{
		session.LoadDatabase();
		AssertSucceededHr(session.Obj()->put_DumpStringOn(VARIANT_TRUE));
		BSTR input = AllocBstr(kDumpInput);
		LONG retval = -1;
		AssertSucceededHr(session.Obj()->RunString(input, &retval));
		SysFreeString(input);
		Assert::AreEqual(0L, retval);

		BSTR dump = nullptr;
		AssertSucceededHr(session.Obj()->GetDumpString(&dump));
		std::wstring text = TakeBstr(dump);
		Assert::IsFalse(text.empty());
		AssertContains(text, L"SOLUTION");
	}

	TEST_METHOD(GetDumpStringWhenDisabledReturnsStatusMessage)
	{
		BSTR dump = nullptr;
		AssertSucceededHr(session.Obj()->GetDumpString(&dump));
		AssertContains(TakeBstr(dump), L"DumpStringOn not set");
	}

	TEST_METHOD(GetSelectedOutputStringAfterRun)
	{
		session.LoadDatabase();
		AssertSucceededHr(session.Obj()->put_SelectedOutputStringOn(VARIANT_TRUE));
		Assert::AreEqual(0L, session.RunSelectedOutput());

		BSTR selected = nullptr;
		AssertSucceededHr(session.Obj()->GetSelectedOutputString(&selected));
		std::wstring text = TakeBstr(selected);
		Assert::IsFalse(text.empty());
		AssertContains(text, L"pH");
	}

	TEST_METHOD(GetSelectedOutputStringWhenDisabledReturnsStatusMessage)
	{
		BSTR selected = nullptr;
		AssertSucceededHr(session.Obj()->GetSelectedOutputString(&selected));
		Assert::AreEqual(L"", TakeBstr(selected).c_str());
	}

	TEST_METHOD(GetWarningStringForDatabaseSwitch)
	{
		session.LoadDatabase();
		std::wstring input = L"DATABASE " + ComRuntime::WateqPath() + L"\nSOLUTION 1\n";
		BSTR bstr = AllocBstr(input);
		LONG retval = 0;
		session.Obj()->RunString(bstr, &retval);
		SysFreeString(bstr);

		BSTR warnings = nullptr;
		AssertSucceededHr(session.Obj()->GetWarningString(&warnings));
		Assert::IsFalse(TakeBstr(warnings).empty());
	}

	TEST_METHOD(DumpFileOnWritesNamedFile)
	{
		session.LoadDatabase();
		std::wstring dumpPath = session.TempFile(L"named.dump");
		BSTR name = AllocBstr(dumpPath);
		AssertSucceededHr(session.Obj()->put_DumpFileName(name));
		SysFreeString(name);
		AssertSucceededHr(session.Obj()->put_DumpFileOn(VARIANT_TRUE));

		BSTR input = AllocBstr(kDumpInput);
		LONG retval = -1;
		AssertSucceededHr(session.Obj()->RunString(input, &retval));
		SysFreeString(input);
		Assert::AreEqual(0L, retval);
		Assert::IsTrue(GetFileAttributesW(dumpPath.c_str()) != INVALID_FILE_ATTRIBUTES);
	}

	TEST_METHOD(SelectedOutputFileOnWritesNamedFile)
	{
		session.LoadDatabase();
		std::wstring selPath = session.TempFile(L"named.sel");
		BSTR name = AllocBstr(selPath);
		AssertSucceededHr(session.Obj()->put_SelectedOutputFileName(name));
		SysFreeString(name);
		AssertSucceededHr(session.Obj()->put_SelectedOutputFileOn(VARIANT_TRUE));
		Assert::AreEqual(0L, session.RunSelectedOutput());
		Assert::IsTrue(GetFileAttributesW(selPath.c_str()) != INVALID_FILE_ATTRIBUTES);
	}

	TEST_METHOD(StringGettersNullPointerReturnEPointer)
	{
		AssertHr(E_POINTER, session.Obj()->GetOutputString(nullptr));
		AssertHr(E_POINTER, session.Obj()->GetLogString(nullptr));
		AssertHr(E_POINTER, session.Obj()->GetDumpString(nullptr));
		AssertHr(E_POINTER, session.Obj()->GetSelectedOutputString(nullptr));
		AssertHr(E_POINTER, session.Obj()->GetWarningString(nullptr));
	}
};
