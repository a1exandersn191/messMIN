#include <stdio.h>
#include <libpq-fe.h>

int main(void)
{
    PGconn* conn = PQconnectdb(
        "host=localhost "
        "port=5432 "
        "dbname=MessMin "
        "user=postgres "
        "password=1"
    );

    if (PQstatus(conn) != CONNECTION_OK)
    {
        printf("Connection failed: %s\n",
            PQerrorMessage(conn));
        return 1;
    }

    printf("Connected!\n");

    PQfinish(conn);
    return 0;
}