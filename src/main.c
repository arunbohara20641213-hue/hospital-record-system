/*
 * main.c - CLI entry point: menus, input flows, pagination.
 *
 * UI layer rules: every core call result goes through report(), input
 * goes through util_* (EOF-safe), lists render as paginated tables.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <io.h>
#define HS_ISATTY(fd) _isatty(fd)
#else
#include <unistd.h>
#define HS_ISATTY(fd) isatty(fd)
#endif

#include "hospital.h"
#include "storage.h"
#include "datetime.h"
#include "ui.h"
#include "util.h"

#define APP_TITLE        "HOSPITAL RECORD SYSTEM"
#define DEFAULT_DATA_DIR "data"
#define PAGE_SIZE        10

static Hospital* g_hospital = NULL;
static Storage* g_storage = NULL;

static void report(HsStatus st, const char* what) {
    if (st == HS_OK)
        ui_ok("%s", what);
    else
        ui_error("%s: %s", what, hs_strerror(st));
}

static int input_cancelled(HsStatus st) {
    if (st == HS_ERR_CANCELLED) {
        ui_warn("Input cancelled.");
        return 1;
    }
    return 0;
}

/* ---------- table renderers ---------- */

static void render_patient_rows(int offset, int count, void* ctx) {
    vec_patient_ptr* list = (vec_patient_ptr*)ctx;
    int widths[5] = {6, 30, 5, 8, 11};
    int i;
    ui_table_sep(5, widths);
    ui_table_row(5, widths, "ID", "Name", "Age", "Gender", "Status");
    ui_table_sep(5, widths);
    for (i = offset; i < offset + count; i++) {
        Patient* p = list->items[i];
        char id[16], age[8];
        snprintf(id, sizeof id, "%d", p->id);
        snprintf(age, sizeof age, "%d", p->age);
        ui_table_row(5, widths, id, p->name, age, p->gender,
                     patient_status_str(p->status));
    }
    ui_table_sep(5, widths);
}

static void print_patient_table(vec_patient_ptr* list) {
    if (list->count == 0) {
        ui_info("No matching patients.");
        return;
    }
    ui_paginate((int)list->count, PAGE_SIZE, list, render_patient_rows);
}

static void render_doctor_rows(int offset, int count, void* ctx) {
    vec_doctor_ptr* list = (vec_doctor_ptr*)ctx;
    int widths[4] = {6, 26, 20, 12};
    int i;
    ui_table_sep(4, widths);
    ui_table_row(4, widths, "ID", "Name", "Specialization", "Status");
    ui_table_sep(4, widths);
    for (i = offset; i < offset + count; i++) {
        Doctor* d = list->items[i];
        char id[16];
        snprintf(id, sizeof id, "%d", d->id);
        ui_table_row(4, widths, id, d->name, d->specialization,
                     doctor_status_str(d->status));
    }
    ui_table_sep(4, widths);
}

static void print_doctor_table(vec_doctor_ptr* list) {
    if (list->count == 0) {
        ui_info("No matching doctors.");
        return;
    }
    ui_paginate((int)list->count, PAGE_SIZE, list, render_doctor_rows);
}

static void render_appointment_rows(int offset, int count, void* ctx) {
    vec_appointment_ptr* list = (vec_appointment_ptr*)ctx;
    int widths[5] = {6, 7, 7, 18, 11};
    int i;
    ui_table_sep(5, widths);
    ui_table_row(5, widths, "ID", "Patient", "Doctor", "When", "Status");
    ui_table_sep(5, widths);
    for (i = offset; i < offset + count; i++) {
        Appointment* a = list->items[i];
        char id[16], pid[16], did[16], when[32];
        snprintf(id, sizeof id, "%d", a->id);
        snprintf(pid, sizeof pid, "%d", a->patient_id);
        snprintf(did, sizeof did, "%d", a->doctor_id);
        dt_format_time_t(a->scheduled_at, when, sizeof when);
        ui_table_row(5, widths, id, pid, did, when,
                     appointment_status_str(a->status));
    }
    ui_table_sep(5, widths);
}

static void print_appointment_table(vec_appointment_ptr* list) {
    if (list->count == 0) {
        ui_info("No matching appointments.");
        return;
    }
    ui_paginate((int)list->count, PAGE_SIZE, list, render_appointment_rows);
}

/* ---------- patients ---------- */

static void patients_register(void) {
    char name[HS_NAME_LEN], gender[HS_GENDER_LEN], address[HS_ADDRESS_LEN];
    char phone[HS_PHONE_LEN], email[HS_EMAIL_LEN], blood[HS_BLOOD_LEN];
    char allergies[HS_NOTES_LEN], ename[HS_NAME_LEN], ephone[HS_PHONE_LEN];
    char history[HS_HISTORY_LEN];
    int age, id;
    Patient* p;
    HsStatus st;

    ui_subheader("REGISTER NEW PATIENT");
    if (input_cancelled(
            util_read_string("Full name: ", name, sizeof name, 1)))
        return;
    if (input_cancelled(util_read_int("Age", 0, 130, &age))) return;
    if (input_cancelled(util_read_string("Gender (Male/Female/Other): ",
                                         gender, sizeof gender, 1)))
        return;
    if (input_cancelled(util_read_string("Address (optional): ", address,
                                         sizeof address, 0)))
        return;
    for (;;) {
        if (input_cancelled(util_read_string("Phone: ", phone,
                                             sizeof phone, 1)))
            return;
        if (util_valid_phone(phone)) break;
        ui_error("Invalid phone number (7+ digits).");
    }
    for (;;) {
        if (input_cancelled(util_read_string("Email (optional): ", email,
                                             sizeof email, 0)))
            return;
        if (email[0] == '\0' || util_valid_email(email)) break;
        ui_error("Invalid email address.");
    }
    for (;;) {
        if (input_cancelled(util_read_string("Blood group (e.g. O+): ",
                                             blood, sizeof blood, 1)))
            return;
        if (util_valid_blood(blood)) break;
        ui_error("Invalid blood group (A+, A-, B+, B-, AB+, AB-, O+, O-).");
    }
    if (input_cancelled(util_read_string("Allergies (optional): ", allergies,
                                         sizeof allergies, 0)))
        return;
    if (input_cancelled(util_read_string(
            "Emergency contact name (optional): ", ename, sizeof ename, 0)))
        return;
    if (input_cancelled(util_read_string(
            "Emergency contact phone (optional): ", ephone,
            sizeof ephone, 0)))
        return;
    if (input_cancelled(util_read_string("Medical history (optional): ",
                                         history, sizeof history, 0)))
        return;

    id = idgen_next(&g_hospital->ids.next_patient);
    p = create_patient(id, name, age, gender, address, phone, email, blood,
                       allergies, ename, ephone, history);
    if (p == NULL) {
        ui_error("Out of memory.");
        return;
    }
    st = add_patient(g_hospital, p);
    if (st != HS_OK) {
        ui_error("Could not register patient: %s", hs_strerror(st));
        free_patient(p);
        return;
    }
    ui_ok("Patient registered with ID %d.", id);
}

