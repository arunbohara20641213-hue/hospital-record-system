const express = require('express');
const router = express.Router();

const authController = require('../controllers/authController');
const { authenticateToken } = require('../middleware/authMiddleware');
const { validate, registerSchema, loginSchema } = require('../middleware/validationMiddleware');
const { asyncHandler } = require('../middleware/errorHandler');

/**
 * Authentication Routes
 * Base path: /api/auth
 */

/**
 * @route POST /api/auth/register
 * @desc Register a new user account
 * @access Public (or Admin only in production)
 * @body {string} username - Unique username (3-50 chars, alphanumeric)
 * @body {string} email - Valid email address
 * @body {string} password - Password (min 8 chars, must contain uppercase, lowercase, and number)
 * @body {string} [role] - User role: ADMIN, DOCTOR, or RECEPTIONIST (default: RECEPTIONIST)
 */
router.post(
  '/register',
  validate(registerSchema),
  asyncHandler(authController.register)
);

/**
 * @route POST /api/auth/login
 * @desc Login and receive JWT token
 * @access Public
 * @body {string} username - Username
 * @body {string} password - Password
 */
router.post(
  '/login',
  validate(loginSchema),
  asyncHandler(authController.login)
);

/**
 * @route GET /api/auth/me
 * @desc Get current authenticated user's profile
 * @access Private (requires authentication)
 */
router.get(
  '/me',
  authenticateToken,
  asyncHandler(authController.getProfile)
);

/**
 * @route PUT /api/auth/password
 * @desc Update current user's password
 * @access Private (requires authentication)
 * @body {string} currentPassword - Current password for verification
 * @body {string} newPassword - New password (must meet password requirements)
 */
router.put(
  '/password',
  authenticateToken,
  asyncHandler(authController.updatePassword)
);

module.exports = router;