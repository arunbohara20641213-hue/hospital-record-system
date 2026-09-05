#include "common.h"

const char* hs_strerror(HsStatus status) {
    switch (status) {
        case HS_OK:              return "success";
        case HS_ERR_NULL:        return "unexpected NULL argument";
        case HS_ERR_ALLOC:       return "out of memory";
        case HS_ERR_NOT_FOUND:   return "record not found";
        case HS_ERR_DUPLICATE:   return "record already exists";
        case HS_ERR_INVALID:     return "invalid input";
        case HS_ERR_INVALID_DATE:return "invalid date/time";
        case HS_ERR_IO:          return "file I/O error";
        case HS_ERR_DB:          return "database error";
        case HS_ERR_CONFLICT:    return "scheduling conflict";
        case HS_ERR_CANCELLED:   return "cancelled";
        case HS_ERR_STATE:       return "operation not allowed in current state";
    }
    return "unknown error";
}
