#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "medical_record.h"
#include "util.h"
#include "ui.h"
#include "datetime.h"

MedicalRecord* create_medical_record(int id, int patient_id, int doctor_id,
                                     int appointment_id, const char* diagnosis,
                                     const char* clinical_notes,
                                     time_t recorded_at) {
    MedicalRecord* r = (MedicalRecord*)malloc(sizeof(MedicalRecord));
    if (r == NULL) return NULL;
    memset(r, 0, sizeof *r);
    r->id = id;
    r->patient_id = patient_id;
    r->doctor_id = doctor_id;
    r->appointment_id = appointment_id;
    util_safe_copy(r->diagnosis, sizeof r->diagnosis, diagnosis);
    util_safe_copy(r->clinical_notes, sizeof r->clinical_notes,
                   clinical_notes);
    r->recorded_at = recorded_at;
    r->created_at = time(NULL);
    r->updated_at = r->created_at;
    return r;
}

void free_medical_record(MedicalRecord* rec) {
    free(rec);
}

void medical_record_set_updated(MedicalRecord* rec) {
    if (rec != NULL) rec->updated_at = time(NULL);
}

void print_medical_record(const MedicalRecord* r) {
    char when[32];
    if (r == NULL) {
        ui_error("No medical record data available.");
        return;
    }
    dt_format_time_t(r->recorded_at, when, sizeof when);
    ui_line();
    printf("Record ID:       %d\n", r->id);
    printf("Patient ID:      %d\n", r->patient_id);
    if (r->doctor_id > 0) {
        printf("Doctor ID:       %d\n", r->doctor_id);
    } else {
        printf("Doctor ID:       (none)\n");
    }
    if (r->appointment_id > 0) {
        printf("Appointment ID:  %d\n", r->appointment_id);
    } else {
        printf("Appointment ID:  (none)\n");
    }
    printf("Date:            %s\n", when);
    printf("Diagnosis:       %s\n", r->diagnosis[0] ? r->diagnosis : "-");
    printf("Clinical notes:  %s\n",
           r->clinical_notes[0] ? r->clinical_notes : "-");
    ui_line();
}
