#include "../include/patient.h"

Patient* create_patient(int id, const char* name, int age, const char* gender,
                        const char* address, const char* phone, const char* email,
                        const char* blood_group, const char* medical_history) {
    
    Patient* patient = (Patient*)malloc(sizeof(Patient));
    if (patient == NULL) {
        return NULL;
    }
    
    patient->id = id;
    strncpy(patient->name, name, MAX_NAME_LENGTH - 1);
    patient->name[MAX_NAME_LENGTH - 1] = '\0';
    
    patient->age = age;
    strncpy(patient->gender, gender, 9);
    patient->gender[9] = '\0';
    
    strncpy(patient->address, address, MAX_ADDRESS_LENGTH - 1);
    patient->address[MAX_ADDRESS_LENGTH - 1] = '\0';
    
    strncpy(patient->phone, phone, MAX_PHONE_LENGTH - 1);
    patient->phone[MAX_PHONE_LENGTH - 1] = '\0';
    
    strncpy(patient->email, email, MAX_EMAIL_LENGTH - 1);
    patient->email[MAX_EMAIL_LENGTH - 1] = '\0';
    
    strncpy(patient->blood_group, blood_group, 4);
    patient->blood_group[4] = '\0';
    
    strncpy(patient->medical_history, medical_history, MAX_MEDICAL_HISTORY_LENGTH - 1);
    patient->medical_history[MAX_MEDICAL_HISTORY_LENGTH - 1] = '\0';
    
    patient->status = ACTIVE;
    patient->admission_date = time(NULL);
    patient->discharge_date = 0;
    
    return patient;
}

void free_patient(Patient* patient) {
    if (patient != NULL) {
        free(patient);
    }
}

void print_patient(const Patient* patient) {
    if (patient == NULL) {
        printf("No patient data available.\n");
        return;
    }
    
    printf("========================================\n");
    printf("Patient ID: %d\n", patient->id);
    printf("Name: %s\n", patient->name);
    printf("Age: %d\n", patient->age);
    printf("Gender: %s\n", patient->gender);
    printf("Address: %s\n", patient->address);
    printf("Phone: %s\n", patient->phone);
    printf("Email: %s\n", patient->email);
    printf("Blood Group: %s\n", patient->blood_group);
    printf("Medical History: %s\n", patient->medical_history);
    
    const char* status_str;
    switch (patient->status) {
        case ACTIVE: status_str = "Active"; break;
        case DISCHARGED: status_str = "Discharged"; break;
        case CRITICAL: status_str = "Critical"; break;
        default: status_str = "Unknown"; break;
    }
    printf("Status: %s\n", status_str);
    
    printf("Admission Date: %s", ctime(&patient->admission_date));
    if (patient->discharge_date != 0) {
        printf("Discharge Date: %s", ctime(&patient->discharge_date));
    }
    printf("========================================\n");
}

int save_patient_to_file(const Patient* patient, const char* filename) {
    if (patient == NULL || filename == NULL) {
        return -1;
    }
    
    FILE* file = fopen(filename, "wb");
    if (file == NULL) {
        return -1;
    }
    
    fwrite(patient, sizeof(Patient), 1, file);
    fclose(file);
    
    return 0;
}

Patient* load_patient_from_file(const char* filename, int patient_id) {
    if (filename == NULL) {
        return NULL;
    }
    
    FILE* file = fopen(filename, "rb");
    if (file == NULL) {
        return NULL;
    }
    
    Patient* patient = (Patient*)malloc(sizeof(Patient));
    if (patient == NULL) {
        fclose(file);
        return NULL;
    }
    
    if (fread(patient, sizeof(Patient), 1, file) != 1) {
        free(patient);
        fclose(file);
        return NULL;
    }
    
    fclose(file);
    
    if (patient->id != patient_id) {
        free(patient);
        return NULL;
    }
    
    return patient;
}

int update_patient_status(Patient* patient, PatientStatus new_status) {
    if (patient == NULL) {
        return -1;
    }
    
    patient->status = new_status;
    
    if (new_status == DISCHARGED) {
        patient->discharge_date = time(NULL);
    }
    
    return 0;
}
