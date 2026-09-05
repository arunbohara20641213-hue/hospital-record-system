/*
 * hospital.c - Service layer: collections + business rules.
 * Never prints; all outcomes are HsStatus codes.
 */

#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>

#include "hospital.h"
#include "util.h"

/* ---------------- lifecycle ---------------- */

Hospital* create_hospital(const char* name, const char* address,
                          const char* phone) {
    Hospital* h = (Hospital*)malloc(sizeof(Hospital));
    if (h == NULL) return NULL;
    memset(h, 0, sizeof *h);
    util_safe_copy(h->name, sizeof h->name, name);
    util_safe_copy(h->address, sizeof h->address, address);
    util_safe_copy(h->phone, sizeof h->phone, phone);
    vec_patient_ptr_init(&h->patients);
    vec_doctor_ptr_init(&h->doctors);
    vec_appointment_ptr_init(&h->appointments);
    vec_visit_ptr_init(&h->visits);
    vec_medrec_ptr_init(&h->medical_records);
    vec_presc_ptr_init(&h->prescriptions);
    vec_lab_ptr_init(&h->lab_tests);
    idgen_init(&h->ids);
    return h;
}

void hospital_clear(Hospital* h) {
    if (h == NULL) return;
    vec_patient_ptr_free(&h->patients, free_patient);
    vec_doctor_ptr_free(&h->doctors, free_doctor);
    vec_appointment_ptr_free(&h->appointments, free_appointment);
    vec_visit_ptr_free(&h->visits, free_visit);
    vec_medrec_ptr_free(&h->medical_records, free_medical_record);
    vec_presc_ptr_free(&h->prescriptions, free_prescription);
    vec_lab_ptr_free(&h->lab_tests, free_lab_test);
    idgen_init(&h->ids);
}

void free_hospital(Hospital* h) {
    if (h == NULL) return;
    hospital_clear(h);
    free(h);
}

void hospital_seed_ids(Hospital* h) {
    size_t i;
    if (h == NULL) return;
    for (i = 0; i < h->patients.count; i++)
        idgen_seed(&h->ids.next_patient, h->patients.items[i]->id);
    for (i = 0; i < h->doctors.count; i++)
        idgen_seed(&h->ids.next_doctor, h->doctors.items[i]->id);
    for (i = 0; i < h->appointments.count; i++)
        idgen_seed(&h->ids.next_appointment, h->appointments.items[i]->id);
    for (i = 0; i < h->visits.count; i++)
        idgen_seed(&h->ids.next_visit, h->visits.items[i]->id);
    for (i = 0; i < h->medical_records.count; i++)
        idgen_seed(&h->ids.next_record, h->medical_records.items[i]->id);
    for (i = 0; i < h->prescriptions.count; i++)
        idgen_seed(&h->ids.next_prescription, h->prescriptions.items[i]->id);
    for (i = 0; i < h->lab_tests.count; i++)
        idgen_seed(&h->ids.next_lab, h->lab_tests.items[i]->id);
}

/* ---------------- patients ---------------- */

HsStatus add_patient(Hospital* h, Patient* patient) {
    size_t i;
    if (h == NULL || patient == NULL) return HS_ERR_NULL;
    if (patient->id <= 0) return HS_ERR_INVALID;
    for (i = 0; i < h->patients.count; i++) {
        if (h->patients.items[i]->id == patient->id) return HS_ERR_DUPLICATE;
    }
    return vec_patient_ptr_push(&h->patients, patient);
}

Patient* get_patient(const Hospital* h, int patient_id) {
    size_t i;
    if (h == NULL) return NULL;
    for (i = 0; i < h->patients.count; i++) {
        if (h->patients.items[i]->id == patient_id)
            return h->patients.items[i];
    }
    return NULL;
}

HsStatus archive_patient(Hospital* h, int patient_id) {
    Patient* p = get_patient(h, patient_id);
    if (p == NULL) return HS_ERR_NOT_FOUND;
    if (p->status == PATIENT_ARCHIVED) return HS_ERR_STATE;
    update_patient_status(p, PATIENT_ARCHIVED);
    return HS_OK;
}