static void patients_view(void) {
    int id;
    Patient* p;
    ui_subheader("VIEW PATIENT");
    if (input_cancelled(util_read_int("Patient ID", 1, 999999999, &id)))
        return;
    p = get_patient(g_hospital, id);
    if (p == NULL) {
        ui_error("Patient %d not found.", id);
        return;
    }
    print_patient(p);
}

static void patients_search(void) {
    char query[HS_NAME_LEN];
    vec_patient_ptr results;
    int choice, id;
    ui_subheader("SEARCH PATIENTS");
    printf("1. By name\n");
    printf("2. By phone\n");
    printf("3. By blood group\n");
    if (input_cancelled(util_read_int("Search by", 1, 3, &choice))) return;

    vec_patient_ptr_init(&results);
    if (choice == 1) {
        if (input_cancelled(util_read_string("Name (or blank for all): ",
                                             query, sizeof query, 0))) {
            vec_patient_ptr_clear(&results);
            return;
        }
        find_patients_by_name(g_hospital, query, &results);
    } else if (choice == 2) {
        if (input_cancelled(util_read_string("Phone: ", query,
                                             sizeof query, 1))) {
            vec_patient_ptr_clear(&results);
            return;
        }
        find_patients_by_phone(g_hospital, query, &results);
    } else {
        if (input_cancelled(util_read_string("Blood group: ", query,
                                             sizeof query, 1))) {
            vec_patient_ptr_clear(&results);
            return;
        }
        find_patients_by_blood(g_hospital, query, &results);
    }

    print_patient_table(&results);
    if (results.count > 0) {
        if (input_cancelled(util_read_int(
                "Enter ID for full details (0 = skip)", 0, 999999999,
                &id)) == HS_OK &&
            id != 0) {
            Patient* p = get_patient(g_hospital, id);
            if (p != NULL)
                print_patient(p);
            else
                ui_error("Patient %d not found.", id);
        }
    }
    vec_patient_ptr_clear(&results);
}

static void patients_edit(void) {
    char buf[HS_HISTORY_LEN];
    Patient* p;
    int id;
    ui_subheader("EDIT PATIENT");
    if (input_cancelled(util_read_int("Patient ID", 1, 999999999, &id)))
        return;
    p = get_patient(g_hospital, id);
    if (p == NULL) {
        ui_error("Patient %d not found.", id);
        return;
    }
    print_patient(p);
    ui_info("Press Enter on any field to keep the current value.");

    if (input_cancelled(util_read_string("Name: ", buf, sizeof buf, 0)))
        return;
    if (buf[0]) util_safe_copy(p->name, sizeof p->name, buf);

    if (input_cancelled(util_read_string("Age: ", buf, sizeof buf, 0)))
        return;
    if (buf[0]) {
        char* end;
        long v = strtol(buf, &end, 10);
        if (*end == '\0' && util_valid_age((int)v))
            p->age = (int)v;
        else
            ui_warn("Invalid age - kept %d.", p->age);
    }

    if (input_cancelled(util_read_string("Gender: ", buf, sizeof buf, 0)))
        return;
    if (buf[0]) util_safe_copy(p->gender, sizeof p->gender, buf);

    if (input_cancelled(util_read_string("Address: ", buf, sizeof buf, 0)))
        return;
    if (buf[0]) util_safe_copy(p->address, sizeof p->address, buf);

    for (;;) {
        if (input_cancelled(util_read_string("Phone: ", buf, sizeof buf, 0)))
            return;
        if (buf[0] == '\0') break;
        if (util_valid_phone(buf)) {
            util_safe_copy(p->phone, sizeof p->phone, buf);
            break;
        }
        ui_error("Invalid phone - try again or press Enter to keep.");
    }

    for (;;) {
        if (input_cancelled(util_read_string("Email: ", buf, sizeof buf, 0)))
            return;
        if (buf[0] == '\0') break;
        if (util_valid_email(buf)) {
            util_safe_copy(p->email, sizeof p->email, buf);
            break;
        }
        ui_error("Invalid email - try again or press Enter to keep.");
    }

    for (;;) {
        if (input_cancelled(util_read_string("Blood group: ", buf,
                                             sizeof buf, 0)))
            return;
        if (buf[0] == '\0') break;
        if (util_valid_blood(buf)) {
            util_safe_copy(p->blood_group, sizeof p->blood_group, buf);
            break;
        }
        ui_error("Invalid blood group - try again or Enter to keep.");
    }

    if (input_cancelled(util_read_string("Allergies: ", buf, sizeof buf, 0)))
        return;
    if (buf[0]) util_safe_copy(p->allergies, sizeof p->allergies, buf);

    if (input_cancelled(util_read_string("Emergency contact name: ", buf,
                                         sizeof buf, 0)))
        return;
    if (buf[0])
        util_safe_copy(p->emergency_name, sizeof p->emergency_name, buf);

    if (input_cancelled(util_read_string("Emergency contact phone: ", buf,
                                         sizeof buf, 0)))
        return;
    if (buf[0])
        util_safe_copy(p->emergency_phone, sizeof p->emergency_phone, buf);

    if (input_cancelled(util_read_string("Medical history: ", buf,
                                         sizeof buf, 0)))
        return;
    if (buf[0])
        util_safe_copy(p->medical_history, sizeof p->medical_history, buf);

    patient_set_updated(p);
    ui_ok("Patient updated.");
}

