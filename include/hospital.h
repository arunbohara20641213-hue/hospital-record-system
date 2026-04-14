#ifndef HOSPITAL_H
#define HOSPITAL_H

#include "patient.h"
#include "doctor.h"
#include "appointment.h"

#define MAX_PATIENTS 1000
#define MAX_DOCTORS 100
#define MAX_APPOINTMENTS 5000
#define HOSPITAL_NAME_LENGTH 100

typedef struct {
    char name[HOSPITAL_NAME_LENGTH];
    char address[MAX_ADDRESS_LENGTH];
    char phone[MAX_PHONE_LENGTH];
    
    Patient* patients[MAX_PATIENTS];
    int patient_count;
    
    Doctor* doctors[MAX_DOCTORS];
    int doctor_count;
    
    Appointment* appointments[MAX_APPOINTMENTS];
    int appointment_count;
} Hospital;

// Function declarations
Hospital* create_hospital(const char* name, const char* address, const char* phone);
void free_hospital(Hospital* hospital);

// Patient management
int add_patient(Hospital* hospital, Patient* patient);
Patient* get_patient(Hospital* hospital, int patient_id);
int remove_patient(Hospital* hospital, int patient_id);
void list_all_patients(const Hospital* hospital);

// Doctor management
int add_doctor(Hospital* hospital, Doctor* doctor);
Doctor* get_doctor(Hospital* hospital, int doctor_id);
int remove_doctor(Hospital* hospital, int doctor_id);
void list_all_doctors(const Hospital* hospital);

// Appointment management
int schedule_appointment(Hospital* hospital, Appointment* appointment);
Appointment* get_appointment(Hospital* hospital, int appointment_id);
void list_appointments_by_patient(const Hospital* hospital, int patient_id);
void list_appointments_by_doctor(const Hospital* hospital, int doctor_id);

// Search functions
Patient* search_patient_by_name(const Hospital* hospital, const char* name);
Doctor* search_doctor_by_specialization(const Hospital* hospital, const char* specialization);

// Data persistence
int save_hospital_data(const Hospital* hospital, const char* data_dir);
int load_hospital_data(Hospital* hospital, const char* data_dir);

#endif // HOSPITAL_H
