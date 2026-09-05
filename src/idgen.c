#include <stddef.h>

#include "idgen.h"

void idgen_init(IdRegistry* reg) {
    if (reg == NULL) return;
    reg->next_patient = 1;
    reg->next_doctor = 1;
    reg->next_appointment = 1;
    reg->next_visit = 1;
    reg->next_record = 1;
    reg->next_prescription = 1;
    reg->next_lab = 1;
}

void idgen_seed(int* next_id, int seen_id) {
    if (next_id == NULL || seen_id < 1) return;
    if (seen_id >= *next_id) *next_id = seen_id + 1;
}

int idgen_next(int* next_id) {
    if (next_id == NULL) return 0;
    if (*next_id < 1) *next_id = 1;
    return (*next_id)++;
}
