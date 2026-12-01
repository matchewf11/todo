#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include <sqlite3.h>

#define UNUSED(x) (void)(x)

// TODO: this can be done dynamically
#define MAX_SCHEDULED 100

void usage(const char *cmd) {
    fprintf(stderr, "USAGE: %s (add FREQ TASK | seed FILE)\n", cmd);
}

int db_open(sqlite3 **db) {
    const char *schedule_table =
        "CREATE TABLE IF NOT EXISTS tasks"
        "( id INTEGER PRIMARY KEY"
        ", created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP"
        ", description TEXT NOT NULL" // description of the task
        ", completed_at TEXT" // null if not completed, else the time it was completed
        ", recur INTEGER" // null if one time task, else how often it recurs (1 is 1 day)
                          // (TODO: better way to represent this?)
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
    UNUSED(db);

    /* const char *recur_sql = */
    /*     "select id, recur, created_at\n" */
    /*     "from tasks\n" */
    /*     "where completed_at is not null and recur is not null\n"; */

    /* sqlite3_stmt *stmt; */
    /* int rc; */

    /* rc = sqlite3_prepare_v2(db, recur_sql, -1, &stmt, NULL); */
    /* if (rc != SQLITE_OK) { */
    /*     return -1; */
    /* } */

    /* while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) { */
    /*     int id = sqlite3_column_int(stmt, 0); */
    /*     int recur = sqlite3_column_int(stmt, 1); */
    /*     const unsigned char *created_at = sqlite3_column_text(stmt, 2); */
    /*     UNUSED(id); */
    /*     UNUSED(recur); */
    /*     UNUSED(created_at); */
    /*     // TODO: do something here */
    /*     // TODO: actually move all the logic to the sql */
    /* } */

    /* if (rc != SQLITE_DONE) { */
    /*     sqlite3_finalize(stmt); */
    /*     return -1; */
    /* } */

    /* rc = sqlite3_finalize(stmt); */
    /* if (rc != SQLITE_OK) { */
    /*     return -1; */
    /* } */

    return 0;
}

int seed(sqlite3 *db, char *filename) {
    FILE *fd = fopen(filename, "r");
    if (!fd) {
        fprintf(stderr, "Failure to find seed file\n");
        return -1;
    }

    // TODO: We should dynamically allocate this
    char buffer[5012];

    // TODO: read more than one line
    if (fgets(buffer, 5012, fd) == NULL) {
        fprintf(stderr, "Failure to read seed file\n");
        fclose(fd);
        return -1;
    }

    if (fclose(fd) == EOF) {
        fprintf(stderr, "Failure to close seed file\n");
        return -1;
    }

    char *err_msg;

    if (sqlite3_exec(db, buffer, NULL, NULL, &err_msg) != SQLITE_OK) {
        fprintf(stderr, "Failure to run seed file\n");
        if (err_msg) {
            printf("%s\n", err_msg);
            sqlite3_free(err_msg);
        }
        return -1;
    }
    assert(!err_msg);

    return 0;
}

int main(int argc, char *argv[]) {
    int main_ret = 1;

    // TODO: todo list
    // TODO: todo seed *.sql
    // TODO: make freq optional for add

    int rc;
    sqlite3 *db;

    rc = db_open(&db);
    if (rc != 0) {
        goto end_of_main;
    }

    // TODO: renable this
    /* rc = refresh_recur(db); */
    /* if (rc != 0) { */
    /*     sqlite3_close(db); */
    /*     return 1; */
    /* } */

    // We require a sub-command right now
    if (argc < 2) {
        usage(argv[0]);
        goto cleanup;
    }

    if (strcmp(argv[1], "add") == 0) {
        if (argc != 4) {
            usage(argv[0]);
            goto cleanup;
        }

        char freq_int = atoi(argv[2]);
        if (freq_int == 0) {
            usage(argv[0]);
            goto cleanup;
        }

        if (add(db, argv[3], freq_int) != 0) {
            goto cleanup;
        }

    } else if (strcmp(argv[1], "seed") == 0) {
        if (argc != 3 || seed(db, argv[2]) != 0) {
            goto cleanup;
        }
    } else {
        goto cleanup;
    }

    main_ret = 0;

cleanup:
    rc = sqlite3_close(db);
    if (rc != SQLITE_OK) {
        main_ret = 1;
    }

end_of_main:
    if (main_ret != 0) {
        fprintf(stderr, "An Error Occured\n");
    }

    return main_ret;
}
