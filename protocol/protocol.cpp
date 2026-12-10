// protocol.cpp : Определяет функции для статической библиотеки.
//

#include "pch.h"
#include "protocol.h"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>

namespace
{
    void WriteUint16BE(uint16_t value, uint8_t* output)
    {
        output[0] = static_cast<uint8_t>((value >> 8) & 0xFF);
        output[1] = static_cast<uint8_t>(value & 0xFF);
    }

    uint16_t ReadUint16BE(const uint8_t* input)
    {
        return static_cast<uint16_t>((static_cast<uint16_t>(input[0]) << 8) |
            static_cast<uint16_t>(input[1]));
    }

    void WriteUint32BE(uint32_t value, uint8_t* output)
    {
        output[0] = static_cast<uint8_t>((value >> 24) & 0xFF);
        output[1] = static_cast<uint8_t>((value >> 16) & 0xFF);
        output[2] = static_cast<uint8_t>((value >> 8) & 0xFF);
        output[3] = static_cast<uint8_t>(value & 0xFF);
    }

    uint32_t ReadUint32BE(const uint8_t* input)
    {
        return (static_cast<uint32_t>(input[0]) << 24) |
            (static_cast<uint32_t>(input[1]) << 16) |
            (static_cast<uint32_t>(input[2]) << 8) |
            static_cast<uint32_t>(input[3]);
    }

    void WriteString(std::vector<uint8_t>& output, const std::string& value)
    {
        if (value.size() > std::numeric_limits<uint16_t>::max())
        {
            throw std::length_error("REGISTER string is too long");
        }

        const auto length = static_cast<uint16_t>(value.size());
        const auto position = output.size();
        output.resize(position + sizeof(uint16_t) + value.size());

        WriteUint16BE(length, output.data() + position);
        std::copy(value.begin(), value.end(), output.begin() + position + sizeof(uint16_t));
    }

    bool ReadString(
        std::span<const uint8_t> bytes,
        std::size_t& offset,
        std::string& value)
    {
        if (bytes.size() - offset < sizeof(uint16_t))
        {
            return false;
        }

        const auto length = ReadUint16BE(bytes.data() + offset);
        offset += sizeof(uint16_t);

        if (bytes.size() - offset < length)
        {
            return false;
        }

        value.assign(
            reinterpret_cast<const char*>(bytes.data() + offset),
            length);
        offset += length;
        return true;
    }
}

namespace protocol
{

    //Хедер
    std::array<uint8_t, HeaderSize> SerializeHeader(const PacketHeader& header)
    {
        std::array<uint8_t, HeaderSize> bytes{};

        bytes[0] = MagicHigh;
        bytes[1] = MagicLow;
        bytes[2] = header.type;
        WriteUint32BE(header.length, bytes.data() + 3);
        WriteUint32BE(header.requestID, bytes.data() + 7);

        return bytes;
    }

    bool TryParseHeader(std::span<const uint8_t> bytes, PacketHeader& header)
    {
        if (bytes.size() < HeaderSize ||
            bytes[0] != MagicHigh ||
            bytes[1] != MagicLow)
        {
            return false;
        }

        header.magic = Magic;
        header.type = bytes[2];
        header.length = ReadUint32BE(bytes.data() + 3);
        header.requestID = ReadUint32BE(bytes.data() + 7);

        return true;
    }


    //КЛИЕНТ

    //Регистрация
    std::vector<uint8_t> SerializeRegisterRequest(const RegisterRequest& request)
    {
        std::vector<uint8_t> bytes;
        bytes.reserve(
            sizeof(uint16_t) * 3 +
            request.username.size() +
            request.displayName.size() +
            request.password.size());

        WriteString(bytes, request.username);
        WriteString(bytes, request.displayName);
        WriteString(bytes, request.password);

        return bytes;
    }


    bool TryParseRegisterResponse(
        std::span<const uint8_t> bytes,
        RegisterResponse& response)
    {
        if (bytes.size() != 1)
        {
            return false;
        }

        response.status.code = bytes[0];
        return true;
    }


	//Вход

    std::vector<uint8_t> SerializeLogInRequest(const LogInRequest& request)
    {
        std::vector<uint8_t> bytes;
        bytes.reserve(
            sizeof(uint16_t) * 2 +
            request.username.size() +
            request.password.size());

        WriteString(bytes, request.username);
        WriteString(bytes, request.password);

        return bytes;
    }


