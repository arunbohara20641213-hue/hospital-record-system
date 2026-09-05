/*
 * test_hospital.c - service layer: CRUD, dynamic growth, archiving,
 * searches, appointment conflicts, visits, medical records, timeline,
 * and file-storage round-trips.
 */

#include "test_framework.h"
#include "hospital.h"
#include "storage.h"
#include "util.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Build a time_t on the next occurrence of a given weekday (0=Mon). */
static time_t next_weekday_time(int weekday_mon0, int hour, int min) {
    DateTime dt;
    dt_today(&dt);
    while (dt_weekday_mon0(&dt) != weekday_mon0) {
        dt.day++;
        if (dt.day > dt_days_in_month(dt.year, dt.month)) {
            dt.day = 1;
            dt.month++;
            if (dt.month > 12) {
                dt.month = 1;
                dt.year++;
            }
        }
    }
    dt.hour = hour;
    dt.min = min;
    return dt_to_time_t(&dt);
}

static Patient* mk_patient(int id, const char* name) {
    return create_patient(id, name, 40, "Female", "1 Main St",
                          "555-0100000", "p@x.com", "O+", "penicillin",
                          "Jane Doe", "555-0199999", "diabetes");
}

static Doctor* mk_doctor(int id, const char* name) {
    return create_doctor(id, name, "Cardiology", "MD", "555-0200000",
                         "d@x.com", 10);
}

/* ---------------- core CRUD ---------------- */

static void test_hospital_create_free(void) {
    Hospital* h = create_hospital("T", "Addr", "555-0000");
    TF_ASSERT(h != NULL);
    TF_ASSERT_INT_EQ((int)h->patients.count, 0);
    TF_ASSERT_INT_EQ((int)h->doctors.count, 0);
    TF_ASSERT_INT_EQ((int)h->appointments.count, 0);
    TF_ASSERT_INT_EQ(h->ids.next_patient, 1);
    free_hospital(h);
    TF_OK();
}

static void test_patient_crud(void) {
    Hospital* h = create_hospital("T", "A", "P");
    Patient* p = mk_patient(1, "John Doe");
    TF_ASSERT_INT_EQ(add_patient(h, p), HS_OK);
    TF_ASSERT_PTR_EQ(get_patient(h, 1), p);
    TF_ASSERT_INT_EQ((int)h->patients.count, 1);

    /* duplicate rejected */
    {
        Patient* dup = mk_patient(1, "Other");
        TF_ASSERT_INT_EQ(add_patient(h, dup), HS_ERR_DUPLICATE);
        free_patient(dup);
    }
    /* invalid id rejected */
    {
        Patient* bad = mk_patient(0, "NoId");
        TF_ASSERT_INT_EQ(add_patient(h, bad), HS_ERR_INVALID);
        free_patient(bad);
    }
    TF_ASSERT(get_patient(h, 42) == NULL);
    free_hospital(h);
    TF_OK();
}

static void test_dynamic_growth_beyond_old_limits(void) {
    Hospital* h = create_hospital("T", "A", "P");
    int i, ok = 1;
    /* Old hard limit was 1000 patients - the dynamic array must not care. */
    for (i = 1; i <= 1200; i++) {
        Patient* p = mk_patient(i, "Bulk");
        if (p == NULL || add_patient(h, p) != HS_OK) {
            ok = 0;
            free_patient(p);
            break;
        }
    }
    TF_ASSERT(ok);
    TF_ASSERT_INT_EQ((int)h->patients.count, 1200);
    TF_ASSERT(get_patient(h, 1200) != NULL);
    free_hospital(h);
    TF_OK();
}

static void test_archive_instead_of_delete(void) {
    Hospital* h = create_hospital("T", "A", "P");
    Patient* p = mk_patient(1, "Archive Me");
    add_patient(h, p);
    TF_ASSERT_INT_EQ(archive_patient(h, 1), HS_OK);
    TF_ASSERT_INT_EQ(p->status, PATIENT_ARCHIVED);
    /* still queryable by id */
    TF_ASSERT_PTR_EQ(get_patient(h, 1), p);
    /* excluded from searches */
    {
        vec_patient_ptr out;
        vec_patient_ptr_init(&out);
        find_patients_by_name(h, "Archive", &out);
        TF_ASSERT_INT_EQ((int)out.count, 0);
        vec_patient_ptr_clear(&out);
    }
    /* archiving twice fails */
    TF_ASSERT_INT_EQ(archive_patient(h, 1), HS_ERR_STATE);
    /* archiving missing fails */
    TF_ASSERT_INT_EQ(archive_patient(h, 99), HS_ERR_NOT_FOUND);
    free_hospital(h);
    TF_OK();
}

