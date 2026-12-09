#include "DB.h"
#include <openssl/sha.h>
#include <iomanip>
#include <sstream>


DB::DB()
{
    conn = nullptr;
}

DB::~DB()
{
    if (conn)
    {
        PQfinish(conn);
    }
}


                                                //Подключение к БД

bool DB::Connect()
{
    conn = PQconnectdb(
        "host=localhost "
        "port=5432 "
        "dbname=MessMin "
        "user=postgres "
        "password=1"
    );

    if (PQstatus(conn) != CONNECTION_OK)
    {
        std::cout
            << "Connection failed: "
            << PQerrorMessage(conn)
            << std::endl;

        return false;
    }

    std::cout
        << "Connected to PostgreSQL"
        << std::endl;

    return true;
}


                                                        //Преобразование пароля в хеш ПЕРЕНЕСТИ В ОТДЕЛЬНЫЙ КЛАСС...
std::string DB::HashPassword(const std::string& password)
{
    unsigned char hash[SHA256_DIGEST_LENGTH];

    SHA256(
        reinterpret_cast<const unsigned char*>(password.c_str()),
        password.size(),
        hash
    );

    std::stringstream ss;

    for (int i = 0; i < SHA256_DIGEST_LENGTH; i++)
    {
        ss << std::hex
            << std::setw(2)
            << std::setfill('0')
            << (int)hash[i];
    }

    return ss.str();
}


                                                    //Добавление нового пользователя
bool DB::CreateUser(const std::string& username,
    const std::string& displayName, 
    const std::string& password){

     std::string pwHash = HashPassword(password); //  в хеш
     const char* params[3] = {
         username.c_str(),
         displayName.c_str(),
         pwHash.c_str()
     };

        PGresult* result =
            PQexecParams(
                conn,
                "INSERT INTO users "
                "(username, display_name, pw_hash) "
                "VALUES ($1, $2, $3);",
                3,
                nullptr,
                params,
                nullptr,
                nullptr,
                0
            );

        bool success =
            PQresultStatus(result)
            == PGRES_COMMAND_OK;

        PQclear(result);

        return success;
    
}
                                                //Аутентификация 
int DB::AuthenticateUser(
    const std::string& username,
    const std::string& password){
     std::string pwHash = HashPassword(password); //  в хеш
    const char* params[2] = {
        username.c_str(),
        pwHash.c_str()
    };

    PGresult* result =
        PQexecParams(
            conn,
            "SELECT user_id "
            "FROM users "
            "WHERE username = $1 AND pw_hash = $2;",
            2,
            nullptr,
            params,
            nullptr,
            nullptr,
            0
        );
    //В КЛИЕНТ ОТПРАВЛЯЮТСЯ ДАННЫЕ ЮЗЕРА
    int userID = -1;
    if (PQntuples(result))
    {
        userID = std::stoi(PQgetvalue(result, 0, 0));
        GetChats(userID); //загрузка чатов ВСЕ В КЛИЕНТ
    }
    else std::cout << "Неверный логин или пароль" << std::endl;
    PQclear(result);

    return userID;
}
                                                    //Получение списка чатов
std::vector<Chat> DB::GetChats(int userID)
{
    std::vector<Chat> chats;
    std::string uID = std::to_string(userID);
    const char* params[1] = { uID.c_str() };

    PGresult* result =
        PQexecParams(
            conn,
        "SELECT "
        "c.chat_id, "
        "c.title, "
        "c.type "
        "FROM chats c "
        "JOIN members m "
        "ON c.chat_id = m.chat_id "
        "WHERE m.user_id = $1;",
            1,
            nullptr,
            params,
            nullptr,
            nullptr,
            0
        );


    int rows = PQntuples(result);
    for (size_t i = 0; i < rows; i++)
    {
        Chat chat;
        chat.chatID = std::stoi(PQgetvalue(result, i, 0));
        chat.title = PQgetvalue(result, i, 1);
        chat.type = PQgetvalue(result, i, 2);
        chats.push_back(chat);
    }
    PQclear(result);
    return chats;

}

                                     
                                            //Создание нового чата
int DB::CreateChat(
    const std::string& type,
    const std::string& title
) 
{
    const char* params[2];

    params[0] = type.c_str();
    params[1] = title.c_str();

    PGresult* result =
        PQexecParams(
            conn,
            "INSERT INTO chats "
            "(type, title, created_at) "
            "VALUES "
            "($1, $2, CURRENT_TIMESTAMP) "
            "RETURNING chat_id;",
            2,
            nullptr,
            params,
            nullptr,
            nullptr,
            0
        );

    if (PQresultStatus(result) != PGRES_TUPLES_OK)
    {
        PQclear(result);
        return -1;
    }

    int chatID =
        std::stoi(
            PQgetvalue(result, 0, 0)
        );

    PQclear(result);

    return chatID;

}
                                        //Добавить пользователя в чат
