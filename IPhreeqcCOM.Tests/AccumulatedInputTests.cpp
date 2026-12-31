#include "ComFixture.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

TEST_CLASS(AccumulatedInputTests)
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

	TEST_METHOD(AccumulateLineAppearsInLines)
	{
		BSTR line1 = AllocBstr(L"SOLUTION 1");
		BSTR line2 = AllocBstr(L"END");
		AssertSucceededHr(session.Obj()->AccumulateLine(line1));
		AssertSucceededHr(session.Obj()->AccumulateLine(line2));
		SysFreeString(line1);
		SysFreeString(line2);

		BSTR lines = nullptr;
		AssertSucceededHr(session.Obj()->get_Lines(&lines));
		std::wstring text = TakeBstr(lines);
		AssertContains(text, L"SOLUTION 1");
		AssertContains(text, L"END");
	}

	TEST_METHOD(ClearAccumulatedLinesEmptiesLines)
	{
		BSTR line = AllocBstr(L"SOLUTION 1");
		AssertSucceededHr(session.Obj()->AccumulateLine(line));
		SysFreeString(line);
		AssertSucceededHr(session.Obj()->ClearAccumulatedLines());

		BSTR lines = nullptr;
		AssertSucceededHr(session.Obj()->get_Lines(&lines));
		Assert::AreEqual(L"", TakeBstr(lines).c_str());
	}

	TEST_METHOD(LinesNullPointerReturnsEPointer)
	{
		AssertHr(E_POINTER, session.Obj()->get_Lines(nullptr));
	}

	TEST_METHOD(EmptyAccumulateLineSucceeds)
	{
		BSTR empty = AllocBstr(L"");
		AssertSucceededHr(session.Obj()->AccumulateLine(empty));
		SysFreeString(empty);
	}
};
