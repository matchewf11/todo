#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sqlite3.h>

#define UNUSED(x) (void)(x)

// TODO: this can be done dynamically
#define MAX_SCHEDULED 100

void usage(const char *cmd) {
    fprintf(stderr, "USAGE: %s add FREQ TASK\n", cmd);
}

int db_open(sqlite3 **db) {
    const char *schedule_table =
        "CREATE TABLE IF NOT EXISTS tasks"
        "( id INTEGER PRIMARY KEY"
        ", created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP"
        ", description TEXT NOT NULL" // description of the task
        ", completed TEXT" // null if not completed, else the time it was completed
        ", recur INTEGER" // null if one time task, else how often it recurs (1 is 1 day)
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

int add(sqlite3 *db, char *desc, int recur) {
    const char *insert_task =
        "INSERT INTO tasks (description, recur)"
        "VALUES (?, ?)";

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

    rc = sqlite3_bind_int(stmt, 2, recur);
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

int refresh_recur(sqlite3 *db) {
    const char *recur_sql =
        "select id, recur, created_at\n"
        "from tasks\n"
        "where completed is not null and recur is not null\n";

    sqlite3_stmt *stmt;
    int rc;

    rc = sqlite3_prepare_v2(db, recur_sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return -1;
    }

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        int id = sqlite3_column_int(stmt, 0);
        int recur = sqlite3_column_int(stmt, 1);
        const unsigned char *created_at = sqlite3_column_text(stmt, 2);
        /* SQLite-3.54 memory-> SELECT julianday('now'); */
        /* ╭────────────────────╮ */
        /* │  julianday('now')  │ */
        /* ╞════════════════════╡ */
        /* │ 2461375.3923585187 │ */
        /* ╰────────────────────╯ */
        /* SQLite-3.54 memory-> SELECT datetime('now'); */
        /* ╭─────────────────────╮ */
        /* │   datetime('now')   │ */
        /* ╞═════════════════════╡ */
        /* │ 2026-11-30 21:25:11 │ */
        /* ╰─────────────────────╯ */
        // do something here
        // printf("ROW: id:%d recur:%d created_at:%s\n", id, recur, created_at);
        // 2026-11-30 09:11:19
        // TODO: check if these should be reset
        // this is reset if it is
        // N % recur == 0
        // where N is days since start (from 4am)
    }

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
    // TODO: todo list
    // TODO: todo seed *.sql
    // TODO: make freq optional for add

    int rc;
    sqlite3 *db;

    rc = db_open(&db);
    if (rc != 0) {
        return 1;
    }

    rc = refresh_recur(db);
    if (rc != 0) {
        sqlite3_close(db);
        return 1;
    }

    if (argc != 4 || strcmp(argv[1], "add") != 0) {
        sqlite3_close(db);
        usage(argv[0]);
        return 1;
    }

    char *desc = argv[3];
    char *freq_str = argv[2];
    char freq_int = atoi(freq_str);
    if (freq_int == 0) {
        sqlite3_close(db);
        usage(argv[0]);
        return 1;
    }

    if (add(db, desc, freq_int) != 0) {
        sqlite3_close(db);
        return 1;
    }

    rc = sqlite3_close(db);
    if (rc != SQLITE_OK) {
        return 1;
    }

    return 0;
}