static void patients_archive(void) {
    int id;
    Patient* p;
    ui_subheader("ARCHIVE PATIENT");
    if (input_cancelled(util_read_int("Patient ID", 1, 999999999, &id)))
        return;
    p = get_patient(g_hospital, id);
    if (p == NULL) {
        ui_error("Patient %d not found.", id);
        return;
    }
    print_patient(p);
    if (!util_confirm("Archive this patient? History stays queryable")) {
        ui_info("Archive cancelled.");
        return;
    }
    report(archive_patient(g_hospital, id), "Archive");
}

static void patients_list(void) {
    vec_patient_ptr list;
    int include_archived;
    size_t i;
    ui_subheader("PATIENT LIST");
    if (input_cancelled(util_read_int(
            "Show archived patients too? (1=yes, 0=no)", 0, 1,
            &include_archived)))
        return;
    vec_patient_ptr_init(&list);
    for (i = 0; i < g_hospital->patients.count; i++) {
        Patient* p = g_hospital->patients.items[i];
        if (!include_archived && p->status == PATIENT_ARCHIVED) continue;
        vec_patient_ptr_push(&list, p);
    }
    print_patient_table(&list);
    vec_patient_ptr_clear(&list);
}

static void patients_admit(void) {
    int id;
    char reason[HS_NOTES_LEN];
    ui_subheader("ADMIT PATIENT");
    if (input_cancelled(util_read_int("Patient ID", 1, 999999999, &id)))
        return;
    if (input_cancelled(util_read_string("Admission reason (optional): ",
                                         reason, sizeof reason, 0)))
        return;
    report(admit_patient(g_hospital, id, reason), "Admission");
}

static void patients_discharge(void) {
    int id;
    ui_subheader("DISCHARGE PATIENT");
    if (input_cancelled(util_read_int("Patient ID", 1, 999999999, &id)))
        return;
    report(discharge_patient(g_hospital, id), "Discharge");
}

static void patients_visit_history(void) {
    int id;
    vec_visit_ptr visits;
    size_t i;
    ui_subheader("VISIT HISTORY");
    if (input_cancelled(util_read_int("Patient ID", 1, 999999999, &id)))
        return;
    vec_visit_ptr_init(&visits);
    visits_by_patient(g_hospital, id, &visits);
    if (visits.count == 0) {
        ui_info("No visit history for patient %d.", id);
    } else {
        for (i = 0; i < visits.count; i++) print_visit(visits.items[i]);
    }
    vec_visit_ptr_clear(&visits);
}

static void patients_menu(void) {
    int choice;
    for (;;) {
        ui_subheader("PATIENTS");
        printf(" 1. Register patient\n");
        printf(" 2. View patient\n");
        printf(" 3. Search patients (name/phone/blood)\n");
        printf(" 4. Edit patient\n");
        printf(" 5. Archive patient\n");
        printf(" 6. List patients\n");
        printf(" 7. Admit patient\n");
        printf(" 8. Discharge patient\n");
        printf(" 9. Visit history\n");
        printf(" 0. Back\n");
        if (input_cancelled(util_read_int("Choice", 0, 9, &choice))) return;
        switch (choice) {
            case 1: patients_register(); break;
            case 2: patients_view(); break;
            case 3: patients_search(); break;
            case 4: patients_edit(); break;
            case 5: patients_archive(); break;
            case 6: patients_list(); break;
            case 7: patients_admit(); break;
            case 8: patients_discharge(); break;
            case 9: patients_visit_history(); break;
            case 0: return;
            default: break;
        }
    }
}

/* ---------- doctors ---------- */

static void doctors_add(void) {
    char name[HS_NAME_LEN], spec[HS_SPEC_LEN], qual[HS_QUAL_LEN];
    char phone[HS_PHONE_LEN], email[HS_EMAIL_LEN];
    int exp, id;
    double fee;
    Doctor* d;
    HsStatus st;

    ui_subheader("ADD DOCTOR");
    if (input_cancelled(util_read_string("Full name: ", name,
                                         sizeof name, 1)))
        return;
    if (input_cancelled(util_read_string("Specialization: ", spec,
                                         sizeof spec, 1)))
        return;
    if (input_cancelled(util_read_string("Qualification (optional): ", qual,
                                         sizeof qual, 0)))
        return;
    for (;;) {
        if (input_cancelled(util_read_string("Phone: ", phone,
                                             sizeof phone, 1)))
            return;
        if (util_valid_phone(phone)) break;
        ui_error("Invalid phone number (7+ digits).");
    }
    for (;;) {
        if (input_cancelled(util_read_string("Email (optional): ", email,
                                             sizeof email, 0)))
            return;
        if (email[0] == '\0' || util_valid_email(email)) break;
        ui_error("Invalid email address.");
    }
    if (input_cancelled(util_read_int("Years of experience", 0, 70, &exp)))
        return;
    if (input_cancelled(util_read_double("Consultation fee", 0, 100000,
                                         &fee)))
        return;

    id = idgen_next(&g_hospital->ids.next_doctor);
    d = create_doctor(id, name, spec, qual, phone, email, exp);
    if (d == NULL) {
        ui_error("Out of memory.");
        return;
    }
    d->consultation_fee = fee;
    st = add_doctor(g_hospital, d);
    if (st != HS_OK) {
        ui_error("Could not add doctor: %s", hs_strerror(st));
        free_doctor(d);
        return;
    }
    ui_ok("Doctor added with ID %d (default schedule Mon-Fri 08:00-17:00).",
          id);
}