    bool TryParseLogInResponse(
        std::span<const uint8_t> bytes,
        LogInResponse& response)
    {
        if (bytes.empty())
        {
            return false;
        }

        LogInResponse parsedResponse;
        parsedResponse.status.code = bytes[0];

        if (parsedResponse.status.code != Status::Ok)
        {
            if (bytes.size() != sizeof(uint8_t))
            {
                return false;
            }

            response = std::move(parsedResponse);
            return true;
        }

        constexpr std::size_t userIdOffset = sizeof(uint8_t);
        if (bytes.size() < userIdOffset + sizeof(uint32_t))
        {
            return false;
        }

        parsedResponse.user_id = ReadUint32BE(bytes.data() + userIdOffset);

        std::size_t displayNameOffset = userIdOffset + sizeof(uint32_t);
        if (!ReadString(bytes, displayNameOffset, parsedResponse.displayName) ||
            displayNameOffset != bytes.size())
        {
            return false;
        }

        response = std::move(parsedResponse);
        return true;
    }




	//Сервер

	//Регистрация

    std::array<uint8_t, 1> SerializeRegisterResponse(const RegisterResponse& response)
    {
        return { response.status.code };
    }

    bool TryParseRegisterRequest(
        std::span<const uint8_t> bytes,
        RegisterRequest& request)
    {
        std::size_t offset = 0;

        if (!ReadString(bytes, offset, request.username) ||
            !ReadString(bytes, offset, request.displayName) ||
            !ReadString(bytes, offset, request.password))
        {
            return false;
        }

        return offset == bytes.size();
    }




	//Вход


    std::vector<uint8_t> SerializeLogInResponse(const LogInResponse& response)
    {
        if (response.status.code != Status::Ok)
        {
            return { response.status.code };
        }

        std::vector<uint8_t> bytes;
        bytes.reserve(
            sizeof(uint8_t) +
            sizeof(uint32_t) +
            sizeof(uint16_t) +
            response.displayName.size());

        bytes.push_back(response.status.code);

        const auto userIdPosition = bytes.size();
        bytes.resize(userIdPosition + sizeof(uint32_t));
        WriteUint32BE(response.user_id, bytes.data() + userIdPosition);

        WriteString(bytes, response.displayName);

        return bytes;
    }

    bool TryParseLogInRequest(
        std::span<const uint8_t> bytes,
        LogInRequest& request)
    {
        std::size_t offset = 0;
        LogInRequest parsedRequest;

        if (!ReadString(bytes, offset, parsedRequest.username) ||
            !ReadString(bytes, offset, parsedRequest.password) ||
            offset != bytes.size())
        {
            return false;
        }

        request = std::move(parsedRequest);
        return true;
    }

    //Список чатов
    std::vector<uint8_t> SerializeGetChatsRequest(const GetChatsRequest& request)
    {
        static_cast<void>(request);
        return {};
    }

    bool TryParseGetChatsRequest(
        std::span<const uint8_t> bytes,
        GetChatsRequest& request)
    {
        static_cast<void>(request);
        return bytes.empty();
    }

    std::vector<uint8_t> SerializeGetChatsResponse(const GetChatsResponse& response)
    {
        if (response.status.code != Status::Ok)
        {
            return { response.status.code };
        }

        if (response.chats.size() > std::numeric_limits<uint16_t>::max())
        {
            throw std::length_error("GETCHATS response contains too many chats");
        }

        std::vector<uint8_t> bytes;
        bytes.reserve(sizeof(uint8_t) + sizeof(uint16_t));
        bytes.push_back(response.status.code);

        const auto countPosition = bytes.size();
        bytes.resize(countPosition + sizeof(uint16_t));
        WriteUint16BE(
            static_cast<uint16_t>(response.chats.size()),
            bytes.data() + countPosition);

        for (const auto& chat : response.chats)
        {
            const auto chatIdPosition = bytes.size();
            bytes.resize(chatIdPosition + sizeof(uint32_t));
            WriteUint32BE(chat.chat_id, bytes.data() + chatIdPosition);
            WriteString(bytes, chat.name);
        }

        return bytes;
    }

