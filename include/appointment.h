#ifndef APPOINTMENT_H
#define APPOINTMENT_H

/*
 * appointment.h - Appointment record with a full status lifecycle.
 *
 * The old `int completed` flag is replaced by a status enum supporting
 * Scheduled / Completed / Cancelled / No-show, plus created/updated
 * timestamps, a duration, and a cancel reason.
 */

#include <time.h>
#include <stddef.h>
#include "common.h"

typedef enum {
    APPT_SCHEDULED = 0,
    APPT_COMPLETED = 1,
    APPT_CANCELLED = 2,
    APPT_NO_SHOW = 3
} AppointmentStatus;

typedef struct {
    int id;
    int patient_id;
    int doctor_id;
    time_t scheduled_at;
    int duration_minutes;
    char notes[HS_NOTES_LEN];
    char cancel_reason[HS_NOTES_LEN]; /* empty unless cancelled */
    AppointmentStatus status;
    time_t created_at;
    time_t updated_at;
} Appointment;

Appointment* create_appointment(int id, int patient_id, int doctor_id,
                                time_t scheduled_at, int duration_minutes,
                                const char* notes);

void free_appointment(Appointment* appointment);
void print_appointment(const Appointment* appointment);

const char* appointment_status_str(AppointmentStatus status);

/* True when [scheduled_at, scheduled_at+duration) overlaps
 * [when, when+duration). Used for double-booking checks. */
int appointment_overlaps(const Appointment* a, time_t when, int duration);

void appointment_set_updated(Appointment* appointment);

#endif /* APPOINTMENT_H */