static void doctors_view(void) {
    int id;
    Doctor* d;
    ui_subheader("VIEW DOCTOR");
    if (input_cancelled(util_read_int("Doctor ID", 1, 999999999, &id)))
        return;
    d = get_doctor(g_hospital, id);
    if (d == NULL) {
        ui_error("Doctor %d not found.", id);
        return;
    }
    print_doctor(d);
}

static void doctors_list(void) {
    vec_doctor_ptr list;
    size_t i;
    ui_subheader("DOCTOR LIST");
    vec_doctor_ptr_init(&list);
    for (i = 0; i < g_hospital->doctors.count; i++) {
        Doctor* d = g_hospital->doctors.items[i];
        if (d->status == DOCTOR_ARCHIVED) continue;
        vec_doctor_ptr_push(&list, d);
    }
    print_doctor_table(&list);
    vec_doctor_ptr_clear(&list);
}

static void doctors_filter(void) {
    char query[HS_SPEC_LEN];
    vec_doctor_ptr results;
    int id;
    ui_subheader("FILTER DOCTORS BY SPECIALIZATION");
    if (input_cancelled(util_read_string(
            "Specialization (or blank for all): ", query, sizeof query, 0)))
        return;
    vec_doctor_ptr_init(&results);
    find_doctors_by_specialization(g_hospital, query, &results);
    print_doctor_table(&results);
    if (results.count > 0) {
        if (input_cancelled(util_read_int(
                "Enter ID for full details (0 = skip)", 0, 999999999,
                &id)) == HS_OK &&
            id != 0) {
            Doctor* d = get_doctor(g_hospital, id);
            if (d != NULL)
                print_doctor(d);
            else
                ui_error("Doctor %d not found.", id);
        }
    }
    vec_doctor_ptr_clear(&results);
}

static void doctors_edit(void) {
    Doctor* d;
    char buf[64];
    int id, choice, hour, min, i;
    ui_subheader("EDIT DOCTOR");
    if (input_cancelled(util_read_int("Doctor ID", 1, 999999999, &id)))
        return;
    d = get_doctor(g_hospital, id);
    if (d == NULL) {
        ui_error("Doctor %d not found.", id);
        return;
    }
    print_doctor(d);
    printf("1. Status\n");
    printf("2. Working days\n");
    printf("3. Start time\n");
    printf("4. End time\n");
    printf("5. Slot length\n");
    printf("6. Consultation fee\n");
    if (input_cancelled(util_read_int("Edit what", 1, 6, &choice))) return;

    if (choice == 1) {
        int st;
        printf("1. Available  2. Busy  3. On leave\n");
        if (input_cancelled(util_read_int("New status", 1, 3, &st))) return;
        update_doctor_status(d, (DoctorStatus)(st - 1));
    } else if (choice == 2) {
        static const char* const day_names[7] = {"Monday", "Tuesday",
                                                 "Wednesday", "Thursday",
                                                 "Friday", "Saturday",
                                                 "Sunday"};
        unsigned mask = 0;
        for (i = 0; i < 7; i++) {
            snprintf(buf, sizeof buf, "Works on %s? ", day_names[i]);
            if (util_confirm(buf)) mask |= (1u << i);
        }
        if (mask == 0) {
            ui_error("A doctor must work at least one day - not changed.");
            return;
        }
        d->work_days = mask;
    } else if (choice == 3 || choice == 4) {
        if (input_cancelled(util_read_string(
                choice == 3 ? "Start time (HH:MM): " : "End time (HH:MM): ",
                buf, sizeof buf, 1)))
            return;
        if (sscanf(buf, "%2d:%2d", &hour, &min) != 2 || hour < 0 ||
            hour > 23 || min < 0 || min > 59) {
            ui_error("Invalid time - use HH:MM (24h).");
            return;
        }
        if (choice == 3)
            d->work_start_min = hour * 60 + min;
        else
            d->work_end_min = hour * 60 + min;
    } else if (choice == 5) {
        int slot;
        if (input_cancelled(util_read_int("Slot length in minutes", 5, 240,
                                          &slot)))
            return;
        d->slot_minutes = slot;
    } else {
        double fee;
        if (input_cancelled(util_read_double("Consultation fee", 0, 100000,
                                             &fee)))
            return;
        d->consultation_fee = fee;
    }
    doctor_set_updated(d);
    ui_ok("Doctor updated.");
}

static void doctors_archive(void) {
    int id;
    Doctor* d;
    ui_subheader("ARCHIVE DOCTOR");
    if (input_cancelled(util_read_int("Doctor ID", 1, 999999999, &id)))
        return;
    d = get_doctor(g_hospital, id);
    if (d == NULL) {
        ui_error("Doctor %d not found.", id);
        return;
    }
    print_doctor(d);
    if (!util_confirm("Archive this doctor?")) {
        ui_info("Archive cancelled.");
        return;
    }
    report(archive_doctor(g_hospital, id), "Archive");
}

