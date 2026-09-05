#ifndef VISIT_H
#define VISIT_H

/*
 * visit.h - Admission/discharge history entries (Phase 2).
 *
 * A visit opens when a patient is admitted (admit_patient) and closes on
 * discharge (discharge_patient). discharged_at == 0 means still admitted.
 */

#include <time.h>
#include "common.h"

typedef struct {
    int id;
    int patient_id;
    time_t admitted_at;
    time_t discharged_at; /* 0 = still admitted */
    char reason[HS_NOTES_LEN];
} Visit;

Visit* create_visit(int id, int patient_id, time_t admitted_at,
                    const char* reason);
void free_visit(Visit* visit);
void print_visit(const Visit* visit);

#endif /* VISIT_H */
