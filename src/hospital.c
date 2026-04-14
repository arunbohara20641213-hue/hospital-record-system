#include "../include/hospital.h"

Hospital* create_hospital(const char* name, const char* address, const char* phone) {
    Hospital* hospital = (Hospital*)malloc(sizeof(Hospital));
    if (hospital == NULL) {
        return NULL;
    }
    
    strncpy(hospital->name, name, HOSPITAL_NAME_LENGTH - 1);
    hospital->name[HOSPITAL_NAME_LENGTH - 1] = '\0';
    
    strncpy(hospital->address, address, MAX_ADDRESS_LENGTH - 1);
    hospital->address[MAX_ADDRESS_LENGTH - 1] = '\0';
    
    strncpy(hospital->phone, phone, MAX_PHONE_LENGTH - 1);
    hospital->phone[MAX_PHONE_LENGTH - 1] = '\0';
    
    for (int i = 0; i < MAX_PATIENTS; i++) {
        hospital->patients[i] = NULL;
    }
    hospital->patient_count = 0;
    
    for (int i = 0; i < MAX_DOCTORS; i++) {
        hospital->doctors[i] = NULL;
    }
    hospital->doctor_count = 0;
    
    for (int i = 0; i < MAX_APPOINTMENTS; i++) {
        hospital->appointments[i] = NULL;
    }
    hospital->appointment_count = 0;
    
    return hospital;
}

void free_hospital(Hospital* hospital) {
    if (hospital == NULL) {
        return;
    }
    
    // Free all patients
    for (int i = 0; i < hospital->patient_count; i++) {
        if (hospital->patients[i] != NULL) {
            free_patient(hospital->patients[i]);
        }
    }
    
    // Free all doctors
    for (int i = 0; i < hospital->doctor_count; i++) {
        if (hospital->doctors[i] != NULL) {
            free_doctor(hospital->doctors[i]);
        }
    }
    
    // Free all appointments
    for (int i = 0; i < hospital->appointment_count; i++) {
        if (hospital->appointments[i] != NULL) {
            free_appointment(hospital->appointments[i]);
        }
    }
    
    free(hospital);
}

int add_patient(Hospital* hospital, Patient* patient) {
    if (hospital == NULL || patient == NULL) {
        return -1;
    }
    
    if (hospital->patient_count >= MAX_PATIENTS) {
        printf("Cannot add patient: Maximum capacity reached.\n");
        return -1;
    }
    
    // Check if patient ID already exists
    for (int i = 0; i < hospital->patient_count; i++) {
        if (hospital->patients[i]->id == patient->id) {
            printf("Cannot add patient: Patient ID %d already exists.\n", patient->id);
            return -1;
        }
    }
    
    hospital->patients[hospital->patient_count] = patient;
    hospital->patient_count++;
    
    return 0;
}

Patient* get_patient(Hospital* hospital, int patient_id) {
    if (hospital == NULL) {
        return NULL;
    }
    
    for (int i = 0; i < hospital->patient_count; i++) {
        if (hospital->patients[i]->id == patient_id) {
            return hospital->patients[i];
        }
    }
    
    return NULL;
}

int remove_patient(Hospital* hospital, int patient_id) {
    if (hospital == NULL) {
        return -1;
    }
    
    for (int i = 0; i < hospital->patient_count; i++) {
        if (hospital->patients[i]->id == patient_id) {
            free_patient(hospital->patients[i]);
            
            // Shift remaining patients
            for (int j = i; j < hospital->patient_count - 1; j++) {
                hospital->patients[j] = hospital->patients[j + 1];
            }
            hospital->patients[hospital->patient_count - 1] = NULL;
            hospital->patient_count--;
            
            return 0;
        }
    }
    
    return -1;
}

void list_all_patients(const Hospital* hospital) {
    if (hospital == NULL) {
        printf("No hospital data available.\n");
        return;
    }
    
    printf("\n=== PATIENT LIST ===\n");
    printf("Total Patients: %d\n\n", hospital->patient_count);
    
    for (int i = 0; i < hospital->patient_count; i++) {
        print_patient(hospital->patients[i]);
    }
}

