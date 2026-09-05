#ifndef MEDICAL_RECORD_H
#define MEDICAL_RECORD_H

/*
 * medical_record.h - Diagnosis records and clinical notes (Phase 4).
 *
 * Every record is linked to a patient and optionally to the appointment
 * and doctor it originated from (use 0 for "not linked").
 */

#include <time.h>
#include "common.h"

typedef struct {
    int id;
    int patient_id;
    int doctor_id;      /* 0 = not recorded */
    int appointment_id; /* 0 = not linked   */
    char diagnosis[HS_DIAGNOSIS_LEN];
    char clinical_notes[HS_NOTES_LEN];
    time_t recorded_at;
    time_t created_at;
    time_t updated_at;
} MedicalRecord;

MedicalRecord* create_medical_record(int id, int patient_id, int doctor_id,
                                     int appointment_id, const char* diagnosis,
                                     const char* clinical_notes,
                                     time_t recorded_at);
void free_medical_record(MedicalRecord* rec);
void print_medical_record(const MedicalRecord* rec);
void medical_record_set_updated(MedicalRecord* rec);

#endif /* MEDICAL_RECORD_H */
