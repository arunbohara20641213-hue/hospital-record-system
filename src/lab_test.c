#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "lab_test.h"
#include "util.h"
#include "ui.h"
#include "datetime.h"

LabTest* create_lab_test(int id, int patient_id, int doctor_id,
                         int appointment_id, const char* test_name,
                         time_t requested_at) {
    LabTest* l = (LabTest*)malloc(sizeof(LabTest));
    if (l == NULL) return NULL;
    memset(l, 0, sizeof *l);
    l->id = id;
    l->patient_id = patient_id;
    l->doctor_id = doctor_id;
    l->appointment_id = appointment_id;
    util_safe_copy(l->test_name, sizeof l->test_name, test_name);
    l->status = LAB_REQUESTED;
    l->requested_at = requested_at;
    l->completed_at = 0;
    return l;
}

void free_lab_test(LabTest* lab) {
    free(lab);
}

const char* lab_status_str(LabStatus status) {
    switch (status) {
        case LAB_REQUESTED: return "Requested";
        case LAB_COMPLETED: return "Completed";
        case LAB_CANCELLED: return "Cancelled";
    }
    return "Unknown";
}

int update_lab_status(LabTest* lab, LabStatus new_status, const char* result) {
    if (lab == NULL) return -1;
    if (lab->status != LAB_REQUESTED) return -1; /* final state */
    if (new_status == LAB_COMPLETED) {
        lab->status = LAB_COMPLETED;
        util_safe_copy(lab->result, sizeof lab->result, result);
        lab->completed_at = time(NULL);
    } else if (new_status == LAB_CANCELLED) {
        lab->status = LAB_CANCELLED;
    } else {
        return -1;
    }
    return 0;
}

void print_lab_test(const LabTest* l) {
    char requested[32], completed[32];
    if (l == NULL) {
        ui_error("No lab test data available.");
        return;
    }
    dt_format_time_t(l->requested_at, requested, sizeof requested);
    if (l->completed_at != 0) {
        dt_format_time_t(l->completed_at, completed, sizeof completed);
    } else {
        util_safe_copy(completed, sizeof completed, "-");
    }
    ui_line();
    printf("Lab Test ID:     %d\n", l->id);
    printf("Patient ID:      %d\n", l->patient_id);
    if (l->doctor_id > 0) printf("Doctor ID:       %d\n", l->doctor_id);
    if (l->appointment_id > 0)
        printf("Appointment ID:  %d\n", l->appointment_id);
    printf("Test:            %s\n", l->test_name);
    printf("Status:          %s\n", lab_status_str(l->status));
    printf("Requested:       %s\n", requested);
    printf("Completed:       %s\n", completed);
    if (l->status == LAB_COMPLETED) {
        printf("Result:          %s\n",
               l->result[0] ? l->result : "(pending entry)");
    }
    ui_line();
}
