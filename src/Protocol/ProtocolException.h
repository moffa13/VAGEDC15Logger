#pragma once

#define PROTOCOL_EXCEPTION_NAMES(X)                                              \
    X(UNKNOWN)                                                                   \
    X(BAD_FRAME)             /* KWP2000, response body incoherent */             \
    X(BAD_CHECKSUM)          /* KWP2000, final received checksum is wrong */     \
    X(ERROR_RETURNED)        /* 0x7F */                                          \
    X(TIMEOUT)               /* Read timeout */                                  \
    X(COMPLEMENT_MISMATCH)   /* Mostly KWP1281, the received complement is wrong */ \
    X(ECHO_MISMATCH)         /* Echo received by FTDI is wrong */                \
    X(INVALID_RESPONSE)      /* Did get what the code expected (e.g bad data length, ...) */ \
    X(BAD_PROTOCOL)          /* Expecting 1281, got 2000 or the opposite */      \
    X(BAD_END_OF_BLOCK)      /* KWP1281, end of block was not 0x30 */            \
    X(WRONG_BLOCK)           /* Response block title was not the expected one */


class ProtocolException : public std::runtime_error {
    using std::runtime_error::runtime_error;
public:
    enum class ExceptionName {
#define X(name) name,
        PROTOCOL_EXCEPTION_NAMES(X)
#undef X
    };

    constexpr std::string_view toString() const {
        switch (name) {
#define X(name) case ExceptionName::name: return #name;
            PROTOCOL_EXCEPTION_NAMES(X)
#undef X
        }
        return "INVALID";
    }
    ProtocolException(const std::string& message, ExceptionName exceptionName) : std::runtime_error::runtime_error(message), name(exceptionName) {}
    ExceptionName name{ ExceptionName::UNKNOWN };
};
