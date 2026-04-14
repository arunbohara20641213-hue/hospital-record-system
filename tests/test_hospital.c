#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "../include/hospital.h"

void test_create_patient() {
    printf("Testing patient creation... ");
    
    Patient* patient = create_patient(1, "John Doe", 35, "Male",
                                       "123 Main St", "555-0100",
                                       "john@example.com", "O+",
                                       "No known allergies");
    
    assert(patient != NULL);
    assert(patient->id == 1);
    assert(strcmp(patient->name, "John Doe") == 0);
    assert(patient->age == 35);
    assert(patient->status == ACTIVE);
    
    free_patient(patient);
    printf("PASSED\n");
}

void test_create_doctor() {
    printf("Testing doctor creation... ");
    
    Doctor* doctor = create_doctor(1, "Dr. Smith", "Cardiology",
                                    "MD, PhD", "555-0200",
                                    "smith@hospital.com", 10);
    
    assert(doctor != NULL);
    assert(doctor->id == 1);
    assert(strcmp(doctor->name, "Dr. Smith") == 0);
    assert(strcmp(doctor->specialization, "Cardiology") == 0);
    assert(doctor->experience_years == 10);
    assert(doctor->status == AVAILABLE);
    
    free_doctor(doctor);
    printf("PASSED\n");
}

void test_create_appointment() {
    printf("Testing appointment creation... ");
    
    Appointment* appointment = create_appointment(1, 1, 1, time(NULL),
                                                   "Regular checkup");
    
    assert(appointment != NULL);
    assert(appointment->id == 1);
    assert(appointment->patient_id == 1);
    assert(appointment->doctor_id == 1);
    assert(appointment->completed == 0);
    
    free_appointment(appointment);
    printf("PASSED\n");
}

void test_hospital_creation() {
    printf("Testing hospital creation... ");
    
    Hospital* hospital = create_hospital("Test Hospital",
                                          "123 Test St",
                                          "555-0000");
    
    assert(hospital != NULL);
    assert(strcmp(hospital->name, "Test Hospital") == 0);
    assert(hospital->patient_count == 0);
    assert(hospital->doctor_count == 0);
    assert(hospital->appointment_count == 0);
    
    free_hospital(hospital);
    printf("PASSED\n");
}

void test_add_patient_to_hospital() {
    printf("Testing add patient to hospital... ");
    
    Hospital* hospital = create_hospital("Test Hospital",
                                          "123 Test St",
                                          "555-0000");
    
    Patient* patient = create_patient(1, "Jane Doe", 28, "Female",
                                       "456 Oak Ave", "555-0150",
                                       "jane@example.com", "A+",
                                       "Diabetes Type 2");
    
    int result = add_patient(hospital, patient);
    assert(result == 0);
    assert(hospital->patient_count == 1);
    assert(get_patient(hospital, 1) == patient);
    
    free_hospital(hospital);
    printf("PASSED\n");
}

void test_add_doctor_to_hospital() {
    printf("Testing add doctor to hospital... ");
    
    Hospital* hospital = create_hospital("Test Hospital",
                                          "123 Test St",
                                          "555-0000");
    
    Doctor* doctor = create_doctor(1, "Dr. Johnson", "Neurology",
                                    "MD", "555-0250",
                                    "johnson@hospital.com", 5);
    
    int result = add_doctor(hospital, doctor);
    assert(result == 0);
    assert(hospital->doctor_count == 1);
    assert(get_doctor(hospital, 1) == doctor);
    
    free_hospital(hospital);
    printf("PASSED\n");
}

void test_schedule_appointment() {
    printf("Testing schedule appointment... ");
    
    Hospital* hospital = create_hospital("Test Hospital",
                                          "123 Test St",
                                          "555-0000");
    
    Patient* patient = create_patient(1, "Test Patient", 40, "Male",
                                       "789 Pine Rd", "555-0300",
                                       "test@example.com", "B+",
                                       "Hypertension");
    
    Doctor* doctor = create_doctor(1, "Dr. Wilson", "General Medicine",
                                    "MBBS", "555-0350",
                                    "wilson@hospital.com", 8);
    
    add_patient(hospital, patient);
    add_doctor(hospital, doctor);
    
    Appointment* appointment = create_appointment(1, 1, 1, time(NULL),
                                                   "Follow-up visit");
    
    int result = schedule_appointment(hospital, appointment);
    assert(result == 0);
    assert(hospital->appointment_count == 1);
    assert(get_appointment(hospital, 1) == appointment);
    assert(doctor->patients_assigned == 1);
    
    free_hospital(hospital);
    printf("PASSED\n");
}

void test_patient_status_update() {
    printf("Testing patient status update... ");
    
    Patient* patient = create_patient(1, "Status Test", 30, "Male",
                                       "111 Test Blvd", "555-0400",
                                       "status@example.com", "AB+",
                                       "None");
    
    assert(patient->status == ACTIVE);
    
    int result = update_patient_status(patient, DISCHARGED);
    assert(result == 0);
    assert(patient->status == DISCHARGED);
    assert(patient->discharge_date != 0);
    
    free_patient(patient);
    printf("PASSED\n");
}

void test_doctor_status_update() {
    printf("Testing doctor status update... ");
    
    Doctor* doctor = create_doctor(1, "Dr. Status", "Orthopedics",
                                    "MS Ortho", "555-0450",
                                    "status@hospital.com", 12);
    
    assert(doctor->status == AVAILABLE);
    
    int result = update_doctor_status(doctor, ON_LEAVE);
    assert(result == 0);
    assert(doctor->status == ON_LEAVE);
    
    free_doctor(doctor);
    printf("PASSED\n");
}

void test_appointment_completion() {
    printf("Testing appointment completion... ");
    
    Appointment* appointment = create_appointment(1, 1, 1, time(NULL),
                                                   "Test appointment");
    
    assert(appointment->completed == 0);
    
    int result = complete_appointment(appointment);
    assert(result == 0);
    assert(appointment->completed == 1);
    
    free_appointment(appointment);
    printf("PASSED\n");
}

void test_duplicate_patient_id() {
    printf("Testing duplicate patient ID prevention... ");
    
    Hospital* hospital = create_hospital("Test Hospital",
                                          "123 Test St",
                                          "555-0000");
    
    Patient* patient1 = create_patient(1, "Patient One", 25, "Female",
                                        "Addr 1", "555-1000",
                                        "one@example.com", "O+",
                                        "None");
    
    Patient* patient2 = create_patient(1, "Patient Two", 30, "Male",
                                        "Addr 2", "555-2000",
                                        "two@example.com", "A+",
                                        "None");
    
    add_patient(hospital, patient1);
    int result = add_patient(hospital, patient2);
    
    assert(result == -1);
    assert(hospital->patient_count == 1);
    
    free_hospital(hospital);
    printf("PASSED\n");
}

void run_all_tests() {
    printf("\n========================================\n");
    printf("Running Hospital System Tests\n");
    printf("========================================\n\n");
    
    test_create_patient();
    test_create_doctor();
    test_create_appointment();
    test_hospital_creation();
    test_add_patient_to_hospital();
    test_add_doctor_to_hospital();
    test_schedule_appointment();
    test_patient_status_update();
    test_doctor_status_update();
    test_appointment_completion();
    test_duplicate_patient_id();
    
    printf("\n========================================\n");
    printf("All tests PASSED!\n");
    printf("========================================\n");
}

int main() {
    run_all_tests();
    return 0;
}
