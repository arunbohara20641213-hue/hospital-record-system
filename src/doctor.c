#include "../include/doctor.h"

Doctor* create_doctor(int id, const char* name, const char* specialization,
                      const char* qualification, const char* phone,
                      const char* email, int experience_years) {
    
    Doctor* doctor = (Doctor*)malloc(sizeof(Doctor));
    if (doctor == NULL) {
        return NULL;
    }
    
    doctor->id = id;
    strncpy(doctor->name, name, MAX_DOCTOR_NAME_LENGTH - 1);
    doctor->name[MAX_DOCTOR_NAME_LENGTH - 1] = '\0';
    
    strncpy(doctor->specialization, specialization, MAX_SPECIALIZATION_LENGTH - 1);
    doctor->specialization[MAX_SPECIALIZATION_LENGTH - 1] = '\0';
    
    strncpy(doctor->qualification, qualification, MAX_QUALIFICATION_LENGTH - 1);
    doctor->qualification[MAX_QUALIFICATION_LENGTH - 1] = '\0';
    
    strncpy(doctor->phone, phone, MAX_PHONE_LENGTH - 1);
    doctor->phone[MAX_PHONE_LENGTH - 1] = '\0';
    
    strncpy(doctor->email, email, MAX_EMAIL_LENGTH - 1);
    doctor->email[MAX_EMAIL_LENGTH - 1] = '\0';
    
    doctor->experience_years = experience_years;
    doctor->status = AVAILABLE;
    doctor->patients_assigned = 0;
    
    return doctor;
}

void free_doctor(Doctor* doctor) {
    if (doctor != NULL) {
        free(doctor);
    }
}

void print_doctor(const Doctor* doctor) {
    if (doctor == NULL) {
        printf("No doctor data available.\n");
        return;
    }
    
    printf("========================================\n");
    printf("Doctor ID: %d\n", doctor->id);
    printf("Name: %s\n", doctor->name);
    printf("Specialization: %s\n", doctor->specialization);
    printf("Qualification: %s\n", doctor->qualification);
    printf("Phone: %s\n", doctor->phone);
    printf("Email: %s\n", doctor->email);
    printf("Experience: %d years\n", doctor->experience_years);
    printf("Patients Assigned: %d\n", doctor->patients_assigned);
    
    const char* status_str;
    switch (doctor->status) {
        case AVAILABLE: status_str = "Available"; break;
        case BUSY: status_str = "Busy"; break;
        case ON_LEAVE: status_str = "On Leave"; break;
        default: status_str = "Unknown"; break;
    }
    printf("Status: %s\n", status_str);
    printf("========================================\n");
}

int assign_patient_to_doctor(Doctor* doctor) {
    if (doctor == NULL) {
        return -1;
    }
    
    if (doctor->status == ON_LEAVE) {
        printf("Cannot assign patient: Doctor is on leave.\n");
        return -1;
    }
    
    doctor->patients_assigned++;
    
    if (doctor->patients_assigned >= 5) {
        doctor->status = BUSY;
    }
    
    return 0;
}

int remove_patient_from_doctor(Doctor* doctor) {
    if (doctor == NULL) {
        return -1;
    }
    
    if (doctor->patients_assigned > 0) {
        doctor->patients_assigned--;
    }
    
    if (doctor->patients_assigned < 5 && doctor->status == BUSY) {
        doctor->status = AVAILABLE;
    }
    
    return 0;
}

int update_doctor_status(Doctor* doctor, DoctorStatus new_status) {
    if (doctor == NULL) {
        return -1;
    }
    
    doctor->status = new_status;
    return 0;
}
