#include "Log.h"
#include "LogDefaultHandler.h"
#include "LogHandler.h"
#include "LogManager.h"

#include <gtest/gtest.h>

#include <exception>
#include <limits>
#include <regex>
#include <thread>

static std::string s_outputBeforeInit;

class LogEnvironment : public ::testing::Environment
{
public :
	void SetUp() override
	{
		// Invalid situation - the log must be initialized first, the message is dropped
		testing::internal::CaptureStdout();
		LOG() << "Before Init";
		s_outputBeforeInit = testing::internal::GetCapturedStdout();

		Log::Init(1024, Log::Enum::eMode_Print, Log::Enum::eLevel_None);
	}
};

static ::testing::Environment* const s_logEnvironment = ::testing::AddGlobalTestEnvironment(new LogEnvironment);

class LogTest : public ::testing::Test
{
protected :
	// The log is global, every test starts from the same options
	void SetUp() override
	{
		Log::SetMode(Log::Enum::eMode_Print);
		Log::SetLevel(Log::Enum::eLevel_None);
	}
};

TEST_F(LogTest, BeforeInit)
{
	EXPECT_EQ(s_outputBeforeInit, "");
}

TEST_F(LogTest, InitTwiceKeepsTheFirstOptions)
{
	Log::Init(1, Log::Enum::eMode_None, Log::Enum::eLevel_Type);

	testing::internal::CaptureStdout();
	LOG() << "Message";
	EXPECT_EQ(testing::internal::GetCapturedStdout(), "[Log] Message\n");
}

TEST_F(LogTest, Mode)
{
	Log::SetMode(Log::Enum::eMode_None);

	testing::internal::CaptureStdout();
	LOG() << "Hidden";
	EXPECT_EQ(testing::internal::GetCapturedStdout(), "");
}

TEST_F(LogTest, EmptyMessageIsNotPrinted)
{
	testing::internal::CaptureStdout();
	LOG();
	LOG() << "";
	EXPECT_EQ(testing::internal::GetCapturedStdout(), "");
}

TEST_F(LogTest, Type)
{
	Log::SetLevel(Log::Enum::eLevel_Type);

	testing::internal::CaptureStdout();
	LOG() << "Message";
	LOGINFO() << "Message";
	LOGWARN() << "Message";
	LOGERROR() << "Message";
	EXPECT_EQ(testing::internal::GetCapturedStdout(),
		"[Type] NONE [Log] Message\n"
		"[Type] INFO [Log] Message\n"
		"[Type] WARN [Log] Message\n"
		"[Type] ERROR [Log] Message\n");
}

TEST_F(LogTest, FileFuncLine)
{
	Log::SetLevel(Log::Enum::eLevel_File | Log::Enum::eLevel_Func | Log::Enum::eLevel_Line);

	testing::internal::CaptureStdout();
	const std::string line = std::to_string(__LINE__); LOGINFO() << "Message";
	EXPECT_EQ(testing::internal::GetCapturedStdout(),
		std::string("[File] main.cpp [Func] ") + __FUNCTION__ + " [Line] " + line + " [Log] Message\n");
}

TEST_F(LogTest, Time)
{
	Log::SetLevel(Log::Enum::eLevel_Time);

	testing::internal::CaptureStdout();
	LOGINFO() << "Message";
	const std::string output = testing::internal::GetCapturedStdout();
	EXPECT_TRUE(std::regex_match(output, std::regex("\\[Time\\] \\d{2}:\\d{2}:\\d{2} \\[Log\\] Message\n"))) << output;
}

TEST(Message, Boolean)
{
	EXPECT_EQ((Log::Message() << true).Get(), "[B] Y");
	EXPECT_EQ((Log::Message() << false).Get(), "[B] N");
}

TEST(Message, UnsignedInteger)
{
	EXPECT_EQ((Log::Message() << std::numeric_limits<uint8_t>::max()).Get(), "[I/US/1] 255");
	EXPECT_EQ((Log::Message() << std::numeric_limits<uint16_t>::max()).Get(), "[I/US/2] 65535");
	EXPECT_EQ((Log::Message() << std::numeric_limits<uint32_t>::max()).Get(), "[I/US/4] 4294967295");
	EXPECT_EQ((Log::Message() << std::numeric_limits<uint64_t>::max()).Get(), "[I/US/8] 18446744073709551615");
}

