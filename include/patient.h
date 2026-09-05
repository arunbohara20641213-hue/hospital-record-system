#ifndef PATIENT_H
#define PATIENT_H

/*
 * patient.h - Patient record.
 *
 * Phase 2 additions: allergies, emergency contact, created/updated
 * timestamps, and the PATIENT_ARCHIVED status. Patients are never
 * deleted - they are archived so their history remains queryable.
 */

#include <time.h>
#include "common.h"

typedef enum {
    PATIENT_ACTIVE = 0,
    PATIENT_DISCHARGED = 1,
    PATIENT_CRITICAL = 2,
    PATIENT_ARCHIVED = 3
} PatientStatus;

typedef struct {
    int id;
    char name[HS_NAME_LEN];
    int age;
    char gender[HS_GENDER_LEN];
    char address[HS_ADDRESS_LEN];
    char phone[HS_PHONE_LEN];
    char email[HS_EMAIL_LEN];
    char blood_group[HS_BLOOD_LEN];
    char allergies[HS_NOTES_LEN];
    char emergency_name[HS_NAME_LEN];
    char emergency_phone[HS_PHONE_LEN];
    char medical_history[HS_HISTORY_LEN];
    PatientStatus status;
    time_t created_at;
    time_t updated_at;
} Patient;

Patient* create_patient(int id, const char* name, int age, const char* gender,
                        const char* address, const char* phone,
                        const char* email, const char* blood_group,
                        const char* allergies, const char* emergency_name,
                        const char* emergency_phone,
                        const char* medical_history);

void free_patient(Patient* patient);
void print_patient(const Patient* patient);

const char* patient_status_str(PatientStatus status);

/* Update the lifecycle status. Interactions with open visits are
 * handled by the hospital service, not here. */
int update_patient_status(Patient* patient, PatientStatus new_status);

void patient_set_updated(Patient* patient);

#endif /* PATIENT_H */
