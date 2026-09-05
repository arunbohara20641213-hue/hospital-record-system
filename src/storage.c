/* storage.c - Dispatch helpers over the Storage vtable. */

#include "storage.h"

HsStatus storage_save(Storage* s, const Hospital* h) {
    if (s == NULL || s->vt == NULL || s->vt->save == NULL) return HS_ERR_NULL;
    return s->vt->save(s, h);
}

HsStatus storage_load(Storage* s, Hospital* h) {
    if (s == NULL || s->vt == NULL || s->vt->load == NULL) return HS_ERR_NULL;
    return s->vt->load(s, h);
}

void storage_close(Storage* s) {
    if (s == NULL || s->vt == NULL || s->vt->close == NULL) return;
    s->vt->close(s);
}