void find_patients_by_name(const Hospital* h, const char* query,
                           vec_patient_ptr* out) {
    size_t i;
    if (h == NULL || out == NULL) return;
    for (i = 0; i < h->patients.count; i++) {
        Patient* p = h->patients.items[i];
        if (p->status == PATIENT_ARCHIVED) continue;
        if (util_is_blank(query) || util_strcasestr(p->name, query) >= 0)
            vec_patient_ptr_push(out, p);
    }
}

void find_patients_by_phone(const Hospital* h, const char* phone,
                            vec_patient_ptr* out) {
    size_t i;
    if (h == NULL || out == NULL) return;
    for (i = 0; i < h->patients.count; i++) {
        Patient* p = h->patients.items[i];
        if (p->status == PATIENT_ARCHIVED) continue;
        if (util_strcasecmp(p->phone, phone) == 0)
            vec_patient_ptr_push(out, p);
    }
}

void find_patients_by_blood(const Hospital* h, const char* blood,
                            vec_patient_ptr* out) {
    size_t i;
    if (h == NULL || out == NULL) return;
    for (i = 0; i < h->patients.count; i++) {
        Patient* p = h->patients.items[i];
        if (p->status == PATIENT_ARCHIVED) continue;
        if (util_strcasecmp(p->blood_group, blood) == 0)
            vec_patient_ptr_push(out, p);
    }
}

/* ---------------- doctors ---------------- */

HsStatus add_doctor(Hospital* h, Doctor* doctor) {
    size_t i;
    if (h == NULL || doctor == NULL) return HS_ERR_NULL;
    if (doctor->id <= 0) return HS_ERR_INVALID;
    for (i = 0; i < h->doctors.count; i++) {
        if (h->doctors.items[i]->id == doctor->id) return HS_ERR_DUPLICATE;
    }
    return vec_doctor_ptr_push(&h->doctors, doctor);
}

Doctor* get_doctor(const Hospital* h, int doctor_id) {
    size_t i;
    if (h == NULL) return NULL;
    for (i = 0; i < h->doctors.count; i++) {
        if (h->doctors.items[i]->id == doctor_id)
            return h->doctors.items[i];
    }
    return NULL;
}

HsStatus archive_doctor(Hospital* h, int doctor_id) {
    Doctor* d = get_doctor(h, doctor_id);
    if (d == NULL) return HS_ERR_NOT_FOUND;
    if (d->status == DOCTOR_ARCHIVED) return HS_ERR_STATE;
    update_doctor_status(d, DOCTOR_ARCHIVED);
    return HS_OK;
}

void find_doctors_by_specialization(const Hospital* h, const char* query,
                                    vec_doctor_ptr* out) {
    size_t i;
    if (h == NULL || out == NULL) return;
    for (i = 0; i < h->doctors.count; i++) {
        Doctor* d = h->doctors.items[i];
        if (d->status == DOCTOR_ARCHIVED) continue;
        if (util_is_blank(query) ||
            util_strcasestr(d->specialization, query) >= 0) {
            vec_doctor_ptr_push(out, d);
        }
    }
}

/* ---------------- appointments ---------------- */

static HsStatus appt_conflict_check(const Hospital* h,
                                    const Appointment* appt,
                                    int exclude_id) {
    size_t i;
    for (i = 0; i < h->appointments.count; i++) {
        const Appointment* o = h->appointments.items[i];
        if (o->id == exclude_id) continue;
        if (o->status != APPT_SCHEDULED) continue;
        if (o->doctor_id == appt->doctor_id ||
            o->patient_id == appt->patient_id) {
            if (appointment_overlaps(o, appt->scheduled_at,
                                     appt->duration_minutes)) {
                return HS_ERR_CONFLICT;
            }
        }
    }
    return HS_OK;
}

/* Working-hours validation shared by schedule and reschedule. */
static HsStatus appt_working_hours_check(const Doctor* doc,
                                         const Appointment* appt) {
    DateTime dt;
    dt_from_time_t(appt->scheduled_at, &dt);
    if (!doctor_works_on_weekday(doc, dt_weekday_mon0(&dt)))
        return HS_ERR_INVALID;
    if (!doctor_works_at_minute(doc, dt_minutes_of_day(&dt)))
        return HS_ERR_INVALID;
    return HS_OK;
}

