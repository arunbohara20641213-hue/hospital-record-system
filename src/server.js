require('dotenv').config();

const { app, prisma } = require('./app');

/**
 * Server Entry Point
 * 
 * This file is the main entry point for starting the Hospital API server.
 * It imports the Express app from app.js and starts the HTTP server.
 * 
 * Usage:
 *   Development: npm run dev
 *   Production: npm start
 */

const PORT = process.env.PORT || 3000;

// Start the server
const server = app.listen(PORT, () => {
  console.log('========================================');
  console.log('  Hospital Management System API');
  console.log('========================================');
  console.log(`Environment: ${process.env.NODE_ENV || 'development'}`);
  console.log(`Server URL: http://localhost:${PORT}`);
  console.log(`Health Check: http://localhost:${PORT}/health`);
  console.log('========================================');
  console.log('API Endpoints:');
  console.log('  POST   /api/auth/register  - Register new user');
  console.log('  POST   /api/auth/login     - User login');
  console.log('  GET    /api/auth/me        - Get current user');
  console.log('  PUT    /api/auth/password  - Update password');
  console.log('  ----------------------------------------');
  console.log('  GET    /api/patients       - List patients');
  console.log('  POST   /api/patients       - Create patient');
  console.log('  GET    /api/patients/:id   - Get patient');
  console.log('  PUT    /api/patients/:id   - Update patient');
  console.log('  DELETE /api/patients/:id   - Delete patient');
  console.log('  ----------------------------------------');
  console.log('  GET    /api/doctors        - List doctors');
  console.log('  POST   /api/doctors        - Create doctor');
  console.log('  GET    /api/doctors/:id    - Get doctor');
  console.log('  PUT    /api/doctors/:id    - Update doctor');
  console.log('  DELETE /api/doctors/:id    - Delete doctor');
  console.log('  ----------------------------------------');
  console.log('  GET    /api/appointments          - List appointments');
  console.log('  POST   /api/appointments          - Create appointment');
  console.log('  GET    /api/appointments/:id      - Get appointment');
  console.log('  PUT    /api/appointments/:id      - Update appointment');
  console.log('  PUT    /api/appointments/:id/status - Update status');
  console.log('  DELETE /api/appointments/:id      - Delete appointment');
  console.log('========================================');
});

// Handle server errors
server.on('error', (error) => {
  if (error.code === 'EADDRINUSE') {
    console.error(`Port ${PORT} is already in use. Please use a different port or stop the process using this port.`);
  } else {
    console.error('Server error:', error);
  }
  process.exit(1);
});

// Handle graceful shutdown from server
process.on('SIGTERM', () => {
  console.log('\nSIGTERM received. Closing server...');
  server.close(() => {
    console.log('HTTP server closed');
  });
});

module.exports = server;