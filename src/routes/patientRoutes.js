const express = require('express');
const router = express.Router();

const patientController = require('../controllers/patientController');
const { authenticateToken, authorizeRoles } = require('../middleware/authMiddleware');
const { validate, createPatientSchema, updatePatientSchema } = require('../middleware/validationMiddleware');
const { asyncHandler } = require('../middleware/errorHandler');

/**
 * Patient Routes
 * Base path: /api/patients
 * 
 * All routes require authentication.
 * Role-based access:
 * - ADMIN: Full access to all operations
 * - DOCTOR: Read/write access to patients and appointments
 * - RECEPTIONIST: Read/write access for registration, limited updates
 */

// Apply authentication to all patient routes
router.use(authenticateToken);

/**
 * @route GET /api/patients
 * @desc Get all patients with pagination and filtering
 * @access Private (Admin, Doctor, Receptionist)
 * @query {string} [search] - Search by patient name
 * @query {string} [status] - Filter by status (ACTIVE, DISCHARGED, CRITICAL)
 * @query {number} [page=1] - Page number
 * @query {number} [limit=10] - Items per page
 */
router.get(
  '/',
  asyncHandler(patientController.getAllPatients)
);

/**
 * @route GET /api/patients/stats
 * @desc Get patient statistics (counts by status)
 * @access Private (Admin, Doctor)
 */
router.get(
  '/stats',
  authorizeRoles('ADMIN', 'DOCTOR'),
  asyncHandler(patientController.getPatientStats)
);

/**
 * @route GET /api/patients/search
 * @desc Search patients by name
 * @access Private (Admin, Doctor, Receptionist)
 * @query {string} name - Search term for patient name
 */
router.get(
  '/search',
  asyncHandler(patientController.searchPatients)
);

/**
 * @route GET /api/patients/:id
 * @desc Get a single patient by ID with appointments
 * @access Private (Admin, Doctor, Receptionist)
 */
router.get(
  '/:id',
  asyncHandler(patientController.getPatientById)
);

/**
 * @route POST /api/patients
 * @desc Create a new patient
 * @access Private (Admin, Doctor, Receptionist)
 * @body {string} name - Patient's full name (required)
 * @body {number} age - Patient's age (required)
 * @body {string} gender - Patient's gender (required)
 * @body {string} address - Patient's address (required)
 * @body {string} phone - Contact phone (required)
 * @body {string} [email] - Email address (optional)
 * @body {string} bloodGroup - Blood type (required)
 * @body {string} [medicalHistory] - Medical history notes (optional)
 * @body {string} [status=ACTIVE] - Patient status (optional)
 */
router.post(
  '/',
  authorizeRoles('ADMIN', 'DOCTOR', 'RECEPTIONIST'),
  validate(createPatientSchema),
  asyncHandler(patientController.createPatient)
);

/**
 * @route PUT /api/patients/:id
 * @desc Update a patient
 * @access Private (Admin, Doctor, Receptionist)
 * @param {string} id - Patient ID
 * @body {string} [name] - Patient's name (optional)
 * @body {number} [age] - Patient's age (optional)
 * @body {string} [gender] - Patient's gender (optional)
 * @body {string} [address] - Patient's address (optional)
 * @body {string} [phone] - Contact phone (optional)
 * @body {string} [email] - Email address (optional)
 * @body {string} [bloodGroup] - Blood type (optional)
 * @body {string} [medicalHistory] - Medical history (optional)
 * @body {string} [status] - Patient status (optional)
 * @body {string} [dischargeDate] - Discharge date (optional, auto-set when status=DISCHARGED)
 */
router.put(
  '/:id',
  authorizeRoles('ADMIN', 'DOCTOR', 'RECEPTIONIST'),
  validate(updatePatientSchema),
  asyncHandler(patientController.updatePatient)
);

/**
 * @route DELETE /api/patients/:id
 * @desc Delete a patient (cascade deletes appointments)
 * @access Private (Admin only)
 * @param {string} id - Patient ID
 */
router.delete(
  '/:id',
  authorizeRoles('ADMIN'),
  asyncHandler(patientController.deletePatient)
);

module.exports = router;