HsStatus schedule_appointment(Hospital* h, Appointment* appt) {
    Doctor* doc;
    Patient* pat;
    HsStatus st;
    if (h == NULL || appt == NULL) return HS_ERR_NULL;
    if (appt->id <= 0) return HS_ERR_INVALID;
    if (get_appointment(h, appt->id) != NULL) return HS_ERR_DUPLICATE;

    pat = get_patient(h, appt->patient_id);
    if (pat == NULL) return HS_ERR_NOT_FOUND;
    if (pat->status == PATIENT_ARCHIVED) return HS_ERR_STATE;

    doc = get_doctor(h, appt->doctor_id);
    if (doc == NULL) return HS_ERR_NOT_FOUND;
    if (doc->status == DOCTOR_ARCHIVED) return HS_ERR_STATE;
    if (doc->status == DOCTOR_ON_LEAVE) return HS_ERR_STATE;

    st = appt_working_hours_check(doc, appt);
    if (st != HS_OK) return st;

    st = appt_conflict_check(h, appt, 0);
    if (st != HS_OK) return st;

    return vec_appointment_ptr_push(&h->appointments, appt);
}

Appointment* get_appointment(const Hospital* h, int appointment_id) {
    size_t i;
    if (h == NULL) return NULL;
    for (i = 0; i < h->appointments.count; i++) {
        if (h->appointments.items[i]->id == appointment_id)
            return h->appointments.items[i];
    }
    return NULL;
}

HsStatus reschedule_appointment(Hospital* h, int appointment_id,
                                time_t new_when) {
    Appointment* appt = get_appointment(h, appointment_id);
    Doctor* doc;
    HsStatus st;
    if (h == NULL) return HS_ERR_NULL;
    if (appt == NULL) return HS_ERR_NOT_FOUND;
    if (appt->status != APPT_SCHEDULED) return HS_ERR_STATE;

    doc = get_doctor(h, appt->doctor_id);
    if (doc == NULL) return HS_ERR_NOT_FOUND;
    if (doc->status == DOCTOR_ARCHIVED || doc->status == DOCTOR_ON_LEAVE)
        return HS_ERR_STATE;

    /* Validate the new time via a temporary probe before mutating. */
    {
        Appointment probe = *appt;
        probe.scheduled_at = new_when;
        st = appt_working_hours_check(doc, &probe);
        if (st != HS_OK) return st;
        st = appt_conflict_check(h, &probe, appointment_id);
        if (st != HS_OK) return st;
    }

    appt->scheduled_at = new_when;
    appointment_set_updated(appt);
    return HS_OK;
}

HsStatus cancel_appointment(Hospital* h, int appointment_id,
                            const char* reason) {
    Appointment* appt = get_appointment(h, appointment_id);
    if (h == NULL) return HS_ERR_NULL;
    if (appt == NULL) return HS_ERR_NOT_FOUND;
    if (appt->status != APPT_SCHEDULED) return HS_ERR_STATE;
    appt->status = APPT_CANCELLED;
    util_safe_copy(appt->cancel_reason, sizeof appt->cancel_reason, reason);
    appointment_set_updated(appt);
    return HS_OK;
}

HsStatus complete_appointment(Hospital* h, int appointment_id) {
    Appointment* appt = get_appointment(h, appointment_id);
    if (h == NULL) return HS_ERR_NULL;
    if (appt == NULL) return HS_ERR_NOT_FOUND;
    if (appt->status != APPT_SCHEDULED) return HS_ERR_STATE;
    appt->status = APPT_COMPLETED;
    appointment_set_updated(appt);
    return HS_OK;
}

HsStatus no_show_appointment(Hospital* h, int appointment_id) {
    Appointment* appt = get_appointment(h, appointment_id);
    if (h == NULL) return HS_ERR_NULL;
    if (appt == NULL) return HS_ERR_NOT_FOUND;
    if (appt->status != APPT_SCHEDULED) return HS_ERR_STATE;
    appt->status = APPT_NO_SHOW;
    appointment_set_updated(appt);
    return HS_OK;
}

