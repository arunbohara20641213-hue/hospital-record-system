/*
 * storage_file.c - Versioned binary snapshot persistence (legacy backend).
 *
 * Format (all integers little-endian as written by the host, fixed-width):
 *   magic "HRSD" | version u32
 *   meta: name, address, phone (u32 length + bytes each)
 *   sections: patients, doctors, appointments, visits, records,
 *             prescriptions (+items), labs, id registry
 *
 * load() validates every read and REPLACES the hospital contents only
 * after the whole file parsed successfully - a truncated or corrupt
 * snapshot can never poison a loaded hospital (the old code wrote
 * attacker-controlled counts straight into fixed arrays).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "storage.h"
#include "util.h"

#define HSD_MAGIC_0 'H'
#define HSD_MAGIC_1 'R'
#define HSD_MAGIC_2 'S'
#define HSD_MAGIC_3 'D'
#define HSD_VERSION 1u

typedef struct StorageFile {
    Storage base;
    char dir[HS_PATH_LEN];
} StorageFile;

/* ---------- primitive writers/readers ---------- */

static HsStatus wr_u32(FILE* f, uint32_t v) {
    return fwrite(&v, sizeof v, 1, f) == 1 ? HS_OK : HS_ERR_IO;
}

static HsStatus wr_i64(FILE* f, int64_t v) {
    return fwrite(&v, sizeof v, 1, f) == 1 ? HS_OK : HS_ERR_IO;
}

static HsStatus wr_dbl(FILE* f, double v) {
    return fwrite(&v, sizeof v, 1, f) == 1 ? HS_OK : HS_ERR_IO;
}

static HsStatus wr_str(FILE* f, const char* s) {
    uint32_t len = (uint32_t)(s != NULL ? strlen(s) : 0);
    HsStatus st = wr_u32(f, len);
    if (st != HS_OK) return st;
    if (len > 0 && fwrite(s, 1, len, f) != len) return HS_ERR_IO;
    return HS_OK;
}

static HsStatus rd_u32(FILE* f, uint32_t* v) {
    return fread(v, sizeof *v, 1, f) == 1 ? HS_OK : HS_ERR_IO;
}

static HsStatus rd_i64(FILE* f, int64_t* v) {
    return fread(v, sizeof *v, 1, f) == 1 ? HS_OK : HS_ERR_IO;
}

static HsStatus rd_dbl(FILE* f, double* v) {
    return fread(v, sizeof *v, 1, f) == 1 ? HS_OK : HS_ERR_IO;
}

static HsStatus rd_str(FILE* f, char* buf, size_t cap) {
    uint32_t len;
    if (rd_u32(f, &len) != HS_OK) return HS_ERR_IO;
    if (len >= cap) return HS_ERR_IO; /* corrupt: string longer than field */
    if (len > 0 && fread(buf, 1, len, f) != len) return HS_ERR_IO;
    buf[len] = '\0';
    return HS_OK;
}

/* ---------- section: patients ---------- */

static HsStatus wr_patient(FILE* f, const Patient* p) {
    HsStatus st;
    st = wr_i64(f, p->id);                    if (st) return st;
    st = wr_str(f, p->name);                  if (st) return st;
    st = wr_i64(f, p->age);                   if (st) return st;
    st = wr_str(f, p->gender);                if (st) return st;
    st = wr_str(f, p->address);               if (st) return st;
    st = wr_str(f, p->phone);                 if (st) return st;
    st = wr_str(f, p->email);                 if (st) return st;
    st = wr_str(f, p->blood_group);           if (st) return st;
    st = wr_str(f, p->allergies);             if (st) return st;
    st = wr_str(f, p->emergency_name);        if (st) return st;
    st = wr_str(f, p->emergency_phone);       if (st) return st;
    st = wr_str(f, p->medical_history);       if (st) return st;
    st = wr_i64(f, (int64_t)p->status);       if (st) return st;
    st = wr_i64(f, (int64_t)p->created_at);   if (st) return st;
    return wr_i64(f, (int64_t)p->updated_at);
}

