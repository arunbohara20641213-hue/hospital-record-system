# Hospital Management System - REST API

A comprehensive REST API backend for hospital record management built with Node.js, Express, and Prisma ORM with PostgreSQL.

## 🏗️ Project Structure

```
hospital_system/
├── prisma/
│   └── schema.prisma          # Database schema and models
├── src/
│   ├── controllers/           # Request handlers
│   │   ├── authController.js
│   │   ├── patientController.js
│   │   ├── doctorController.js
│   │   └── appointmentController.js
│   ├── middleware/            # Custom middleware
│   │   ├── authMiddleware.js  # JWT authentication & role-based access
│   │   ├── validationMiddleware.js  # Zod validation schemas
│   │   └── errorHandler.js    # Global error handling
│   ├── routes/                # API route definitions
│   │   ├── authRoutes.js
│   │   ├── patientRoutes.js
│   │   ├── doctorRoutes.js
│   │   └── appointmentRoutes.js
│   ├── app.js                 # Express app configuration
│   └── server.js              # Server entry point
├── .env.example               # Environment variables template
└── package.json
```

## 🚀 Quick Start

### Prerequisites

- Node.js 18+ installed
- PostgreSQL database running
- npm or yarn package manager

### Installation

1. **Clone and install dependencies:**
```bash
npm install
```

2. **Set up environment variables:**
```bash
# Copy the example file
cp .env.example .env

# Edit .env with your configuration
# DATABASE_URL="postgresql://user:password@localhost:5432/hospital_db"
# JWT_SECRET="your-secret-key"
```

3. **Generate Prisma client and run migrations:**
```bash
npm run db:generate
npm run db:migrate
```

4. **Start the server:**
```bash
# Development mode (with auto-reload)
npm run dev

# Production mode
npm start
```

The API will be available at `http://localhost:3000`

## 📋 Available Scripts

| Script | Description |
|--------|-------------|
| `npm start` | Start production server |
| `npm run dev` | Start development server with auto-reload |
| `npm run db:generate` | Generate Prisma client |
| `npm run db:migrate` | Run database migrations (development) |
| `npm run db:migrate:prod` | Run migrations (production) |
| `npm run db:studio` | Open Prisma Studio (database GUI) |
| `npm run db:push` | Push schema to database (dev only) |

## 🔐 Authentication

The API uses JWT (JSON Web Token) authentication. After logging in, include the token in the `Authorization` header:

```
Authorization: Bearer <your-jwt-token>
```

### User Roles

- **ADMIN** - Full access to all resources
- **DOCTOR** - Access to patients, appointments, and own profile
- **RECEPTIONIST** - Access to schedule appointments and manage records

## 📚 API Endpoints

### Authentication

| Method | Endpoint | Description | Access |
|--------|----------|-------------|--------|
| POST | `/api/auth/register` | Register new user | Public |
| POST | `/api/auth/login` | User login | Public |
| GET | `/api/auth/me` | Get current user | Private |
| PUT | `/api/auth/password` | Update password | Private |

### Patients

| Method | Endpoint | Description | Access |
|--------|----------|-------------|--------|
| GET | `/api/patients` | List all patients | Private |
| GET | `/api/patients/search` | Search by name | Private |
| GET | `/api/patients/stats` | Get statistics | Private |
| GET | `/api/patients/:id` | Get single patient | Private |
| POST | `/api/patients` | Create patient | Private |
| PUT | `/api/patients/:id` | Update patient | Private |
| DELETE | `/api/patients/:id` | Delete patient | Admin |

### Doctors

| Method | Endpoint | Description | Access |
|--------|----------|-------------|--------|
| GET | `/api/doctors` | List all doctors | Private |
| GET | `/api/doctors/available` | List available doctors | Private |
| GET | `/api/doctors/search` | Search by specialization | Private |
| GET | `/api/doctors/stats` | Get statistics | Private |
| GET | `/api/doctors/:id` | Get single doctor | Private |
| POST | `/api/doctors` | Create doctor | Admin, Receptionist |
| PUT | `/api/doctors/:id` | Update doctor | Private |
| DELETE | `/api/doctors/:id` | Delete doctor | Admin |

