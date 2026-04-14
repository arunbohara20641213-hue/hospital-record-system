const { PrismaClient } = require('@prisma/client');

const prisma = new PrismaClient();

/**
 * Get all doctors with optional search and filtering
 * GET /api/doctors?search=name&specialization=Cardiology&status=AVAILABLE&page=1&limit=10
 * 
 * Query parameters:
 * - search: Search by doctor name (case-insensitive partial match)
 * - specialization: Filter by specialization
 * - status: Filter by status (AVAILABLE, BUSY, ON_LEAVE)
 * - page: Page number for pagination (default: 1)
 * - limit: Items per page (default: 10, max: 100)
 */
const getAllDoctors = async (req, res) => {
  try {
    const { search, specialization, status, page = 1, limit = 10 } = req.query;

    // Build where clause for filtering
    const where = {};

    // Search by name if provided
    if (search) {
      where.name = {
        contains: search,
        mode: 'insensitive' // Case-insensitive search
      };
    }

    // Filter by specialization if provided (case-insensitive exact match)
    if (specialization) {
      where.specialization = {
        equals: specialization,
        mode: 'insensitive'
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
    const total = await prisma.doctor.count({ where });

    // Fetch doctors with pagination
    const doctors = await prisma.doctor.findMany({
      where,
      skip,
      take,
      orderBy: { createdAt: 'desc' }, // Most recent first
      include: {
        user: {
          select: {
            id: true,
            username: true,
            role: true
          }
        },
        appointments: {
          select: {
            id: true,
            dateTime: true,
            status: true,
            patient: {
              select: {
                id: true,
                name: true
              }
            }
          },
          take: 5, // Include last 5 appointments
          orderBy: { dateTime: 'desc' }
        }
      }
    });

    res.status(200).json({
      success: true,
      data: {
        doctors,
        pagination: {
          total,
          page: parseInt(page),
          limit: parseInt(limit),
          totalPages: Math.ceil(total / parseInt(limit))
        }
      }
    });
  } catch (error) {
    console.error('Get all doctors error:', error);
    res.status(500).json({
      success: false,
      error: 'Failed to fetch doctors',
      details: error.message
    });
  }
};

/**
 * Get a single doctor by ID
 * GET /api/doctors/:id
 */
const getDoctorById = async (req, res) => {
  try {
    const { id } = req.params;

    const doctor = await prisma.doctor.findUnique({
      where: { id: parseInt(id) },
      include: {
        user: {
          select: {
            id: true,
            username: true,
            email: true,
            role: true
          }
        },
        appointments: {
          include: {
            patient: {
              select: {
                id: true,
                name: true,
                age: true,
                phone: true
              }
            }
          },
          orderBy: { dateTime: 'desc' }
        }
      }
    });

    if (!doctor) {
      return res.status(404).json({
        success: false,
        error: 'Doctor not found'
      });
    }

    res.status(200).json({
      success: true,
      data: { doctor }
    });
  } catch (error) {
    console.error('Get doctor by ID error:', error);
    res.status(500).json({
      success: false,
      error: 'Failed to fetch doctor',
      details: error.message
    });
  }
};

/**
 * Create a new doctor
 * POST /api/doctors
 * 
 * Body:
 * - name: Doctor's full name
 * - specialization: Medical specialization
 * - qualification: Educational qualifications
 * - phone: Contact phone number
 * - email: Contact email
 * - yearsExperience: Years of professional experience
 * - status: Doctor status (default: AVAILABLE)
 */
const createDoctor = async (req, res) => {
  try {
    const doctorData = req.body;

    const doctor = await prisma.doctor.create({
      data: doctorData,
      include: {
        user: true,
        appointments: true
      }
    });

    res.status(201).json({
      success: true,
      message: 'Doctor created successfully',
      data: { doctor }
    });
  } catch (error) {
    console.error('Create doctor error:', error);
    res.status(500).json({
      success: false,
      error: 'Failed to create doctor',
      details: error.message
    });
  }
};

/**
 * Update a doctor
 * PUT /api/doctors/:id
 * 
 * All fields are optional - only provided fields will be updated
 */
const updateDoctor = async (req, res) => {
  try {
    const { id } = req.params;
    const updateData = req.body;

    // Check if doctor exists
    const existingDoctor = await prisma.doctor.findUnique({
      where: { id: parseInt(id) }
    });

    if (!existingDoctor) {
      return res.status(404).json({
        success: false,
        error: 'Doctor not found'
      });
    }

    const doctor = await prisma.doctor.update({
      where: { id: parseInt(id) },
      data: updateData,
      include: {
        user: true,
        appointments: true
      }
    });

    res.status(200).json({
      success: true,
      message: 'Doctor updated successfully',
      data: { doctor }
    });
  } catch (error) {
    console.error('Update doctor error:', error);
    res.status(500).json({
      success: false,
      error: 'Failed to update doctor',
      details: error.message
    });
  }
};

/**
 * Delete a doctor
 * DELETE /api/doctors/:id
 * 
 * Note: This will cascade delete all related appointments
 */
const deleteDoctor = async (req, res) => {
  try {
    const { id } = req.params;

    // Check if doctor exists
    const existingDoctor = await prisma.doctor.findUnique({
      where: { id: parseInt(id) }
    });

    if (!existingDoctor) {
      return res.status(404).json({
        success: false,
        error: 'Doctor not found'
      });
    }

    // Delete the doctor (appointments will be cascade deleted)
    await prisma.doctor.delete({
      where: { id: parseInt(id) }
    });

    res.status(200).json({
      success: true,
      message: 'Doctor deleted successfully'
    });
  } catch (error) {
    console.error('Delete doctor error:', error);
    res.status(500).json({
      success: false,
      error: 'Failed to delete doctor',
      details: error.message
    });
  }
};

/**
 * Search doctors by specialization
 * GET /api/doctors/search?specialization=Cardiology
 * 
 * Returns doctors whose specialization matches the search term (case-insensitive)
 */
const searchDoctors = async (req, res) => {
  try {
    const { specialization } = req.query;

    if (!specialization || specialization.trim().length === 0) {
      return res.status(400).json({
        success: false,
        error: 'Search term (specialization) is required'
      });
    }

    const doctors = await prisma.doctor.findMany({
      where: {
        specialization: {
          contains: specialization.trim(),
          mode: 'insensitive'
        },
        status: 'AVAILABLE' // Only return available doctors
      },
      select: {
        id: true,
        name: true,
        specialization: true,
        qualification: true,
        phone: true,
        email: true,
        yearsExperience: true,
        status: true
      },
      orderBy: { name: 'asc' },
      take: 50 // Limit results
    });

    res.status(200).json({
      success: true,
      data: {
        doctors,
        count: doctors.length
      }
    });
  } catch (error) {
    console.error('Search doctors error:', error);
    res.status(500).json({
      success: false,
      error: 'Failed to search doctors',
      details: error.message
    });
  }
};

/**
 * Get doctor statistics
 * GET /api/doctors/stats
 * 
 * Returns summary statistics about doctors
 */
const getDoctorStats = async (req, res) => {
  try {
    // Get total count
    const totalDoctors = await prisma.doctor.count();

    // Get count by status
    const availableCount = await prisma.doctor.count({ where: { status: 'AVAILABLE' } });
    const busyCount = await prisma.doctor.count({ where: { status: 'BUSY' } });
    const onLeaveCount = await prisma.doctor.count({ where: { status: 'ON_LEAVE' } });

    // Get count by specialization
    const specializationCounts = await prisma.doctor.groupBy({
      by: ['specialization'],
      _count: {
        id: true
      }
    });

    res.status(200).json({
      success: true,
      data: {
        totalDoctors,
        byStatus: {
          available: availableCount,
          busy: busyCount,
          onLeave: onLeaveCount
        },
        bySpecialization: specializationCounts.map(s => ({
          specialization: s.specialization,
          count: s._count.id
        }))
      }
    });
  } catch (error) {
    console.error('Get doctor stats error:', error);
    res.status(500).json({
      success: false,
      error: 'Failed to fetch doctor statistics',
      details: error.message
    });
  }
};

/**
 * Get available doctors
 * GET /api/doctors/available
 * 
 * Returns all doctors who are currently available
 */
const getAvailableDoctors = async (req, res) => {
  try {
    const doctors = await prisma.doctor.findMany({
      where: {
        status: 'AVAILABLE'
      },
      select: {
        id: true,
        name: true,
        specialization: true,
        qualification: true,
        yearsExperience: true,
        phone: true,
        email: true
      },
      orderBy: { name: 'asc' }
    });

    res.status(200).json({
      success: true,
      data: {
        doctors,
        count: doctors.length
      }
    });
  } catch (error) {
    console.error('Get available doctors error:', error);
    res.status(500).json({
      success: false,
      error: 'Failed to fetch available doctors',
      details: error.message
    });
  }
};

module.exports = {
  getAllDoctors,
  getDoctorById,
  createDoctor,
  updateDoctor,
  deleteDoctor,
  searchDoctors,
  getDoctorStats,
  getAvailableDoctors
};