int add_doctor(Hospital* hospital, Doctor* doctor) {
    if (hospital == NULL || doctor == NULL) {
        return -1;
    }
    
    if (hospital->doctor_count >= MAX_DOCTORS) {
        printf("Cannot add doctor: Maximum capacity reached.\n");
        return -1;
    }
    
    // Check if doctor ID already exists
    for (int i = 0; i < hospital->doctor_count; i++) {
        if (hospital->doctors[i]->id == doctor->id) {
            printf("Cannot add doctor: Doctor ID %d already exists.\n", doctor->id);
            return -1;
        }
    }
    
    hospital->doctors[hospital->doctor_count] = doctor;
    hospital->doctor_count++;
    
    return 0;
}

Doctor* get_doctor(Hospital* hospital, int doctor_id) {
    if (hospital == NULL) {
        return NULL;
    }
    
    for (int i = 0; i < hospital->doctor_count; i++) {
        if (hospital->doctors[i]->id == doctor_id) {
            return hospital->doctors[i];
        }
    }
    
    return NULL;
}

int remove_doctor(Hospital* hospital, int doctor_id) {
    if (hospital == NULL) {
        return -1;
    }
    
    for (int i = 0; i < hospital->doctor_count; i++) {
        if (hospital->doctors[i]->id == doctor_id) {
            free_doctor(hospital->doctors[i]);
            
            // Shift remaining doctors
            for (int j = i; j < hospital->doctor_count - 1; j++) {
                hospital->doctors[j] = hospital->doctors[j + 1];
            }
            hospital->doctors[hospital->doctor_count - 1] = NULL;
            hospital->doctor_count--;
            
            return 0;
        }
    }
    
    return -1;
}

void list_all_doctors(const Hospital* hospital) {
    if (hospital == NULL) {
        printf("No hospital data available.\n");
        return;
    }
    
    printf("\n=== DOCTOR LIST ===\n");
    printf("Total Doctors: %d\n\n", hospital->doctor_count);
    
    for (int i = 0; i < hospital->doctor_count; i++) {
        print_doctor(hospital->doctors[i]);
    }
}

int schedule_appointment(Hospital* hospital, Appointment* appointment) {
    if (hospital == NULL || appointment == NULL) {
        return -1;
    }
    
    if (hospital->appointment_count >= MAX_APPOINTMENTS) {
        printf("Cannot schedule appointment: Maximum capacity reached.\n");
        return -1;
    }
    
    // Verify patient exists
    if (get_patient(hospital, appointment->patient_id) == NULL) {
        printf("Cannot schedule appointment: Patient ID %d not found.\n", 
               appointment->patient_id);
        return -1;
    }
    
    // Verify doctor exists
    Doctor* doctor = get_doctor(hospital, appointment->doctor_id);
    if (doctor == NULL) {
        printf("Cannot schedule appointment: Doctor ID %d not found.\n", 
               appointment->doctor_id);
        return -1;
    }
    
    hospital->appointments[hospital->appointment_count] = appointment;
    hospital->appointment_count++;
    
    // Assign patient to doctor
    assign_patient_to_doctor(doctor);
    
    return 0;
}

Appointment* get_appointment(Hospital* hospital, int appointment_id) {
    if (hospital == NULL) {
        return NULL;
    }
    
    for (int i = 0; i < hospital->appointment_count; i++) {
        if (hospital->appointments[i]->id == appointment_id) {
            return hospital->appointments[i];
        }
    }
    
    return NULL;
}

void list_appointments_by_patient(const Hospital* hospital, int patient_id) {
    if (hospital == NULL) {
        return;
    }
    
    printf("\n=== APPOINTMENTS FOR PATIENT %d ===\n", patient_id);
    
    int found = 0;
    for (int i = 0; i < hospital->appointment_count; i++) {
        if (hospital->appointments[i]->patient_id == patient_id) {
            print_appointment(hospital->appointments[i]);
            found++;
        }
    }
    
    if (found == 0) {
        printf("No appointments found for patient %d.\n", patient_id);
    }
}

void list_appointments_by_doctor(const Hospital* hospital, int doctor_id) {
    if (hospital == NULL) {
        return;
    }
    
    printf("\n=== APPOINTMENTS FOR DOCTOR %d ===\n", doctor_id);
    
    int found = 0;
    for (int i = 0; i < hospital->appointment_count; i++) {
        if (hospital->appointments[i]->doctor_id == doctor_id) {
            print_appointment(hospital->appointments[i]);
            found++;
        }
    }
    
    if (found == 0) {
        printf("No appointments found for doctor %d.\n", doctor_id);
    }
}

