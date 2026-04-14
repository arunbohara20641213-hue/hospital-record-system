#ifndef DOCTOR_H
#define DOCTOR_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_DOCTOR_NAME_LENGTH 100
#define MAX_SPECIALIZATION_LENGTH 50
#define MAX_QUALIFICATION_LENGTH 100
#define MAX_PHONE_LENGTH 20
#define MAX_EMAIL_LENGTH 100

typedef enum {
    AVAILABLE,
    BUSY,
    ON_LEAVE
} DoctorStatus;

typedef struct {
    int id;
    char name[MAX_DOCTOR_NAME_LENGTH];
    char specialization[MAX_SPECIALIZATION_LENGTH];
    char qualification[MAX_QUALIFICATION_LENGTH];
    char phone[MAX_PHONE_LENGTH];
    char email[MAX_EMAIL_LENGTH];
    int experience_years;
    DoctorStatus status;
    int patients_assigned;
} Doctor;

// Function declarations
Doctor* create_doctor(int id, const char* name, const char* specialization,
                      const char* qualification, const char* phone,
                      const char* email, int experience_years);

void free_doctor(Doctor* doctor);
void print_doctor(const Doctor* doctor);
int assign_patient_to_doctor(Doctor* doctor);
int remove_patient_from_doctor(Doctor* doctor);
int update_doctor_status(Doctor* doctor, DoctorStatus new_status);

#endif // DOCTOR_H