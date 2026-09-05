#ifndef VECTORS_H
#define VECTORS_H

/*
 * vectors.h - Concrete dynamic array types used by the Hospital container
 *             and by search functions that return collections of results.
 *             Search results share element pointers with the hospital:
 *             use vec_*_clear() on them, never vec_*_free().
 */

#include "vector.h"
#include "patient.h"
#include "doctor.h"
#include "appointment.h"
#include "visit.h"
#include "medical_record.h"
#include "prescription.h"
#include "lab_test.h"

VEC_DECL(Patient*, patient_ptr);
VEC_DECL(Doctor*, doctor_ptr);
VEC_DECL(Appointment*, appointment_ptr);
VEC_DECL(Visit*, visit_ptr);
VEC_DECL(MedicalRecord*, medrec_ptr);
VEC_DECL(Prescription*, presc_ptr);
VEC_DECL(LabTest*, lab_ptr);

#endif /* VECTORS_H */