static void test_searches(void) {
    Hospital* h = create_hospital("T", "A", "P");
    Patient* a = mk_patient(1, "Alice Smith");
    Patient* b = mk_patient(2, "Bob Jones");
    vec_patient_ptr out;
    util_safe_copy(b->phone, sizeof b->phone, "555-7777777");
    util_safe_copy(b->blood_group, sizeof b->blood_group, "AB-");
    add_patient(h, a);
    add_patient(h, b);

    vec_patient_ptr_init(&out);

    find_patients_by_name(h, "smith", &out);
    TF_ASSERT_INT_EQ((int)out.count, 1);
    TF_ASSERT_PTR_EQ(out.items[0], a);
    vec_patient_ptr_clear(&out);

    find_patients_by_name(h, "", &out); /* blank = all */
    TF_ASSERT_INT_EQ((int)out.count, 2);
    vec_patient_ptr_clear(&out);

    find_patients_by_phone(h, "555-7777777", &out);
    TF_ASSERT_INT_EQ((int)out.count, 1);
    TF_ASSERT_PTR_EQ(out.items[0], b);
    vec_patient_ptr_clear(&out);

    find_patients_by_blood(h, "ab-", &out);
    TF_ASSERT_INT_EQ((int)out.count, 1);
    TF_ASSERT_PTR_EQ(out.items[0], b);
    vec_patient_ptr_clear(&out);

    vec_patient_ptr_clear(&out);
    free_hospital(h);
    TF_OK();
}

/* ---------------- doctors ---------------- */

static void test_doctor_crud_and_schedule(void) {
    Hospital* h = create_hospital("T", "A", "P");
    Doctor* d = mk_doctor(1, "Dr. Smith");
    char sched[128];
    TF_ASSERT_INT_EQ(add_doctor(h, d), HS_OK);
    TF_ASSERT_PTR_EQ(get_doctor(h, 1), d);

    /* default schedule: Mon-Fri 08:00-17:00, 30-min slots */
    TF_ASSERT(doctor_works_on_weekday(d, 0));
    TF_ASSERT(!doctor_works_on_weekday(d, 5));
    TF_ASSERT(doctor_works_at_minute(d, 8 * 60));
    TF_ASSERT(!doctor_works_at_minute(d, 17 * 60));
    doctor_format_schedule(d, sched, sizeof sched);
    TF_ASSERT(util_strcasestr(sched, "Mon") >= 0);

    {
        Doctor* dup = mk_doctor(1, "Dup");
        TF_ASSERT_INT_EQ(add_doctor(h, dup), HS_ERR_DUPLICATE);
        free_doctor(dup);
    }
    free_hospital(h);
    TF_OK();
}

/* ---------------- appointments ---------------- */