static HsStatus rd_patient(FILE* f, Patient* p) {
    int64_t tmp;
    HsStatus st;
    memset(p, 0, sizeof *p);
    st = rd_i64(f, &tmp);                      if (st) return st;
    p->id = (int)tmp;
    st = rd_str(f, p->name, sizeof p->name);   if (st) return st;
    st = rd_i64(f, &tmp);                      if (st) return st;
    p->age = (int)tmp;
    st = rd_str(f, p->gender, sizeof p->gender);          if (st) return st;
    st = rd_str(f, p->address, sizeof p->address);        if (st) return st;
    st = rd_str(f, p->phone, sizeof p->phone);            if (st) return st;
    st = rd_str(f, p->email, sizeof p->email);            if (st) return st;
    st = rd_str(f, p->blood_group, sizeof p->blood_group);
    if (st) return st;
    st = rd_str(f, p->allergies, sizeof p->allergies);    if (st) return st;
    st = rd_str(f, p->emergency_name, sizeof p->emergency_name);
    if (st) return st;
    st = rd_str(f, p->emergency_phone, sizeof p->emergency_phone);
    if (st) return st;
    st = rd_str(f, p->medical_history, sizeof p->medical_history);
    if (st) return st;
    st = rd_i64(f, &tmp);                      if (st) return st;
    p->status = (PatientStatus)tmp;
    st = rd_i64(f, &tmp);                      if (st) return st;
    p->created_at = (time_t)tmp;
    st = rd_i64(f, &tmp);                      if (st) return st;
    p->updated_at = (time_t)tmp;
    return HS_OK;
}

/* ---------- section: doctors ---------- */

static HsStatus wr_doctor(FILE* f, const Doctor* d) {
    HsStatus st;
    st = wr_i64(f, d->id);                  if (st) return st;
    st = wr_str(f, d->name);                if (st) return st;
    st = wr_str(f, d->specialization);      if (st) return st;
    st = wr_str(f, d->qualification);       if (st) return st;
    st = wr_str(f, d->phone);               if (st) return st;
    st = wr_str(f, d->email);               if (st) return st;
    st = wr_i64(f, d->experience_years);    if (st) return st;
    st = wr_dbl(f, d->consultation_fee);    if (st) return st;
    st = wr_i64(f, (int64_t)d->work_days);  if (st) return st;
    st = wr_i64(f, d->work_start_min);      if (st) return st;
    st = wr_i64(f, d->work_end_min);        if (st) return st;
    st = wr_i64(f, d->slot_minutes);        if (st) return st;
    st = wr_i64(f, (int64_t)d->status);     if (st) return st;
    st = wr_i64(f, (int64_t)d->created_at); if (st) return st;
    return wr_i64(f, (int64_t)d->updated_at);
}

static HsStatus rd_doctor(FILE* f, Doctor* d) {
    int64_t tmp;
    HsStatus st;
    memset(d, 0, sizeof *d);
    st = rd_i64(f, &tmp); d->id = (int)tmp;                    if (st) return st;
    st = rd_str(f, d->name, sizeof d->name);                   if (st) return st;
    st = rd_str(f, d->specialization, sizeof d->specialization);
    if (st) return st;
    st = rd_str(f, d->qualification, sizeof d->qualification);
    if (st) return st;
    st = rd_str(f, d->phone, sizeof d->phone);                 if (st) return st;
    st = rd_str(f, d->email, sizeof d->email);                 if (st) return st;
    st = rd_i64(f, &tmp); d->experience_years = (int)tmp;      if (st) return st;
    st = rd_dbl(f, &d->consultation_fee);                      if (st) return st;
    st = rd_i64(f, &tmp); d->work_days = (unsigned)tmp;        if (st) return st;
    st = rd_i64(f, &tmp); d->work_start_min = (int)tmp;        if (st) return st;
    st = rd_i64(f, &tmp); d->work_end_min = (int)tmp;          if (st) return st;
    st = rd_i64(f, &tmp); d->slot_minutes = (int)tmp;          if (st) return st;
    st = rd_i64(f, &tmp); d->status = (DoctorStatus)tmp;       if (st) return st;
    st = rd_i64(f, &tmp); d->created_at = (time_t)tmp;         if (st) return st;
    st = rd_i64(f, &tmp); d->updated_at = (time_t)tmp;         if (st) return st;
    return HS_OK;
}

