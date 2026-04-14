#include "../include/hospital.h"
#include <ctype.h>

#define MAX_INPUT_LENGTH 256

void clear_input_buffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

void get_string_input(char* buffer, int max_length) {
    if (fgets(buffer, max_length, stdin) != NULL) {
        buffer[strcspn(buffer, "\n")] = '\0';
    }
}

int get_int_input() {
    int value;
    while (scanf("%d", &value) != 1) {
        printf("Invalid input. Please enter a number: ");
        clear_input_buffer();
    }
    clear_input_buffer();
    return value;
}

void print_menu() {
    printf("\n========================================\n");
    printf("       HOSPITAL RECORD SYSTEM\n");
    printf("========================================\n");
    printf("1. Add Patient\n");
    printf("2. View Patient\n");
    printf("3. List All Patients\n");
    printf("4. Remove Patient\n");
    printf("5. Add Doctor\n");
    printf("6. View Doctor\n");
    printf("7. List All Doctors\n");
    printf("8. Remove Doctor\n");
    printf("9. Schedule Appointment\n");
    printf("10. View Appointment\n");
    printf("11. List Appointments by Patient\n");
    printf("12. List Appointments by Doctor\n");
    printf("13. Search Patient by Name\n");
    printf("14. Search Doctor by Specialization\n");
    printf("15. Save Data\n");
    printf("16. Load Data\n");
    printf("0. Exit\n");
    printf("========================================\n");
    printf("Enter your choice: ");
}

void add_patient_menu(Hospital* hospital) {
    printf("\n--- ADD NEW PATIENT ---\n");
    
    static int next_patient_id = 1;
    
    char name[MAX_NAME_LENGTH];
    char gender[10];
    char address[MAX_ADDRESS_LENGTH];
    char phone[MAX_PHONE_LENGTH];
    char email[MAX_EMAIL_LENGTH];
    char blood_group[5];
    char medical_history[MAX_MEDICAL_HISTORY_LENGTH];
    int age;
    
    printf("Enter Name: ");
    get_string_input(name, MAX_NAME_LENGTH);
    
    printf("Enter Age: ");
    age = get_int_input();
    
    printf("Enter Gender: ");
    get_string_input(gender, 10);
    
    printf("Enter Address: ");
    get_string_input(address, MAX_ADDRESS_LENGTH);
    
    printf("Enter Phone: ");
    get_string_input(phone, MAX_PHONE_LENGTH);
    
    printf("Enter Email: ");
    get_string_input(email, MAX_EMAIL_LENGTH);
    
    printf("Enter Blood Group: ");
    get_string_input(blood_group, 5);
    
    printf("Enter Medical History: ");
    get_string_input(medical_history, MAX_MEDICAL_HISTORY_LENGTH);
    
    Patient* patient = create_patient(next_patient_id, name, age, gender,
                                       address, phone, email, blood_group,
                                       medical_history);
    
    if (add_patient(hospital, patient) == 0) {
        printf("\nPatient added successfully with ID: %d\n", next_patient_id);
        next_patient_id++;
    } else {
        printf("\nFailed to add patient.\n");
        free_patient(patient);
    }
}

void view_patient(Hospital* hospital) {
    printf("\n--- VIEW PATIENT ---\n");
    printf("Enter Patient ID: ");
    int patient_id = get_int_input();
    
    Patient* patient = get_patient(hospital, patient_id);
    if (patient != NULL) {
        print_patient(patient);
    } else {
        printf("Patient with ID %d not found.\n", patient_id);
    }
}

void remove_patient_menu(Hospital* hospital) {
    printf("\n--- REMOVE PATIENT ---\n");
    printf("Enter Patient ID: ");
    int patient_id = get_int_input();
    
    if (remove_patient(hospital, patient_id) == 0) {
        printf("Patient removed successfully.\n");
    } else {
        printf("Failed to remove patient. Patient ID not found.\n");
    }
}

