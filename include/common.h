#ifndef COMMON_H
#define COMMON_H

#include <stddef.h>

/*
 * common.h - Shared status codes and field size limits.
 *
 * Every core function returns HsStatus. Core layers must NEVER print;
 * they translate outcomes into these codes and the UI layer renders
 * human-readable messages via hs_strerror().
 */

typedef enum {
    HS_OK = 0,             /* success                                        */
    HS_ERR_NULL = -1,      /* unexpected NULL argument                       */
    HS_ERR_ALLOC = -2,     /* memory allocation failed                       */
    HS_ERR_NOT_FOUND = -3, /* referenced record does not exist               */
    HS_ERR_DUPLICATE = -4, /* record with same ID already exists             */
    HS_ERR_INVALID = -5,   /* invalid argument / value                       */
    HS_ERR_INVALID_DATE = -6, /* date/time failed validation                 */
    HS_ERR_IO = -7,        /* file I/O failure                               */
    HS_ERR_DB = -8,        /* database failure                               */
    HS_ERR_CONFLICT = -9,  /* scheduling / business rule conflict            */
    HS_ERR_CANCELLED = -10,/* operation cancelled (e.g. EOF on input)        */
    HS_ERR_STATE = -11     /* operation not valid in current state           */
} HsStatus;

const char* hs_strerror(HsStatus status);

/* ---- shared field size limits ---- */
#define HS_NAME_LEN        100
#define HS_ADDRESS_LEN     200
#define HS_PHONE_LEN       20
#define HS_EMAIL_LEN       100
#define HS_BLOOD_LEN       5
#define HS_GENDER_LEN      10
#define HS_HISTORY_LEN     500
#define HS_NOTES_LEN       500
#define HS_SPEC_LEN        50
#define HS_QUAL_LEN        100
#define HS_DIAGNOSIS_LEN   200
#define HS_MED_LEN         100
#define HS_DOSAGE_LEN      50
#define HS_FREQ_LEN        50
#define HS_SUMMARY_LEN     160
#define HS_PATH_LEN        512

#endif /* COMMON_H */
