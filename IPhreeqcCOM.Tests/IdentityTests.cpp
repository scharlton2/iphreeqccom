#include "ComFixture.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

TEST_CLASS(IdentityTests)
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

	TEST_METHOD(CreateInstanceWithoutRegistration)
	{
		Assert::IsNotNull(session.Obj());
	}

	TEST_METHOD(IdIsNonNegativeAndUniqueAcrossInstances)
	{
		LONG id1 = -1;
		AssertSucceededHr(session.Obj()->get_Id(&id1));
		Assert::IsTrue(id1 >= 0);

		IPhreeqcCOM* other = ComRuntime::CreateInstance();
		LONG id2 = -1;
		AssertSucceededHr(other->get_Id(&id2));
		other->Release();

		Assert::IsTrue(id2 >= 0);
		Assert::AreNotEqual(id1, id2);
	}

	TEST_METHOD(IdNullPointerReturnsEPointer)
	{
		AssertHr(E_POINTER, session.Obj()->get_Id(nullptr));
	}

	TEST_METHOD(VersionMatchesBuildString)
	{
		BSTR version = nullptr;
		AssertSucceededHr(session.Obj()->get_Version(&version));
		std::wstring value = TakeBstr(version);
#if defined(_WIN64)
		Assert::AreEqual(L"3.0.0-0-x64", value.c_str());
#else
		Assert::AreEqual(L"3.0.0-0", value.c_str());
#endif
	}

	TEST_METHOD(VersionNullPointerReturnsEPointer)
	{
		AssertHr(E_POINTER, session.Obj()->get_Version(nullptr));
	}

	TEST_METHOD(InterfaceSupportsErrorInfo)
	{
		ISupportErrorInfo* errorInfo = nullptr;
		AssertSucceededHr(session.Obj()->QueryInterface(IID_ISupportErrorInfo, reinterpret_cast<void**>(&errorInfo)));
		AssertHr(S_OK, errorInfo->InterfaceSupportsErrorInfo(IID_IPhreeqcCOM));
		AssertHr(S_FALSE, errorInfo->InterfaceSupportsErrorInfo(IID_IUnknown));
		errorInfo->Release();
	}

	TEST_METHOD(TwoInstancesDoNotShareAccumulatedLines)
	{
		BSTR line = AllocBstr(L"SOLUTION 1");
		AssertSucceededHr(session.Obj()->AccumulateLine(line));
		SysFreeString(line);

		IPhreeqcCOM* other = ComRuntime::CreateInstance();
		BSTR lines = nullptr;
		AssertSucceededHr(other->get_Lines(&lines));
		std::wstring otherLines = TakeBstr(lines);
		other->Release();

		Assert::AreEqual(L"", otherLines.c_str());
	}

	TEST_METHOD(TwoInstancesDoNotShareDatabaseState)
	{
		session.LoadDatabase();
		IPhreeqcCOM* other = ComRuntime::CreateInstance();
		BSTR input = AllocBstr(kSimpleSolution);
		LONG retval = 0;
		HRESULT hr = other->RunString(input, &retval);
		SysFreeString(input);
		BSTR errors = nullptr;
		AssertSucceededHr(other->GetErrorString(&errors));
		std::wstring errorText = TakeBstr(errors);
		other->Release();

		Assert::IsTrue(FAILED(hr) || retval != 0);
		Assert::IsFalse(errorText.empty());
	}
};