/* ---------- section: prescriptions (needs explicit items) ---------- */

static HsStatus wr_prescription(FILE* f, const Prescription* p) {
    uint32_t i;
    HsStatus st;
    st = wr_i64(f, p->id);                     if (st) return st;
    st = wr_i64(f, p->patient_id);             if (st) return st;
    st = wr_i64(f, p->doctor_id);              if (st) return st;
    st = wr_i64(f, p->appointment_id);         if (st) return st;
    st = wr_u32(f, (uint32_t)p->item_count);   if (st) return st;
    st = wr_str(f, p->notes);                  if (st) return st;
    st = wr_i64(f, (int64_t)p->issued_at);     if (st) return st;
    st = wr_i64(f, (int64_t)p->created_at);    if (st) return st;
    st = wr_i64(f, (int64_t)p->updated_at);    if (st) return st;
    for (i = 0; i < (uint32_t)p->item_count; i++) {
        const PrescriptionItem* it = &p->items[i];
        st = wr_str(f, it->medicine);          if (st) return st;
        st = wr_str(f, it->dosage);            if (st) return st;
        st = wr_str(f, it->frequency);         if (st) return st;
        st = wr_i64(f, it->duration_days);     if (st) return st;
        st = wr_i64(f, it->quantity);          if (st) return st;
    }
    return HS_OK;
}

static HsStatus rd_prescription(FILE* f, Prescription* p) {
    int64_t tmp;
    uint32_t i, item_count;
    HsStatus st;
    memset(p, 0, sizeof *p);
    st = rd_i64(f, &tmp); p->id = (int)tmp;                 if (st) return st;
    st = rd_i64(f, &tmp); p->patient_id = (int)tmp;         if (st) return st;
    st = rd_i64(f, &tmp); p->doctor_id = (int)tmp;          if (st) return st;
    st = rd_i64(f, &tmp); p->appointment_id = (int)tmp;     if (st) return st;
    st = rd_u32(f, &item_count);                            if (st) return st;
    st = rd_str(f, p->notes, sizeof p->notes);              if (st) return st;
    st = rd_i64(f, &tmp); p->issued_at = (time_t)tmp;       if (st) return st;
    st = rd_i64(f, &tmp); p->created_at = (time_t)tmp;      if (st) return st;
    st = rd_i64(f, &tmp); p->updated_at = (time_t)tmp;      if (st) return st;
    for (i = 0; i < item_count; i++) {
        char med[HS_MED_LEN], dos[HS_DOSAGE_LEN], frq[HS_FREQ_LEN];
        int64_t dur, qty;
        st = rd_str(f, med, sizeof med);                    if (st) return st;
        st = rd_str(f, dos, sizeof dos);                    if (st) return st;
        st = rd_str(f, frq, sizeof frq);                    if (st) return st;
        st = rd_i64(f, &dur);                               if (st) return st;
        st = rd_i64(f, &qty);                               if (st) return st;
        st = prescription_add_item(p, med, dos, frq, (int)dur, (int)qty);
        if (st != HS_OK) return st;
    }
    return HS_OK;
}

/* ---------- generic field-list sections ----------
 * appointments / visits / records / labs are flat records; serialize
 * them field-by-field with the same primitives. */