void appointments_by_patient(const Hospital* h, int patient_id,
                             vec_appointment_ptr* out) {
    size_t i;
    if (h == NULL || out == NULL) return;
    for (i = 0; i < h->appointments.count; i++) {
        if (h->appointments.items[i]->patient_id == patient_id)
            vec_appointment_ptr_push(out, h->appointments.items[i]);
    }
}

void appointments_by_doctor(const Hospital* h, int doctor_id,
                            vec_appointment_ptr* out) {
    size_t i;
    if (h == NULL || out == NULL) return;
    for (i = 0; i < h->appointments.count; i++) {
        if (h->appointments.items[i]->doctor_id == doctor_id)
            vec_appointment_ptr_push(out, h->appointments.items[i]);
    }
}

void appointments_today(const Hospital* h, vec_appointment_ptr* out) {
    DateTime today;
    size_t i;
    if (h == NULL || out == NULL) return;
    dt_today(&today);
    for (i = 0; i < h->appointments.count; i++) {
        Appointment* a = h->appointments.items[i];
        DateTime when;
        dt_from_time_t(a->scheduled_at, &when);
        if (dt_same_date(&when, &today)) vec_appointment_ptr_push(out, a);
    }
}

void appointments_by_doctor_day(const Hospital* h, int doctor_id,
                                const DateTime* day,
                                vec_appointment_ptr* out) {
    size_t i;
    if (h == NULL || out == NULL || day == NULL) return;
    for (i = 0; i < h->appointments.count; i++) {
        Appointment* a = h->appointments.items[i];
        DateTime when;
        if (a->doctor_id != doctor_id) continue;
        dt_from_time_t(a->scheduled_at, &when);
        if (dt_same_date(&when, day)) vec_appointment_ptr_push(out, a);
    }
}

/* ---------------- visits (admission/discharge history) ---------------- */

static int has_open_visit(const Hospital* h, int patient_id) {
    size_t i;
    for (i = 0; i < h->visits.count; i++) {
        const Visit* v = h->visits.items[i];
        if (v->patient_id == patient_id && v->discharged_at == 0) return 1;
    }
    return 0;
}

HsStatus admit_patient(Hospital* h, int patient_id, const char* reason) {
    Patient* p;
    Visit* v;
    HsStatus st;
    if (h == NULL) return HS_ERR_NULL;
    p = get_patient(h, patient_id);
    if (p == NULL) return HS_ERR_NOT_FOUND;
    if (p->status == PATIENT_ARCHIVED) return HS_ERR_STATE;
    if (has_open_visit(h, patient_id)) return HS_ERR_STATE;

    v = create_visit(idgen_next(&h->ids.next_visit), patient_id, time(NULL),
                     reason);
    if (v == NULL) return HS_ERR_ALLOC;
    st = vec_visit_ptr_push(&h->visits, v);
    if (st != HS_OK) {
        free_visit(v);
        return st;
    }
    if (p->status != PATIENT_CRITICAL) update_patient_status(p, PATIENT_ACTIVE);
    return HS_OK;
}

HsStatus discharge_patient(Hospital* h, int patient_id) {
    Patient* p;
    Visit* open = NULL;
    size_t i;
    if (h == NULL) return HS_ERR_NULL;
    p = get_patient(h, patient_id);
    if (p == NULL) return HS_ERR_NOT_FOUND;
    if (p->status == PATIENT_ARCHIVED) return HS_ERR_STATE;

    for (i = 0; i < h->visits.count; i++) {
        Visit* v = h->visits.items[i];
        if (v->patient_id == patient_id && v->discharged_at == 0) open = v;
    }
    if (open == NULL) return HS_ERR_STATE; /* no open admission */

    open->discharged_at = time(NULL);
    update_patient_status(p, PATIENT_DISCHARGED);
    return HS_OK;
}

