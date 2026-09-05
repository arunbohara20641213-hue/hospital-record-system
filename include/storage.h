#ifndef STORAGE_H
#define STORAGE_H

/*
 * storage.h - Persistence interface.
 *
 * Implementations:
 *   storage_file_open()   versioned binary snapshot (src/storage_file.c)
 *   storage_sqlite_open() SQLite database        (src/storage_sqlite.c)
 *
 * The rest of the program only talks to this interface, so swapping the
 * backend does not touch the core. load() REPLACES the contents of the
 * hospital (existing records are freed first) and re-seeds the ID
 * registry from the highest loaded IDs.
 */

#include "hospital.h"

typedef struct Storage Storage;

typedef struct {
    HsStatus (*save)(Storage* self, const Hospital* h);
    HsStatus (*load)(Storage* self, Hospital* h);
    void (*close)(Storage* self);
} StorageVTable;

struct Storage {
    const StorageVTable* vt;
};

HsStatus storage_save(Storage* s, const Hospital* h);
HsStatus storage_load(Storage* s, Hospital* h);
void storage_close(Storage* s);

/* Binary snapshot backend. `dir` is created if missing; the snapshot is
 * stored as <dir>/hospital.hsd. */
Storage* storage_file_open(const char* dir);

/* SQLite backend (Phase 5). Stores everything in one database file. */
Storage* storage_sqlite_open(const char* db_path);

#endif /* STORAGE_H */
