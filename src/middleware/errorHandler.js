const { Prisma } = require('@prisma/client');

/**
 * Custom Application Error Class
 * Extends the native Error class to include status code and additional properties
 */
class AppError extends Error {
  constructor(message, statusCode, code = 'APPLICATION_ERROR') {
    super(message);
    this.statusCode = statusCode;
    this.code = code;
    this.isOperational = true; // Marks operational errors vs programming errors

    Error.captureStackTrace(this, this.constructor);
  }
}

/**
 * Not Found Error Handler (404)
 * Middleware to handle routes that don't exist
 */
const notFoundHandler = (req, res, next) => {
  const error = new AppError(
    `Route ${req.originalUrl} not found`,
    404,
    'ROUTE_NOT_FOUND'
  );
  next(error);
};

/**
 * Global Error Handler Middleware
 * Centralized error handling for all routes
 * Formats errors consistently and logs them
 */
const errorHandler = (err, req, res, next) => {
  // Default values
  let statusCode = err.statusCode || 500;
  let message = err.message || 'Internal Server Error';
  let code = err.code || 'INTERNAL_ERROR';
  let details = null;

  // Log error for debugging (in production, use proper logging service)
  console.error(`[${new Date().toISOString()}] Error:`, {
    name: err.name,
    message: err.message,
    stack: err.stack,
    statusCode: err.statusCode
  });

  // Handle Prisma-specific errors
  if (err instanceof Prisma.PrismaClientKnownRequestError) {
    statusCode = 400;
    code = 'DATABASE_ERROR';

    // Handle unique constraint violations
    if (err.code === 'P2002') {
      message = 'A record with this value already exists';
      const target = err.meta?.target;
      if (target) {
        message = `${target} must be unique`;
      }
    }

    // Handle foreign key constraint violations
    if (err.code === 'P2003') {
      message = 'Referenced record does not exist';
    }

    // Handle record not found
    if (err.code === 'P2025') {
      statusCode = 404;
      message = 'Record not found';
      code = 'NOT_FOUND';
    }

    // Handle validation errors
    if (err.code === 'P2009') {
      message = 'Invalid data provided';
      details = err.meta?.argument;
    }
  }

  // Handle Prisma client errors
  if (err instanceof Prisma.PrismaClientValidationError) {
    statusCode = 400;
    code = 'VALIDATION_ERROR';
    message = 'Invalid data format';
  }

  // Handle JWT errors
  if (err.name === 'JsonWebTokenError') {
    statusCode = 401;
    code = 'INVALID_TOKEN';
    message = 'Invalid token';
  }

  if (err.name === 'TokenExpiredError') {
    statusCode = 401;
    code = 'TOKEN_EXPIRED';
    message = 'Token has expired';
  }

  // Handle Zod validation errors (if they slip through)
  if (err.name === 'ZodError') {
    statusCode = 400;
    code = 'VALIDATION_ERROR';
    message = 'Validation failed';
    details = err.errors.map(e => ({
      field: e.path.join('.'),
      message: e.message
    }));
  }

  // Handle multer (file upload) errors
  if (err.code === 'LIMIT_FILE_SIZE') {
    statusCode = 400;
    code = 'FILE_TOO_LARGE';
    message = 'File size exceeds the maximum allowed size';
  }

  // Send consistent error response
  res.status(statusCode).json({
    success: false,
    error: message,
    code,
    ...(details && { details }),
    // Include stack trace only in development
    ...(process.env.NODE_ENV === 'development' && { stack: err.stack })
  });
};

/**
 * Async Handler Wrapper
 * Wraps async route handlers to catch errors and pass them to next()
 * This prevents unhandled promise rejections
 */
const asyncHandler = (fn) => {
  return (req, res, next) => {
    Promise.resolve(fn(req, res, next)).catch(next);
  };
};

module.exports = {
  AppError,
  notFoundHandler,
  errorHandler,
  asyncHandler
};