TEST(Message, SignedInteger)
{
	EXPECT_EQ((Log::Message() << std::numeric_limits<int8_t>::min()).Get(), "[I/S/1] -128");
	EXPECT_EQ((Log::Message() << std::numeric_limits<int16_t>::min()).Get(), "[I/S/2] -32768");
	EXPECT_EQ((Log::Message() << std::numeric_limits<int32_t>::min()).Get(), "[I/S/4] -2147483648");
	EXPECT_EQ((Log::Message() << std::numeric_limits<int64_t>::min()).Get(), "[I/S/8] -9223372036854775808");
}

TEST(Message, FloatingPoint)
{
	EXPECT_EQ((Log::Message() << 0.01f).Get(), "[F] 0.010000");
	EXPECT_EQ((Log::Message() << -0.01).Get(), "[DF] -0.010000");
}

TEST(Message, Pointer)
{
	EXPECT_EQ((Log::Message() << reinterpret_cast<const void*>(uintptr_t(0xAB12))).Get(), "[P] 0xAB12");
}

TEST(Message, String)
{
	EXPECT_EQ((Log::Message() << "Hello " << std::string("World!")).Get(), "Hello World!");
}

TEST(Message, NullString)
{
	const char* text = nullptr;
	EXPECT_EQ((Log::Message() << "Name : " << text).Get(), "Name : (null)");
}

TEST_F(LogTest, MessageIsPrintedOnce)
{
	testing::internal::CaptureStdout();
	{
		Log::Message message = std::move(LOG() << "Message");
	}
	EXPECT_EQ(testing::internal::GetCapturedStdout(), "[Log] Message\n");

	testing::internal::CaptureStdout();
	{
		Log::Message copied = LOG() << "Message";
		EXPECT_EQ(copied.Get(), "Message");
	}
	EXPECT_EQ(testing::internal::GetCapturedStdout(), "[Log] Message\n");
}

TEST_F(LogTest, RethrowFromExceptionPtr)
{
	testing::internal::CaptureStdout();

	std::exception_ptr exception;
	try
	{
		throw EXCEPT(LOG() << "The message longer than the small string buffer");
	}
	catch (...)
	{
		exception = std::current_exception();
	}

	try
	{
		std::rethrow_exception(exception);
	}
	catch (const Log::Message& e)
	{
		EXPECT_EQ(e.Get(), "The message longer than the small string buffer");
	}

	exception = nullptr;
	EXPECT_EQ(testing::internal::GetCapturedStdout(), "[Log] The message longer than the small string buffer\n");
}

TEST(Message, AppendMessage)
{
	Log::Message other;
	other << "World";

	EXPECT_EQ((Log::Message() << "Hello " << other << 1).Get(), "Hello World[I/S/4] 1");
}

TEST_F(LogTest, Throw)
{
	testing::internal::CaptureStdout();
	try
	{
		throw EXCEPT(LOG() << "Something went wrong! : " << 999);
	}
	catch (const Log::Message& e)
	{
		EXPECT_EQ(e.Get(), "Something went wrong! : [I/S/4] 999");
	}

	// The message is moved into the exception, so it is printed once
	EXPECT_EQ(testing::internal::GetCapturedStdout(), "[Log] Something went wrong! : [I/S/4] 999\n");
}

TEST_F(LogTest, SaveAndPrintAgain)
{
	Log::SetMode(Log::Enum::eMode_Save);

	testing::internal::CaptureStdout();
	LOGINFO() << "Saved";
	EXPECT_EQ(testing::internal::GetCapturedStdout(), "");

	testing::internal::CaptureStdout();
	Log::Print(Log::Enum::eType_Info);
	EXPECT_NE(testing::internal::GetCapturedStdout().find("[Log] Saved\n"), std::string::npos);
}

