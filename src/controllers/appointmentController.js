const { PrismaClient } = require('@prisma/client');

const prisma = new PrismaClient();

/**
 * Get all appointments with optional filtering
 * GET /api/appointments?status=PENDING&page=1&limit=10
 * 
 * Query parameters:
 * - status: Filter by appointment status
 * - patientId: Filter by patient ID
 * - doctorId: Filter by doctor ID
 * - date: Filter by specific date (YYYY-MM-DD)
 * - page: Page number for pagination (default: 1)
 * - limit: Items per page (default: 10, max: 100)
 */
const getAllAppointments = async (req, res) => {
  try {
    const { status, patientId, doctorId, date, page = 1, limit = 10 } = req.query;

    // Build where clause for filtering
    const where = {};

    // Filter by status if provided
    if (status) {
      where.status = status;
    }

    // Filter by patient ID if provided
    if (patientId) {
      where.patientId = parseInt(patientId);
    }

    // Filter by doctor ID if provided
    if (doctorId) {
      where.doctorId = parseInt(doctorId);
    }

    // Filter by date if provided
    if (date) {
      const startDate = new Date(date);
      startDate.setHours(0, 0, 0, 0);
      const endDate = new Date(date);
      endDate.setHours(23, 59, 59, 999);
      where.dateTime = {
        gte: startDate,
        lte: endDate
      };
    }

    // Calculate pagination
    const skip = (parseInt(page) - 1) * parseInt(limit);
    const take = parseInt(limit);

    // Get total count for pagination info
    const total = await prisma.appointment.count({ where });

    // Fetch appointments with pagination
    const appointments = await prisma.appointment.findMany({
      where,
      skip,
      take,
      orderBy: { dateTime: 'asc' }, // Earliest first
      include: {
        patient: {
          select: {
            id: true,
            name: true,
            age: true,
            phone: true,
            status: true
          }
        },
        doctor: {
          select: {
            id: true,
            name: true,
            specialization: true,
            phone: true
          }
        }
      }
    });

    res.status(200).json({
      success: true,
      data: {
        appointments,
        pagination: {
          total,
          page: parseInt(page),
          limit: parseInt(limit),
          totalPages: Math.ceil(total / parseInt(limit))
        }
      }
    });
  } catch (error) {
    console.error('Get all appointments error:', error);
    res.status(500).json({
      success: false,
      error: 'Failed to fetch appointments',
      details: error.message
    });
  }
};

/**
 * Get a single appointment by ID
 * GET /api/appointments/:id
 */
const getAppointmentById = async (req, res) => {
  try {
    const { id } = req.params;

    const appointment = await prisma.appointment.findUnique({
      where: { id: parseInt(id) },
      include: {
        patient: {
          select: {
            id: true,
            name: true,
            age: true,
            gender: true,
            phone: true,
            email: true,
            bloodGroup: true
          }
        },
        doctor: {
          select: {
            id: true,
            name: true,
            specialization: true,
            qualification: true,
            phone: true,
            email: true
          }
        }
      }
    });

    if (!appointment) {
      return res.status(404).json({
        success: false,
        error: 'Appointment not found'
      });
    }

    res.status(200).json({
      success: true,
      data: { appointment }
    });
  } catch (error) {
    console.error('Get appointment by ID error:', error);
    res.status(500).json({
      success: false,
      error: 'Failed to fetch appointment',
      details: error.message
    });
  }
};

/**
 * Create a new appointment
 * POST /api/appointments
 * 
 * Body:
 * - patientId: ID of the patient
 * - doctorId: ID of the doctor
 * - dateTime: Appointment date and time (ISO format)
 * - notes: Optional notes about the appointment
 */
const createAppointment = async (req, res) => {
  try {
    const { patientId, doctorId, dateTime, notes } = req.body;

    // Verify patient exists
    const patient = await prisma.patient.findUnique({
      where: { id: patientId }
    });

    if (!patient) {
      return res.status(404).json({
        success: false,
        error: 'Patient not found'
      });
    }

    // Verify doctor exists
    const doctor = await prisma.doctor.findUnique({
      where: { id: doctorId }
    });

    if (!doctor) {
      return res.status(404).json({
        success: false,
        error: 'Doctor not found'
      });
    }

    // Check if doctor is available
    if (doctor.status === 'ON_LEAVE') {
      return res.status(400).json({
        success: false,
        error: 'Doctor is currently on leave'
      });
    }

    // Check for conflicting appointments (same doctor, same time)
    const appointmentDateTime = new Date(dateTime);
    const conflictingAppointment = await prisma.appointment.findFirst({
      where: {
        doctorId,
        dateTime: appointmentDateTime,
        status: {
          in: ['PENDING', 'COMPLETED']
        }
      }
    });

    if (conflictingAppointment) {
      return res.status(409).json({
        success: false,
        error: 'Doctor already has an appointment at this time'
      });
    }

    const appointment = await prisma.appointment.create({
      data: {
        patientId,
        doctorId,
        dateTime: appointmentDateTime,
        notes,
        status: 'PENDING'
      },
      include: {
        patient: {
          select: {
            id: true,
            name: true,
            phone: true
          }
        },
        doctor: {
          select: {
            id: true,
            name: true,
            specialization: true
          }
        }
      }
    });

    // Update doctor status to BUSY if they have pending appointments
    if (doctor.status === 'AVAILABLE') {
      await prisma.doctor.update({
        where: { id: doctorId },
        data: { status: 'BUSY' }
      });
    }

    res.status(201).json({
      success: true,
      message: 'Appointment scheduled successfully',
      data: { appointment }
    });
  } catch (error) {
    console.error('Create appointment error:', error);
    res.status(500).json({
      success: false,
      error: 'Failed to create appointment',
      details: error.message
    });
  }
};