static HsStatus wr_appointment(FILE* f, const Appointment* a) {
    HsStatus st;
    st = wr_i64(f, a->id);                     if (st) return st;
    st = wr_i64(f, a->patient_id);             if (st) return st;
    st = wr_i64(f, a->doctor_id);              if (st) return st;
    st = wr_i64(f, (int64_t)a->scheduled_at);  if (st) return st;
    st = wr_i64(f, a->duration_minutes);       if (st) return st;
    st = wr_str(f, a->notes);                  if (st) return st;
    st = wr_str(f, a->cancel_reason);          if (st) return st;
    st = wr_i64(f, (int64_t)a->status);        if (st) return st;
    st = wr_i64(f, (int64_t)a->created_at);    if (st) return st;
    return wr_i64(f, (int64_t)a->updated_at);
}

static HsStatus rd_appointment(FILE* f, Appointment* a) {
    int64_t tmp;
    HsStatus st;
    memset(a, 0, sizeof *a);
    st = rd_i64(f, &tmp); a->id = (int)tmp;                    if (st) return st;
    st = rd_i64(f, &tmp); a->patient_id = (int)tmp;            if (st) return st;
    st = rd_i64(f, &tmp); a->doctor_id = (int)tmp;             if (st) return st;
    st = rd_i64(f, &tmp); a->scheduled_at = (time_t)tmp;       if (st) return st;
    st = rd_i64(f, &tmp); a->duration_minutes = (int)tmp;      if (st) return st;
    st = rd_str(f, a->notes, sizeof a->notes);                 if (st) return st;
    st = rd_str(f, a->cancel_reason, sizeof a->cancel_reason);
    if (st) return st;
    st = rd_i64(f, &tmp); a->status = (AppointmentStatus)tmp;  if (st) return st;
    st = rd_i64(f, &tmp); a->created_at = (time_t)tmp;         if (st) return st;
    st = rd_i64(f, &tmp); a->updated_at = (time_t)tmp;         if (st) return st;
    return HS_OK;
}

static HsStatus wr_visit(FILE* f, const Visit* v) {
    HsStatus st;
    st = wr_i64(f, v->id);                     if (st) return st;
    st = wr_i64(f, v->patient_id);             if (st) return st;
    st = wr_i64(f, (int64_t)v->admitted_at);   if (st) return st;
    st = wr_i64(f, (int64_t)v->discharged_at); if (st) return st;
    return wr_str(f, v->reason);
}

static HsStatus rd_visit(FILE* f, Visit* v) {
    int64_t tmp;
    HsStatus st;
    memset(v, 0, sizeof *v);
    st = rd_i64(f, &tmp); v->id = (int)tmp;                    if (st) return st;
    st = rd_i64(f, &tmp); v->patient_id = (int)tmp;            if (st) return st;
    st = rd_i64(f, &tmp); v->admitted_at = (time_t)tmp;        if (st) return st;
    st = rd_i64(f, &tmp); v->discharged_at = (time_t)tmp;      if (st) return st;
    return rd_str(f, v->reason, sizeof v->reason);
}

static HsStatus wr_record(FILE* f, const MedicalRecord* r) {
    HsStatus st;
    st = wr_i64(f, r->id);                     if (st) return st;
    st = wr_i64(f, r->patient_id);             if (st) return st;
    st = wr_i64(f, r->doctor_id);              if (st) return st;
    st = wr_i64(f, r->appointment_id);         if (st) return st;
    st = wr_str(f, r->diagnosis);              if (st) return st;
    st = wr_str(f, r->clinical_notes);         if (st) return st;
    st = wr_i64(f, (int64_t)r->recorded_at);   if (st) return st;
    st = wr_i64(f, (int64_t)r->created_at);    if (st) return st;
    return wr_i64(f, (int64_t)r->updated_at);
}

