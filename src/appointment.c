#include "../include/appointment.h"

Appointment* create_appointment(int id, int patient_id, int doctor_id, 
                                time_t appointment_date, const char* notes) {
    
    Appointment* appointment = (Appointment*)malloc(sizeof(Appointment));
    if (appointment == NULL) {
        return NULL;
    }
    
    appointment->id = id;
    appointment->patient_id = patient_id;
    appointment->doctor_id = doctor_id;
    appointment->appointment_date = appointment_date;
    
    strncpy(appointment->notes, notes, MAX_APPOINTMENT_NOTES_LENGTH - 1);
    appointment->notes[MAX_APPOINTMENT_NOTES_LENGTH - 1] = '\0';
    
    appointment->completed = 0;
    
    return appointment;
}

void free_appointment(Appointment* appointment) {
    if (appointment != NULL) {
        free(appointment);
    }
}

void print_appointment(const Appointment* appointment) {
    if (appointment == NULL) {
        printf("No appointment data available.\n");
        return;
    }
    
    printf("========================================\n");
    printf("Appointment ID: %d\n", appointment->id);
    printf("Patient ID: %d\n", appointment->patient_id);
    printf("Doctor ID: %d\n", appointment->doctor_id);
    printf("Date: %s", ctime(&appointment->appointment_date));
    printf("Notes: %s\n", appointment->notes);
    printf("Status: %s\n", appointment->completed ? "Completed" : "Pending");
    printf("========================================\n");
}

int complete_appointment(Appointment* appointment) {
    if (appointment == NULL) {
        return -1;
    }
    
    appointment->completed = 1;
    return 0;
}