/**
 * Update an appointment
 * PUT /api/appointments/:id
 * 
 * All fields are optional - only provided fields will be updated
 */
const updateAppointment = async (req, res) => {
  try {
    const { id } = req.params;
    const updateData = req.body;

    // Check if appointment exists
    const existingAppointment = await prisma.appointment.findUnique({
      where: { id: parseInt(id) }
    });

    if (!existingAppointment) {
      return res.status(404).json({
        success: false,
        error: 'Appointment not found'
      });
    }

    // Verify patient if patientId is being updated
    if (updateData.patientId) {
      const patient = await prisma.patient.findUnique({
        where: { id: updateData.patientId }
      });
      if (!patient) {
        return res.status(404).json({
          success: false,
          error: 'Patient not found'
        });
      }
    }

    // Verify doctor if doctorId is being updated
    if (updateData.doctorId) {
      const doctor = await prisma.doctor.findUnique({
        where: { id: updateData.doctorId }
      });
      if (!doctor) {
        return res.status(404).json({
          success: false,
          error: 'Doctor not found'
        });
      }
    }

    // Convert dateTime to Date if provided
    if (updateData.dateTime) {
      updateData.dateTime = new Date(updateData.dateTime);
    }

    const appointment = await prisma.appointment.update({
      where: { id: parseInt(id) },
      data: updateData,
      include: {
        patient: {
          select: {
            id: true,
            name: true,
            phone: true
          }
        },
        doctor: {
          select: {
            id: true,
            name: true,
            specialization: true
          }
        }
      }
    });

    res.status(200).json({
      success: true,
      message: 'Appointment updated successfully',
      data: { appointment }
    });
  } catch (error) {
    console.error('Update appointment error:', error);
    res.status(500).json({
      success: false,
      error: 'Failed to update appointment',
      details: error.message
    });
  }
};

/**
 * Update appointment status
 * PUT /api/appointments/:id/status
 * 
 * Body:
 * - status: New status (PENDING, COMPLETED, CANCELLED, NO_SHOW)
 */
const updateAppointmentStatus = async (req, res) => {
  try {
    const { id } = req.params;
    const { status } = req.body;

    // Check if appointment exists
    const existingAppointment = await prisma.appointment.findUnique({
      where: { id: parseInt(id) }
    });

    if (!existingAppointment) {
      return res.status(404).json({
        success: false,
        error: 'Appointment not found'
      });
    }

    // Update the appointment status
    const appointment = await prisma.appointment.update({
      where: { id: parseInt(id) },
      data: { status },
      include: {
        patient: {
          select: {
            id: true,
            name: true
          }
        },
        doctor: {
          select: {
            id: true,
            name: true,
            specialization: true
          }
        }
      }
    });

    // If appointment is completed or cancelled, check if doctor should be AVAILABLE
    if (status === 'COMPLETED' || status === 'CANCELLED') {
      const pendingCount = await prisma.appointment.count({
        where: {
          doctorId: existingAppointment.doctorId,
          status: 'PENDING'
        }
      });

      // If no pending appointments, set doctor to AVAILABLE
      if (pendingCount === 0) {
        await prisma.doctor.update({
          where: { id: existingAppointment.doctorId },
          data: { status: 'AVAILABLE' }
        });
      }
    }

    res.status(200).json({
      success: true,
      message: 'Appointment status updated successfully',
      data: { appointment }
    });
  } catch (error) {
    console.error('Update appointment status error:', error);
    res.status(500).json({
      success: false,
      error: 'Failed to update appointment status',
      details: error.message
    });
  }
};

/**
 * Delete an appointment
 * DELETE /api/appointments/:id
 */
