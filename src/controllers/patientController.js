const { PrismaClient } = require('@prisma/client');

const prisma = new PrismaClient();

/**
 * Get all patients with optional search and filtering
 * GET /api/patients?search=name&status=ACTIVE&page=1&limit=10
 * 
 * Query parameters:
 * - search: Search by patient name (case-insensitive partial match)
 * - status: Filter by patient status (ACTIVE, DISCHARGED, CRITICAL)
 * - page: Page number for pagination (default: 1)
 * - limit: Items per page (default: 10, max: 100)
 */
const getAllPatients = async (req, res) => {
  try {
    const { search, status, page = 1, limit = 10 } = req.query;

    // Build where clause for filtering
    const where = {};

    // Search by name if provided
    if (search) {
      where.name = {
        contains: search,
        mode: 'insensitive' // Case-insensitive search
      };
    }

    // Filter by status if provided
    if (status) {
      where.status = status;
    }

    // Calculate pagination
    const skip = (parseInt(page) - 1) * parseInt(limit);
    const take = parseInt(limit);

    // Get total count for pagination info
    const total = await prisma.patient.count({ where });

    // Fetch patients with pagination
    const patients = await prisma.patient.findMany({
      where,
      skip,
      take,
      orderBy: { createdAt: 'desc' }, // Most recent first
      include: {
        appointments: {
          select: {
            id: true,
            dateTime: true,
            status: true
          },
          take: 5, // Include last 5 appointments
          orderBy: { dateTime: 'desc' }
        }
      }
    });

    res.status(200).json({
      success: true,
      data: {
        patients,
        pagination: {
          total,
          page: parseInt(page),
          limit: parseInt(limit),
          totalPages: Math.ceil(total / parseInt(limit))
        }
      }
    });
  } catch (error) {
    console.error('Get all patients error:', error);
    res.status(500).json({
      success: false,
      error: 'Failed to fetch patients',
      details: error.message
    });
  }
};

/**
 * Get a single patient by ID
 * GET /api/patients/:id
 */
const getPatientById = async (req, res) => {
  try {
    const { id } = req.params;

    const patient = await prisma.patient.findUnique({
      where: { id: parseInt(id) },
      include: {
        appointments: {
          include: {
            doctor: {
              select: {
                id: true,
                name: true,
                specialization: true
              }
            }
          },
          orderBy: { dateTime: 'desc' }
        }
      }
    });

    if (!patient) {
      return res.status(404).json({
        success: false,
        error: 'Patient not found'
      });
    }

    res.status(200).json({
      success: true,
      data: { patient }
    });
  } catch (error) {
    console.error('Get patient by ID error:', error);
    res.status(500).json({
      success: false,
      error: 'Failed to fetch patient',
      details: error.message
    });
  }
};

/**
 * Create a new patient
 * POST /api/patients
 * 
 * Body:
 * - name: Patient's full name
 * - age: Patient's age
 * - gender: Patient's gender
 * - address: Patient's address
 * - phone: Contact phone number
 * - email: Optional email address
 * - bloodGroup: Blood type (A+, A-, B+, B-, AB+, AB-, O+, O-)
 * - medicalHistory: Optional medical history notes
 * - status: Patient status (default: ACTIVE)
 */
const createPatient = async (req, res) => {
  try {
    const patientData = req.body;

    const patient = await prisma.patient.create({
      data: patientData,
      include: {
        appointments: true
      }
    });

    res.status(201).json({
      success: true,
      message: 'Patient created successfully',
      data: { patient }
    });
  } catch (error) {
    console.error('Create patient error:', error);
    res.status(500).json({
      success: false,
      error: 'Failed to create patient',
      details: error.message
    });
  }
};

/**
 * Update a patient
 * PUT /api/patients/:id
 * 
 * All fields are optional - only provided fields will be updated
 */
const updatePatient = async (req, res) => {
  try {
    const { id } = req.params;
    const updateData = req.body;

    // Check if patient exists
    const existingPatient = await prisma.patient.findUnique({
      where: { id: parseInt(id) }
    });

    if (!existingPatient) {
      return res.status(404).json({
        success: false,
        error: 'Patient not found'
      });
    }

    // Handle discharge date - set when status changes to DISCHARGED
    if (updateData.status === 'DISCHARGED' && !updateData.dischargeDate) {
      updateData.dischargeDate = new Date();
    }

    const patient = await prisma.patient.update({
      where: { id: parseInt(id) },
      data: updateData,
      include: {
        appointments: true
      }
    });

    res.status(200).json({
      success: true,
      message: 'Patient updated successfully',
      data: { patient }
    });
  } catch (error) {
    console.error('Update patient error:', error);
    res.status(500).json({
      success: false,
      error: 'Failed to update patient',
      details: error.message
    });
  }
};

/**
 * Delete a patient
 * DELETE /api/patients/:id
 * 
 * Note: This will cascade delete all related appointments
 */
const deletePatient = async (req, res) => {
  try {
    const { id } = req.params;

    // Check if patient exists
    const existingPatient = await prisma.patient.findUnique({
      where: { id: parseInt(id) }
    });

    if (!existingPatient) {
      return res.status(404).json({
        success: false,
        error: 'Patient not found'
      });
    }

    // Delete the patient (appointments will be cascade deleted)
    await prisma.patient.delete({
      where: { id: parseInt(id) }
    });

    res.status(200).json({
      success: true,
      message: 'Patient deleted successfully'
    });
  } catch (error) {
    console.error('Delete patient error:', error);
    res.status(500).json({
      success: false,
      error: 'Failed to delete patient',
      details: error.message
    });
  }
};

/**
 * Search patients by name
 * GET /api/patients/search?name=john
 * 
 * Returns patients whose name contains the search term (case-insensitive)
 */
const searchPatients = async (req, res) => {
  try {
    const { name } = req.query;

    if (!name || name.trim().length === 0) {
      return res.status(400).json({
        success: false,
        error: 'Search term (name) is required'
      });
    }

    const patients = await prisma.patient.findMany({
      where: {
        name: {
          contains: name.trim(),
          mode: 'insensitive'
        }
      },
      select: {
        id: true,
        name: true,
        age: true,
        gender: true,
        phone: true,
        status: true,
        bloodGroup: true
      },
      orderBy: { name: 'asc' },
      take: 50 // Limit results
    });

    res.status(200).json({
      success: true,
      data: {
        patients,
        count: patients.length
      }
    });
  } catch (error) {
    console.error('Search patients error:', error);
    res.status(500).json({
      success: false,
      error: 'Failed to search patients',
      details: error.message
    });
  }
};

/**
 * Get patient statistics
 * GET /api/patients/stats
 * 
 * Returns summary statistics about patients
 */
const getPatientStats = async (req, res) => {
  try {
    // Get total count
    const totalPatients = await prisma.patient.count();

    // Get count by status
    const activeCount = await prisma.patient.count({ where: { status: 'ACTIVE' } });
    const dischargedCount = await prisma.patient.count({ where: { status: 'DISCHARGED' } });
    const criticalCount = await prisma.patient.count({ where: { status: 'CRITICAL' } });

    res.status(200).json({
      success: true,
      data: {
        totalPatients,
        byStatus: {
          active: activeCount,
          discharged: dischargedCount,
          critical: criticalCount
        }
      }
    });
  } catch (error) {
    console.error('Get patient stats error:', error);
    res.status(500).json({
      success: false,
      error: 'Failed to fetch patient statistics',
      details: error.message
    });
  }
};

module.exports = {
  getAllPatients,
  getPatientById,
  createPatient,
  updatePatient,
  deletePatient,
  searchPatients,
  getPatientStats
};