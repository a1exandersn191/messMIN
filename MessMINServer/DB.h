#pragma once
#include <iostream>
#include <vector>
#include <string>
struct User
{
    int userID;
    std::string username;
    std::string displayName;

};

struct Chat
{
    int chatID;
    std::string title;
    std::string type;

};


struct Message
{
    int messageID;
    int userID;
    int chatID;
    std::string body;
};

struct FileInfo 
{
    int fileID;
    int messageID;
    int size;
    std::string filename;

};

class DB
{

public:
    bool Connect();

    bool CreateUser(
      const  std::string& username,
      const  std::string& displayName,
      const  std::string& password
    );

    int AuthenticateUser(
        const std::string& username,
        const std::string& password
        );

    User GetUser(int userID);

    int CreateChat(
        const std::string& type,
        const std::string& title
    );

    bool AddMember(
        int chatID,
        int userID,
        const std::string& role
    );

    int SaveMessage(
        int chatID,
        int userID, 
        const std::string& textMessage
    );

    int SaveFile(
        int messageID,
        const std::string& filename,
        int size,
        const std::string& path
        );

    std::vector<Chat> GetChats(int userID);

    std::vector<Message> GetMessages(int chatID);

    bool FindUser(const std::string& username);

};

