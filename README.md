# Hospital Record System

A comprehensive C-based hospital record management system for managing patients, doctors, and appointments.

## Project Structure

```
hospital_system/
├── include/           # Header files
│   ├── patient.h      # Patient structure and functions
│   ├── doctor.h       # Doctor structure and functions
│   ├── appointment.h  # Appointment structure and functions
│   └── hospital.h     # Main hospital management header
├── src/               # Source files
│   ├── main.c         # Main program entry point
│   ├── patient.c      # Patient implementation
│   ├── doctor.c       # Doctor implementation
│   ├── appointment.c  # Appointment implementation
│   └── hospital.c     # Hospital management implementation
├── data/              # Data storage directory
├── tests/             # Test files
├── docs/              # Documentation
├── Makefile           # Build configuration
└── README.md          # This file
```

## Features

- **Patient Management**
  - Add new patients with complete medical information
  - View patient details
  - Update patient status (Active, Discharged, Critical)
  - Search patients by name
  - Remove patients from records

- **Doctor Management**
  - Add doctors with specialization and qualifications
  - View doctor details and availability
  - Track number of patients assigned
  - Search doctors by specialization
  - Remove doctors from records

- **Appointment Management**
  - Schedule appointments between patients and doctors
  - Track appointment status (Pending/Completed)
  - View appointments by patient or doctor
  - Add notes to appointments

- **Data Persistence**
  - Save all hospital data to binary files
  - Load previously saved data
  - Automatic data backup on exit

## Requirements

- GCC compiler (or any C99 compatible compiler)
- Make (optional, for using Makefile)
- Standard C library

## Building the Project

### Using Make (Linux/Mac)

```bash
cd hospital_system
make          # Build the project
make run      # Build and run
make clean    # Clean build artifacts
make rebuild  # Clean and rebuild
```

### Using GCC directly (Windows)

```bash
cd hospital_system
mkdir -p bin obj

# Compile all source files
gcc -Wall -Wextra -g -I./include -c src/patient.c -o obj/patient.o
gcc -Wall -Wextra -g -I./include -c src/doctor.c -o obj/doctor.o
gcc -Wall -Wextra -g -I./include -c src/appointment.c -o obj/appointment.o
gcc -Wall -Wextra -g -I./include -c src/hospital.c -o obj/hospital.o
gcc -Wall -Wextra -g -I./include -c src/main.c -o obj/main.o

# Link object files
gcc obj/*.o -o bin/hospital_system.exe

# Run the program
bin/hospital_system.exe
```

### Using MinGW on Windows

```bash
cd hospital_system
mingw32-make    # Or make if available
```

## Usage

When you run the program, you'll see an interactive menu:

```
========================================
       HOSPITAL RECORD SYSTEM
========================================
1. Add Patient
2. View Patient
3. List All Patients
4. Remove Patient
5. Add Doctor
6. View Doctor
7. List All Doctors
8. Remove Doctor
9. Schedule Appointment
10. View Appointment
11. List Appointments by Patient
12. List Appointments by Doctor
13. Search Patient by Name
14. Search Doctor by Specialization
15. Save Data
16. Load Data
0. Exit
========================================
Enter your choice:
```

### Example Workflow

1. **Add a Doctor**: First, add doctors to the system
2. **Add a Patient**: Register new patients with their medical information
3. **Schedule Appointment**: Book appointments between patients and doctors
4. **View Records**: Check patient history, doctor schedules, or appointments
5. **Save Data**: Persist all records to disk before exiting

## Data Storage

All data is stored in binary format in the `data/` directory:
- `patients.dat` - Patient records
- `doctors.dat` - Doctor records
- `appointments.dat` - Appointment records

## Data Structures

### Patient
- ID, Name, Age, Gender
- Contact Information (Address, Phone, Email)
- Blood Group, Medical History
- Status (Active/Discharged/Critical)
- Admission and Discharge Dates

### Doctor
- ID, Name, Specialization
- Qualification, Contact Information
- Years of Experience
- Status (Available/Busy/On Leave)
- Number of Patients Assigned

### Appointment
- ID, Patient ID, Doctor ID
- Appointment Date/Time
- Notes, Completion Status

## Error Handling

The system includes basic error handling for:
- Invalid input validation
- Duplicate ID prevention
- Maximum capacity limits
- File I/O operations
- Null pointer checks

## Limitations

- Maximum 1000 patients
- Maximum 100 doctors
- Maximum 5000 appointments
- Case-insensitive search (using strcasecmp)

## Future Enhancements

- [ ] Support for unlimited records using dynamic data structures
- [ ] GUI interface
- [ ] Database integration (SQLite)
- [ ] Multi-user support with authentication
- [ ] Prescription management
- [ ] Billing system
- [ ] Laboratory test results
- [ ] Inventory management
- [ ] Report generation
- [ ] Network support for multiple terminals

## License

This project is open-source and available for educational purposes.

## Author

Created as a demonstration of C programming for hospital management systems.

## Support

For issues or questions, please refer to the documentation in the `docs/` folder.