static HsStatus rd_record(FILE* f, MedicalRecord* r) {
    int64_t tmp;
    HsStatus st;
    memset(r, 0, sizeof *r);
    st = rd_i64(f, &tmp); r->id = (int)tmp;                    if (st) return st;
    st = rd_i64(f, &tmp); r->patient_id = (int)tmp;            if (st) return st;
    st = rd_i64(f, &tmp); r->doctor_id = (int)tmp;             if (st) return st;
    st = rd_i64(f, &tmp); r->appointment_id = (int)tmp;        if (st) return st;
    st = rd_str(f, r->diagnosis, sizeof r->diagnosis);         if (st) return st;
    st = rd_str(f, r->clinical_notes, sizeof r->clinical_notes);
    if (st) return st;
    st = rd_i64(f, &tmp); r->recorded_at = (time_t)tmp;        if (st) return st;
    st = rd_i64(f, &tmp); r->created_at = (time_t)tmp;         if (st) return st;
    st = rd_i64(f, &tmp); r->updated_at = (time_t)tmp;         if (st) return st;
    return HS_OK;
}

static HsStatus wr_lab(FILE* f, const LabTest* l) {
    HsStatus st;
    st = wr_i64(f, l->id);                     if (st) return st;
    st = wr_i64(f, l->patient_id);             if (st) return st;
    st = wr_i64(f, l->doctor_id);              if (st) return st;
    st = wr_i64(f, l->appointment_id);         if (st) return st;
    st = wr_str(f, l->test_name);              if (st) return st;
    st = wr_str(f, l->result);                 if (st) return st;
    st = wr_i64(f, (int64_t)l->status);        if (st) return st;
    st = wr_i64(f, (int64_t)l->requested_at);  if (st) return st;
    return wr_i64(f, (int64_t)l->completed_at);
}

static HsStatus rd_lab(FILE* f, LabTest* l) {
    int64_t tmp;
    HsStatus st;
    memset(l, 0, sizeof *l);
    st = rd_i64(f, &tmp); l->id = (int)tmp;                    if (st) return st;
    st = rd_i64(f, &tmp); l->patient_id = (int)tmp;            if (st) return st;
    st = rd_i64(f, &tmp); l->doctor_id = (int)tmp;             if (st) return st;
    st = rd_i64(f, &tmp); l->appointment_id = (int)tmp;        if (st) return st;
    st = rd_str(f, l->test_name, sizeof l->test_name);         if (st) return st;
    st = rd_str(f, l->result, sizeof l->result);               if (st) return st;
    st = rd_i64(f, &tmp); l->status = (LabStatus)tmp;          if (st) return st;
    st = rd_i64(f, &tmp); l->requested_at = (time_t)tmp;       if (st) return st;
    st = rd_i64(f, &tmp); l->completed_at = (time_t)tmp;       if (st) return st;
    return HS_OK;
}

/* ---------- save / load ---------- */

