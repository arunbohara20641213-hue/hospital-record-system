# Quick Start Guide - Hospital Record System

## Getting Started

### Prerequisites
- GCC compiler (MinGW for Windows)
- Basic understanding of command line

### Building the Project

#### Option 1: Using the Build Script (Windows)
```batch
cd hospital_system
build.bat
```

#### Option 2: Using Make (Linux/Mac/Windows with Make)
```bash
cd hospital_system
make
```

#### Option 3: Manual Compilation
```bash
cd hospital_system
mkdir -p obj bin data

# Compile each source file
gcc -Wall -Wextra -g -I./include -c src/patient.c -o obj/patient.o
gcc -Wall -Wextra -g -I./include -c src/doctor.c -o obj/doctor.o
gcc -Wall -Wextra -g -I./include -c src/appointment.c -o obj/appointment.o
gcc -Wall -Wextra -g -I./include -c src/hospital.c -o obj/hospital.o
gcc -Wall -Wextra -g -I./include -c src/main.c -o obj/main.o

# Link all object files
gcc obj/*.o -o bin/hospital_system.exe
```

### Running the Program

#### Windows
```batch
bin\hospital_system.exe
```

#### Linux/Mac
```bash
./bin/hospital_system
```

## Basic Usage Workflow

1. **Start the Program**
   - Run the executable
   - You'll see the main menu

2. **Add a Doctor First**
   - Select option 5 (Add Doctor)
   - Enter doctor details:
     - Name (e.g., "Dr. Smith")
     - Specialization (e.g., "Cardiology")
     - Qualification (e.g., "MD, PhD")
     - Phone, Email
     - Years of Experience

3. **Add a Patient**
   - Select option 1 (Add Patient)
   - Enter patient details:
     - Name, Age, Gender
     - Address, Phone, Email
     - Blood Group
     - Medical History

4. **Schedule an Appointment**
   - Select option 9 (Schedule Appointment)
   - Enter Patient ID and Doctor ID
   - Add appointment notes

5. **View Records**
   - Use options 2-4 for patient operations
   - Use options 6-8 for doctor operations
   - Use options 10-12 for appointment operations

6. **Search**
   - Option 13: Search patient by name
   - Option 14: Search doctor by specialization

7. **Save Your Data**
   - Select option 15 before exiting
   - Data is saved to the `data/` directory

8. **Exit**
   - Select option 0
   - Data is automatically saved

## Example Session

```
========================================
       HOSPITAL RECORD SYSTEM
========================================
1. Add Patient
2. View Patient
...
Enter your choice: 5

--- ADD NEW DOCTOR ---
Enter Name: Dr. Sarah Johnson
Enter Specialization: Cardiology
Enter Qualification: MD, FACC
Enter Phone: 555-0100
Enter Email: sjohnson@hospital.com
Enter Years of Experience: 15

Doctor added successfully with ID: 1

Enter your choice: 1

--- ADD NEW PATIENT ---
Enter Name: John Doe
Enter Age: 45
Enter Gender: Male
Enter Address: 123 Main Street
Enter Phone: 555-0200
Enter Email: john.doe@email.com
Enter Blood Group: O+
Enter Medical History: Hypertension, Diabetes Type 2

Patient added successfully with ID: 1

Enter your choice: 9

--- SCHEDULE APPOINTMENT ---
Enter Patient ID: 1
Enter Doctor ID: 1
Enter Notes: Regular follow-up for hypertension management

Appointment scheduled successfully with ID: 1
```

## Tips

- **IDs are Auto-generated**: Patient, doctor, and appointment IDs are automatically assigned starting from 1
- **Data Persistence**: Always save your data (option 15) before exiting to preserve records
- **Search is Case-Insensitive**: You can search using any case (e.g., "john" or "JOHN")
- **Doctor Availability**: Doctors become "Busy" when assigned 5 or more patients
- **Patient Status**: Patients can be Active, Discharged, or Critical

## Troubleshooting

### Compilation Errors
- Ensure GCC is installed and in your PATH
- Check that all header files are in the `include/` directory
- Verify you're running commands from the `hospital_system` directory

### Runtime Issues
- If data doesn't load, check that files exist in the `data/` directory
- Ensure you have write permissions in the project directory
- Check that no other instance is using the data files

### Common Errors
- **"Patient ID already exists"**: IDs are unique; the system prevents duplicates
- **"Maximum capacity reached"**: The system supports up to 1000 patients, 100 doctors, and 5000 appointments
- **"Doctor not found"**: Verify the doctor ID exists by listing all doctors first

## Next Steps

- Explore all menu options to understand full functionality
- Test the search features with different inputs
- Try saving and loading data to verify persistence
- Review the source code to understand the implementation
- Consider extending the system with additional features

For more detailed information, see README.md in the project root.