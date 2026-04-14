#ifndef APPOINTMENT_H
#define APPOINTMENT_H

#include "patient.h"
#include "doctor.h"
#include <time.h>

#define MAX_APPOINTMENT_NOTES_LENGTH 500

typedef struct {
    int id;
    int patient_id;
    int doctor_id;
    time_t appointment_date;
    char notes[MAX_APPOINTMENT_NOTES_LENGTH];
    int completed;
} Appointment;

// Function declarations
Appointment* create_appointment(int id, int patient_id, int doctor_id, 
                                time_t appointment_date, const char* notes);

void free_appointment(Appointment* appointment);
void print_appointment(const Appointment* appointment);
int complete_appointment(Appointment* appointment);

#endif // APPOINTMENT_H