const deleteAppointment = async (req, res) => {
  try {
    const { id } = req.params;

    // Check if appointment exists
    const existingAppointment = await prisma.appointment.findUnique({
      where: { id: parseInt(id) }
    });

    if (!existingAppointment) {
      return res.status(404).json({
        success: false,
        error: 'Appointment not found'
      });
    }

    // Delete the appointment
    await prisma.appointment.delete({
      where: { id: parseInt(id) }
    });

    res.status(200).json({
      success: true,
      message: 'Appointment deleted successfully'
    });
  } catch (error) {
    console.error('Delete appointment error:', error);
    res.status(500).json({
      success: false,
      error: 'Failed to delete appointment',
      details: error.message
    });
  }
};

/**
 * Get appointments by patient ID
 * GET /api/appointments/patient/:patientId
 */
const getAppointmentsByPatient = async (req, res) => {
  try {
    const { patientId } = req.params;
    const { status } = req.query;

    // Verify patient exists
    const patient = await prisma.patient.findUnique({
      where: { id: parseInt(patientId) }
    });

    if (!patient) {
      return res.status(404).json({
        success: false,
        error: 'Patient not found'
      });
    }

    // Build where clause
    const where = { patientId: parseInt(patientId) };
    if (status) {
      where.status = status;
    }

    const appointments = await prisma.appointment.findMany({
      where,
      include: {
        doctor: {
          select: {
            id: true,
            name: true,
            specialization: true,
            phone: true
          }
        }
      },
      orderBy: { dateTime: 'desc' }
    });

    res.status(200).json({
      success: true,
      data: {
        appointments,
        count: appointments.length
      }
    });
  } catch (error) {
    console.error('Get appointments by patient error:', error);
    res.status(500).json({
      success: false,
      error: 'Failed to fetch patient appointments',
      details: error.message
    });
  }
};

/**
 * Get appointments by doctor ID
 * GET /api/appointments/doctor/:doctorId
 */
const getAppointmentsByDoctor = async (req, res) => {
  try {
    const { doctorId } = req.params;
    const { status, date } = req.query;

    // Verify doctor exists
    const doctor = await prisma.doctor.findUnique({
      where: { id: parseInt(doctorId) }
    });

    if (!doctor) {
      return res.status(404).json({
        success: false,
        error: 'Doctor not found'
      });
    }

    // Build where clause
    const where = { doctorId: parseInt(doctorId) };

    if (status) {
      where.status = status;
    }

    if (date) {
      const startDate = new Date(date);
      startDate.setHours(0, 0, 0, 0);
      const endDate = new Date(date);
      endDate.setHours(23, 59, 59, 999);
      where.dateTime = {
        gte: startDate,
        lte: endDate
      };
    }

    const appointments = await prisma.appointment.findMany({
      where,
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
      orderBy: { dateTime: 'asc' }
    });

    res.status(200).json({
      success: true,
      data: {
        appointments,
        count: appointments.length
      }
    });
  } catch (error) {
    console.error('Get appointments by doctor error:', error);
    res.status(500).json({
      success: false,
      error: 'Failed to fetch doctor appointments',
      details: error.message
    });
  }
};

/**
 * Get appointment statistics
 * GET /api/appointments/stats
 */
const getAppointmentStats = async (req, res) => {
  try {
    const totalAppointments = await prisma.appointment.count();

    const pendingCount = await prisma.appointment.count({ where: { status: 'PENDING' } });
    const completedCount = await prisma.appointment.count({ where: { status: 'COMPLETED' } });
    const cancelledCount = await prisma.appointment.count({ where: { status: 'CANCELLED' } });
    const noShowCount = await prisma.appointment.count({ where: { status: 'NO_SHOW' } });

    // Today's appointments
    const today = new Date();
    today.setHours(0, 0, 0, 0);
    const tomorrow = new Date(today);
    tomorrow.setDate(tomorrow.getDate() + 1);

    const todayAppointments = await prisma.appointment.count({
      where: {
        dateTime: {
          gte: today,
          lt: tomorrow
        }
      }
    });

    res.status(200).json({
      success: true,
      data: {
        totalAppointments,
        byStatus: {
          pending: pendingCount,
          completed: completedCount,
          cancelled: cancelledCount,
          noShow: noShowCount
        },
        today: todayAppointments
      }
    });
  } catch (error) {
    console.error('Get appointment stats error:', error);
    res.status(500).json({
      success: false,
      error: 'Failed to fetch appointment statistics',
      details: error.message
    });
  }
};

module.exports = {
  getAllAppointments,
  getAppointmentById,
  createAppointment,
  updateAppointment,
  updateAppointmentStatus,
  deleteAppointment,
  getAppointmentsByPatient,
  getAppointmentsByDoctor,
  getAppointmentStats
};