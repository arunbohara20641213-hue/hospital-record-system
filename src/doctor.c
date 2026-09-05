#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "doctor.h"
#include "util.h"
#include "ui.h"
#include "datetime.h"

#define DEFAULT_WORK_DAYS 0x1Fu /* Monday..Friday */
#define DEFAULT_START_MIN 480   /* 08:00 */
#define DEFAULT_END_MIN   1020  /* 17:00 */
#define DEFAULT_SLOT_MIN  30

Doctor* create_doctor(int id, const char* name, const char* specialization,
                      const char* qualification, const char* phone,
                      const char* email, int experience_years) {
    Doctor* d = (Doctor*)malloc(sizeof(Doctor));
    if (d == NULL) return NULL;
    memset(d, 0, sizeof *d);

    d->id = id;
    util_safe_copy(d->name, sizeof d->name, name);
    util_safe_copy(d->specialization, sizeof d->specialization,
                   specialization);
    util_safe_copy(d->qualification, sizeof d->qualification, qualification);
    util_safe_copy(d->phone, sizeof d->phone, phone);
    util_safe_copy(d->email, sizeof d->email, email);
    d->experience_years = experience_years;
    d->consultation_fee = 0.0;
    d->work_days = DEFAULT_WORK_DAYS;
    d->work_start_min = DEFAULT_START_MIN;
    d->work_end_min = DEFAULT_END_MIN;
    d->slot_minutes = DEFAULT_SLOT_MIN;
    d->status = DOCTOR_AVAILABLE;
    d->created_at = time(NULL);
    d->updated_at = d->created_at;
    return d;
}

void free_doctor(Doctor* doctor) {
    free(doctor);
}

const char* doctor_status_str(DoctorStatus status) {
    switch (status) {
        case DOCTOR_AVAILABLE: return "Available";
        case DOCTOR_BUSY:      return "Busy";
        case DOCTOR_ON_LEAVE:  return "On Leave";
        case DOCTOR_ARCHIVED:  return "Archived";
    }
    return "Unknown";
}

int update_doctor_status(Doctor* doctor, DoctorStatus new_status) {
    if (doctor == NULL) return -1;
    doctor->status = new_status;
    doctor_set_updated(doctor);
    return 0;
}

int doctor_works_on_weekday(const Doctor* d, int weekday) {
    if (d == NULL || weekday < 0 || weekday > 6) return 0;
    return (d->work_days & (1u << weekday)) != 0;
}

int doctor_works_at_minute(const Doctor* d, int minute_of_day) {
    if (d == NULL) return 0;
    if (d->work_end_min <= d->work_start_min) return 0;
    return minute_of_day >= d->work_start_min &&
           minute_of_day < d->work_end_min;
}

void doctor_format_schedule(const Doctor* d, char* buf, size_t cap) {
    static const char* const names[7] = {"Mon", "Tue", "Wed", "Thu",
                                         "Fri", "Sat", "Sun"};
    char days[64];
    size_t used = 0;
    int i;
    if (buf == NULL || cap == 0) return;
    buf[0] = '\0';
    if (d == NULL) return;

    days[0] = '\0';
    for (i = 0; i < 7; i++) {
        if (d->work_days & (1u << i)) {
            int n = snprintf(days + used, sizeof days - used, "%s%s",
                             used > 0 ? "," : "", names[i]);
            if (n < 0 || (size_t)n >= sizeof days - used) break;
            used += (size_t)n;
        }
    }
    if (used == 0) {
        util_safe_copy(buf, cap, "(no working days set)");
        return;
    }
    snprintf(buf, cap, "%s %02d:%02d-%02d:%02d (%dmin slots)", days,
             d->work_start_min / 60, d->work_start_min % 60,
             d->work_end_min / 60, d->work_end_min % 60, d->slot_minutes);
}

void doctor_set_updated(Doctor* doctor) {
    if (doctor != NULL) doctor->updated_at = time(NULL);
}

void print_doctor(const Doctor* d) {
    char sched[128];
    if (d == NULL) {
        ui_error("No doctor data available.");
        return;
    }
    doctor_format_schedule(d, sched, sizeof sched);
    ui_line();
    printf("Doctor ID:       %d\n", d->id);
    printf("Name:            %s\n", d->name);
    printf("Specialization:  %s\n", d->specialization);
    printf("Qualification:   %s\n",
           d->qualification[0] ? d->qualification : "-");
    printf("Phone:           %s\n", d->phone);
    printf("Email:           %s\n", d->email[0] ? d->email : "-");
    printf("Experience:      %d years\n", d->experience_years);
    printf("Consultation fee: %.2f\n", d->consultation_fee);
    printf("Schedule:        %s\n", sched);
    printf("Status:          %s\n", doctor_status_str(d->status));
    ui_line();
}
