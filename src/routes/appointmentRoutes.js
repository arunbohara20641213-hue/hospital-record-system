const express = require('express');
const router = express.Router();

const appointmentController = require('../controllers/appointmentController');
const { authenticateToken, authorizeRoles } = require('../middleware/authMiddleware');
const { validate, createAppointmentSchema, updateAppointmentSchema, updateAppointmentStatusSchema } = require('../middleware/validationMiddleware');
const { asyncHandler } = require('../middleware/errorHandler');

/**
 * Appointment Routes
 * Base path: /api/appointments
 * 
 * All routes require authentication.
 * Role-based access:
 * - ADMIN: Full access to all operations
 * - DOCTOR: Full access to appointments (view, create, update, manage status)
 * - RECEPTIONIST: Full access to appointments (scheduling, updates)
 */

// Apply authentication to all appointment routes
router.use(authenticateToken);

/**
 * @route GET /api/appointments
 * @desc Get all appointments with pagination and filtering
 * @access Private (Admin, Doctor, Receptionist)
 * @query {string} [status] - Filter by status (PENDING, COMPLETED, CANCELLED, NO_SHOW)
 * @query {number} [patientId] - Filter by patient ID
 * @query {number} [doctorId] - Filter by doctor ID
 * @query {string} [date] - Filter by date (YYYY-MM-DD)
 * @query {number} [page=1] - Page number
 * @query {number} [limit=10] - Items per page
 */
router.get(
  '/',
  asyncHandler(appointmentController.getAllAppointments)
);

/**
 * @route GET /api/appointments/stats
 * @desc Get appointment statistics
 * @access Private (Admin, Doctor)
 */
router.get(
  '/stats',
  authorizeRoles('ADMIN', 'DOCTOR'),
  asyncHandler(appointmentController.getAppointmentStats)
);

/**
 * @route GET /api/appointments/patient/:patientId
 * @desc Get all appointments for a specific patient
 * @access Private (Admin, Doctor, Receptionist)
 * @param {string} patientId - Patient ID
 * @query {string} [status] - Filter by status
 */
router.get(
  '/patient/:patientId',
  asyncHandler(appointmentController.getAppointmentsByPatient)
);

/**
 * @route GET /api/appointments/doctor/:doctorId
 * @desc Get all appointments for a specific doctor
 * @access Private (Admin, Doctor, Receptionist)
 * @param {string} doctorId - Doctor ID
 * @query {string} [status] - Filter by status
 * @query {string} [date] - Filter by date (YYYY-MM-DD)
 */
router.get(
  '/doctor/:doctorId',
  asyncHandler(appointmentController.getAppointmentsByDoctor)
);

/**
 * @route GET /api/appointments/:id
 * @desc Get a single appointment by ID
 * @access Private (Admin, Doctor, Receptionist)
 */
router.get(
  '/:id',
  asyncHandler(appointmentController.getAppointmentById)
);

/**
 * @route POST /api/appointments
 * @desc Create a new appointment (schedule appointment)
 * @access Private (Admin, Doctor, Receptionist)
 * @body {number} patientId - ID of the patient (required)
 * @body {number} doctorId - ID of the doctor (required)
 * @body {string} dateTime - Appointment date/time in ISO format (required)
 * @body {string} [notes] - Optional notes about the appointment
 */
router.post(
  '/',
  authorizeRoles('ADMIN', 'DOCTOR', 'RECEPTIONIST'),
  validate(createAppointmentSchema),
  asyncHandler(appointmentController.createAppointment)
);

/**
 * @route PUT /api/appointments/:id
 * @desc Update an appointment
 * @access Private (Admin, Doctor, Receptionist)
 * @param {string} id - Appointment ID
 * @body {number} [patientId] - Patient ID (optional)
 * @body {number} [doctorId] - Doctor ID (optional)
 * @body {string} [dateTime] - Appointment date/time (optional)
 * @body {string} [notes] - Notes (optional)
 * @body {string} [status] - Appointment status (optional)
 */
router.put(
  '/:id',
  authorizeRoles('ADMIN', 'DOCTOR', 'RECEPTIONIST'),
  validate(updateAppointmentSchema),
  asyncHandler(appointmentController.updateAppointment)
);

/**
 * @route PUT /api/appointments/:id/status
 * @desc Update appointment status only
 * @access Private (Admin, Doctor, Receptionist)
 * @param {string} id - Appointment ID
 * @body {string} status - New status: PENDING, COMPLETED, CANCELLED, or NO_SHOW
 */
router.put(
  '/:id/status',
  authorizeRoles('ADMIN', 'DOCTOR', 'RECEPTIONIST'),
  validate(updateAppointmentStatusSchema),
  asyncHandler(appointmentController.updateAppointmentStatus)
);

/**
 * @route DELETE /api/appointments/:id
 * @desc Delete an appointment
 * @access Private (Admin only)
 * @param {string} id - Appointment ID
 */
router.delete(
  '/:id',
  authorizeRoles('ADMIN'),
  asyncHandler(appointmentController.deleteAppointment)
);

module.exports = router;