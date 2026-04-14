#ifndef PATIENT_H
#define PATIENT_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_NAME_LENGTH 100
#define MAX_ADDRESS_LENGTH 200
#define MAX_PHONE_LENGTH 20
#define MAX_EMAIL_LENGTH 100
#define MAX_MEDICAL_HISTORY_LENGTH 500

typedef enum {
    ACTIVE,
    DISCHARGED,
    CRITICAL
} PatientStatus;

typedef struct {
    int id;
    char name[MAX_NAME_LENGTH];
    int age;
    char gender[10];
    char address[MAX_ADDRESS_LENGTH];
    char phone[MAX_PHONE_LENGTH];
    char email[MAX_EMAIL_LENGTH];
    char blood_group[5];
    char medical_history[MAX_MEDICAL_HISTORY_LENGTH];
    PatientStatus status;
    time_t admission_date;
    time_t discharge_date;
} Patient;

// Function declarations
Patient* create_patient(int id, const char* name, int age, const char* gender,
                        const char* address, const char* phone, const char* email,
                        const char* blood_group, const char* medical_history);

void free_patient(Patient* patient);
void print_patient(const Patient* patient);
int save_patient_to_file(const Patient* patient, const char* filename);
Patient* load_patient_from_file(const char* filename, int patient_id);
int update_patient_status(Patient* patient, PatientStatus new_status);

#endif // PATIENT_H