static void doctors_menu(void) {
    int choice;
    for (;;) {
        ui_subheader("DOCTORS");
        printf(" 1. Add doctor\n");
        printf(" 2. View doctor\n");
        printf(" 3. List doctors\n");
        printf(" 4. Edit doctor (status/schedule/fee)\n");
        printf(" 5. Archive doctor\n");
        printf(" 6. Filter by specialization\n");
        printf(" 0. Back\n");
        if (input_cancelled(util_read_int("Choice", 0, 6, &choice))) return;
        switch (choice) {
            case 1: doctors_add(); break;
            case 2: doctors_view(); break;
            case 3: doctors_list(); break;
            case 4: doctors_edit(); break;
            case 5: doctors_archive(); break;
            case 6: doctors_filter(); break;
            case 0: return;
            default: break;
        }
    }
}

/* ---------- appointments ---------- */

/* Prompt for a date and time, returning the combined time_t. */
static int prompt_datetime(const char* what, time_t* out) {
    char buf[64];
    DateTime dt;
    if (input_cancelled(util_read_string(what, buf, sizeof buf, 1)))
        return 0;
    if (dt_parse_datetime(buf, &dt) != HS_OK) {
        ui_error("Invalid date/time - use YYYY-MM-DD HH:MM (24h).");
        return 0;
    }
    *out = dt_to_time_t(&dt);
    return 1;
}

static void appointments_schedule(void) {
    int patient_id, doctor_id, duration;
    time_t when;
    char notes[HS_NOTES_LEN], datebuf[64], timebuf[32];
    DateTime dt;
    Appointment* a;
    Doctor* doc;
    HsStatus st;

    ui_subheader("SCHEDULE APPOINTMENT");
    if (input_cancelled(util_read_int("Patient ID", 1, 999999999,
                                      &patient_id)))
        return;
    if (get_patient(g_hospital, patient_id) == NULL) {
        ui_error("Patient %d not found.", patient_id);
        return;
    }
    if (input_cancelled(util_read_int("Doctor ID", 1, 999999999,
                                      &doctor_id)))
        return;
    doc = get_doctor(g_hospital, doctor_id);
    if (doc == NULL) {
        ui_error("Doctor %d not found.", doctor_id);
        return;
    }

    if (input_cancelled(util_read_string("Date (YYYY-MM-DD): ", datebuf,
                                         sizeof datebuf, 1)))
        return;
    if (dt_parse_date(datebuf, &dt) != HS_OK) {
        ui_error("Invalid date - use YYYY-MM-DD.");
        return;
    }
    if (input_cancelled(util_read_string("Time (HH:MM, 24h): ", timebuf,
                                         sizeof timebuf, 1)))
        return;
    {
        int hour, min;
        if (sscanf(timebuf, "%2d:%2d", &hour, &min) != 2 || hour < 0 ||
            hour > 23 || min < 0 || min > 59) {
            ui_error("Invalid time - use HH:MM (24h).");
            return;
        }
        dt.hour = hour;
        dt.min = min;
    }
    when = dt_to_time_t(&dt);

    if (input_cancelled(util_read_int("Duration in minutes", 5, 480,
                                      &duration)))
        return;
    if (input_cancelled(util_read_string("Notes (optional): ", notes,
                                         sizeof notes, 0)))
        return;

    {
        int id = idgen_next(&g_hospital->ids.next_appointment);
        a = create_appointment(id, patient_id, doctor_id, when, duration,
                               notes);
        if (a == NULL) {
            ui_error("Out of memory.");
            return;
        }
        st = schedule_appointment(g_hospital, a);
        if (st != HS_OK) {
            if (st == HS_ERR_CONFLICT) {
                ui_error("Could not schedule: doctor or patient already "
                         "has an appointment in that time window.");
            } else if (st == HS_ERR_INVALID) {
                char sched[128];
                doctor_format_schedule(doc, sched, sizeof sched);
                ui_error("Could not schedule: outside working hours (%s).",
                         sched);
            } else {
                ui_error("Could not schedule: %s", hs_strerror(st));
            }
            free_appointment(a);
            return;
        }
        ui_ok("Appointment scheduled with ID %d.", id);
    }
}

static void appointments_view(void) {
    int id;
    Appointment* a;
    ui_subheader("VIEW APPOINTMENT");
    if (input_cancelled(util_read_int("Appointment ID", 1, 999999999, &id)))
        return;
    a = get_appointment(g_hospital, id);
    if (a == NULL) {
        ui_error("Appointment %d not found.", id);
        return;
    }
    print_appointment(a);
}

static void appt_show_today(void) {
    vec_appointment_ptr list;
    ui_subheader("TODAY'S APPOINTMENTS");
    vec_appointment_ptr_init(&list);
    appointments_today(g_hospital, &list);
    print_appointment_table(&list);
    vec_appointment_ptr_clear(&list);
}

static void appointments_by_patient_menu(void) {
    int id;
    vec_appointment_ptr list;
    ui_subheader("PATIENT APPOINTMENT HISTORY");
    if (input_cancelled(util_read_int("Patient ID", 1, 999999999, &id)))
        return;
    vec_appointment_ptr_init(&list);
    appointments_by_patient(g_hospital, id, &list);
    print_appointment_table(&list);
    vec_appointment_ptr_clear(&list);
}

