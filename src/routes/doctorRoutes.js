const express = require('express');
const router = express.Router();

const doctorController = require('../controllers/doctorController');
const { authenticateToken, authorizeRoles } = require('../middleware/authMiddleware');
const { validate, createDoctorSchema, updateDoctorSchema } = require('../middleware/validationMiddleware');
const { asyncHandler } = require('../middleware/errorHandler');

/**
 * Doctor Routes
 * Base path: /api/doctors
 * 
 * All routes require authentication.
 * Role-based access:
 * - ADMIN: Full access to all operations
 * - DOCTOR: Read access to all doctors, write to own profile
 * - RECEPTIONIST: Read/write access for managing doctors
 */

// Apply authentication to all doctor routes
router.use(authenticateToken);

/**
 * @route GET /api/doctors
 * @desc Get all doctors with pagination and filtering
 * @access Private (Admin, Doctor, Receptionist)
 * @query {string} [search] - Search by doctor name
 * @query {string} [specialization] - Filter by specialization
 * @query {string} [status] - Filter by status (AVAILABLE, BUSY, ON_LEAVE)
 * @query {number} [page=1] - Page number
 * @query {number} [limit=10] - Items per page
 */
router.get(
  '/',
  asyncHandler(doctorController.getAllDoctors)
);

/**
 * @route GET /api/doctors/stats
 * @desc Get doctor statistics (counts by status and specialization)
 * @access Private (Admin, Doctor)
 */
router.get(
  '/stats',
  authorizeRoles('ADMIN', 'DOCTOR'),
  asyncHandler(doctorController.getDoctorStats)
);

/**
 * @route GET /api/doctors/available
 * @desc Get all available doctors
 * @access Private (Admin, Doctor, Receptionist)
 */
router.get(
  '/available',
  asyncHandler(doctorController.getAvailableDoctors)
);

/**
 * @route GET /api/doctors/search
 * @desc Search doctors by specialization
 * @access Private (Admin, Doctor, Receptionist)
 * @query {string} specialization - Search term for specialization
 */
router.get(
  '/search',
  asyncHandler(doctorController.searchDoctors)
);

/**
 * @route GET /api/doctors/:id
 * @desc Get a single doctor by ID with appointments
 * @access Private (Admin, Doctor, Receptionist)
 */
router.get(
  '/:id',
  asyncHandler(doctorController.getDoctorById)
);

/**
 * @route POST /api/doctors
 * @desc Create a new doctor
 * @access Private (Admin, Receptionist)
 * @body {string} name - Doctor's full name (required)
 * @body {string} specialization - Medical specialization (required)
 * @body {string} qualification - Educational qualifications (required)
 * @body {string} phone - Contact phone (required)
 * @body {string} email - Contact email (required)
 * @body {number} yearsExperience - Years of experience (required)
 * @body {string} [status=AVAILABLE] - Doctor status (optional)
 */
router.post(
  '/',
  authorizeRoles('ADMIN', 'RECEPTIONIST'),
  validate(createDoctorSchema),
  asyncHandler(doctorController.createDoctor)
);

/**
 * @route PUT /api/doctors/:id
 * @desc Update a doctor
 * @access Private (Admin, Doctor, Receptionist)
 * @param {string} id - Doctor ID
 * @body {string} [name] - Doctor's name (optional)
 * @body {string} [specialization] - Specialization (optional)
 * @body {string} [qualification] - Qualification (optional)
 * @body {string} [phone] - Contact phone (optional)
 * @body {string} [email] - Contact email (optional)
 * @body {number} [yearsExperience] - Years of experience (optional)
 * @body {string} [status] - Doctor status (optional)
 */
router.put(
  '/:id',
  authorizeRoles('ADMIN', 'DOCTOR', 'RECEPTIONIST'),
  validate(updateDoctorSchema),
  asyncHandler(doctorController.updateDoctor)
);

/**
 * @route DELETE /api/doctors/:id
 * @desc Delete a doctor (cascade deletes appointments)
 * @access Private (Admin only)
 * @param {string} id - Doctor ID
 */
router.delete(
  '/:id',
  authorizeRoles('ADMIN'),
  asyncHandler(doctorController.deleteDoctor)
);

module.exports = router;