void visits_by_patient(const Hospital* h, int patient_id,
                       vec_visit_ptr* out) {
    size_t i;
    if (h == NULL || out == NULL) return;
    for (i = 0; i < h->visits.count; i++) {
        if (h->visits.items[i]->patient_id == patient_id)
            vec_visit_ptr_push(out, h->visits.items[i]);
    }
}

/* ------------- medical records / prescriptions / labs ------------- */

HsStatus add_medical_record(Hospital* h, MedicalRecord* rec) {
    size_t i;
    if (h == NULL || rec == NULL) return HS_ERR_NULL;
    if (rec->id <= 0) return HS_ERR_INVALID;
    if (get_patient(h, rec->patient_id) == NULL) return HS_ERR_NOT_FOUND;
    for (i = 0; i < h->medical_records.count; i++) {
        if (h->medical_records.items[i]->id == rec->id)
            return HS_ERR_DUPLICATE;
    }
    return vec_medrec_ptr_push(&h->medical_records, rec);
}

void records_by_patient(const Hospital* h, int patient_id,
                        vec_medrec_ptr* out) {
    size_t i;
    if (h == NULL || out == NULL) return;
    for (i = 0; i < h->medical_records.count; i++) {
        if (h->medical_records.items[i]->patient_id == patient_id)
            vec_medrec_ptr_push(out, h->medical_records.items[i]);
    }
}

HsStatus add_prescription(Hospital* h, Prescription* presc) {
    size_t i;
    if (h == NULL || presc == NULL) return HS_ERR_NULL;
    if (presc->id <= 0) return HS_ERR_INVALID;
    if (get_patient(h, presc->patient_id) == NULL) return HS_ERR_NOT_FOUND;
    for (i = 0; i < h->prescriptions.count; i++) {
        if (h->prescriptions.items[i]->id == presc->id)
            return HS_ERR_DUPLICATE;
    }
    return vec_presc_ptr_push(&h->prescriptions, presc);
}

void prescriptions_by_patient(const Hospital* h, int patient_id,
                              vec_presc_ptr* out) {
    size_t i;
    if (h == NULL || out == NULL) return;
    for (i = 0; i < h->prescriptions.count; i++) {
        if (h->prescriptions.items[i]->patient_id == patient_id)
            vec_presc_ptr_push(out, h->prescriptions.items[i]);
    }
}

HsStatus add_lab_test(Hospital* h, LabTest* lab) {
    size_t i;
    if (h == NULL || lab == NULL) return HS_ERR_NULL;
    if (lab->id <= 0) return HS_ERR_INVALID;
    if (get_patient(h, lab->patient_id) == NULL) return HS_ERR_NOT_FOUND;
    for (i = 0; i < h->lab_tests.count; i++) {
        if (h->lab_tests.items[i]->id == lab->id) return HS_ERR_DUPLICATE;
    }
    return vec_lab_ptr_push(&h->lab_tests, lab);
}

void labs_by_patient(const Hospital* h, int patient_id, vec_lab_ptr* out) {
    size_t i;
    if (h == NULL || out == NULL) return;
    for (i = 0; i < h->lab_tests.count; i++) {
        if (h->lab_tests.items[i]->patient_id == patient_id)
            vec_lab_ptr_push(out, h->lab_tests.items[i]);
    }
}

LabTest* get_lab_test(const Hospital* h, int lab_id) {
    size_t i;
    if (h == NULL) return NULL;
    for (i = 0; i < h->lab_tests.count; i++) {
        if (h->lab_tests.items[i]->id == lab_id) return h->lab_tests.items[i];
    }
    return NULL;
}

/* ---------------- patient timeline ---------------- */

typedef struct {
    TimelineEvent* items;
    size_t count;
    size_t capacity;
} TlBuffer;

static HsStatus tl_push(TlBuffer* b, TimelineKind kind, time_t when,
                        int ref_id, const char* fmt, ...) {
    TimelineEvent* ev;
    va_list ap;
    if (b->count >= b->capacity) {
        size_t ncap = (b->capacity == 0) ? 16 : b->capacity * 2;
        TimelineEvent* grown =
            (TimelineEvent*)realloc(b->items, ncap * sizeof(TimelineEvent));
        if (grown == NULL) return HS_ERR_ALLOC;
        b->items = grown;
        b->capacity = ncap;
    }
    ev = &b->items[b->count++];
    ev->kind = kind;
    ev->when = when;
    ev->ref_id = ref_id;
    va_start(ap, fmt);
    vsnprintf(ev->summary, sizeof ev->summary, fmt, ap);
    va_end(ap);
    return HS_OK;
}