TEST(Manager, KeepsTheOrder)
{
	Log::Manager manager;
	manager.SetLog(Log::Enum::eType_Error, "First");
	manager.SetLog(Log::Enum::eType_Info, "Second");
	manager.SetLog(Log::Enum::eType_Error, "Third");

	const std::vector<std::string> expected = { "First", "Second", "Third" };
	EXPECT_EQ(manager.GetLogs(Log::Enum::eType_Info | Log::Enum::eType_Error), expected);
}

TEST(Manager, FiltersByType)
{
	Log::Manager manager;
	manager.SetLog(Log::Enum::eType_None, "None");
	manager.SetLog(Log::Enum::eType_Info, "Info");
	manager.SetLog(Log::Enum::eType_Warn, "Warn");
	manager.SetLog(Log::Enum::eType_Error, "Error");

	EXPECT_EQ(manager.GetLogs(Log::Enum::eType_None), std::vector<std::string>({ "None" }));
	EXPECT_EQ(manager.GetLogs(Log::Enum::eType_Info), std::vector<std::string>({ "Info" }));
	EXPECT_EQ(manager.GetLogs(Log::Enum::eType_Warn), std::vector<std::string>({ "Warn" }));
	EXPECT_EQ(manager.GetLogs(Log::Enum::eType_Error), std::vector<std::string>({ "Error" }));
	EXPECT_EQ(manager.GetLogs(Log::Enum::eType_None | Log::Enum::eType_Info), std::vector<std::string>({ "None", "Info" }));
}

TEST(Manager, CountLimit)
{
	Log::Manager manager;
	manager.Init(2);

	manager.SetLog(Log::Enum::eType_Info, "1");
	manager.SetLog(Log::Enum::eType_Info, "2");
	EXPECT_EQ(manager.GetLogs(Log::Enum::eType_Info), std::vector<std::string>({ "1", "2" }));

	// The log over the limit clears the previous ones
	manager.SetLog(Log::Enum::eType_Info, "3");
	EXPECT_EQ(manager.GetLogs(Log::Enum::eType_Info), std::vector<std::string>({ "3" }));
}

TEST(Manager, ChangeCount)
{
	Log::Manager manager;
	manager.Init(2);

	manager.SetLog(Log::Enum::eType_Info, "1");
	manager.SetLog(Log::Enum::eType_Info, "2");

	// The logs are kept as long as they fit in the new limit
	manager.Init(2);
	EXPECT_EQ(manager.GetLogs(Log::Enum::eType_Info), std::vector<std::string>({ "1", "2" }));
	manager.Init(3);
	EXPECT_EQ(manager.GetLogs(Log::Enum::eType_Info), std::vector<std::string>({ "1", "2" }));
	manager.Init(1);
	EXPECT_TRUE(manager.GetLogs(Log::Enum::eType_Info).empty());
}

TEST(Manager, SavesFromManyThreads)
{
	constexpr size_t threadCount = 4;
	constexpr size_t logCount = 2000;

	Log::Manager manager;
	manager.Init(threadCount * logCount);

	std::vector<std::thread> threads;
	for (size_t index = 0; index < threadCount; index++)
	{
		threads.emplace_back([&]()
		{
			for (size_t count = 0; count < logCount; count++)
			{
				manager.SetLog(Log::Enum::eType_Info, "The message from one of the threads");
				if (count % 500 == 0)
				{
					manager.GetLogs(Log::Enum::eType_Info);
				}
			}
		});
	}

	for (std::thread& thread : threads)
	{
		thread.join();
	}

	EXPECT_EQ(manager.GetLogs(Log::Enum::eType_Info).size(), threadCount * logCount);
}

TEST(Handler, ExpiredManager)
{
	Log::DefaultHandler handler{ std::weak_ptr<Log::Manager>() };
	handler.Init(Log::Enum::eMode_Save, Log::Enum::eLevel_Type);

	EXPECT_EQ(handler.GetMode(), Log::Enum::eMode_Save);
	EXPECT_EQ(handler.GetLevel(), Log::Enum::eLevel_Type);

	handler.Send(Log::Entry(Log::MetaData(), "Dropped"));
}