static void test_schedule_validations_and_conflicts(void) {
    Hospital* h = create_hospital("T", "A", "P");
    Patient* p = mk_patient(1, "Pat");
    Doctor* d1 = mk_doctor(1, "Dr. One");
    Doctor* d2 = mk_doctor(2, "Dr. Two");
    time_t mon10 = next_weekday_time(0, 10, 0);  /* Monday 10:00 */
    time_t mon1030 = mon10 + 30 * 60;
    Appointment* a;

    add_patient(h, p);
    add_doctor(h, d1);
    add_doctor(h, d2);

    /* unknown patient/doctor */
    a = create_appointment(1, 99, 1, mon10, 30, "x");
    TF_ASSERT_INT_EQ(schedule_appointment(h, a), HS_ERR_NOT_FOUND);
    free_appointment(a);
    a = create_appointment(1, 1, 99, mon10, 30, "x");
    TF_ASSERT_INT_EQ(schedule_appointment(h, a), HS_ERR_NOT_FOUND);
    free_appointment(a);

    /* valid booking */
    a = create_appointment(1, 1, 1, mon10, 30, "checkup");
    TF_ASSERT_INT_EQ(schedule_appointment(h, a), HS_OK);
    TF_ASSERT_INT_EQ(a->status, APPT_SCHEDULED);

    /* double-booking same doctor (overlap) */
    {
        Appointment* b = create_appointment(2, 1, 1, mon1030 - 1, 30, "x");
        TF_ASSERT_INT_EQ(schedule_appointment(h, b), HS_ERR_CONFLICT);
        free_appointment(b);
    }
    /* patient clash with a different doctor (same time as appt 1) */
    {
        Appointment* b = create_appointment(2, 1, 2, mon10, 30, "x");
        TF_ASSERT_INT_EQ(schedule_appointment(h, b), HS_ERR_CONFLICT);
        free_appointment(b);
    }
    /* back-to-back is fine (no overlap): 10:30-11:00 with doctor 2.
     * NOTE: on success the hospital takes ownership of the appointment,
     * so it must NOT be freed here - free_hospital() cleans it up. */
    {
        Appointment* b = create_appointment(2, 1, 2, mon1030, 30, "x");
        TF_ASSERT_INT_EQ(schedule_appointment(h, b), HS_OK);
    }
    /* duplicate appointment id */
    {
        Appointment* b = create_appointment(1, 1, 2, mon1030 + 3600, 30, "x");
        TF_ASSERT_INT_EQ(schedule_appointment(h, b), HS_ERR_DUPLICATE);
        free_appointment(b);
    }
    /* outside working hours: next Saturday 10:00 */
    {
        Appointment* b = create_appointment(3, 1, 1,
                                            next_weekday_time(5, 10, 0),
                                            30, "x");
        TF_ASSERT_INT_EQ(schedule_appointment(h, b), HS_ERR_INVALID);
        free_appointment(b);
    }
    /* archived patient cannot book */
    update_patient_status(p, PATIENT_ARCHIVED);
    {
        Appointment* b = create_appointment(4, 1, 1, mon10 + 3600, 30, "x");
        TF_ASSERT_INT_EQ(schedule_appointment(h, b), HS_ERR_STATE);
        free_appointment(b);
    }
    free_hospital(h);
    TF_OK();
}

static void test_reschedule_cancel_status(void) {
    Hospital* h = create_hospital("T", "A", "P");
    time_t mon10 = next_weekday_time(0, 10, 0);
    time_t mon14 = next_weekday_time(0, 14, 0);
    Appointment* a = create_appointment(1, 1, 1, mon10, 30, "x");
    add_patient(h, mk_patient(1, "Pat"));
    add_doctor(h, mk_doctor(1, "Dr. One"));
    add_doctor(h, mk_doctor(2, "Dr. Two"));
    TF_ASSERT_INT_EQ(schedule_appointment(h, a), HS_OK);

    /* occupy 14:00-14:30 with doctor 2 for the same patient */
    {
        Appointment* b = create_appointment(2, 1, 2, mon14, 30, "x");
        TF_ASSERT_INT_EQ(schedule_appointment(h, b), HS_OK);
        /* moving appt 1 onto the occupied slot conflicts (same patient) */
        TF_ASSERT_INT_EQ(reschedule_appointment(h, 1, mon14),
                         HS_ERR_CONFLICT);
        /* moving it to a genuinely free slot (11:00) works */
        TF_ASSERT_INT_EQ(reschedule_appointment(h, 1, mon10 + 3600), HS_OK);
        TF_ASSERT(a->scheduled_at == mon10 + 3600);
    }

    /* cancel flow */
    TF_ASSERT_INT_EQ(cancel_appointment(h, 1, "patient called"), HS_OK);
    TF_ASSERT_INT_EQ(a->status, APPT_CANCELLED);
    TF_ASSERT_STR_EQ(a->cancel_reason, "patient called");
    TF_ASSERT_INT_EQ(cancel_appointment(h, 1, "again"), HS_ERR_STATE);
    TF_ASSERT_INT_EQ(complete_appointment(h, 1), HS_ERR_STATE);
    TF_ASSERT_INT_EQ(no_show_appointment(h, 1), HS_ERR_STATE);

    /* complete flow on second appointment; further transitions fail */
    TF_ASSERT_INT_EQ(complete_appointment(h, 2), HS_OK);
    TF_ASSERT_INT_EQ(reschedule_appointment(h, 2, mon10), HS_ERR_STATE);
    free_hospital(h);
    TF_OK();
}

