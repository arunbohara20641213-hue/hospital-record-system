#ifndef IDGEN_H
#define IDGEN_H

/*
 * idgen.h - Central ID generation.
 *
 * Replaces the old `static int next_id` counters inside menu functions,
 * which were never persisted: after Load Data the counters restarted at 1
 * and every add was rejected as a duplicate. Counters now live in the
 * Hospital and are re-seeded from the highest loaded ID on startup
 * (hospital_seed_ids). When the SQLite backend is active, IDs come from
 * AUTOINCREMENT and the registry mirrors the database values on load.
 */

typedef struct {
    int next_patient;
    int next_doctor;
    int next_appointment;
    int next_visit;
    int next_record;      /* medical records     */
    int next_prescription;
    int next_lab;
} IdRegistry;

void idgen_init(IdRegistry* reg);

/* If seen_id >= *next_id, advance the counter so new IDs never collide. */
void idgen_seed(int* next_id, int seen_id);

/* Return the current ID and advance the counter. Never returns <= 0. */
int idgen_next(int* next_id);

#endif /* IDGEN_H */
