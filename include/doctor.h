#ifndef DOCTOR_H
#define DOCTOR_H

/*
 * doctor.h - Doctor record with weekly working hours.
 *
 * Working hours model: a bitmask of working days (bit 0 = Monday ...
 * bit 6 = Sunday) plus a start/end time in minutes since midnight and
 * an appointment slot length in minutes. Example: Mon-Fri 08:00-17:00
 * with 30-minute slots  ->  work_days = 0x1F, start = 480, end = 1020.
 */

#include <time.h>
#include <stddef.h>
#include "common.h"

typedef enum {
    DOCTOR_AVAILABLE = 0,
    DOCTOR_BUSY = 1,
    DOCTOR_ON_LEAVE = 2,
    DOCTOR_ARCHIVED = 3
} DoctorStatus;

typedef struct {
    int id;
    char name[HS_NAME_LEN];
    char specialization[HS_SPEC_LEN];
    char qualification[HS_QUAL_LEN];
    char phone[HS_PHONE_LEN];
    char email[HS_EMAIL_LEN];
    int experience_years;
    double consultation_fee;
    unsigned work_days;     /* bit 0 = Mon ... bit 6 = Sun */
    int work_start_min;     /* minutes since midnight      */
    int work_end_min;
    int slot_minutes;
    DoctorStatus status;
    time_t created_at;
    time_t updated_at;
} Doctor;

Doctor* create_doctor(int id, const char* name, const char* specialization,
                      const char* qualification, const char* phone,
                      const char* email, int experience_years);

void free_doctor(Doctor* doctor);
void print_doctor(const Doctor* doctor);

const char* doctor_status_str(DoctorStatus status);

int update_doctor_status(Doctor* doctor, DoctorStatus new_status);

/* Weekday: 0 = Monday ... 6 = Sunday. */
int doctor_works_on_weekday(const Doctor* d, int weekday);
/* minute_of_day: 0..1439. Checks start <= minute < end. */
int doctor_works_at_minute(const Doctor* d, int minute_of_day);
/* Human-readable schedule, e.g. "Mon-Fri 08:00-17:00 (30min slots)". */
void doctor_format_schedule(const Doctor* d, char* buf, size_t cap);

void doctor_set_updated(Doctor* doctor);

#endif /* DOCTOR_H */