static void test_listing_helpers(void) {
    Hospital* h = create_hospital("T", "A", "P");
    time_t mon10 = next_weekday_time(0, 10, 0);
    time_t tue10 = next_weekday_time(1, 10, 0);
    vec_appointment_ptr out;
    add_patient(h, mk_patient(1, "Pat"));
    add_doctor(h, mk_doctor(1, "Dr. One"));
    schedule_appointment(h,
                         create_appointment(1, 1, 1, mon10, 30, ""));
    schedule_appointment(h,
                         create_appointment(2, 1, 1, tue10, 30, ""));

    vec_appointment_ptr_init(&out);
    appointments_by_patient(h, 1, &out);
    TF_ASSERT_INT_EQ((int)out.count, 2);
    vec_appointment_ptr_clear(&out);

    appointments_by_doctor(h, 1, &out);
    TF_ASSERT_INT_EQ((int)out.count, 2);
    vec_appointment_ptr_clear(&out);

    /* per-day listings must not crash with NULL/empty input */
    appointments_by_doctor_day(h, 1, NULL, &out);
    vec_appointment_ptr_clear(&out);
    appointments_today(h, &out);
    vec_appointment_ptr_clear(&out);
    vec_appointment_ptr_clear(&out);
    free_hospital(h);
    TF_OK();
}

/* ---------------- visits ---------------- */

static void test_admit_discharge(void) {
    Hospital* h = create_hospital("T", "A", "P");
    Patient* p = mk_patient(1, "Admit Me");
    vec_visit_ptr visits;
    add_patient(h, p);

    /* discharge without admission */
    TF_ASSERT_INT_EQ(discharge_patient(h, 1), HS_ERR_STATE);

    TF_ASSERT_INT_EQ(admit_patient(h, 1, "surgery"), HS_OK);
    TF_ASSERT_INT_EQ(p->status, PATIENT_ACTIVE);

    /* double admission blocked */
    TF_ASSERT_INT_EQ(admit_patient(h, 1, "again"), HS_ERR_STATE);

    vec_visit_ptr_init(&visits);
    visits_by_patient(h, 1, &visits);
    TF_ASSERT_INT_EQ((int)visits.count, 1);
    TF_ASSERT_INT_EQ(visits.items[0]->discharged_at, 0);
    TF_ASSERT_STR_EQ(visits.items[0]->reason, "surgery");
    vec_visit_ptr_clear(&visits);

    TF_ASSERT_INT_EQ(discharge_patient(h, 1), HS_OK);
    TF_ASSERT_INT_EQ(p->status, PATIENT_DISCHARGED);
    vec_visit_ptr_init(&visits);
    visits_by_patient(h, 1, &visits);
    TF_ASSERT(visits.items[0]->discharged_at != 0);
    vec_visit_ptr_clear(&visits);

    /* archived patients cannot be admitted */
    update_patient_status(p, PATIENT_ARCHIVED);
    TF_ASSERT_INT_EQ(admit_patient(h, 1, "x"), HS_ERR_STATE);
    vec_visit_ptr_clear(&visits);
    free_hospital(h);
    TF_OK();
}

/* ---------------- medical records / prescriptions / labs ---------------- */