static void appointments_doctor_schedule(void) {
    int id, mode, i;
    Doctor* doc;
    DateTime day;
    vec_appointment_ptr list;
    ui_subheader("DOCTOR SCHEDULE");
    if (input_cancelled(util_read_int("Doctor ID", 1, 999999999, &id)))
        return;
    doc = get_doctor(g_hospital, id);
    if (doc == NULL) {
        ui_error("Doctor %d not found.", id);
        return;
    }
    printf("1. Single day\n");
    printf("2. Next 7 days\n");
    if (input_cancelled(util_read_int("View", 1, 2, &mode))) return;

    dt_today(&day);
    for (i = 0; i < (mode == 2 ? 7 : 1); i++) {
        char datebuf[32];
        dt_format_date(&day, datebuf, sizeof datebuf);
        vec_appointment_ptr_init(&list);
        appointments_by_doctor_day(g_hospital, id, &day, &list);
        ui_info("%s (%d appointment%s):", datebuf, (int)list.count,
                list.count == 1 ? "" : "s");
        print_appointment_table(&list);
        vec_appointment_ptr_clear(&list);
        /* advance one day */
        day.day += 1;
        if (day.day > dt_days_in_month(day.year, day.month)) {
            day.day = 1;
            day.month += 1;
            if (day.month > 12) {
                day.month = 1;
                day.year += 1;
            }
        }
    }
}

static void appointments_reschedule(void) {
    int id;
    time_t when;
    ui_subheader("RESCHEDULE APPOINTMENT");
    if (input_cancelled(util_read_int("Appointment ID", 1, 999999999, &id)))
        return;
    if (!prompt_datetime("New date/time (YYYY-MM-DD HH:MM): ", &when))
        return;
    report(reschedule_appointment(g_hospital, id, when), "Reschedule");
}

static void appointments_cancel(void) {
    int id;
    char reason[HS_NOTES_LEN];
    Appointment* a;
    ui_subheader("CANCEL APPOINTMENT");
    if (input_cancelled(util_read_int("Appointment ID", 1, 999999999, &id)))
        return;
    a = get_appointment(g_hospital, id);
    if (a == NULL) {
        ui_error("Appointment %d not found.", id);
        return;
    }
    print_appointment(a);
    if (!util_confirm("Cancel this appointment")) {
        ui_info("Cancellation aborted.");
        return;
    }
    if (input_cancelled(util_read_string("Reason (optional): ", reason,
                                         sizeof reason, 0)))
        return;
    report(cancel_appointment(g_hospital, id, reason), "Cancellation");
}

static void appointments_status(int to_no_show) {
    int id;
    ui_subheader(to_no_show ? "MARK NO-SHOW" : "MARK COMPLETED");
    if (input_cancelled(util_read_int("Appointment ID", 1, 999999999, &id)))
        return;
    report(to_no_show ? no_show_appointment(g_hospital, id)
                      : complete_appointment(g_hospital, id),
          "Update");
}

static void appointments_menu(void) {
    int choice;
    for (;;) {
        ui_subheader("APPOINTMENTS");
        printf(" 1. Schedule appointment\n");
        printf(" 2. View appointment\n");
        printf(" 3. Today's appointments\n");
        printf(" 4. Patient appointment history\n");
        printf(" 5. Doctor schedule (day/week)\n");
        printf(" 6. Reschedule appointment\n");
        printf(" 7. Cancel appointment\n");
        printf(" 8. Mark completed\n");
        printf(" 9. Mark no-show\n");
        printf(" 0. Back\n");
        if (input_cancelled(util_read_int("Choice", 0, 9, &choice))) return;
        switch (choice) {
            case 1: appointments_schedule(); break;
            case 2: appointments_view(); break;
            case 3: appt_show_today(); break;
            case 4: appointments_by_patient_menu(); break;
            case 5: appointments_doctor_schedule(); break;
            case 6: appointments_reschedule(); break;
            case 7: appointments_cancel(); break;
            case 8: appointments_status(0); break;
            case 9: appointments_status(1); break;
            case 0: return;
            default: break;
        }
    }
}

/* ---------- medical records ---------- */

static void records_add_diagnosis(void) {
    int patient_id, doctor_id = 0, appt_id = 0, choice, id;
    char diagnosis[HS_DIAGNOSIS_LEN], notes[HS_NOTES_LEN];
    MedicalRecord* r;
    HsStatus st;

    ui_subheader("ADD DIAGNOSIS / CLINICAL NOTE");
    if (input_cancelled(util_read_int("Patient ID", 1, 999999999,
                                      &patient_id)))
        return;
    if (get_patient(g_hospital, patient_id) == NULL) {
        ui_error("Patient %d not found.", patient_id);
        return;
    }
    printf("Link to doctor/appointment? (1 = yes, 0 = no)\n");
    if (input_cancelled(util_read_int("Link", 0, 1, &choice))) return;
    if (choice) {
        if (input_cancelled(util_read_int("Doctor ID (0 = skip)", 0,
                                          999999999, &doctor_id)))
            return;
        if (input_cancelled(util_read_int("Appointment ID (0 = skip)", 0,
                                          999999999, &appt_id)))
            return;
    }
    if (input_cancelled(util_read_string("Diagnosis: ", diagnosis,
                                         sizeof diagnosis, 1)))
        return;
    if (input_cancelled(util_read_string("Clinical notes (optional): ",
                                         notes, sizeof notes, 0)))
        return;

    id = idgen_next(&g_hospital->ids.next_record);
    r = create_medical_record(id, patient_id, doctor_id, appt_id, diagnosis,
                              notes, time(NULL));
    if (r == NULL) {
        ui_error("Out of memory.");
        return;
    }
    st = add_medical_record(g_hospital, r);
    if (st != HS_OK) {
        ui_error("Could not add record: %s", hs_strerror(st));
        free_medical_record(r);
        return;
    }
    ui_ok("Medical record #%d added.", id);
}

static void records_view_records(void) {
    int id;
    vec_medrec_ptr list;
    size_t i;
    ui_subheader("PATIENT MEDICAL RECORDS");
    if (input_cancelled(util_read_int("Patient ID", 1, 999999999, &id)))
        return;
    vec_medrec_ptr_init(&list);
    records_by_patient(g_hospital, id, &list);
    if (list.count == 0) {
        ui_info("No medical records for patient %d.", id);
    } else {
        for (i = 0; i < list.count; i++)
            print_medical_record(list.items[i]);
    }
    vec_medrec_ptr_clear(&list);
}

