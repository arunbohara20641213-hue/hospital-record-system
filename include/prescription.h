#ifndef PRESCRIPTION_H
#define PRESCRIPTION_H

/*
 * prescription.h - Prescriptions with medication items (Phase 4).
 *
 * A prescription is a header (patient, doctor, optional appointment,
 * issue date) plus a dynamic list of items: medicine, dosage, frequency,
 * duration and quantity. Items live in a growable array owned by the
 * prescription itself.
 */

#include <time.h>
#include "common.h"

typedef struct {
    char medicine[HS_MED_LEN];
    char dosage[HS_DOSAGE_LEN];   /* e.g. "500 mg"   */
    char frequency[HS_FREQ_LEN];  /* e.g. "3x/day"   */
    int duration_days;
    int quantity;
} PrescriptionItem;

typedef struct {
    int id;
    int patient_id;
    int doctor_id;
    int appointment_id; /* 0 = not linked */
    PrescriptionItem* items;
    int item_count;
    int item_capacity;
    char notes[HS_NOTES_LEN];
    time_t issued_at;
    time_t created_at;
    time_t updated_at;
} Prescription;

Prescription* create_prescription(int id, int patient_id, int doctor_id,
                                  int appointment_id, time_t issued_at,
                                  const char* notes);
void free_prescription(Prescription* presc);

/* Appends an item; copies are truncated to field limits. */
HsStatus prescription_add_item(Prescription* presc, const char* medicine,
                               const char* dosage, const char* frequency,
                               int duration_days, int quantity);

void print_prescription(const Prescription* presc);
void prescription_set_updated(Prescription* presc);

#endif /* PRESCRIPTION_H */