void add_doctor_menu_func(Hospital* hospital) {
    printf("\n--- ADD NEW DOCTOR ---\n");
    
    static int next_doctor_id = 1;
    
    char name[MAX_DOCTOR_NAME_LENGTH];
    char specialization[MAX_SPECIALIZATION_LENGTH];
    char qualification[MAX_QUALIFICATION_LENGTH];
    char phone[MAX_PHONE_LENGTH];
    char email[MAX_EMAIL_LENGTH];
    int experience_years;
    
    printf("Enter Name: ");
    get_string_input(name, MAX_DOCTOR_NAME_LENGTH);
    
    printf("Enter Specialization: ");
    get_string_input(specialization, MAX_SPECIALIZATION_LENGTH);
    
    printf("Enter Qualification: ");
    get_string_input(qualification, MAX_QUALIFICATION_LENGTH);
    
    printf("Enter Phone: ");
    get_string_input(phone, MAX_PHONE_LENGTH);
    
    printf("Enter Email: ");
    get_string_input(email, MAX_EMAIL_LENGTH);
    
    printf("Enter Years of Experience: ");
    experience_years = get_int_input();
    
    Doctor* doctor = create_doctor(next_doctor_id, name, specialization,
                                    qualification, phone, email, experience_years);
    
    if (add_doctor(hospital, doctor) == 0) {
        printf("\nDoctor added successfully with ID: %d\n", next_doctor_id);
        next_doctor_id++;
    } else {
        printf("\nFailed to add doctor.\n");
        free_doctor(doctor);
    }
}

void view_doctor(Hospital* hospital) {
    printf("\n--- VIEW DOCTOR ---\n");
    printf("Enter Doctor ID: ");
    int doctor_id = get_int_input();
    
    Doctor* doctor = get_doctor(hospital, doctor_id);
    if (doctor != NULL) {
        print_doctor(doctor);
    } else {
        printf("Doctor with ID %d not found.\n", doctor_id);
    }
}

void remove_doctor_menu(Hospital* hospital) {
    printf("\n--- REMOVE DOCTOR ---\n");
    printf("Enter Doctor ID: ");
    int doctor_id = get_int_input();
    
    if (remove_doctor(hospital, doctor_id) == 0) {
        printf("Doctor removed successfully.\n");
    } else {
        printf("Failed to remove doctor. Doctor ID not found.\n");
    }
}

void schedule_appointment_menu(Hospital* hospital) {
    printf("\n--- SCHEDULE APPOINTMENT ---\n");
    
    static int next_appointment_id = 1;
    
    int patient_id, doctor_id;
    char notes[MAX_APPOINTMENT_NOTES_LENGTH];
    
    printf("Enter Patient ID: ");
    patient_id = get_int_input();
    
    printf("Enter Doctor ID: ");
    doctor_id = get_int_input();
    
    printf("Enter Notes: ");
    get_string_input(notes, MAX_APPOINTMENT_NOTES_LENGTH);
    
    Appointment* appointment = create_appointment(next_appointment_id, patient_id,
                                                   doctor_id, time(NULL), notes);
    
    if (schedule_appointment(hospital, appointment) == 0) {
        printf("\nAppointment scheduled successfully with ID: %d\n", next_appointment_id);
        next_appointment_id++;
    } else {
        printf("\nFailed to schedule appointment.\n");
        free_appointment(appointment);
    }
}

void view_appointment(Hospital* hospital) {
    printf("\n--- VIEW APPOINTMENT ---\n");
    printf("Enter Appointment ID: ");
    int appointment_id = get_int_input();
    
    Appointment* appointment = get_appointment(hospital, appointment_id);
    if (appointment != NULL) {
        print_appointment(appointment);
    } else {
        printf("Appointment with ID %d not found.\n", appointment_id);
    }
}