static void records_new_prescription(void) {
    int patient_id, doctor_id = 0, appt_id = 0, choice, id;
    char notes[HS_NOTES_LEN], medicine[HS_MED_LEN], dosage[HS_DOSAGE_LEN];
    char frequency[HS_FREQ_LEN];
    int duration, quantity;
    Prescription* p;
    HsStatus st;

    ui_subheader("NEW PRESCRIPTION");
    if (input_cancelled(util_read_int("Patient ID", 1, 999999999,
                                      &patient_id)))
        return;
    if (get_patient(g_hospital, patient_id) == NULL) {
        ui_error("Patient %d not found.", patient_id);
        return;
    }
    printf("Link to doctor/appointment? (1 = yes, 0 = no)\n");
    if (input_cancelled(util_read_int("Link", 0, 1, &choice))) return;
    if (choice) {
        if (input_cancelled(util_read_int("Doctor ID (0 = skip)", 0,
                                          999999999, &doctor_id)))
            return;
        if (input_cancelled(util_read_int("Appointment ID (0 = skip)", 0,
                                          999999999, &appt_id)))
            return;
    }
    if (input_cancelled(util_read_string("Notes (optional): ", notes,
                                         sizeof notes, 0)))
        return;

    id = idgen_next(&g_hospital->ids.next_prescription);
    p = create_prescription(id, patient_id, doctor_id, appt_id, time(NULL),
                            notes);
    if (p == NULL) {
        ui_error("Out of memory.");
        return;
    }

    for (;;) {
        if (input_cancelled(util_read_string(
                "Medicine (blank to finish): ", medicine, sizeof medicine,
                0)))
            goto fail;
        if (medicine[0] == '\0') {
            if (p->item_count == 0) {
                ui_error("A prescription needs at least one medicine.");
                continue;
            }
            break;
        }
        if (input_cancelled(util_read_string("Dosage (e.g. 500 mg): ",
                                             dosage, sizeof dosage, 1)))
            goto fail;
        if (input_cancelled(util_read_string("Frequency (e.g. 3x/day): ",
                                             frequency, sizeof frequency,
                                             1)))
            goto fail;
        if (input_cancelled(util_read_int("Duration (days)", 1, 365,
                                          &duration)))
            goto fail;
        if (input_cancelled(util_read_int("Quantity", 1, 1000, &quantity)))
            goto fail;
        st = prescription_add_item(p, medicine, dosage, frequency, duration,
                                   quantity);
        if (st != HS_OK) {
            ui_error("Could not add item: %s", hs_strerror(st));
            continue;
        }
        ui_info("Item added (%d item%s so far). Enter another medicine, "
                "or blank to finish.",
                p->item_count, p->item_count == 1 ? "" : "s");
    }

    st = add_prescription(g_hospital, p);
    if (st != HS_OK) {
        ui_error("Could not save prescription: %s", hs_strerror(st));
        goto fail;
    }
    ui_ok("Prescription #%d saved with %d item%s.", id, p->item_count,
          p->item_count == 1 ? "" : "s");
    return;

fail:
    free_prescription(p);
}

static void records_view_prescriptions(void) {
    int id;
    vec_presc_ptr list;
    size_t i;
    ui_subheader("PATIENT PRESCRIPTIONS");
    if (input_cancelled(util_read_int("Patient ID", 1, 999999999, &id)))
        return;
    vec_presc_ptr_init(&list);
    prescriptions_by_patient(g_hospital, id, &list);
    if (list.count == 0) {
        ui_info("No prescriptions for patient %d.", id);
    } else {
        for (i = 0; i < list.count; i++)
            print_prescription(list.items[i]);
    }
    vec_presc_ptr_clear(&list);
}

static void records_request_lab(void) {
    int patient_id, doctor_id = 0, appt_id = 0, choice, id;
    char test[HS_MED_LEN];
    LabTest* l;
    HsStatus st;
    ui_subheader("REQUEST LAB TEST");
    if (input_cancelled(util_read_int("Patient ID", 1, 999999999,
                                      &patient_id)))
        return;
    if (get_patient(g_hospital, patient_id) == NULL) {
        ui_error("Patient %d not found.", patient_id);
        return;
    }
    printf("Link to doctor/appointment? (1 = yes, 0 = no)\n");
    if (input_cancelled(util_read_int("Link", 0, 1, &choice))) return;
    if (choice) {
        if (input_cancelled(util_read_int("Doctor ID (0 = skip)", 0,
                                          999999999, &doctor_id)))
            return;
        if (input_cancelled(util_read_int("Appointment ID (0 = skip)", 0,
                                          999999999, &appt_id)))
            return;
    }
    if (input_cancelled(util_read_string("Test name: ", test,
                                         sizeof test, 1)))
        return;
    id = idgen_next(&g_hospital->ids.next_lab);
    l = create_lab_test(id, patient_id, doctor_id, appt_id, test,
                        time(NULL));
    if (l == NULL) {
        ui_error("Out of memory.");
        return;
    }
    st = add_lab_test(g_hospital, l);
    if (st != HS_OK) {
        ui_error("Could not request lab test: %s", hs_strerror(st));
        free_lab_test(l);
        return;
    }
    ui_ok("Lab test #%d requested.", id);
}