static HsStatus sf_save(Storage* self, const Hospital* h) {
    StorageFile* sf = (StorageFile*)self;
    char path[HS_PATH_LEN], tmp[HS_PATH_LEN];
    FILE* f;
    uint32_t i;
    HsStatus st;

    if (h == NULL) return HS_ERR_NULL;
    if (snprintf(path, sizeof path, "%s/hospital.hsd", sf->dir) >=
        (int)sizeof path)
        return HS_ERR_IO;
    if (snprintf(tmp, sizeof tmp, "%s/hospital.hsd.tmp", sf->dir) >=
        (int)sizeof tmp)
        return HS_ERR_IO;

    f = fopen(tmp, "wb");
    if (f == NULL) return HS_ERR_IO;

    /* header */
    if (fputc(HSD_MAGIC_0, f) == EOF || fputc(HSD_MAGIC_1, f) == EOF ||
        fputc(HSD_MAGIC_2, f) == EOF || fputc(HSD_MAGIC_3, f) == EOF) {
        fclose(f);
        return HS_ERR_IO;
    }
    st = wr_u32(f, HSD_VERSION);
    if (st != HS_OK) goto fail;

    /* meta */
    st = wr_str(f, h->name);     if (st != HS_OK) goto fail;
    st = wr_str(f, h->address);  if (st != HS_OK) goto fail;
    st = wr_str(f, h->phone);    if (st != HS_OK) goto fail;

    /* patients */
    st = wr_u32(f, (uint32_t)h->patients.count);
    if (st != HS_OK) goto fail;
    for (i = 0; i < h->patients.count; i++) {
        st = wr_patient(f, h->patients.items[i]);
        if (st != HS_OK) goto fail;
    }

    /* doctors */
    st = wr_u32(f, (uint32_t)h->doctors.count);
    if (st != HS_OK) goto fail;
    for (i = 0; i < h->doctors.count; i++) {
        st = wr_doctor(f, h->doctors.items[i]);
        if (st != HS_OK) goto fail;
    }

    /* appointments */
    st = wr_u32(f, (uint32_t)h->appointments.count);
    if (st != HS_OK) goto fail;
    for (i = 0; i < h->appointments.count; i++) {
        st = wr_appointment(f, h->appointments.items[i]);
        if (st != HS_OK) goto fail;
    }

    /* visits */
    st = wr_u32(f, (uint32_t)h->visits.count);
    if (st != HS_OK) goto fail;
    for (i = 0; i < h->visits.count; i++) {
        st = wr_visit(f, h->visits.items[i]);
        if (st != HS_OK) goto fail;
    }

    /* medical records */
    st = wr_u32(f, (uint32_t)h->medical_records.count);
    if (st != HS_OK) goto fail;
    for (i = 0; i < h->medical_records.count; i++) {
        st = wr_record(f, h->medical_records.items[i]);
        if (st != HS_OK) goto fail;
    }

    /* prescriptions (+ items) */
    st = wr_u32(f, (uint32_t)h->prescriptions.count);
    if (st != HS_OK) goto fail;
    for (i = 0; i < h->prescriptions.count; i++) {
        st = wr_prescription(f, h->prescriptions.items[i]);
        if (st != HS_OK) goto fail;
    }

    /* labs */
    st = wr_u32(f, (uint32_t)h->lab_tests.count);
    if (st != HS_OK) goto fail;
    for (i = 0; i < h->lab_tests.count; i++) {
        st = wr_lab(f, h->lab_tests.items[i]);
        if (st != HS_OK) goto fail;
    }

    /* ID registry */
    st = wr_i64(f, h->ids.next_patient);      if (st != HS_OK) goto fail;
    st = wr_i64(f, h->ids.next_doctor);       if (st != HS_OK) goto fail;
    st = wr_i64(f, h->ids.next_appointment);  if (st != HS_OK) goto fail;
    st = wr_i64(f, h->ids.next_visit);        if (st != HS_OK) goto fail;
    st = wr_i64(f, h->ids.next_record);       if (st != HS_OK) goto fail;
    st = wr_i64(f, h->ids.next_prescription); if (st != HS_OK) goto fail;
    st = wr_i64(f, h->ids.next_lab);          if (st != HS_OK) goto fail;

    if (fclose(f) != 0) return HS_ERR_IO;

    /* atomic-ish replace */
    remove(path);
    if (rename(tmp, path) != 0) return HS_ERR_IO;
    return HS_OK;

fail:
    fclose(f);
    return st;
}

/* Read one section of count-prefixed records. Records are allocated
 * with malloc and pushed; any failure frees everything parsed so far. */
static HsStatus rd_count(FILE* f, uint32_t* count) {
    if (rd_u32(f, count) != HS_OK) return HS_ERR_IO;
    if (*count > 10000000u) return HS_ERR_IO; /* sanity clamp */
    return HS_OK;
}

