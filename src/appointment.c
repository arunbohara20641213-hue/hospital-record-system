#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "appointment.h"
#include "util.h"
#include "ui.h"
#include "datetime.h"

#define DEFAULT_DURATION_MIN 30

Appointment* create_appointment(int id, int patient_id, int doctor_id,
                                time_t scheduled_at, int duration_minutes,
                                const char* notes) {
    Appointment* a = (Appointment*)malloc(sizeof(Appointment));
    if (a == NULL) return NULL;
    memset(a, 0, sizeof *a);

    a->id = id;
    a->patient_id = patient_id;
    a->doctor_id = doctor_id;
    a->scheduled_at = scheduled_at;
    a->duration_minutes = duration_minutes > 0 ? duration_minutes
                                               : DEFAULT_DURATION_MIN;
    util_safe_copy(a->notes, sizeof a->notes, notes);
    a->status = APPT_SCHEDULED;
    a->created_at = time(NULL);
    a->updated_at = a->created_at;
    return a;
}

void free_appointment(Appointment* appointment) {
    free(appointment);
}

const char* appointment_status_str(AppointmentStatus status) {
    switch (status) {
        case APPT_SCHEDULED: return "Scheduled";
        case APPT_COMPLETED: return "Completed";
        case APPT_CANCELLED: return "Cancelled";
        case APPT_NO_SHOW:   return "No-show";
    }
    return "Unknown";
}

int appointment_overlaps(const Appointment* a, time_t when, int duration) {
    time_t a_end, b_end;
    if (a == NULL || duration <= 0) return 0;
    a_end = a->scheduled_at + (time_t)a->duration_minutes * 60;
    b_end = when + (time_t)duration * 60;
    return (a->scheduled_at < b_end) && (when < a_end);
}

void appointment_set_updated(Appointment* appointment) {
    if (appointment != NULL) appointment->updated_at = time(NULL);
}

void print_appointment(const Appointment* a) {
    char when[32], created[32];
    if (a == NULL) {
        ui_error("No appointment data available.");
        return;
    }
    dt_format_time_t(a->scheduled_at, when, sizeof when);
    dt_format_time_t(a->created_at, created, sizeof created);
    ui_line();
    printf("Appointment ID:  %d\n", a->id);
    printf("Patient ID:      %d\n", a->patient_id);
    printf("Doctor ID:       %d\n", a->doctor_id);
    printf("Date/Time:       %s (%d min)\n", when, a->duration_minutes);
    printf("Notes:           %s\n", a->notes[0] ? a->notes : "-");
    printf("Status:          %s\n", appointment_status_str(a->status));
    if (a->status == APPT_CANCELLED && a->cancel_reason[0] != '\0') {
        printf("Cancel reason:   %s\n", a->cancel_reason);
    }
    printf("Created:         %s\n", created);
    ui_line();
}
