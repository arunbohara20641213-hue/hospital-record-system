const jwt = require('jsonwebtoken');
const { PrismaClient } = require('@prisma/client');

const prisma = new PrismaClient();

/**
 * JWT Authentication Middleware
 * Verifies the JWT token from the Authorization header
 * and attaches the user to the request object
 */
const authenticateToken = async (req, res, next) => {
  try {
    // Get token from Authorization header (format: "Bearer <token>")
    const authHeader = req.headers['authorization'];
    const token = authHeader && authHeader.split(' ')[1]; // Extract token after "Bearer "

    // Return 401 if no token is provided
    if (!token) {
      return res.status(401).json({
        success: false,
        error: 'Access denied. No token provided.'
      });
    }

    // Get secret key from environment variables
    const secret = process.env.JWT_SECRET;
    if (!secret) {
      return res.status(500).json({
        success: false,
        error: 'Server configuration error. JWT secret not configured.'
      });
    }

    // Verify the token
    const decoded = jwt.verify(token, secret);

    // Find the user in the database
    const user = await prisma.user.findUnique({
      where: { id: decoded.id },
      include: { doctor: true } // Include doctor relation if exists
    });

    // Return 401 if user not found
    if (!user) {
      return res.status(401).json({
        success: false,
        error: 'Invalid token. User not found.'
      });
    }

    // Attach user info to request object for use in subsequent middleware/routes
    req.user = {
      id: user.id,
      username: user.username,
      email: user.email,
      role: user.role
    };

    next();
  } catch (error) {
    // Handle different JWT errors
    if (error.name === 'TokenExpiredError') {
      return res.status(401).json({
        success: false,
        error: 'Token expired. Please login again.'
      });
    }

    if (error.name === 'JsonWebTokenError') {
      return res.status(401).json({
        success: false,
        error: 'Invalid token.'
      });
    }

    // Handle other errors
    return res.status(500).json({
      success: false,
      error: 'Authentication failed.',
      details: error.message
    });
  }
};

/**
 * Role-based Access Control Middleware
 * Checks if the authenticated user has the required role(s)
 * @param {string|string[]} allowedRoles - Single role or array of roles allowed to access
 */
const authorizeRoles = (...allowedRoles) => {
  return (req, res, next) => {
    // Check if user exists on request (should be set by authenticateToken)
    if (!req.user) {
      return res.status(401).json({
        success: false,
        error: 'User not authenticated.'
      });
    }

    // Check if user's role is in the allowed roles list
    if (!allowedRoles.includes(req.user.role)) {
      return res.status(403).json({
        success: false,
        error: 'Access denied. Insufficient permissions.',
        required: allowedRoles,
        current: req.user.role
      });
    }

    next();
  };
};

/**
 * Optional authentication middleware
 * Attaches user if token is valid, but doesn't require it
 * Useful for routes that have different behavior for authenticated vs unauthenticated users
 */
const optionalAuth = async (req, res, next) => {
  try {
    const authHeader = req.headers['authorization'];
    const token = authHeader && authHeader.split(' ')[1];

    if (token) {
      const decoded = jwt.verify(token, process.env.JWT_SECRET);
      const user = await prisma.user.findUnique({
        where: { id: decoded.id },
        include: { doctor: true }
      });

      if (user) {
        req.user = {
          id: user.id,
          username: user.username,
          email: user.email,
          role: user.role
        };
      }
    }
  } catch (error) {
    // Silently fail - this is optional auth
  }

  next();
};

module.exports = {
  authenticateToken,
  authorizeRoles,
  optionalAuth
};