#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "visit.h"
#include "util.h"
#include "ui.h"
#include "datetime.h"

Visit* create_visit(int id, int patient_id, time_t admitted_at,
                    const char* reason) {
    Visit* v = (Visit*)malloc(sizeof(Visit));
    if (v == NULL) return NULL;
    memset(v, 0, sizeof *v);
    v->id = id;
    v->patient_id = patient_id;
    v->admitted_at = admitted_at;
    v->discharged_at = 0;
    util_safe_copy(v->reason, sizeof v->reason, reason);
    return v;
}

void free_visit(Visit* visit) {
    free(visit);
}

void print_visit(const Visit* v) {
    char admitted[32], discharged[32];
    if (v == NULL) {
        ui_error("No visit data available.");
        return;
    }
    dt_format_time_t(v->admitted_at, admitted, sizeof admitted);
    if (v->discharged_at != 0) {
        dt_format_time_t(v->discharged_at, discharged, sizeof discharged);
    } else {
        util_safe_copy(discharged, sizeof discharged, "(still admitted)");
    }
    ui_line();
    printf("Visit ID:      %d\n", v->id);
    printf("Patient ID:    %d\n", v->patient_id);
    printf("Admitted:      %s\n", admitted);
    printf("Discharged:    %s\n", discharged);
    printf("Reason:        %s\n", v->reason[0] ? v->reason : "-");
    ui_line();
}
