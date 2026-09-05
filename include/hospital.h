#ifndef HOSPITAL_H
#define HOSPITAL_H

/*
 * hospital.h - Service container and business rules.
 *
 * Holds dynamic collections (no fixed 1000/100/5000 limits anymore) and
 * implements the workflows: unique IDs, searches, appointment conflict
 * detection, admissions, medical records and the patient timeline.
 *
 * Core rule: functions here NEVER print. They return HsStatus codes;
 * the UI layer renders messages.
 */

#include "common.h"
#include "idgen.h"
#include "datetime.h"
#include "vectors.h"

typedef struct Hospital {
    char name[HS_NAME_LEN];
    char address[HS_ADDRESS_LEN];
    char phone[HS_PHONE_LEN];

    vec_patient_ptr patients;
    vec_doctor_ptr doctors;
    vec_appointment_ptr appointments;
    vec_visit_ptr visits;
    vec_medrec_ptr medical_records;
    vec_presc_ptr prescriptions;
    vec_lab_ptr lab_tests;

    IdRegistry ids;
} Hospital;

Hospital* create_hospital(const char* name, const char* address,
                          const char* phone);
void free_hospital(Hospital* h);

/* Re-seed every ID counter from the highest existing record ID.
 * Called after storage_load() so newly generated IDs never collide. */
void hospital_seed_ids(Hospital* h);

/* Free every record held by the hospital but keep the container itself
 * (name/address/phone). Used by storage_load() before replacing data. */
void hospital_clear(Hospital* h);

/* ---------------- patients ---------------- */

/* Takes ownership of the patient on success; on failure the caller
 * keeps ownership (see main.c for the free-on-error pattern). */
HsStatus add_patient(Hospital* h, Patient* patient);
Patient* get_patient(const Hospital* h, int patient_id);

/* Soft delete: sets PATIENT_ARCHIVED. Returns HS_ERR_NOT_FOUND if the
 * patient does not exist, HS_OK otherwise. */
HsStatus archive_patient(Hospital* h, int patient_id);

/* Search helpers append shared pointers (not copies) to `out`.
 * The caller must vec_*_clear(out) afterwards. Matching is
 * case-insensitive; name is a substring match. */
void find_patients_by_name(const Hospital* h, const char* query,
                           vec_patient_ptr* out);
void find_patients_by_phone(const Hospital* h, const char* phone,
                            vec_patient_ptr* out);
void find_patients_by_blood(const Hospital* h, const char* blood,
                            vec_patient_ptr* out);

/* ---------------- doctors ---------------- */

HsStatus add_doctor(Hospital* h, Doctor* doctor);
Doctor* get_doctor(const Hospital* h, int doctor_id);
HsStatus archive_doctor(Hospital* h, int doctor_id);
void find_doctors_by_specialization(const Hospital* h, const char* query,
                                    vec_doctor_ptr* out);

/* ---------------- appointments ---------------- */

/* Full validation: patient/doctor must exist and not be archived, the
 * doctor must work at that time, and neither the doctor nor the patient
 * may have an overlapping scheduled appointment (HS_ERR_CONFLICT). */
HsStatus schedule_appointment(Hospital* h, Appointment* appt);

Appointment* get_appointment(const Hospital* h, int appointment_id);
/* Move a scheduled appointment; re-checks conflicts and working hours. */
HsStatus reschedule_appointment(Hospital* h, int appointment_id,
                                time_t new_when);

/* Status transitions; each stamps updated_at and validates the current
 * state (e.g. cancelling an already-completed appointment fails with
 * HS_ERR_STATE). */
HsStatus cancel_appointment(Hospital* h, int appointment_id,
                            const char* reason);
HsStatus complete_appointment(Hospital* h, int appointment_id);
HsStatus no_show_appointment(Hospital* h, int appointment_id);

/* Listing helpers append shared pointers to `out` (vec_*_clear after). */
void appointments_by_patient(const Hospital* h, int patient_id,
                             vec_appointment_ptr* out);
void appointments_by_doctor(const Hospital* h, int doctor_id,
                            vec_appointment_ptr* out);
void appointments_today(const Hospital* h, vec_appointment_ptr* out);
void appointments_by_doctor_day(const Hospital* h, int doctor_id,
                                const DateTime* day,
                                vec_appointment_ptr* out);

/* ---------------- visits (admission/discharge history) ---------------- */

/* Opens a visit and sets the patient status to ACTIVE (or keeps
 * CRITICAL if already critical). */
HsStatus admit_patient(Hospital* h, int patient_id, const char* reason);

/* Closes the most recent open visit and sets status DISCHARGED. */
HsStatus discharge_patient(Hospital* h, int patient_id);

void visits_by_patient(const Hospital* h, int patient_id,
                       vec_visit_ptr* out);

/* ---------------- medical records / prescriptions / labs ---------------- */

HsStatus add_medical_record(Hospital* h, MedicalRecord* rec);
void records_by_patient(const Hospital* h, int patient_id,
                        vec_medrec_ptr* out);

HsStatus add_prescription(Hospital* h, Prescription* presc);
void prescriptions_by_patient(const Hospital* h, int patient_id,
                              vec_presc_ptr* out);

HsStatus add_lab_test(Hospital* h, LabTest* lab);
LabTest* get_lab_test(const Hospital* h, int lab_id);
void labs_by_patient(const Hospital* h, int patient_id, vec_lab_ptr* out);

/* ---------------- patient timeline ---------------- */

typedef enum {
    TL_REGISTERED,
    TL_VISIT,
    TL_APPOINTMENT,
    TL_DIAGNOSIS,
    TL_PRESCRIPTION,
    TL_LAB
} TimelineKind;

typedef struct {
    TimelineKind kind;
    time_t when;
    int ref_id;
    char summary[HS_SUMMARY_LEN];
} TimelineEvent;

/* Chronological (ascending) merge of registration, visits,
 * appointments, diagnoses, prescriptions and lab tests for one patient.
 * Caller frees the returned array with free(). */
HsStatus build_patient_timeline(const Hospital* h, int patient_id,
                                TimelineEvent** out_events,
                                size_t* out_count);

#endif /* HOSPITAL_H */