void list_appointments_by_patient_menu(Hospital* hospital) {
    printf("\n--- LIST APPOINTMENTS BY PATIENT ---\n");
    printf("Enter Patient ID: ");
    int patient_id = get_int_input();
    
    list_appointments_by_patient(hospital, patient_id);
}

void list_appointments_by_doctor_menu(Hospital* hospital) {
    printf("\n--- LIST APPOINTMENTS BY DOCTOR ---\n");
    printf("Enter Doctor ID: ");
    int doctor_id = get_int_input();
    
    list_appointments_by_doctor(hospital, doctor_id);
}

void search_patient_by_name_menu(Hospital* hospital) {
    printf("\n--- SEARCH PATIENT BY NAME ---\n");
    char name[MAX_NAME_LENGTH];
    
    printf("Enter Patient Name: ");
    get_string_input(name, MAX_NAME_LENGTH);
    
    Patient* patient = search_patient_by_name(hospital, name);
    if (patient != NULL) {
        print_patient(patient);
    } else {
        printf("No patient found with name: %s\n", name);
    }
}

void search_doctor_by_specialization_menu(Hospital* hospital) {
    printf("\n--- SEARCH DOCTOR BY SPECIALIZATION ---\n");
    char specialization[MAX_SPECIALIZATION_LENGTH];
    
    printf("Enter Specialization: ");
    get_string_input(specialization, MAX_SPECIALIZATION_LENGTH);
    
    Doctor* doctor = search_doctor_by_specialization(hospital, specialization);
    if (doctor != NULL) {
        print_doctor(doctor);
    } else {
        printf("No doctor found with specialization: %s\n", specialization);
    }
}

void save_data(Hospital* hospital) {
    printf("\n--- SAVE DATA ---\n");
    if (save_hospital_data(hospital, "../data") == 0) {
        printf("Data saved successfully.\n");
    } else {
        printf("Failed to save data.\n");
    }
}

void load_data(Hospital* hospital) {
    printf("\n--- LOAD DATA ---\n");
    if (load_hospital_data(hospital, "../data") == 0) {
        printf("Data loaded successfully.\n");
    } else {
        printf("Failed to load data or no data found.\n");
    }
}

int main() {
    printf("\nWelcome to Hospital Record System\n");
    
    Hospital* hospital = create_hospital("City General Hospital", 
                                          "123 Health Street, Medical City",
                                          "+1-555-0100");
    
    if (hospital == NULL) {
        printf("Failed to initialize hospital system.\n");
        return 1;
    }
    
    int choice;
    
    do {
        print_menu();
        choice = get_int_input();
        
        switch (choice) {
            case 1:
                add_patient_menu(hospital);
                break;
            case 2:
                view_patient(hospital);
                break;
            case 3:
                list_all_patients(hospital);
                break;
            case 4:
                remove_patient_menu(hospital);
                break;
            case 5:
                add_doctor_menu_func(hospital);
                break;
            case 6:
                view_doctor(hospital);
                break;
            case 7:
                list_all_doctors(hospital);
                break;
            case 8:
                remove_doctor_menu(hospital);
                break;
            case 9:
                schedule_appointment_menu(hospital);
                break;
            case 10:
                view_appointment(hospital);
                break;
            case 11:
                list_appointments_by_patient_menu(hospital);
                break;
            case 12:
                list_appointments_by_doctor_menu(hospital);
                break;
            case 13:
                search_patient_by_name_menu(hospital);
                break;
            case 14:
                search_doctor_by_specialization_menu(hospital);
                break;
            case 15:
                save_data(hospital);
                break;
            case 16:
                load_data(hospital);
                break;
            case 0:
                printf("\nSaving data before exit...\n");
                save_data(hospital);
                printf("Thank you for using Hospital Record System!\n");
                break;
            default:
                printf("Invalid choice. Please try again.\n");
        }
    } while (choice != 0);
    
    free_hospital(hospital);
    
    return 0;
}