static void test_records_prescriptions_labs(void) {
    Hospital* h = create_hospital("T", "A", "P");
    MedicalRecord* r;
    Prescription* pr;
    LabTest* l;
    vec_medrec_ptr mr;
    vec_presc_ptr vp;
    vec_lab_ptr vl;
    add_patient(h, mk_patient(1, "Sick"));

    r = create_medical_record(1, 1, 1, 0, "Type 2 diabetes",
                              "Start metformin.", time(NULL));
    TF_ASSERT_INT_EQ(add_medical_record(h, r), HS_OK);
    TF_ASSERT_INT_EQ(add_medical_record(h, r), HS_ERR_DUPLICATE);
    {
        MedicalRecord* bad =
            create_medical_record(2, 99, 0, 0, "x", "", time(NULL));
        TF_ASSERT_INT_EQ(add_medical_record(h, bad), HS_ERR_NOT_FOUND);
        free_medical_record(bad);
    }

    pr = create_prescription(1, 1, 1, 0, time(NULL), "take with food");
    TF_ASSERT_INT_EQ(prescription_add_item(pr, "Metformin", "500 mg",
                                           "2x/day", 30, 60), HS_OK);
    TF_ASSERT_INT_EQ(pr->item_count, 1);
    TF_ASSERT_STR_EQ(pr->items[0].medicine, "Metformin");
    TF_ASSERT_INT_EQ(prescription_add_item(pr, "", "x", "x", 1, 1),
                     HS_ERR_INVALID);
    TF_ASSERT_INT_EQ(add_prescription(h, pr), HS_OK);

    l = create_lab_test(1, 1, 1, 0, "HbA1c", time(NULL));
    TF_ASSERT_INT_EQ(add_lab_test(h, l), HS_OK);
    TF_ASSERT_INT_EQ(l->status, LAB_REQUESTED);
    TF_ASSERT_INT_EQ(update_lab_status(l, LAB_COMPLETED, "7.2%"), 0);
    TF_ASSERT_STR_EQ(l->result, "7.2%");
    TF_ASSERT(l->completed_at != 0);
    TF_ASSERT(update_lab_status(l, LAB_CANCELLED, NULL) != 0); /* final */

    vec_medrec_ptr_init(&mr);
    records_by_patient(h, 1, &mr);
    TF_ASSERT_INT_EQ((int)mr.count, 1);
    vec_medrec_ptr_clear(&mr);

    vec_presc_ptr_init(&vp);
    prescriptions_by_patient(h, 1, &vp);
    TF_ASSERT_INT_EQ((int)vp.count, 1);
    vec_presc_ptr_clear(&vp);

    vec_lab_ptr_init(&vl);
    labs_by_patient(h, 1, &vl);
    TF_ASSERT_INT_EQ((int)vl.count, 1);
    vec_lab_ptr_clear(&vl);

    vec_medrec_ptr_clear(&mr);
    vec_presc_ptr_clear(&vp);
    vec_lab_ptr_clear(&vl);
    free_hospital(h);
    TF_OK();
}

/* ---------------- timeline ---------------- */

static void test_timeline(void) {
    Hospital* h = create_hospital("T", "A", "P");
    TimelineEvent* events = NULL;
    size_t count = 0, i;
    time_t mon10 = next_weekday_time(0, 10, 0);
    Patient* p = mk_patient(1, "Timeline");
    add_patient(h, p);
    add_doctor(h, mk_doctor(1, "Dr. One"));
    admit_patient(h, 1, "fever");
    schedule_appointment(h, create_appointment(1, 1, 1, mon10, 30, ""));
    discharge_patient(h, 1);
    add_medical_record(h, create_medical_record(1, 1, 1, 0, "flu", "",
                                                time(NULL)));
    {
        Prescription* pr = create_prescription(1, 1, 1, 0, time(NULL), "");
        prescription_add_item(pr, "Paracetamol", "500mg", "3x/day", 5, 15);
        add_prescription(h, pr);
    }
    add_lab_test(h, create_lab_test(1, 1, 1, 0, "CBC", time(NULL)));

    TF_ASSERT_INT_EQ(build_patient_timeline(h, 1, &events, &count), HS_OK);
    TF_ASSERT(events != NULL);
    TF_ASSERT(count >= 7); /* registration + admission + discharge + appt +
                              diagnosis + prescription + lab */
    /* strictly non-decreasing in time */
    for (i = 1; i < count; i++) {
        TF_ASSERT(events[i - 1].when <= events[i].when);
    }
    /* unknown patient */
    {
        TimelineEvent* ev2 = NULL;
        size_t n2 = 0;
        TF_ASSERT_INT_EQ(build_patient_timeline(h, 42, &ev2, &n2),
                         HS_ERR_NOT_FOUND);
    }
    free(events);
    free_hospital(h);
    TF_OK();
}

/* ---------------- file storage ---------------- */