### Appointments

| Method | Endpoint | Description | Access |
|--------|----------|-------------|--------|
| GET | `/api/appointments` | List all appointments | Private |
| GET | `/api/appointments/stats` | Get statistics | Private |
| GET | `/api/appointments/patient/:id` | List by patient | Private |
| GET | `/api/appointments/doctor/:id` | List by doctor | Private |
| GET | `/api/appointments/:id` | Get single appointment | Private |
| POST | `/api/appointments` | Create appointment | Private |
| PUT | `/api/appointments/:id` | Update appointment | Private |
| PUT | `/api/appointments/:id/status` | Update status only | Private |
| DELETE | `/api/appointments/:id` | Delete appointment | Admin |

## 📝 Request/Response Examples

### Register User

```bash
curl -X POST http://localhost:3000/api/auth/register \
  -H "Content-Type: application/json" \
  -d '{
    "username": "admin",
    "email": "admin@hospital.com",
    "password": "SecurePass123!",
    "role": "ADMIN"
  }'
```

### Login

```bash
curl -X POST http://localhost:3000/api/auth/login \
  -H "Content-Type: application/json" \
  -d '{
    "username": "admin",
    "password": "SecurePass123!"
  }'
```

Response:
```json
{
  "success": true,
  "message": "Login successful",
  "data": {
    "token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9...",
    "user": {
      "id": 1,
      "username": "admin",
      "email": "admin@hospital.com",
      "role": "ADMIN"
    }
  }
}
```

### Create Patient

```bash
curl -X POST http://localhost:3000/api/patients \
  -H "Content-Type: application/json" \
  -H "Authorization: Bearer YOUR_TOKEN" \
  -d '{
    "name": "John Doe",
    "age": 45,
    "gender": "Male",
    "address": "123 Main St",
    "phone": "555-1234",
    "email": "john@email.com",
    "bloodGroup": "O+",
    "medicalHistory": "No known allergies"
  }'
```

### Schedule Appointment

```bash
curl -X POST http://localhost:3000/api/appointments \
  -H "Content-Type: application/json" \
  -H "Authorization: Bearer YOUR_TOKEN" \
  -d '{
    "patientId": 1,
    "doctorId": 1,
    "dateTime": "2025-01-15T10:00:00Z",
    "notes": "Regular checkup"
  }'
```

## 🗄️ Database Models

### Patient
- id, name, age, gender, address, phone, email
- bloodGroup, medicalHistory, status
- admissionDate, dischargeDate

### Doctor
- id, name, specialization, qualification
- phone, email, yearsExperience, status

### Appointment
- id, patientId, doctorId, dateTime
- notes, status (PENDING/COMPLETED/CANCELLED/NO_SHOW)

### User
- id, username, email, password (hashed)
- role (ADMIN/DOCTOR/RECEPTIONIST)

## ⚙️ Environment Variables

| Variable | Description | Default |
|----------|-------------|---------|
| PORT | Server port | 3000 |
| NODE_ENV | Environment | development |
| DATABASE_URL | PostgreSQL connection string | Required |
| JWT_SECRET | JWT signing secret | Required |
| JWT_EXPIRES_IN | Token expiration | 7d |
| CORS_ORIGIN | Allowed CORS origin | * |

## 🔒 Security Features

- **JWT Authentication** - Secure token-based auth
- **Role-Based Access Control** - Granular permissions
- **Input Validation** - Zod schema validation
- **Rate Limiting** - Prevents brute force attacks
- **Helmet.js** - Security HTTP headers
- **CORS Protection** - Cross-origin request control
- **Password Hashing** - bcrypt with salt rounds

## 🛠️ Technologies Used

- **Runtime:** Node.js
- **Framework:** Express.js
- **Database:** PostgreSQL
- **ORM:** Prisma
- **Validation:** Zod
- **Authentication:** JWT (jsonwebtoken)
- **Password Hashing:** bcryptjs
- **Security:** Helmet, express-rate-limit, CORS

## 📜 License

MIT License