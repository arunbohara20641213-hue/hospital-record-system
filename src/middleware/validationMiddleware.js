const { z } = require('zod');

/**
 * Validation Middleware Factory
 * Creates middleware that validates request data against a Zod schema
 * @param {z.ZodSchema} schema - The Zod schema to validate against
 * @param {string} source - Where to get data from: 'body', 'query', 'params'
 */
const validate = (schema, source = 'body') => {
  return (req, res, next) => {
    try {
      // Parse and validate the data
      const validatedData = schema.parse(req[source]);
      
      // Replace the original data with validated (and transformed) data
      req[source] = validatedData;
      
      next();
    } catch (error) {
      if (error instanceof z.ZodError) {
        // Format Zod errors into a more readable format
        const errors = error.errors.map(err => ({
          field: err.path.join('.'),
          message: err.message,
          code: err.code
        }));

        return res.status(400).json({
          success: false,
          error: 'Validation failed',
          details: errors
        });
      }

      // Handle unexpected errors
      return res.status(500).json({
        success: false,
        error: 'Internal server error during validation'
      });
    }
  };
};

// ============ Authentication Schemas ============

const registerSchema = z.object({
  body: z.object({
    username: z
      .string()
      .min(3, 'Username must be at least 3 characters')
      .max(50, 'Username must be less than 50 characters')
      .regex(/^[a-zA-Z0-9_]+$/, 'Username can only contain letters, numbers, and underscores'),
    email: z
      .string()
      .email('Invalid email format')
      .max(100, 'Email must be less than 100 characters'),
    password: z
      .string()
      .min(8, 'Password must be at least 8 characters')
      .max(100, 'Password must be less than 100 characters')
      .regex(/[A-Z]/, 'Password must contain at least one uppercase letter')
      .regex(/[a-z]/, 'Password must contain at least one lowercase letter')
      .regex(/[0-9]/, 'Password must contain at least one number'),
    role: z
      .enum(['ADMIN', 'DOCTOR', 'RECEPTIONIST'])
      .optional()
      .default('RECEPTIONIST')
  })
});

const loginSchema = z.object({
  body: z.object({
    username: z
      .string()
      .min(1, 'Username is required')
      .max(50, 'Username must be less than 50 characters'),
    password: z
      .string()
      .min(1, 'Password is required')
  })
});

// ============ Patient Schemas ============

const createPatientSchema = z.object({
  body: z.object({
    name: z
      .string()
      .min(1, 'Name is required')
      .max(100, 'Name must be less than 100 characters'),
    age: z
      .number()
      .min(0, 'Age must be non-negative')
      .max(150, 'Age must be less than 150'),
    gender: z
      .string()
      .max(10, 'Gender must be less than 10 characters'),
    address: z
      .string()
      .max(200, 'Address must be less than 200 characters'),
    phone: z
      .string()
      .max(20, 'Phone must be less than 20 characters'),
    email: z
      .string()
      .email('Invalid email format')
      .max(100, 'Email must be less than 100 characters')
      .optional()
      .or(z.literal('')),
    bloodGroup: z
      .enum(['A+', 'A-', 'B+', 'B-', 'AB+', 'AB-', 'O+', 'O-'], 
        'Invalid blood group. Must be one of: A+, A-, B+, B-, AB+, AB-, O+, O-'
      ),
    medicalHistory: z
      .string()
      .max(500, 'Medical history must be less than 500 characters')
      .optional(),
    status: z
      .enum(['ACTIVE', 'DISCHARGED', 'CRITICAL'])
      .optional()
      .default('ACTIVE')
  })
});

const updatePatientSchema = z.object({
  params: z.object({
    id: z.string().regex(/^\d+$/, 'ID must be a number')
  }),
  body: z.object({
    name: z
      .string()
      .min(1, 'Name is required')
      .max(100, 'Name must be less than 100 characters')
      .optional(),
    age: z
      .number()
      .min(0, 'Age must be non-negative')
      .max(150, 'Age must be less than 150')
      .optional(),
    gender: z
      .string()
      .max(10, 'Gender must be less than 10 characters')
      .optional(),
    address: z
      .string()
      .max(200, 'Address must be less than 200 characters')
      .optional(),
    phone: z
      .string()
      .max(20, 'Phone must be less than 20 characters')
      .optional(),
    email: z
      .string()
      .email('Invalid email format')
      .max(100, 'Email must be less than 100 characters')
      .optional()
      .or(z.literal('')),
    bloodGroup: z
      .enum(['A+', 'A-', 'B+', 'B-', 'AB+', 'AB-', 'O+', 'O-'])
      .optional(),
    medicalHistory: z
      .string()
      .max(500, 'Medical history must be less than 500 characters')
      .optional(),
    status: z
      .enum(['ACTIVE', 'DISCHARGED', 'CRITICAL'])
      .optional(),
    dischargeDate: z
      .string()
      .datetime()
      .optional()
  })
});

