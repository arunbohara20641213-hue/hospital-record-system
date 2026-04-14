# Hospital Record System - API Documentation

## Overview

This document describes the public API functions available in the Hospital Record System.

## Data Structures

### Patient
```c
typedef struct {
    int id;
    char name[MAX_NAME_LENGTH];
    int age;
    char gender[10];
    char address[MAX_ADDRESS_LENGTH];
    char phone[MAX_PHONE_LENGTH];
    char email[MAX_EMAIL_LENGTH];
    char blood_group[5];
    char medical_history[MAX_MEDICAL_HISTORY_LENGTH];
    PatientStatus status;  // ACTIVE, DISCHARGED, CRITICAL
    time_t admission_date;
    time_t discharge_date;
} Patient;
```

### Doctor
```c
typedef struct {
    int id;
    char name[MAX_DOCTOR_NAME_LENGTH];
    char specialization[MAX_SPECIALIZATION_LENGTH];
    char qualification[MAX_QUALIFICATION_LENGTH];
    char phone[MAX_PHONE_LENGTH];
    char email[MAX_EMAIL_LENGTH];
    int experience_years;
    DoctorStatus status;  // AVAILABLE, BUSY, ON_LEAVE
    int patients_assigned;
} Doctor;
```

### Appointment
```c
typedef struct {
    int id;
    int patient_id;
    int doctor_id;
    time_t appointment_date;
    char notes[MAX_APPOINTMENT_NOTES_LENGTH];
    int completed;  // 0 = pending, 1 = completed
} Appointment;
```

### Hospital
```c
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
```

## Patient Module (patient.h)

### create_patient()
```c
Patient* create_patient(int id, const char* name, int age, const char* gender,
                        const char* address, const char* phone, const char* email,
                        const char* blood_group, const char* medical_history);
```
**Description:** Creates a new patient record  
**Returns:** Pointer to Patient struct, or NULL on failure  
**Parameters:**
- `id`: Unique patient identifier
- `name`: Patient's full name
- `age`: Patient's age
- `gender`: Patient's gender
- `address`: Full address
- `phone`: Contact phone number
- `email`: Email address
- `blood_group`: Blood type (e.g., "O+", "A-")
- `medical_history`: Medical history notes

### free_patient()
```c
void free_patient(Patient* patient);
```
**Description:** Frees memory allocated for a patient record

### print_patient()
```c
void print_patient(const Patient* patient);
```
**Description:** Displays patient information to stdout

### save_patient_to_file()
```c
int save_patient_to_file(const Patient* patient, const char* filename);
```
**Description:** Saves patient data to a binary file  
**Returns:** 0 on success, -1 on failure

### load_patient_from_file()
```c
Patient* load_patient_from_file(const char* filename, int patient_id);
```
**Description:** Loads patient data from a binary file  
**Returns:** Pointer to Patient struct, or NULL on failure

### update_patient_status()
```c
int update_patient_status(Patient* patient, PatientStatus new_status);
```
**Description:** Updates patient status and sets discharge date if discharged  
**Returns:** 0 on success, -1 on failure

## Doctor Module (doctor.h)

### create_doctor()
```c
Doctor* create_doctor(int id, const char* name, const char* specialization,
                      const char* qualification, const char* phone,
                      const char* email, int experience_years);
```
**Description:** Creates a new doctor record  
**Returns:** Pointer to Doctor struct, or NULL on failure

### free_doctor()
```c
void free_doctor(Doctor* doctor);
```
**Description:** Frees memory allocated for a doctor record

### print_doctor()
```c
void print_doctor(const Doctor* doctor);
```
**Description:** Displays doctor information to stdout

### assign_patient_to_doctor()
```c
int assign_patient_to_doctor(Doctor* doctor);
```
**Description:** Increments patient count and updates status if busy  
**Returns:** 0 on success, -1 on failure

### remove_patient_from_doctor()
```c
int remove_patient_from_doctor(Doctor* doctor);
```
**Description:** Decrements patient count and updates status if available  
**Returns:** 0 on success, -1 on failure

### update_doctor_status()
```c
int update_doctor_status(Doctor* doctor, DoctorStatus new_status);
```
**Description:** Updates doctor status  
**Returns:** 0 on success, -1 on failure

## Appointment Module (appointment.h)

### create_appointment()
```c
Appointment* create_appointment(int id, int patient_id, int doctor_id, 
                                time_t appointment_date, const char* notes);
```
**Description:** Creates a new appointment record  
**Returns:** Pointer to Appointment struct, or NULL on failure

### free_appointment()
```c
void free_appointment(Appointment* appointment);
```
**Description:** Frees memory allocated for an appointment record

### print_appointment()
```c
void print_appointment(const Appointment* appointment);
```
**Description:** Displays appointment information to stdout

### complete_appointment()
```c
int complete_appointment(Appointment* appointment);
```
**Description:** Marks appointment as completed  
**Returns:** 0 on success, -1 on failure

## Hospital Module (hospital.h)

### create_hospital()
```c
Hospital* create_hospital(const char* name, const char* address, const char* phone);
```
**Description:** Creates and initializes a new hospital instance  
**Returns:** Pointer to Hospital struct, or NULL on failure

### free_hospital()
```c
void free_hospital(Hospital* hospital);
```
**Description:** Frees all memory associated with hospital and its records

### add_patient()
```c
int add_patient(Hospital* hospital, Patient* patient);
```
**Description:** Adds a patient to the hospital  
**Returns:** 0 on success, -1 on failure (duplicate ID or capacity reached)

### get_patient()
```c
Patient* get_patient(Hospital* hospital, int patient_id);
```
**Description:** Retrieves a patient by ID  
**Returns:** Pointer to Patient struct, or NULL if not found