static HsStatus sf_load(Storage* self, Hospital* h) {
    StorageFile* sf = (StorageFile*)self;
    char path[HS_PATH_LEN];
    FILE* f;
    Hospital* tmp = NULL;
    char magic[4];
    uint32_t version, count, i;
    int64_t id_tmp;
    HsStatus st = HS_OK;

    if (h == NULL) return HS_ERR_NULL;
    if (snprintf(path, sizeof path, "%s/hospital.hsd", sf->dir) >=
        (int)sizeof path)
        return HS_ERR_IO;

    f = fopen(path, "rb");
    if (f == NULL) return HS_ERR_NOT_FOUND; /* no snapshot yet */

    magic[0] = (char)fgetc(f);
    magic[1] = (char)fgetc(f);
    magic[2] = (char)fgetc(f);
    magic[3] = (char)fgetc(f);
    if (ferror(f) || magic[0] != HSD_MAGIC_0 || magic[1] != HSD_MAGIC_1 ||
        magic[2] != HSD_MAGIC_2 || magic[3] != HSD_MAGIC_3) {
        fclose(f);
        return HS_ERR_IO;
    }
    if (rd_u32(f, &version) != HS_OK || version != HSD_VERSION) {
        fclose(f);
        return HS_ERR_IO;
    }

    tmp = create_hospital("", "", "");
    if (tmp == NULL) {
        fclose(f);
        return HS_ERR_ALLOC;
    }

    st = rd_str(f, tmp->name, sizeof tmp->name);
    if (st == HS_OK) st = rd_str(f, tmp->address, sizeof tmp->address);
    if (st == HS_OK) st = rd_str(f, tmp->phone, sizeof tmp->phone);
    if (st != HS_OK) goto fail;

    /* patients */
    st = rd_count(f, &count);
    if (st != HS_OK) goto fail;
    for (i = 0; i < count && st == HS_OK; i++) {
        Patient* p = (Patient*)malloc(sizeof(Patient));
        if (p == NULL) { st = HS_ERR_ALLOC; break; }
        st = rd_patient(f, p);
        if (st != HS_OK) { free(p); break; }
        st = vec_patient_ptr_push(&tmp->patients, p);
        if (st != HS_OK) free(p);
    }
    if (st != HS_OK) goto fail;

    /* doctors */
    st = rd_count(f, &count);
    if (st != HS_OK) goto fail;
    for (i = 0; i < count && st == HS_OK; i++) {
        Doctor* d = (Doctor*)malloc(sizeof(Doctor));
        if (d == NULL) { st = HS_ERR_ALLOC; break; }
        st = rd_doctor(f, d);
        if (st != HS_OK) { free(d); break; }
        st = vec_doctor_ptr_push(&tmp->doctors, d);
        if (st != HS_OK) free(d);
    }
    if (st != HS_OK) goto fail;

    /* appointments */
    st = rd_count(f, &count);
    if (st != HS_OK) goto fail;
    for (i = 0; i < count && st == HS_OK; i++) {
        Appointment* a = (Appointment*)malloc(sizeof(Appointment));
        if (a == NULL) { st = HS_ERR_ALLOC; break; }
        st = rd_appointment(f, a);
        if (st != HS_OK) { free(a); break; }
        st = vec_appointment_ptr_push(&tmp->appointments, a);
        if (st != HS_OK) free(a);
    }
    if (st != HS_OK) goto fail;

    /* visits */
    st = rd_count(f, &count);
    if (st != HS_OK) goto fail;
    for (i = 0; i < count && st == HS_OK; i++) {
        Visit* v = (Visit*)malloc(sizeof(Visit));
        if (v == NULL) { st = HS_ERR_ALLOC; break; }
        st = rd_visit(f, v);
        if (st != HS_OK) { free(v); break; }
        st = vec_visit_ptr_push(&tmp->visits, v);
        if (st != HS_OK) free(v);
    }
    if (st != HS_OK) goto fail;

    /* medical records */
    st = rd_count(f, &count);
    if (st != HS_OK) goto fail;
    for (i = 0; i < count && st == HS_OK; i++) {
        MedicalRecord* r = (MedicalRecord*)malloc(sizeof(MedicalRecord));
        if (r == NULL) { st = HS_ERR_ALLOC; break; }
        st = rd_record(f, r);
        if (st != HS_OK) { free(r); break; }
        st = vec_medrec_ptr_push(&tmp->medical_records, r);
        if (st != HS_OK) free(r);
    }
    if (st != HS_OK) goto fail;

    /* prescriptions (+ items, rebuilt via prescription_add_item) */
    st = rd_count(f, &count);
    if (st != HS_OK) goto fail;
    for (i = 0; i < count && st == HS_OK; i++) {
        Prescription* p = (Prescription*)malloc(sizeof(Prescription));
        if (p == NULL) { st = HS_ERR_ALLOC; break; }
        st = rd_prescription(f, p);
        if (st != HS_OK) { free_prescription(p); break; }
        st = vec_presc_ptr_push(&tmp->prescriptions, p);
        if (st != HS_OK) free_prescription(p);
    }
    if (st != HS_OK) goto fail;

    /* labs */
    st = rd_count(f, &count);
    if (st != HS_OK) goto fail;
    for (i = 0; i < count && st == HS_OK; i++) {
        LabTest* l = (LabTest*)malloc(sizeof(LabTest));
        if (l == NULL) { st = HS_ERR_ALLOC; break; }
        st = rd_lab(f, l);
        if (st != HS_OK) { free(l); break; }
        st = vec_lab_ptr_push(&tmp->lab_tests, l);
        if (st != HS_OK) free(l);
    }
    if (st != HS_OK) goto fail;

    /* ID registry */
    st = rd_i64(f, &id_tmp);
    tmp->ids.next_patient = (int)id_tmp;
    if (st == HS_OK) { st = rd_i64(f, &id_tmp); tmp->ids.next_doctor = (int)id_tmp; }
    if (st == HS_OK) { st = rd_i64(f, &id_tmp); tmp->ids.next_appointment = (int)id_tmp; }
    if (st == HS_OK) { st = rd_i64(f, &id_tmp); tmp->ids.next_visit = (int)id_tmp; }
    if (st == HS_OK) { st = rd_i64(f, &id_tmp); tmp->ids.next_record = (int)id_tmp; }
    if (st == HS_OK) { st = rd_i64(f, &id_tmp); tmp->ids.next_prescription = (int)id_tmp; }
    if (st == HS_OK) { st = rd_i64(f, &id_tmp); tmp->ids.next_lab = (int)id_tmp; }
    if (st != HS_OK) goto fail;

    fclose(f);

    /* Commit: replace target contents with the parsed snapshot. The
     * vector structs are moved by value; free(tmp) is shallow on
     * purpose. */
    hospital_clear(h);
    util_safe_copy(h->name, sizeof h->name, tmp->name);
    util_safe_copy(h->address, sizeof h->address, tmp->address);
    util_safe_copy(h->phone, sizeof h->phone, tmp->phone);
    h->patients = tmp->patients;
    h->doctors = tmp->doctors;
    h->appointments = tmp->appointments;
    h->visits = tmp->visits;
    h->medical_records = tmp->medical_records;
    h->prescriptions = tmp->prescriptions;
    h->lab_tests = tmp->lab_tests;
    h->ids = tmp->ids;
    hospital_seed_ids(h); /* belt and braces vs stored registry */
    free(tmp);
    return HS_OK;

fail:
    fclose(f);
    free_hospital(tmp);
    return st;
}

/* ---------- backend glue ---------- */

static void sf_close(Storage* self) {
    free(self);
}

static const StorageVTable SF_VTABLE = {sf_save, sf_load, sf_close};

#ifdef _WIN32
#include <direct.h>
#define HS_MKDIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#include <sys/types.h>
#define HS_MKDIR(p) mkdir(p, 0755)
#endif

Storage* storage_file_open(const char* dir) {
    StorageFile* sf;
    if (util_is_blank(dir)) return NULL;
    sf = (StorageFile*)malloc(sizeof(StorageFile));
    if (sf == NULL) return NULL;
    sf->base.vt = &SF_VTABLE;
    util_safe_copy(sf->dir, sizeof sf->dir, dir);
    HS_MKDIR(sf->dir); /* best effort; exists -> EEXIST, ignored */
    return &sf->base;
}