bool DB::AddMember(
    int chatID,
    int userID,
    const std::string& role
) 
{
    const char* params[3];

    std::string cID = std::to_string(chatID);
    std::string uID = std::to_string(userID);

    params[0] = cID.c_str();
    params[1] = uID.c_str();
    params[2] = role.c_str();

    PGresult* result =
        PQexecParams(
            conn,
            "INSERT INTO members "
            "(chat_id, user_id, role_u) "
            "VALUES "
            "($1, $2, $3) ",
            3,
            nullptr,
            params,
            nullptr,
            nullptr,
            0
        );

    bool success =
        PQresultStatus(result)
        == PGRES_COMMAND_OK;

    PQclear(result);

    return success;

}
                                        //Сохранение сообщения
int DB::SaveMessage(
    int chatID,
    int userID,
    const std::string& textMessage
) 
{
    const char* params[3];

    std::string cID = std::to_string(chatID);
    std::string uID = std::to_string(userID);

    params[0] = cID.c_str();
    params[1] = uID.c_str();
    params[2] = textMessage.c_str();

    PGresult* result =
        PQexecParams(
            conn,
            "INSERT INTO messages "
            "(chat_id, sender_id, body) "
            "VALUES "
            "($1, $2, $3) "
            "RETURNING message_id;",
            3,
            nullptr,
            params,
            nullptr,
            nullptr,
            0
        );
    if (PQresultStatus(result) != PGRES_TUPLES_OK)
    {
        PQclear(result);
        return -1;
    }

    int messageID =
        std::stoi(
            PQgetvalue(result, 0, 0)
        );

    PQclear(result);

    return messageID;

}
                                        //Сохранение файла
int DB::SaveFile(
    int messageID,
    const std::string& filename,
    int size,
    const std::string& path)
{
    const char* params[4];

    std::string mID = std::to_string(messageID);
    std::string fileSize = std::to_string(size);

    params[0] = mID.c_str();
    params[1] = filename.c_str();
    params[2] = fileSize.c_str();
    params[3] = path.c_str();

    PGresult* result =
        PQexecParams(
            conn,
            "INSERT INTO files "
            "(message_id, filename, size_f, storage_path) "
            "VALUES "
            "($1, $2, $3, $4) "
            "RETURNING file_id;",
            4,
            nullptr,
            params,
            nullptr,
            nullptr,
            0
        );

    if (PQresultStatus(result) != PGRES_TUPLES_OK)
    {
        PQclear(result);
        return -1;
    }

    int fileID =
        std::stoi(
            PQgetvalue(result, 0, 0)
        );

    PQclear(result);

    return fileID;
}
                                     

                                        //Получение сообщений
std::vector<Message> DB::GetMessages(int chatID)
{
    std::vector<Message> messages;

    std::string cID =
        std::to_string(chatID);

    const char* params[1];
    params[0] = cID.c_str();

    PGresult* result =
        PQexecParams(
            conn,
            "SELECT "
            "message_id, "
            "sender_id, "
            "body "
            "FROM messages "
            "WHERE chat_id = $1 "
            "ORDER BY created_at;",
            1,
            nullptr,
            params,
            nullptr,
            nullptr,
            0
        );

    int rows = PQntuples(result);

    for (int i = 0; i < rows; i++)
    {
        Message msg;

        msg.messageID =
            std::stoi(
                PQgetvalue(result, i, 0)
            );

        msg.userID =
            std::stoi(
                PQgetvalue(result, i, 1)
            );

        msg.body =
            PQgetvalue(result, i, 2);

        messages.push_back(msg);
    }

    PQclear(result);

    return messages;
}


                                      //Найти пользователя      
int DB::FindUser(const std::string& username)
{
    const char* params[1] = { username.c_str() };

    PGresult* result =
        PQexecParams(
            conn,
            "SELECT user_id "
            "FROM users "
            "WHERE username = $1;",
            1,
            nullptr,
            params,
            nullptr,
            nullptr,
            0
        );

    if (PQntuples(result)) 
    {
        int userID =
            std::stoi(
                PQgetvalue(result, 0, 0)
            );

        PQclear(result);

        return userID;
    }

    PQclear(result);

    return -1;

}
