#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <stdexcept>
#include <unistd.h>
#include <libpq-fe.h>

using namespace std;

struct Query {
    string title;
    string sql;
};

// Загружаем названия и SQL-запросы из файла queries.sql.
vector<Query> loadQueries()
{
    ifstream file("queries.sql");
    if (!file) throw runtime_error("Не удалось открыть queries.sql");

    vector<Query> queries;
    string line;
    while (getline(file, line)) {
        if (line.rfind("-- ", 0) == 0) {
            queries.push_back({line.substr(3), ""});
        } else if (!queries.empty()) {
            queries.back().sql += line + "\n";
        }
    }
    if (queries.size() != 10)
        throw runtime_error("В queries.sql должно быть 10 запросов");
    return queries;
}

string input(const string& prompt)
{
    cout << prompt << flush;
    string value;
    if (!getline(cin, value))
        throw runtime_error("Ввод завершён.");
    return value;
}

// Количество символов UTF-8 для выравнивания русских названий.
size_t width(const string& str)
{
    size_t n = 0;
    for (unsigned char ch : str)
        if ((ch & 0xC0) != 0x80) ++n;
    return n;
}

// Выполняет SQL; параметры передаются отдельно от текста запроса.
bool execute(PGconn* db, const string& sql,
             const vector<string>& params = {})
{
    vector<const char*> values;
    for (const string& value : params)
        values.push_back(value.c_str());

    PGresult* result = params.empty()
        ? PQexec(db, sql.c_str())
        : PQexecParams(db, sql.c_str(), static_cast<int>(values.size()),
                       nullptr, values.data(), nullptr, nullptr, 0);

    if (!result) {
        cerr << "Ошибка: " << PQerrorMessage(db);
        return false;
    }

    ExecStatusType status = PQresultStatus(result);
    if (status != PGRES_TUPLES_OK && status != PGRES_COMMAND_OK) {
        cerr << "Ошибка SQL: " << PQresultErrorMessage(result);
        PQclear(result);
        return false;
    }

    if (status == PGRES_TUPLES_OK) {
        int rows = PQntuples(result);
        int cols = PQnfields(result);
        vector<size_t> widths(cols);
        for (int j = 0; j < cols; ++j) {
            widths[j] = width(PQfname(result, j));
            for (int i = 0; i < rows; ++i) {
                string value = PQgetisnull(result, i, j)
                    ? "NULL" : PQgetvalue(result, i, j);
                if (width(value) > widths[j]) widths[j] = width(value);
            }
        }

        auto printCell = [&](const string& text, int col) {
            cout << text << string(widths[col] - width(text), ' ')
                 << (col + 1 == cols ? "\n" : " | ");
        };

        for (int j = 0; j < cols; ++j)
            printCell(PQfname(result, j), j);
        for (int j = 0; j < cols; ++j)
            cout << string(widths[j], '-')
                 << (j + 1 == cols ? "\n" : "-+-");

        for (int i = 0; i < rows; ++i)
            for (int j = 0; j < cols; ++j)
                printCell(PQgetisnull(result, i, j)
                          ? "NULL" : PQgetvalue(result, i, j), j);

        cout << "Записей: " << rows << "\n";
    } else {
        cout << "Изменено записей: " << PQcmdTuples(result) << "\n";
    }

    PQclear(result);
    return true;
}

void addAppointment(PGconn* db)
{
    cout << "\nПитомцы:\n";
    if (!execute(db, "SELECT id, name FROM pets ORDER BY id")) return;
    string pet = input("ID питомца: ");

    cout << "\nВетеринары:\n";
    if (!execute(db, "SELECT id, full_name FROM veterinarians ORDER BY id")) return;
    string vet = input("ID ветеринара: ");

    cout << "\nУслуги:\n";
    if (!execute(db, "SELECT id, name, price FROM services ORDER BY id")) return;
    string service = input("ID услуги: ");

    string date = input("Дата (ГГГГ-ММ-ДД): ");
    string diagnosis = input("Диагноз: ");

    execute(db,
        "INSERT INTO appointments "
        "(pet_id, veterinarian_id, service_id, visit_date, diagnosis) "
        "VALUES ($1, $2, $3, $4, $5) RETURNING id AS \"Новый ID\"",
        {pet, vet, service, date, diagnosis});
}

void editAppointment(PGconn* db, const string& query)
{
    if (!execute(db, query)) return;
    string id = input("ID приёма: ");
    string diagnosis = input("Новый диагноз: ");

    execute(db, "UPDATE appointments SET diagnosis = $1 WHERE id = $2",
            {diagnosis, id});
}

void deleteAppointment(PGconn* db, const string& query)
{
    if (!execute(db, query)) return;
    string id = input("ID приёма: ");

    if (input("Удалить приём? (да/нет): ") != "да") {
        cout << "Удаление отменено.\n";
        return;
    }

    execute(db, "DELETE FROM appointments WHERE id = $1", {id});
}

int main()
{
    vector<Query> queries;
    try {
        queries = loadQueries();
    } catch (const exception& e) {
        cerr << e.what() << "\n";
        return 1;
    }

    // getpass работает в терминале Linux и скрывает пароль.
    char* password = getpass("Пароль PostgreSQL (postgres): ");
    if (!password) return 1;

    const char* keys[] = {"host", "port", "dbname", "user", "password", nullptr};
    const char* vals[] = {"localhost", "5432", "vet_clinic", "postgres", password, nullptr};

    PGconn* db = PQconnectdbParams(keys, vals, 0);
    if (!db) {
        cerr << "Не удалось создать подключение.\n";
        return 1;
    }

    if (PQstatus(db) != CONNECTION_OK) {
        cerr << "Ошибка подключения: " << PQerrorMessage(db);
        PQfinish(db);
        return 1;
    }

    if (PQsetClientEncoding(db, "UTF8") != 0) {
        cerr << "Ошибка кодировки: " << PQerrorMessage(db);
        PQfinish(db);
        return 1;
    }
    cout << "Подключение к vet_clinic успешно!\n";

    try {
        while (true) {
            cout << "\n=== Ветеринарная клиника ===\n";
            for (const Query& query : queries)
                cout << query.title << "\n";
            cout << "11. Добавить приём\n"
                 << "12. Изменить диагноз\n"
                 << "13. Удалить приём\n"
                 << "0. Выход\n";

            string choice = input("Выберите действие: ");
            if (choice == "0") break;

            int number = -1;
            try {
                size_t pos;
                number = stoi(choice, &pos);
                if (pos != choice.size()) number = -1;
            } catch (const exception&) {
                number = -1;
            }

            if (number >= 1 && number <= 10)
                execute(db, queries[number - 1].sql);
            else if (number == 11)
                addAppointment(db);
            else if (number == 12)
                editAppointment(db, queries[0].sql);
            else if (number == 13)
                deleteAppointment(db, queries[0].sql);
            else
                cout << "Выберите число от 0 до 13.\n";
        }
    } catch (const exception& e) {
        cout << "\n" << e.what() << "\n";
    }

    PQfinish(db);
    cout << "Соединение закрыто.\n";
    return 0;
}
