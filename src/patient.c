#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "patient.h"
#include "util.h"
#include "ui.h"
#include "datetime.h"

Patient* create_patient(int id, const char* name, int age, const char* gender,
                        const char* address, const char* phone,
                        const char* email, const char* blood_group,
                        const char* allergies, const char* emergency_name,
                        const char* emergency_phone,
                        const char* medical_history) {
    Patient* p = (Patient*)malloc(sizeof(Patient));
    if (p == NULL) return NULL;
    memset(p, 0, sizeof *p);

    p->id = id;
    util_safe_copy(p->name, sizeof p->name, name);
    p->age = age;
    util_safe_copy(p->gender, sizeof p->gender, gender);
    util_safe_copy(p->address, sizeof p->address, address);
    util_safe_copy(p->phone, sizeof p->phone, phone);
    util_safe_copy(p->email, sizeof p->email, email);
    util_safe_copy(p->blood_group, sizeof p->blood_group, blood_group);
    util_safe_copy(p->allergies, sizeof p->allergies, allergies);
    util_safe_copy(p->emergency_name, sizeof p->emergency_name,
                   emergency_name);
    util_safe_copy(p->emergency_phone, sizeof p->emergency_phone,
                   emergency_phone);
    util_safe_copy(p->medical_history, sizeof p->medical_history,
                   medical_history);

    p->status = PATIENT_ACTIVE;
    p->created_at = time(NULL);
    p->updated_at = p->created_at;
    return p;
}

void free_patient(Patient* patient) {
    free(patient);
}

const char* patient_status_str(PatientStatus status) {
    switch (status) {
        case PATIENT_ACTIVE:    return "Active";
        case PATIENT_DISCHARGED:return "Discharged";
        case PATIENT_CRITICAL:  return "Critical";
        case PATIENT_ARCHIVED:  return "Archived";
    }
    return "Unknown";
}

int update_patient_status(Patient* patient, PatientStatus new_status) {
    if (patient == NULL) return -1;
    patient->status = new_status;
    patient_set_updated(patient);
    return 0;
}

void patient_set_updated(Patient* patient) {
    if (patient != NULL) patient->updated_at = time(NULL);
}

void print_patient(const Patient* p) {
    char datebuf[32];
    if (p == NULL) {
        ui_error("No patient data available.");
        return;
    }
    ui_line();
    printf("Patient ID:      %d\n", p->id);
    printf("Name:            %s\n", p->name);
    printf("Age:             %d\n", p->age);
    printf("Gender:          %s\n", p->gender);
    printf("Address:         %s\n", p->address[0] ? p->address : "-");
    printf("Phone:           %s\n", p->phone);
    printf("Email:           %s\n", p->email[0] ? p->email : "-");
    printf("Blood Group:     %s\n", p->blood_group[0] ? p->blood_group : "-");
    printf("Allergies:       %s\n",
           p->allergies[0] ? p->allergies : "(none recorded)");
    printf("Emergency:       %s %s\n",
           p->emergency_name[0] ? p->emergency_name : "-",
           p->emergency_phone[0] ? p->emergency_phone : "");
    printf("Medical History: %s\n",
           p->medical_history[0] ? p->medical_history : "(none recorded)");
    dt_format_time_t(p->created_at, datebuf, sizeof datebuf);
    printf("Registered:      %s\n", datebuf);
    printf("Status:          %s\n", patient_status_str(p->status));
    ui_line();
}