Patient* search_patient_by_name(const Hospital* hospital, const char* name) {
    if (hospital == NULL || name == NULL) {
        return NULL;
    }
    
    for (int i = 0; i < hospital->patient_count; i++) {
        if (strcasecmp(hospital->patients[i]->name, name) == 0) {
            return hospital->patients[i];
        }
    }
    
    return NULL;
}

Doctor* search_doctor_by_specialization(const Hospital* hospital, const char* specialization) {
    if (hospital == NULL || specialization == NULL) {
        return NULL;
    }
    
    for (int i = 0; i < hospital->doctor_count; i++) {
        if (strcasecmp(hospital->doctors[i]->specialization, specialization) == 0) {
            return hospital->doctors[i];
        }
    }
    
    return NULL;
}

int save_hospital_data(const Hospital* hospital, const char* data_dir) {
    if (hospital == NULL || data_dir == NULL) {
        return -1;
    }
    
    char filename[300];
    
    // Save patients
    snprintf(filename, sizeof(filename), "%s/patients.dat", data_dir);
    FILE* patient_file = fopen(filename, "wb");
    if (patient_file != NULL) {
        fwrite(&hospital->patient_count, sizeof(int), 1, patient_file);
        for (int i = 0; i < hospital->patient_count; i++) {
            fwrite(hospital->patients[i], sizeof(Patient), 1, patient_file);
        }
        fclose(patient_file);
    }
    
    // Save doctors
    snprintf(filename, sizeof(filename), "%s/doctors.dat", data_dir);
    FILE* doctor_file = fopen(filename, "wb");
    if (doctor_file != NULL) {
        fwrite(&hospital->doctor_count, sizeof(int), 1, doctor_file);
        for (int i = 0; i < hospital->doctor_count; i++) {
            fwrite(hospital->doctors[i], sizeof(Doctor), 1, doctor_file);
        }
        fclose(doctor_file);
    }
    
    // Save appointments
    snprintf(filename, sizeof(filename), "%s/appointments.dat", data_dir);
    FILE* appointment_file = fopen(filename, "wb");
    if (appointment_file != NULL) {
        fwrite(&hospital->appointment_count, sizeof(int), 1, appointment_file);
        for (int i = 0; i < hospital->appointment_count; i++) {
            fwrite(hospital->appointments[i], sizeof(Appointment), 1, appointment_file);
        }
        fclose(appointment_file);
    }
    
    return 0;
}

int load_hospital_data(Hospital* hospital, const char* data_dir) {
    if (hospital == NULL || data_dir == NULL) {
        return -1;
    }
    
    char filename[300];
    
    // Load patients
    snprintf(filename, sizeof(filename), "%s/patients.dat", data_dir);
    FILE* patient_file = fopen(filename, "rb");
    if (patient_file != NULL) {
        fread(&hospital->patient_count, sizeof(int), 1, patient_file);
        for (int i = 0; i < hospital->patient_count; i++) {
            hospital->patients[i] = (Patient*)malloc(sizeof(Patient));
            if (hospital->patients[i] != NULL) {
                fread(hospital->patients[i], sizeof(Patient), 1, patient_file);
            }
        }
        fclose(patient_file);
    }
    
    // Load doctors
    snprintf(filename, sizeof(filename), "%s/doctors.dat", data_dir);
    FILE* doctor_file = fopen(filename, "rb");
    if (doctor_file != NULL) {
        fread(&hospital->doctor_count, sizeof(int), 1, doctor_file);
        for (int i = 0; i < hospital->doctor_count; i++) {
            hospital->doctors[i] = (Doctor*)malloc(sizeof(Doctor));
            if (hospital->doctors[i] != NULL) {
                fread(hospital->doctors[i], sizeof(Doctor), 1, doctor_file);
            }
        }
        fclose(doctor_file);
    }
    
    // Load appointments
    snprintf(filename, sizeof(filename), "%s/appointments.dat", data_dir);
    FILE* appointment_file = fopen(filename, "rb");
    if (appointment_file != NULL) {
        fread(&hospital->appointment_count, sizeof(int), 1, appointment_file);
        for (int i = 0; i < hospital->appointment_count; i++) {
            hospital->appointments[i] = (Appointment*)malloc(sizeof(Appointment));
            if (hospital->appointments[i] != NULL) {
                fread(hospital->appointments[i], sizeof(Appointment), 1, appointment_file);
            }
        }
        fclose(appointment_file);
    }
    
    return 0;
}