static void records_lab_result(void) {
    int id;
    char result[HS_NOTES_LEN];
    LabTest* l;
    ui_subheader("ENTER LAB RESULT");
    if (input_cancelled(util_read_int("Lab test ID", 1, 999999999, &id)))
        return;
    l = get_lab_test(g_hospital, id);
    if (l == NULL) {
        ui_error("Lab test %d not found.", id);
        return;
    }
    print_lab_test(l);
    if (l->status != LAB_REQUESTED) {
        ui_error("Lab test %d is already %s.", id,
                 lab_status_str(l->status));
        return;
    }
    if (input_cancelled(util_read_string("Result: ", result,
                                         sizeof result, 1)))
        return;
    if (update_lab_status(l, LAB_COMPLETED, result) == 0)
        ui_ok("Lab test #%d marked completed.", id);
    else
        ui_error("Could not update lab test.");
}

static void records_view_labs(void) {
    int id;
    vec_lab_ptr list;
    size_t i;
    ui_subheader("PATIENT LAB TESTS");
    if (input_cancelled(util_read_int("Patient ID", 1, 999999999, &id)))
        return;
    vec_lab_ptr_init(&list);
    labs_by_patient(g_hospital, id, &list);
    if (list.count == 0) {
        ui_info("No lab tests for patient %d.", id);
    } else {
        for (i = 0; i < list.count; i++) print_lab_test(list.items[i]);
    }
    vec_lab_ptr_clear(&list);
}

static void records_timeline(void) {
    int id;
    TimelineEvent* events = NULL;
    size_t count = 0, i;
    char when[32];
    HsStatus st;
    ui_subheader("PATIENT TIMELINE");
    if (input_cancelled(util_read_int("Patient ID", 1, 999999999, &id)))
        return;
    st = build_patient_timeline(g_hospital, id, &events, &count);
    if (st != HS_OK) {
        ui_error("Could not build timeline: %s", hs_strerror(st));
        return;
    }
    if (count == 0) {
        ui_info("No timeline events.");
    } else {
        ui_info("Timeline for patient %d (%d event%s):", id, (int)count,
                count == 1 ? "" : "s");
        for (i = 0; i < count; i++) {
            dt_format_time_t(events[i].when, when, sizeof when);
            printf("%s  %s\n", when, events[i].summary);
        }
    }
    free(events);
}

static void records_menu(void) {
    int choice;
    for (;;) {
        ui_subheader("MEDICAL RECORDS");
        printf(" 1. Add diagnosis / clinical note\n");
        printf(" 2. View patient medical records\n");
        printf(" 3. New prescription (medicines + dosage)\n");
        printf(" 4. View patient prescriptions\n");
        printf(" 5. Request lab test\n");
        printf(" 6. Enter lab result\n");
        printf(" 7. View patient lab tests\n");
        printf(" 8. Patient timeline (full history)\n");
        printf(" 0. Back\n");
        if (input_cancelled(util_read_int("Choice", 0, 8, &choice))) return;
        switch (choice) {
            case 1: records_add_diagnosis(); break;
            case 2: records_view_records(); break;
            case 3: records_new_prescription(); break;
            case 4: records_view_prescriptions(); break;
            case 5: records_request_lab(); break;
            case 6: records_lab_result(); break;
            case 7: records_view_labs(); break;
            case 8: records_timeline(); break;
            case 0: return;
            default: break;
        }
    }
}

/* ---------- main menu / entry point ---------- */

static void main_menu(void) {
    int choice;
    for (;;) {
        ui_banner(APP_TITLE);
        printf(" 1. Patients\n");
        printf(" 2. Doctors\n");
        printf(" 3. Appointments\n");
        printf(" 4. Medical Records\n");
        printf(" 5. Save Data\n");
        printf(" 6. Load Data\n");
        printf(" 0. Exit\n");
        if (input_cancelled(util_read_int("Choice", 0, 6, &choice))) {
            ui_info("Input closed - exiting.");
            return;
        }
        switch (choice) {
            case 1: patients_menu(); break;
            case 2: doctors_menu(); break;
            case 3: appointments_menu(); break;
            case 4: records_menu(); break;
            case 5:
                report(storage_save(g_storage, g_hospital), "Save data");
                break;
            case 6:
                report(storage_load(g_storage, g_hospital), "Load data");
                break;
            case 0:
                return;
            default:
                break;
        }
    }
}

int main(int argc, char** argv) {
    const char* data_dir = DEFAULT_DATA_DIR;
    HsStatus st;

    if (argc > 1) data_dir = argv[1];
    ui_init();

    /* When stdin is redirected (pipes, demo scripts, CI), echo what the
     * user "types" so sessions read like an interactive terminal. */
    if (!HS_ISATTY(fileno(stdin))) util_set_echo(1);

    g_hospital = create_hospital("City General Hospital",
                                 "123 Health Street, Medical City",
                                 "+1-555-0100");
    if (g_hospital == NULL) {
        ui_error("Failed to initialize hospital system.");
        return 1;
    }

    g_storage = storage_file_open(data_dir);
    if (g_storage == NULL) {
        ui_error("Failed to open storage in '%s'.", data_dir);
        free_hospital(g_hospital);
        return 1;
    }

    st = storage_load(g_storage, g_hospital);
    if (st == HS_OK) {
        ui_info("Loaded data from '%s': %d patient(s), %d doctor(s), "
                "%d appointment(s).",
                data_dir, (int)g_hospital->patients.count,
                (int)g_hospital->doctors.count,
                (int)g_hospital->appointments.count);
    } else if (st == HS_ERR_NOT_FOUND) {
        ui_info("No existing data in '%s' - starting fresh.", data_dir);
    } else {
        ui_warn("Could not load data: %s", hs_strerror(st));
    }

    main_menu();

    ui_info("Saving data before exit...");
    report(storage_save(g_storage, g_hospital), "Save data");
    storage_close(g_storage);
    free_hospital(g_hospital);
    ui_info("Thank you for using Hospital Record System!");
    return 0;
}











