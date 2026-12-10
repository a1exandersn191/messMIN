#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace protocol
{
	inline constexpr uint8_t MagicHigh = 0xCA;
	inline constexpr uint8_t MagicLow = 0xFE;
	inline constexpr uint16_t Magic = 0xCAFE;
	inline constexpr std::size_t HeaderSize = 11;

	struct Status
	{
		static constexpr uint8_t Ok = 0;
		static constexpr uint8_t Error = 1;

		uint8_t code = Ok;
	};

	//команды от клиента к серверу
	enum class Command : uint8_t
	{
		REGISTER = 0x01,
		LOGIN = 0x02,
		GETCHATS = 0x03,
		CREATECHAT = 0x04,
		SENDMESSAGE = 0x05,
		GETHISTORY = 0x06,
		FINDUSER = 0x07,
		ADDMEMBER = 0x08
	};


	struct PacketHeader
	{
		uint16_t magic = Magic;
		uint8_t type = 0;
		uint32_t length = 0;
		uint32_t requestID = 0;
	};

	//Регистрация пользователя
	struct RegisterRequest
	{
		std::string username;
		std::string displayName;
		std::string password;
	};

	struct RegisterResponse
	{
		Status status;
	};

	//Вход пользователя
	struct LogInRequest
	{
		std::string username;
		std::string password;
	};

	struct LogInResponse
	{
		Status status;
		uint32_t user_id = 0;
		std::string displayName;
	};

	//Список чатов
	struct GetChatsRequest
	{
	};

	struct ChatInfo
	{
		uint32_t chat_id = 0;
		std::string name;
	};

	struct GetChatsResponse
	{
		Status status;
		std::vector<ChatInfo> chats;
	};

	//Создание чата
	enum class ChatType : uint8_t
	{
		GROUP = 0x00,
		PRIVATE = 0x01
	};

	struct CreateChatRequest
	{
		ChatType type = ChatType::GROUP;
		std::string name;
	};

	struct CreateChatResponse
	{
		Status status;
		uint32_t chat_id = 0;
		std::string name;
	};


	//Сериализаторы

	[[nodiscard]] std::array<uint8_t, HeaderSize> SerializeHeader(const PacketHeader& header);

	[[nodiscard]] std::vector<uint8_t> SerializeRegisterRequest(const RegisterRequest& request);
	[[nodiscard]] std::array<uint8_t, 1> SerializeRegisterResponse(const RegisterResponse& response);

	[[nodiscard]] std::vector<uint8_t> SerializeLogInRequest(const LogInRequest& request);
	[[nodiscard]] std::vector<uint8_t> SerializeLogInResponse(const LogInResponse& response);

	[[nodiscard]] std::vector<uint8_t> SerializeGetChatsRequest(const GetChatsRequest& request);
	[[nodiscard]] std::vector<uint8_t> SerializeGetChatsResponse(const GetChatsResponse& response);

	[[nodiscard]] std::vector<uint8_t> SerializeCreateChatRequest(const CreateChatRequest& request);
	[[nodiscard]] std::vector<uint8_t> SerializeCreateChatResponse(const CreateChatResponse& response);


	//Десериализаторы

	[[nodiscard]] bool TryParseHeader(std::span<const uint8_t> bytes, PacketHeader& header);

	[[nodiscard]] bool TryParseRegisterRequest(std::span<const uint8_t> bytes, RegisterRequest& request);
	[[nodiscard]] bool TryParseRegisterResponse(std::span<const uint8_t> bytes, RegisterResponse& response);

	[[nodiscard]] bool TryParseLogInRequest(std::span<const uint8_t> bytes, LogInRequest& request);
	[[nodiscard]] bool TryParseLogInResponse(std::span<const uint8_t> bytes, LogInResponse& response);

	[[nodiscard]] bool TryParseGetChatsRequest(std::span<const uint8_t> bytes, GetChatsRequest& request);
	[[nodiscard]] bool TryParseGetChatsResponse(std::span<const uint8_t> bytes, GetChatsResponse& response);

	[[nodiscard]] bool TryParseCreateChatRequest(std::span<const uint8_t> bytes, CreateChatRequest& request);
	[[nodiscard]] bool TryParseCreateChatResponse(std::span<const uint8_t> bytes, CreateChatResponse& response);
}
