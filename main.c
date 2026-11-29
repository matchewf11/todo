#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sqlite3.h>

#define UNUSED(x) (void)(x)

void usage(const char *cmd) {
    fprintf(stderr, "USAGE: %s schedule TASK\n", cmd);
}

int db_open(sqlite3 **db) {
    const char *schedule_table =
        "CREATE TABLE IF NOT EXISTS tasks"
        "( id INTEGER PRIMARY KEY"
        ", description TEXT"
        ", completed TEXT"
        ")";

    // TODO: make this ~/.todo.db
    const char *db_name = ".todo.db";

    int rc;

    rc = sqlite3_open(db_name, db);
    if (rc != SQLITE_OK) {
        return -1;
    }

    rc = sqlite3_exec(*db, schedule_table, NULL, NULL, NULL);
    if (rc != SQLITE_OK) {
        sqlite3_close(*db);
        return -1;
    }

    return 0;
}

int schedule(sqlite3 *db, char *desc) {
    const char *insert_task =
        "INSERT INTO tasks (description)"
        "VALUES (?)";

    sqlite3_stmt *stmt;
    int rc;

    rc = sqlite3_prepare_v2(db, insert_task, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return -1;
    }

    rc = sqlite3_bind_text(stmt, 1, desc, -1, SQLITE_STATIC);
    if (rc != SQLITE_OK) {
        sqlite3_finalize(stmt);
        return -1;
    }

    rc = sqlite3_step(stmt);
    if (rc != SQLITE_DONE) {
        sqlite3_finalize(stmt);
        return -1;
    }

    rc = sqlite3_finalize(stmt);
    if (rc != SQLITE_OK) {
        return -1;
    }

    return 0;
}

int main(int argc, char *argv[]) {
    if (argc != 3 || strcmp(argv[1], "schedule") != 0) {
        usage(argv[0]);
        exit(1);
    }
    char *desc = argv[2];

    int rc;
    sqlite3 *db;

    rc = db_open(&db);
    if (rc != 0) {
        return 1;
    }

    if (schedule(db, desc) != 0) {
        sqlite3_close(db);
        return 1;
    }

    rc = sqlite3_close(db);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Could not close db\n");
        return 1;
    }

    return 0;
}