    bool TryParseGetChatsResponse(
        std::span<const uint8_t> bytes,
        GetChatsResponse& response)
    {
        if (bytes.empty())
        {
            return false;
        }

        GetChatsResponse parsedResponse;
        parsedResponse.status.code = bytes[0];

        if (parsedResponse.status.code != Status::Ok)
        {
            if (bytes.size() != sizeof(uint8_t))
            {
                return false;
            }

            response = std::move(parsedResponse);
            return true;
        }

        constexpr std::size_t statusAndCountSize = sizeof(uint8_t) + sizeof(uint16_t);
        if (bytes.size() < statusAndCountSize)
        {
            return false;
        }

        std::size_t offset = sizeof(uint8_t);
        const auto chatCount = ReadUint16BE(bytes.data() + offset);
        offset += sizeof(uint16_t);
        parsedResponse.chats.reserve(chatCount);

        for (uint16_t index = 0; index < chatCount; ++index)
        {
            if (bytes.size() - offset < sizeof(uint32_t))
            {
                return false;
            }

            ChatInfo chat;
            chat.chat_id = ReadUint32BE(bytes.data() + offset);
            offset += sizeof(uint32_t);

            if (!ReadString(bytes, offset, chat.name))
            {
                return false;
            }

            parsedResponse.chats.push_back(std::move(chat));
        }

        if (offset != bytes.size())
        {
            return false;
        }

        response = std::move(parsedResponse);
        return true;
    }

    //Создание чата
    std::vector<uint8_t> SerializeCreateChatRequest(const CreateChatRequest& request)
    {
        std::vector<uint8_t> bytes;
        bytes.reserve(sizeof(uint8_t) + sizeof(uint16_t) + request.name.size());
        bytes.push_back(static_cast<uint8_t>(request.type));
        WriteString(bytes, request.name);
        return bytes;
    }

    bool TryParseCreateChatResponse(
        std::span<const uint8_t> bytes,
        CreateChatResponse& response)
    {
        if (bytes.empty())
        {
            return false;
        }

        CreateChatResponse parsedResponse;
        parsedResponse.status.code = bytes[0];

        if (parsedResponse.status.code != Status::Ok)
        {
            if (bytes.size() != sizeof(uint8_t))
            {
                return false;
            }

            response = std::move(parsedResponse);
            return true;
        }

        constexpr std::size_t statusAndChatIdSize = sizeof(uint8_t) + sizeof(uint32_t);
        if (bytes.size() < statusAndChatIdSize)
        {
            return false;
        }

        std::size_t offset = sizeof(uint8_t);
        parsedResponse.chat_id = ReadUint32BE(bytes.data() + offset);
        offset += sizeof(uint32_t);

        if (!ReadString(bytes, offset, parsedResponse.name) ||
            offset != bytes.size())
        {
            return false;
        }

        response = std::move(parsedResponse);
        return true;
    }

    //Сервер
    bool TryParseCreateChatRequest(
        std::span<const uint8_t> bytes,
        CreateChatRequest& request)
    {
        if (bytes.size() < sizeof(uint8_t))
        {
            return false;
        }

        const auto type = static_cast<ChatType>(bytes[0]);
        if (type != ChatType::GROUP && type != ChatType::PRIVATE)
        {
            return false;
        }

        CreateChatRequest parsedRequest;
        parsedRequest.type = type;
        std::size_t offset = sizeof(uint8_t);

        if (!ReadString(bytes, offset, parsedRequest.name) ||
            offset != bytes.size())
        {
            return false;
        }

        request = std::move(parsedRequest);
        return true;
    }

    std::vector<uint8_t> SerializeCreateChatResponse(const CreateChatResponse& response)
    {
        if (response.status.code != Status::Ok)
        {
            return { response.status.code };
        }

        std::vector<uint8_t> bytes;
        bytes.reserve(
            sizeof(uint8_t) +
            sizeof(uint32_t) +
            sizeof(uint16_t) +
            response.name.size());

        bytes.push_back(response.status.code);

        const auto chatIdPosition = bytes.size();
        bytes.resize(chatIdPosition + sizeof(uint32_t));
        WriteUint32BE(response.chat_id, bytes.data() + chatIdPosition);
        WriteString(bytes, response.name);

        return bytes;
    }
}
