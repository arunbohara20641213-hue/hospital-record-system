#ifndef LAB_TEST_H
#define LAB_TEST_H

/*
 * lab_test.h - Laboratory test requests and results (Phase 4).
 *
 * Lifecycle: REQUESTED -> COMPLETED (with result text) or CANCELLED.
 */

#include <time.h>
#include "common.h"

typedef enum {
    LAB_REQUESTED = 0,
    LAB_COMPLETED = 1,
    LAB_CANCELLED = 2
} LabStatus;

typedef struct {
    int id;
    int patient_id;
    int doctor_id;
    int appointment_id; /* 0 = not linked */
    char test_name[HS_MED_LEN];
    char result[HS_NOTES_LEN];
    LabStatus status;
    time_t requested_at;
    time_t completed_at; /* 0 unless completed */
} LabTest;

LabTest* create_lab_test(int id, int patient_id, int doctor_id,
                         int appointment_id, const char* test_name,
                         time_t requested_at);
void free_lab_test(LabTest* lab);
void print_lab_test(const LabTest* lab);

const char* lab_status_str(LabStatus status);

/* Transition to COMPLETED (records result + completed_at) or CANCELLED. */
int update_lab_status(LabTest* lab, LabStatus new_status, const char* result);

#endif /* LAB_TEST_H */