static void test_storage_roundtrip(void) {
    Hospital* h = create_hospital("General", "1 Road", "555-0000");
    Hospital* loaded;
    Storage* st;
    time_t mon10 = next_weekday_time(0, 10, 0);
    Prescription* pr;

    add_patient(h, mk_patient(1, "Alice"));
    add_doctor(h, mk_doctor(1, "Dr. One"));
    schedule_appointment(h, create_appointment(1, 1, 1, mon10, 30, "visit"));
    admit_patient(h, 1, "observation");
    add_medical_record(h, create_medical_record(1, 1, 1, 0, "flu", "rest",
                                                time(NULL)));
    pr = create_prescription(1, 1, 1, 0, time(NULL), "note");
    prescription_add_item(pr, "Ibuprofen", "200mg", "3x/day", 7, 21);
    prescription_add_item(pr, "Vitamin D", "1000 IU", "1x/day", 30, 30);
    add_prescription(h, pr);
    add_lab_test(h, create_lab_test(1, 1, 1, 0, "CBC", time(NULL)));
    h->ids.next_patient = 50; /* registry must survive the roundtrip */

    st = storage_file_open("test_data_tmp");
    TF_ASSERT(st != NULL);
    TF_ASSERT_INT_EQ(storage_save(st, h), HS_OK);
    storage_close(st);

    loaded = create_hospital("", "", "");
    st = storage_file_open("test_data_tmp");
    TF_ASSERT(st != NULL);
    TF_ASSERT_INT_EQ(storage_load(st, loaded), HS_OK);
    storage_close(st);

    TF_ASSERT_STR_EQ(loaded->name, "General");
    TF_ASSERT_INT_EQ((int)loaded->patients.count, 1);
    TF_ASSERT_INT_EQ((int)loaded->doctors.count, 1);
    TF_ASSERT_INT_EQ((int)loaded->appointments.count, 1);
    TF_ASSERT_INT_EQ((int)loaded->visits.count, 1);
    TF_ASSERT_INT_EQ((int)loaded->medical_records.count, 1);
    TF_ASSERT_INT_EQ((int)loaded->prescriptions.count, 1);
    TF_ASSERT_INT_EQ((int)loaded->lab_tests.count, 1);

    TF_ASSERT_STR_EQ(loaded->patients.items[0]->name, "Alice");
    TF_ASSERT_STR_EQ(loaded->patients.items[0]->allergies, "penicillin");
    TF_ASSERT(loaded->appointments.items[0]->scheduled_at == mon10);
    TF_ASSERT_STR_EQ(loaded->appointments.items[0]->notes, "visit");
    TF_ASSERT_INT_EQ(loaded->prescriptions.items[0]->item_count, 2);
    TF_ASSERT_STR_EQ(loaded->prescriptions.items[0]->items[1].medicine,
                     "Vitamin D");
    TF_ASSERT(loaded->visits.items[0]->discharged_at == 0); /* still open */
    TF_ASSERT_INT_EQ(loaded->ids.next_patient, 50);

    free_hospital(h);
    free_hospital(loaded);
    TF_OK();
}

static void test_storage_missing_and_corrupt(void) {
    Storage* st;
    Hospital* h = create_hospital("", "", "");
    FILE* f;

    /* missing snapshot -> HS_ERR_NOT_FOUND */
    st = storage_file_open("test_data_missing");
    TF_ASSERT(st != NULL);
    TF_ASSERT_INT_EQ(storage_load(st, h), HS_ERR_NOT_FOUND);
    storage_close(st);

    /* corrupt snapshot -> HS_ERR_IO, hospital untouched */
    st = storage_file_open("test_data_tmp");
    TF_ASSERT(st != NULL);
    f = fopen("test_data_tmp/hospital.hsd", "wb");
    TF_ASSERT(f != NULL);
    fwrite("GARBAGE-NOT-A-SNAPSHOT", 1, 22, f);
    fclose(f);
    {
        Patient* p = mk_patient(7, "KeepMe");
        add_patient(h, p);
    }
    TF_ASSERT_INT_EQ(storage_load(st, h), HS_ERR_IO);
    /* failed load must not have cleared the hospital */
    TF_ASSERT_INT_EQ((int)h->patients.count, 1);
    storage_close(st);
    free_hospital(h);
    TF_OK();
}

void run_tests_hospital(void) {
    tf_begin_suite("hospital");
    test_hospital_create_free();
    test_patient_crud();
    test_dynamic_growth_beyond_old_limits();
    test_archive_instead_of_delete();
    test_searches();
    test_doctor_crud_and_schedule();
    test_schedule_validations_and_conflicts();
    test_reschedule_cancel_status();
    test_listing_helpers();
    test_admit_discharge();
    test_records_prescriptions_labs();
    test_timeline();
    test_storage_roundtrip();
    test_storage_missing_and_corrupt();
}




