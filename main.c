#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sqlite3.h>

void usage(const char *cmd) {
    printf("usage: %s <command> [<args>]\n", cmd);
    printf("Commands:\n");
    printf("\tadd [-r RECUR_DAYS] TASK    Add tasks.\n");
    printf("\tlist                        List tasks.\n");
    printf("\tseed SQL_FILE               Seed db.\n");
}

// TODO: fix this
int db_open(sqlite3 **db) {
    const char *init_sql =
        "CREATE TABLE IF NOT EXISTS tasks"
        "( id INTEGER PRIMARY KEY"
        ", created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP"
        ", description TEXT NOT NULL"
        ", completed_at TEXT"
        ", recur_days INTEGER"
        ", next_reset_at TEXT"
        ", CHECK (completed_at IS NULL OR completed_at > created_at)"
        ", CHECK (next_reset_at IS NULL OR next_reset_at > created_at)"
        ", CHECK (completed_at IS NULL OR"
        "         next_reset_at IS NULL OR"
        "         completed_at < next_reset_at)"
        ", CHECK (recur_days IS NULL OR recur_days > 0)"
        ", CHECK ((next_reset_at IS NULL AND recur_days IS NULL) OR"
        "         (next_reset_at IS NOT NULL AND recur_days IS NOT NULL))"
        ");"
        "CREATE INDEX IF NOT EXISTS idx_reset_task ON TASKS (next_reset_at)\n"
        "WHERE completed_at IS NOT NULL AND recur_days IS NOT NULL;";

    const char *home_path = getenv("HOME");
    if (!home_path) {
        fprintf(stderr, "HOME not set in env\n");
        return -1;
    }

    // TODO: error handling?
    char db_name[100];
    sprintf(db_name, "%s/.todo.db", home_path);

    int rc;

    rc = sqlite3_open(db_name, db);
    if (rc != SQLITE_OK) {
        return -1;
    }

    char *err_msg;
    rc = sqlite3_exec(*db, init_sql, NULL, NULL, &err_msg);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "%s\n", err_msg);
        sqlite3_free(err_msg);
        sqlite3_close(*db);
        return -1;
    }

    return 0;
}

// TODO: fix this
int list(sqlite3 *db) {
    // If this query were to change, indexes should also be updated to maintain
    // preformance
    const char *get_tasks =
        "SELECT id, description\n"
        "FROM tasks\n"
        "WHERE completed_at IS NULL";

    // TODO: index for completed_at?

    sqlite3_stmt *stmt;
    int rc;

    rc = sqlite3_prepare_v2(db, get_tasks, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return -1;
    }

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        int id = sqlite3_column_int(stmt, 0);
        const unsigned char *desc = sqlite3_column_text(stmt, 1);
        printf("%d %s\n", id, desc);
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

// TODO: fix this
int add(sqlite3 *db, char *desc, int recur) {
    const char *insert_task =
        "INSERT INTO tasks (description, recur_days, next_reset_at)"
        "VALUES (?1, ?2, datetime(julianday('now') + ?2))";

    sqlite3_stmt *stmt;
    int rc;
    int fn_ret = -1;

    rc = sqlite3_prepare_v2(db, insert_task, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return -1;
    }

    rc = sqlite3_bind_text(stmt, 1, desc, -1, SQLITE_STATIC);
    if (rc != SQLITE_OK) {
        goto cleanup;
    }

    rc = sqlite3_bind_int(stmt, 2, recur);
    if (rc != SQLITE_OK) {
        goto cleanup;
    }

    rc = sqlite3_step(stmt);
    if (rc != SQLITE_DONE) {
        goto cleanup;
    }

    fn_ret = 0;

cleanup:
    rc = sqlite3_finalize(stmt);
    if (rc != SQLITE_OK) {
        fn_ret = -1;
    }

    return fn_ret;
}

int refresh_recur(sqlite3 *db) {
    const char *refresh =
        "UPDATE tasks\n"
        "SET completed_at = NULL"
        "  , next_reset_at = next_reset_at + recur_days\n"
        "WHERE completed_at IS NOT NULL AND"
        "      recur_days IS NOT NULL AND"
        "      next_reset_at <= CURRENT_TIMESTAMP";

    char *err_msg;
    if (sqlite3_exec(db, refresh, NULL, NULL, &err_msg) != SQLITE_OK) {
        fprintf(stderr, "Failed To Refresh: %s\n", err_msg);
        sqlite3_free(err_msg);
        return -1;
    }
    return 0;
}

// TODO: fix this
int seed(sqlite3 *db, char *filename) {
    FILE *fd = fopen(filename, "r");
    if (!fd) {
        fprintf(stderr, "Seed file does not exist: %s\n", filename);
        return -1;
    }

    // dynamically realloc this
    char buffer[5012];
    char linebuffer[256];
    for (;;) {
        if (fgets(linebuffer, 256, fd) == NULL) {
            break;
        }
        strcat(buffer, linebuffer);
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

    return 0;
}

// TODO: fix this
int main(int argc, char *argv[]) {
    int main_ret = 1;

    // TODO: make freq optional for add
    // TODO: add a complete cmd
    // TODO: allow for tags

    int rc;
    sqlite3 *db;

    rc = db_open(&db);
    if (rc != 0) {
        goto end_of_main;
    }

    rc = refresh_recur(db);
    if (rc != 0) {
        goto cleanup;
    }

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
    } else if (strcmp(argv[1], "list") == 0) {
        if (list(db) != 0) { goto cleanup; }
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
    return main_ret;
}
