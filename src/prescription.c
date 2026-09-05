#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "prescription.h"
#include "util.h"
#include "ui.h"
#include "datetime.h"

Prescription* create_prescription(int id, int patient_id, int doctor_id,
                                  int appointment_id, time_t issued_at,
                                  const char* notes) {
    Prescription* p = (Prescription*)malloc(sizeof(Prescription));
    if (p == NULL) return NULL;
    memset(p, 0, sizeof *p);
    p->id = id;
    p->patient_id = patient_id;
    p->doctor_id = doctor_id;
    p->appointment_id = appointment_id;
    p->items = NULL;
    p->item_count = 0;
    p->item_capacity = 0;
    util_safe_copy(p->notes, sizeof p->notes, notes);
    p->issued_at = issued_at;
    p->created_at = time(NULL);
    p->updated_at = p->created_at;
    return p;
}

void free_prescription(Prescription* presc) {
    if (presc == NULL) return;
    free(presc->items);
    free(presc);
}

HsStatus prescription_add_item(Prescription* p, const char* medicine,
                               const char* dosage, const char* frequency,
                               int duration_days, int quantity) {
    PrescriptionItem* grown;
    PrescriptionItem* it;
    if (p == NULL) return HS_ERR_NULL;
    if (util_is_blank(medicine)) return HS_ERR_INVALID;
    if (p->item_count >= p->item_capacity) {
        int newcap = (p->item_capacity == 0) ? 4 : p->item_capacity * 2;
        grown = (PrescriptionItem*)realloc(
            p->items, (size_t)newcap * sizeof(PrescriptionItem));
        if (grown == NULL) return HS_ERR_ALLOC;
        p->items = grown;
        p->item_capacity = newcap;
    }
    it = &p->items[p->item_count++];
    memset(it, 0, sizeof *it);
    util_safe_copy(it->medicine, sizeof it->medicine, medicine);
    util_safe_copy(it->dosage, sizeof it->dosage, dosage);
    util_safe_copy(it->frequency, sizeof it->frequency, frequency);
    it->duration_days = duration_days;
    it->quantity = quantity;
    return HS_OK;
}

void prescription_set_updated(Prescription* presc) {
    if (presc != NULL) presc->updated_at = time(NULL);
}

void print_prescription(const Prescription* p) {
    char issued[32];
    int i;
    int widths[5] = {4, 24, 12, 12, 16};
    if (p == NULL) {
        ui_error("No prescription data available.");
        return;
    }
    dt_format_time_t(p->issued_at, issued, sizeof issued);
    ui_line();
    printf("Prescription ID: %d\n", p->id);
    printf("Patient ID:      %d\n", p->patient_id);
    if (p->doctor_id > 0) printf("Doctor ID:       %d\n", p->doctor_id);
    if (p->appointment_id > 0)
        printf("Appointment ID:  %d\n", p->appointment_id);
    printf("Issued:          %s\n", issued);
    printf("Notes:           %s\n", p->notes[0] ? p->notes : "-");
    if (p->item_count == 0) {
        printf("Items:           (none)\n");
    } else {
        ui_table_sep(5, widths);
        ui_table_row(5, widths, "#", "Medicine", "Dosage", "Frequency",
                     "Duration/Qty");
        ui_table_sep(5, widths);
        for (i = 0; i < p->item_count; i++) {
            const PrescriptionItem* it = &p->items[i];
            char dur[32];
            char idx[16];
            snprintf(dur, sizeof dur, "%dd / x%d", it->duration_days,
                     it->quantity);
            snprintf(idx, sizeof idx, "%d", i + 1);
            ui_table_row(5, widths, idx, it->medicine, it->dosage,
                         it->frequency, dur);
        }
        ui_table_sep(5, widths);
    }
    ui_line();
}
