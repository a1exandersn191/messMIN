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

        std::string query =
            "INSERT INTO users "
            "(username, display_name, pw_hash) "
            "VALUES ('" +
            username + "', '" +
            displayName + "', '" +
            pwHash + "');";

        PGresult* result =
            PQexec(conn, query.c_str());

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
    std::string query =
        "SELECT user_id "
        "FROM users "
        "WHERE username = '" +
        username  +
        "' AND pw_hash = '" +
        pwHash + "';";

    PGresult* result =
        PQexec(conn, query.c_str());
    //В КЛИЕНТ ОТПРАВЛЯЮТСЯ ДАННЫЕ ЮЗЕРА
    if (PQntuples(result)) GetChats(std::stoi(PQgetvalue(result, 0, 0))); //загрузка чатов ВСЕ В КЛИЕНТ
    else std::cout << "Неверный логин или пароль" << std::endl;
    PQclear(result);
      
}
                                                    //Получение списка чатов
std::vector<Chat> DB::GetChats(int userID)
{
    std::vector<Chat> chats;
    std::string query =
        "SELECT "
        "c.chat_id, "
        "c.title, "
        "c.type "
        "FROM chats c "
        "JOIN members m "
        "ON c.chat_id = m.chat_id "
        " WHERE m.user_id = " + std::to_string(userID) + ";";
    PGresult* result =
        PQexec(conn, query.c_str());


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

}
                                        //Сохранение сообщения
int DB::SaveMessage(
    int chatID,
    int userID,
    const std::string& textMessage
) 
{

}
                                        //Сохранение файла
int DB::SaveFile(
    int messageID,
    const std::string& filename,
    int size,
    const std::string& path
) 
{

}
                                     

                                        //Получение сообщений
std::vector<Message> DB::GetMessages(int chatID)
{

}
                                      //Найти пользователя      
int DB::FindUser(const std::string& username)
{
    std::string query =
        "SELECT user_id "
        "FROM users "
        "WHERE username = '" +
        username + "';";

    PGresult* result =
        PQexec(conn, query.c_str());

    if (PQntuples(result)) 
    {
        PQgetvalue(result, 0, 0); //Отправляем данные в клиента
    
    }

    PQclear(result);

}