### remove_patient()
```c
int remove_patient(Hospital* hospital, int patient_id);
```
**Description:** Removes a patient from the hospital  
**Returns:** 0 on success, -1 if not found

### list_all_patients()
```c
void list_all_patients(const Hospital* hospital);
```
**Description:** Displays all patients in the hospital

### add_doctor()
```c
int add_doctor(Hospital* hospital, Doctor* doctor);
```
**Description:** Adds a doctor to the hospital  
**Returns:** 0 on success, -1 on failure

### get_doctor()
```c
Doctor* get_doctor(Hospital* hospital, int doctor_id);
```
**Description:** Retrieves a doctor by ID  
**Returns:** Pointer to Doctor struct, or NULL if not found

### remove_doctor()
```c
int remove_doctor(Hospital* hospital, int doctor_id);
```
**Description:** Removes a doctor from the hospital  
**Returns:** 0 on success, -1 if not found

### list_all_doctors()
```c
void list_all_doctors(const Hospital* hospital);
```
**Description:** Displays all doctors in the hospital

### schedule_appointment()
```c
int schedule_appointment(Hospital* hospital, Appointment* appointment);
```
**Description:** Schedules a new appointment  
**Returns:** 0 on success, -1 on failure

### get_appointment()
```c
Appointment* get_appointment(Hospital* hospital, int appointment_id);
```
**Description:** Retrieves an appointment by ID  
**Returns:** Pointer to Appointment struct, or NULL if not found

### list_appointments_by_patient()
```c
void list_appointments_by_patient(const Hospital* hospital, int patient_id);
```
**Description:** Displays all appointments for a specific patient

### list_appointments_by_doctor()
```c
void list_appointments_by_doctor(const Hospital* hospital, int doctor_id);
```
**Description:** Displays all appointments for a specific doctor

### search_patient_by_name()
```c
Patient* search_patient_by_name(const Hospital* hospital, const char* name);
```
**Description:** Searches for a patient by name (case-insensitive)  
**Returns:** Pointer to Patient struct, or NULL if not found

### search_doctor_by_specialization()
```c
Doctor* search_doctor_by_specialization(const Hospital* hospital, const char* specialization);
```
**Description:** Searches for a doctor by specialization (case-insensitive)  
**Returns:** Pointer to Doctor struct, or NULL if not found

### save_hospital_data()
```c
int save_hospital_data(const Hospital* hospital, const char* data_dir);
```
**Description:** Saves all hospital data to binary files  
**Returns:** 0 on success, -1 on failure

### load_hospital_data()
```c
int load_hospital_data(Hospital* hospital, const char* data_dir);
```
**Description:** Loads all hospital data from binary files  
**Returns:** 0 on success, -1 on failure

## Constants

```c
#define MAX_PATIENTS 1000
#define MAX_DOCTORS 100
#define MAX_APPOINTMENTS 5000
#define MAX_NAME_LENGTH 100
#define MAX_ADDRESS_LENGTH 200
#define MAX_PHONE_LENGTH 20
#define MAX_EMAIL_LENGTH 100
#define MAX_MEDICAL_HISTORY_LENGTH 500
#define MAX_DOCTOR_NAME_LENGTH 100
#define MAX_SPECIALIZATION_LENGTH 50
#define MAX_QUALIFICATION_LENGTH 100
#define MAX_APPOINTMENT_NOTES_LENGTH 500
#define HOSPITAL_NAME_LENGTH 100
```

## Enums

### PatientStatus
```c
typedef enum {
    ACTIVE,      // Currently admitted
    DISCHARGED,  // Released from hospital
    CRITICAL     // Critical condition
} PatientStatus;
```

### DoctorStatus
```c
typedef enum {
    AVAILABLE,   // Available for appointments
    BUSY,        // Currently busy (5+ patients)
    ON_LEAVE     // On leave/unavailable
} DoctorStatus;
```

## Error Handling

All functions return appropriate error codes:
- **0**: Success
- **-1**: Failure (check context for specific reason)
- **NULL**: Pointer return indicates failure

Common error scenarios:
- Memory allocation failure
- Invalid parameters (NULL pointers)
- Capacity limits reached
- Duplicate IDs
- File I/O errors
- Record not found

## Thread Safety

This library is **not thread-safe**. For multi-threaded applications, implement appropriate synchronization mechanisms.

## Memory Management

- All `create_*` functions allocate memory that must be freed
- Use corresponding `free_*` functions to prevent memory leaks
- `free_hospital()` automatically frees all contained records
- Never free records added to Hospital directly; use Hospital management functions

## Example Usage

```c
#include "include/hospital.h"

int main() {
    // Create hospital
    Hospital* hospital = create_hospital("City Hospital", 
                                          "123 Health St", 
                                          "555-0100");
    
    // Add a doctor
    Doctor* doctor = create_doctor(1, "Dr. Smith", "Cardiology",
                                    "MD, PhD", "555-0200",
                                    "smith@hospital.com", 10);
    add_doctor(hospital, doctor);
    
    // Add a patient
    Patient* patient = create_patient(1, "John Doe", 45, "Male",
                                       "456 Main St", "555-0300",
                                       "john@email.com", "O+",
                                       "Hypertension");
    add_patient(hospital, patient);
    
    // Schedule appointment
    Appointment* appt = create_appointment(1, 1, 1, time(NULL),
                                            "Regular checkup");
    schedule_appointment(hospital, appt);
    
    // Save data
    save_hospital_data(hospital, "./data");
    
    // Cleanup
    free_hospital(hospital);
    
    return 0;
}
```