static int tl_cmp(const void* pa, const void* pb) {
    const TimelineEvent* a = (const TimelineEvent*)pa;
    const TimelineEvent* b = (const TimelineEvent*)pb;
    if (a->when < b->when) return -1;
    if (a->when > b->when) return 1;
    return 0;
}

HsStatus build_patient_timeline(const Hospital* h, int patient_id,
                                TimelineEvent** out_events,
                                size_t* out_count) {
    TlBuffer buf;
    Patient* p;
    size_t i;
    HsStatus st = HS_OK;

    if (h == NULL || out_events == NULL || out_count == NULL)
        return HS_ERR_NULL;
    *out_events = NULL;
    *out_count = 0;

    p = get_patient(h, patient_id);
    if (p == NULL) return HS_ERR_NOT_FOUND;

    buf.items = NULL;
    buf.count = 0;
    buf.capacity = 0;

    st = tl_push(&buf, TL_REGISTERED, p->created_at, p->id,
                 "Registered as patient (status: %s)",
                 patient_status_str(p->status));
    if (st != HS_OK) goto fail;

    for (i = 0; i < h->visits.count; i++) {
        const Visit* v = h->visits.items[i];
        if (v->patient_id != patient_id) continue;
        st = tl_push(&buf, TL_VISIT, v->admitted_at, v->id,
                     "Admission: %s", v->reason[0] ? v->reason : "-");
        if (st != HS_OK) goto fail;
        if (v->discharged_at != 0) {
            st = tl_push(&buf, TL_VISIT, v->discharged_at, v->id,
                         "Discharged (visit #%d)", v->id);
            if (st != HS_OK) goto fail;
        }
    }

    for (i = 0; i < h->appointments.count; i++) {
        const Appointment* a = h->appointments.items[i];
        const Doctor* d;
        if (a->patient_id != patient_id) continue;
        d = get_doctor(h, a->doctor_id);
        st = tl_push(&buf, TL_APPOINTMENT, a->scheduled_at, a->id,
                     "Appointment with %s - %s",
                     d != NULL ? d->name : "unknown doctor",
                     appointment_status_str(a->status));
        if (st != HS_OK) goto fail;
    }

    for (i = 0; i < h->medical_records.count; i++) {
        const MedicalRecord* r = h->medical_records.items[i];
        if (r->patient_id != patient_id) continue;
        st = tl_push(&buf, TL_DIAGNOSIS, r->recorded_at, r->id,
                     "Diagnosis: %s", r->diagnosis[0] ? r->diagnosis : "-");
        if (st != HS_OK) goto fail;
    }

    for (i = 0; i < h->prescriptions.count; i++) {
        const Prescription* pr = h->prescriptions.items[i];
        if (pr->patient_id != patient_id) continue;
        st = tl_push(&buf, TL_PRESCRIPTION, pr->issued_at, pr->id,
                     "Prescription #%d issued (%d medicine%s)", pr->id,
                     pr->item_count, pr->item_count == 1 ? "" : "s");
        if (st != HS_OK) goto fail;
    }

    for (i = 0; i < h->lab_tests.count; i++) {
        const LabTest* l = h->lab_tests.items[i];
        if (l->patient_id != patient_id) continue;
        st = tl_push(&buf, TL_LAB, l->requested_at, l->id,
                     "Lab test '%s' - %s", l->test_name,
                     lab_status_str(l->status));
        if (st != HS_OK) goto fail;
    }

    if (buf.count > 0) {
        qsort(buf.items, buf.count, sizeof(TimelineEvent), tl_cmp);
    }
    *out_events = buf.items;
    *out_count = buf.count;
    return HS_OK;

fail:
    free(buf.items);
    return st;
}