// ============ Doctor Schemas ============

const createDoctorSchema = z.object({
  body: z.object({
    name: z
      .string()
      .min(1, 'Name is required')
      .max(100, 'Name must be less than 100 characters'),
    specialization: z
      .string()
      .max(50, 'Specialization must be less than 50 characters'),
    qualification: z
      .string()
      .max(100, 'Qualification must be less than 100 characters'),
    phone: z
      .string()
      .max(20, 'Phone must be less than 20 characters'),
    email: z
      .string()
      .email('Invalid email format')
      .max(100, 'Email must be less than 100 characters'),
    yearsExperience: z
      .number()
      .min(0, 'Years of experience must be non-negative')
      .max(100, 'Years of experience must be less than 100'),
    status: z
      .enum(['AVAILABLE', 'BUSY', 'ON_LEAVE'])
      .optional()
      .default('AVAILABLE')
  })
});

const updateDoctorSchema = z.object({
  params: z.object({
    id: z.string().regex(/^\d+$/, 'ID must be a number')
  }),
  body: z.object({
    name: z
      .string()
      .min(1, 'Name is required')
      .max(100, 'Name must be less than 100 characters')
      .optional(),
    specialization: z
      .string()
      .max(50, 'Specialization must be less than 50 characters')
      .optional(),
    qualification: z
      .string()
      .max(100, 'Qualification must be less than 100 characters')
      .optional(),
    phone: z
      .string()
      .max(20, 'Phone must be less than 20 characters')
      .optional(),
    email: z
      .string()
      .email('Invalid email format')
      .max(100, 'Email must be less than 100 characters')
      .optional(),
    yearsExperience: z
      .number()
      .min(0, 'Years of experience must be non-negative')
      .max(100, 'Years of experience must be less than 100')
      .optional(),
    status: z
      .enum(['AVAILABLE', 'BUSY', 'ON_LEAVE'])
      .optional()
  })
});

// ============ Appointment Schemas ============

const createAppointmentSchema = z.object({
  body: z.object({
    patientId: z
      .number()
      .int('Patient ID must be an integer')
      .positive('Patient ID must be positive'),
    doctorId: z
      .number()
      .int('Doctor ID must be an integer')
      .positive('Doctor ID must be positive'),
    dateTime: z
      .string()
      .datetime('Date time must be in ISO format'),
    notes: z
      .string()
      .max(500, 'Notes must be less than 500 characters')
      .optional()
  })
});

const updateAppointmentSchema = z.object({
  params: z.object({
    id: z.string().regex(/^\d+$/, 'ID must be a number')
  }),
  body: z.object({
    patientId: z
      .number()
      .int('Patient ID must be an integer')
      .positive('Patient ID must be positive')
      .optional(),
    doctorId: z
      .number()
      .int('Doctor ID must be an integer')
      .positive('Doctor ID must be positive')
      .optional(),
    dateTime: z
      .string()
      .datetime('Date time must be in ISO format')
      .optional(),
    notes: z
      .string()
      .max(500, 'Notes must be less than 500 characters')
      .optional(),
    status: z
      .enum(['PENDING', 'COMPLETED', 'CANCELLED', 'NO_SHOW'])
      .optional()
  })
});

const updateAppointmentStatusSchema = z.object({
  params: z.object({
    id: z.string().regex(/^\d+$/, 'ID must be a number')
  }),
  body: z.object({
    status: z
      .enum(['PENDING', 'COMPLETED', 'CANCELLED', 'NO_SHOW'], 
        'Status must be one of: PENDING, COMPLETED, CANCELLED, NO_SHOW'
      )
  })
});

// Export all schemas and the validate middleware
module.exports = {
  validate,
  // Auth schemas
  registerSchema,
  loginSchema,
  // Patient schemas
  createPatientSchema,
  updatePatientSchema,
  // Doctor schemas
  createDoctorSchema,
  updateDoctorSchema,
  // Appointment schemas
  createAppointmentSchema,
  updateAppointmentSchema,
  updateAppointmentStatusSchema
};